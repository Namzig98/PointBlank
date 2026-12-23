#include "Dock04.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "DockSound.h"

// Only rounds that actually pass an operator's head or shoulders can crack.
// Test the finite trace, then the gap to the listener so walls block the cue.
void ADock04Controller::CheckFlyby(FVector Origin,FVector End)
{
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    const double Now=GetWorld()->GetTimeSeconds();
    if (!HasAuthority() || Now<NextFlyby || !Op || Op->Life) return;
    const FVector Ear=Op->EyePosition();
    const FVector Pass=FMath::ClosestPointOnSegment(Ear,Origin,End);
    if (FVector::DistSquared(Ear,Pass)>FMath::Square(135.) ||
        Pass.Equals(End,1.) || Pass.Equals(Origin,1.)) return;
    if (GetWorld()->LineTraceTestByChannel(Ear,Pass,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(DockPass),false,Op))) return;
    NextFlyby=Now+.16;
    ClientIncoming(FRotator::CompressAxisToByte((Pass-Ear).Rotation().Yaw),false,true,Pass);
}

float ADock04Controller::NearMissBlink(double Now) const
{
    // Follow-up passes start from the current shade instead of flashing clear.
    const float Age=float(Now-LastFlyby);
    if (Age<0 || Age>=.64f) return 0;
    const float Close=FMath::SmoothStep(0.f,.064f,Age);
    const float Open=1.f-FMath::SmoothStep(.085f,.42f,Age);
    const float Tail=1.f-FMath::SmoothStep(.16f,.64f,Age);
    return FMath::Lerp(BlinkFrom,BlinkPeak,Close)*(.75f*Open+.25f*Tail);
}

void ADock04Controller::ClientIncoming_Implementation(uint8 Bearing,bool bPlate,bool bPass,FVector_NetQuantize Point)
{
    UWorld& World=*GetWorld();
    auto* State=World.GetGameState<ADock04State>();
    if (!IsLocalController() || !State || State->Outcome || !State->IsExpedition()) return;
    FirePressure=FMath::Min(1.f,FirePressure+(bPass?.38f:.62f));
    if (bPass)
    {
        BlinkFrom=NearMissBlink(World.GetTimeSeconds());
        BlinkPeak=.69f+.28f*FirePressure;
        LastFlyby=World.GetTimeSeconds();
        FlybyYaw=FRotator::DecompressAxisFromByte(Bearing);
        DockSound::NearMiss(World,Point);
    }
    else
    {
        LastStrike=World.GetTimeSeconds();
        StrikeYaw=FRotator::DecompressAxisFromByte(Bearing);
        bPlateHit=bPlate;
        DockSound::Hurt(World,bPlate);
        if (auto* Op=Cast<ACoopOperator>(GetPawn()))
            Op->ReactToStrike(bPlate?.58f:1.f, FMath::Sin(FMath::DegreesToRadians(StrikeYaw-float(GetControlRotation().Yaw))));
    }
}

void ADock04Controller::TickDistress(const ACoopOperator& Op)
{
    UWorld& World=*GetWorld();
    const double Now=World.GetTimeSeconds();
    if (Op.Life) FirePressure=0;
    else if (Now-FMath::Max(LastFlyby,LastStrike)>.32)
        FirePressure=FMath::Max(0.f,FirePressure-World.GetDeltaSeconds()*.62f);
    const bool UnderFire=FirePressure>.52f;
    if (Op.Life==2 || (!Op.Life && Health>35 && !UnderFire))
    {
        NextPulse=0;
        LastPulse=-100;
        return;
    }
    if (Now>=NextBreath)
    {
        NextBreath=Now+(Op.Life?2.35:1.74);
        DockSound::Breath(World);
    }
    // Incoming volleys draw a breath. Reserve the heartbeat for critical HP.
    if (!Op.Life && Health>35) return;
    if (Now<NextPulse) return;
    LastPulse=Now;
    NextPulse=Now+(Op.Life?.93:FMath::Lerp(.55,.81,FMath::Clamp(Health/35.,0.,1.)));
    DockSound::Pulse(World);
}

ACoopOperator* ADock04Controller::FindReviveTarget() const
{
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    const auto* Helper=Cast<ACoopOperator>(GetPawn());
    if (!State || State->Outcome || !Helper || Helper->Life) return nullptr;

    const double Now=State->GetServerWorldTimeSeconds();
    const bool Server=HasAuthority();
    ACoopOperator* Patient=nullptr;
    double Best=FMath::Square(220.);
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (*It==Helper || It->Life!=1 || It->RescueEnd<=Now) continue;
        const double Distance=FVector::DistSquared(Helper->GetActorLocation(),It->GetActorLocation());
        if (Distance>Best) continue;
        // Other players' controllers exist only on the server. Actor order can differ on guests.
        const auto* TargetState=It->GetPlayerState();
        if (Server ? !Cast<ADock04Controller>(It->GetController()) : !IsValid(TargetState)) continue;
        if (Patient && Distance==Best && TargetState && Patient->GetPlayerState() &&
            TargetState->GetPlayerId()>=Patient->GetPlayerState()->GetPlayerId()) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(DockRevive),false,Helper);
        Query.AddIgnoredActor(*It);
        if (GetWorld()->LineTraceTestByChannel(Helper->GetPawnViewLocation(),
            It->GetActorLocation(),ECC_Visibility,Query)) continue;
        Patient=*It;
        Best=Distance;
    }
    return Patient;
}

bool ADock04Controller::TryRevive()
{
    if (!HasAuthority()) return false;
    auto* Patient=FindReviveTarget();
    if (!Patient) return false;
    auto* OwnerPC=CastChecked<ADock04Controller>(Patient->GetController());
    Patient->Life=0;
    Patient->RescueEnd=0;
    Patient->ApplyLife();
    Patient->ForceNetUpdate();
    OwnerPC->Health=48;
    OwnerPC->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock revived %s by %s"),*GetNameSafe(Patient),*GetNameSafe(GetPawn()));
    return true;
}

void ADock04State::TickSurvival(float Dt)
{
    if (!HasAuthority() || Outcome) return;
    const double Now=GetServerWorldTimeSeconds();
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (const auto* Seat=Cast<ADock04Controller>(It->GetController()))
            It->Condition=uint8(FMath::Clamp(Seat->Health,0,100));
        if (It->Life!=1 || It->RescueEnd>Now) continue;
        It->Life=2;
        It->RescueEnd=0;
        It->ApplyLife();
        It->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock rescue window expired %s"),*GetNameSafe(*It));
    }
}
