#include "Dock04.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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

void ADock04Controller::ClientIncoming_Implementation(uint8 Bearing,bool bPlate,bool bPass,FVector_NetQuantize Point)
{
    UWorld& World=*GetWorld();
    auto* State=World.GetGameState<ADock04State>();
    if (!IsLocalController() || !State || State->Outcome || !State->IsExpedition()) return;
    if (bPass)
    {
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
    }
}

void ADock04Controller::TickDistress(const ACoopOperator& Op)
{
    UWorld& World=*GetWorld();
    const double Now=World.GetTimeSeconds();
    if (Op.Life==2 || (!Op.Life && Health>35))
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
    if (Now<NextPulse) return;
    LastPulse=Now;
    NextPulse=Now+(Op.Life?.93:FMath::Lerp(.55,.81,FMath::Clamp(Health/35.,0.,1.)));
    DockSound::Pulse(World);
}

bool ADock04Controller::TryRevive()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Helper=Cast<ACoopOperator>(GetPawn());
    if (!HasAuthority() || !State || State->Outcome || !Helper || Helper->Life!=0) return false;

    ACoopOperator* Patient=nullptr;
    double Best=FMath::Square(220.);
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (It->Life!=1 || It->BleedEnd<=State->GetServerWorldTimeSeconds() ||
            !Cast<ADock04Controller>(It->GetController())) continue;
        const double Distance=FVector::DistSquared(Helper->GetActorLocation(),It->GetActorLocation());
        if (Distance>Best) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(DockRevive),false,Helper);
        Query.AddIgnoredActor(*It);
        if (GetWorld()->LineTraceTestByChannel(Helper->GetPawnViewLocation(),
            It->GetActorLocation(),ECC_Visibility,Query)) continue;
        Patient=*It;
        Best=Distance;
    }
    if (!Patient) return false;
    auto* OwnerPC=CastChecked<ADock04Controller>(Patient->GetController());
    Patient->Life=0;
    Patient->BleedEnd=0;
    Patient->ApplyLife();
    Patient->ForceNetUpdate();
    OwnerPC->Health=48;
    OwnerPC->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock revived %s by %s"),*GetNameSafe(Patient),*GetNameSafe(Helper));
    return true;
}

void ADock04State::TickSurvival(float Dt)
{
    if (!HasAuthority() || Outcome) return;
    const double Now=GetServerWorldTimeSeconds();
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (It->Life!=1 || It->BleedEnd>Now) continue;
        It->Life=2;
        It->BleedEnd=0;
        It->ApplyLife();
        It->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock bled out %s"),*GetNameSafe(*It));
    }
}
