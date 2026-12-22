#include "DockGuard.h"
#include "CombatLab.h"
#include "DockSound.h"
#include "Dock04.h"
#include "DockDevTuning.h"
#include "Camera/CameraActor.h"
#include "Dock04Layout.h"
#include "RangeImpact.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Gangman.h"

namespace
{
const FVector Eyes(0,0,154);
const DockDev::FTuning& GuardTune(const ADockGuard& G)
{
    static const DockDev::FTuning Defaults;
    auto* S=G.GetWorld()->GetGameState<ADock04State>();
    return S?DockDev::For(*S):Defaults;
}
bool Safe(const FVector& P,bool Night)
{
    if (Night) return P.Y>2030 && P.X< -2200;
    return P.X < -2700 && FMath::Abs(P.Y-Dock04::VanRear.Y)<1200;
}
}

ADockGuard::ADockGuard()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(25);
    bExternalOrders=true;
    Bay=7;
}

void ADockGuard::SpawnPost(UWorld& World,int Index,FVector Start,FVector End,double Yaw)
{
    // Reverse selected aisle patrols without moving a guard off their authored beat.
    const bool Reverse=(Index==3 || Index==7 || Index==10) &&
        World.GetGameState<ADockNightShiftState>() && FMath::RandBool();
    const FTransform T(FRotator(0,Reverse?Yaw:Yaw-180,0),Reverse?End:Start);
    auto* G=World.SpawnActorDeferred<ADockGuard>(StaticClass(),T);
    if (!ensure(G)) return;
    G->Post=Index;
    G->A=Start;
    G->B=End;
    G->Goal=Reverse?Start:End;
    G->Watch=T.Rotator().Vector()*-1;
    G->Hold=.4f+.19f*Index;
    G->Scan=.02f*Index;
    G->FinishSpawning(T);
}

void ADockGuard::BeginPlay()
{
    Body->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
    Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    Jog=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
    StepLeft=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Left.MF_Unarmed_Walk_Left"));
    StepRight=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Right.MF_Unarmed_Walk_Right"));
    PistolPose=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"));
    Sidearm->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol")));
    Report=LoadObject<USoundBase>(nullptr,TEXT("/Game/XRFramework/Audio/Fire01.Fire01"));
    Super::BeginPlay();
    Reaction->bYieldOnImpact=true;
    for (int32 I=0; I<Body->GetNumMaterials(); ++I)
        if (auto* Jacket=Body->CreateDynamicMaterialInstance(I))
        {
            Jacket->SetVectorParameterValue(TEXT("Paint Tint"),FLinearColor(.68f,.035f,.018f));
            Jacket->SetVectorParameterValue(TEXT("LogoTint"),FLinearColor(.85f,.16f,.02f));
        }
    bWarehouse=GetWorld()->GetGameState<ADockNightShiftState>()!=nullptr;
    if (GetWorld()->GetNetMode()!=NM_DedicatedServer)
        Gangman::Dress(*Body);
    if (bWarehouse)
    {
        for (const TCHAR* Gait:{TEXT("Walk"),TEXT("Jog")})
            for (const TCHAR* Direction:{TEXT("Fwd"),TEXT("Fwd_Right"),TEXT("Right"),TEXT("Bwd_Right"),
                TEXT("Bwd"),TEXT("Bwd_Left"),TEXT("Left"),TEXT("Fwd_Left")})
            {
                const FString Path=FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/%s/MF_Unarmed_%s_%s"),Gait,Gait,Direction);
                NightCycles.Add(LoadObject<UAnimSequence>(nullptr,*Path));
            }
        if (NightCycles.ContainsByPredicate([](const auto& Cycle){ return !Cycle || Cycle->GetPlayLength()<=0; }))
            NightCycles.Reset();
    }
    Temper.GenerateNewSeed();
    Boldness=Temper.FRand();
    Pace=FVector::ZeroVector;
    if (HasAuthority()) Focus=GetActorLocation()+Eyes+Watch*900;
}

void ADockGuard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADockGuard,Post);
    DOREPLIFETIME(ADockGuard,Alert);
    DOREPLIFETIME(ADockGuard,Duty);
    DOREPLIFETIME(ADockGuard,bDown);
    DOREPLIFETIME(ADockGuard,Reports);
    DOREPLIFETIME(ADockGuard,Focus);
    DOREPLIFETIME(ADockGuard,Pace);
    DOREPLIFETIME(ADockGuard,bAiming);
}

#include "DockNightBehavior.inl"

bool ADockGuard::Clear(FVector Origin,FVector End,const AActor* Ignore) const
{
    FCollisionQueryParams Q(NAME_None,false,this);
    if (Ignore) Q.AddIgnoredActor(Ignore);
    if (bWarehouse && GetWorld()->GetGameState<ADock04State>()->Obscured(Origin,End)) return false;
    return !GetWorld()->LineTraceTestByChannel(Origin,End,ECC_Visibility,Q);
}

void ADockGuard::Transition(EDockAlert Next)
{
    if (Next==Alert) return;
    const FVector At=GetActorLocation();
    const bool Crossing=bWarehouse && At.Z>3 && At.Z<402 && !Route.IsEmpty();
    if (!Crossing && Duty!=EDockDuty::Flank && !(Travel==EDockMove::Overwatch && Next!=EDockAlert::Return))
    {
        Route.Reset();
        Goal=GetActorLocation();
    }
    if (Next==EDockAlert::Investigate || Next==EDockAlert::Combat || Next==EDockAlert::Patrol) Checks=0;
    Alert=Next;
    StateAge=Hold=Decision=0;
    if (Next==EDockAlert::Return)
    {
        Threat.Reset();
        bSaw=false;
        if (!Crossing) Goal=GetActorLocation();
    }
    if (Next==EDockAlert::Patrol)
    {
        Goal=GetActorLocation();
        Vigilance=0;
        Hide=0;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("Dock alert post=%d state=%d"),Post,int32(Alert));
    ForceNetUpdate();
}

void ADockGuard::Noise(FVector Where,float Radius,float Muffled,bool Urgent,EDockCue Cue)
{
    if (bDown || (Deaf>0 && Cue!=EDockCue::Fallen) || bSaw || (bWarehouse && ContactAge<1.1f) || (Memory>0 && LastVisual<2.f) || Duty!=EDockDuty::Defend) return;
    const FVector Origin=GetActorLocation()+Eyes;
    const double D=FVector::Distance(Origin,Where);
    const bool ShotCue=Cue==EDockCue::Gunshot || Cue==EDockCue::Suppressed;
    const bool Strong=bWarehouse && (ShotCue || Cue==EDockCue::Sprint || Cue==EDockCue::Fallen);
    if (bWarehouse && Cue==EDockCue::Gunshot) Muffled=Radius>5000?3550.f:2850.f;
    if (Cue!=EDockCue::Fallen)
    {
        const float Factor=GuardTune(*this).Hearing;
        if (!Factor) return;
        Radius*=Factor;
        Muffled*=Factor;
    }
    if (D>Radius || (Vigilance>0 && !Strong)) return;
    // Smoke attenuates sight only. Use the physical world for acoustics.
    const bool Open=!GetWorld()->LineTraceTestByChannel(Origin,Where+(Origin-Where).GetSafeNormal()*60,
        ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
    if (!Open && D>Muffled) return;
    if (Strong)
    {
        FVector Bearing=NightHearing::Bearing(*GetWorld()->GetGameState<ADock04State>(),Origin,Where);
        Bearing.Z=Origin.Z-16;
        if (Vigilance<=0 || FVector::Dist2D(Bearing,Focus)>275)
        {
            Checks=0;
            RadioDelay=Temper.FRandRange(.18f,.46f);
            if (Travel==EDockMove::Investigate && !Route.IsEmpty())
            {
                Route.Reset();
                Goal=GetActorLocation();
            }
            Transition(EDockAlert::Investigate);
        }
        Focus=Bearing;
        Vigilance=FMath::Max(Vigilance,Cue==EDockCue::Sprint?8.f:24.f);
        Memory=FMath::Max(Memory,Vigilance);
        return;
    }
    // A rough bearing is enough to inspect the sound. No live target handle.
    if (bWarehouse && !Urgent && Alert==EDockAlert::Search && Memory>1) return;
    Focus=Where.GridSnap(Open?100.:300.);
    if (bWarehouse)
    {
        if (!Open) Focus+=FVector(Temper.FRandRange(-110.f,110.f),Temper.FRandRange(-110.f,110.f),0);
        if (!Alerted()) RadioDelay=Temper.FRandRange(.18f,.52f);
        if (!Urgent && Alert==EDockAlert::Suspicious && StateAge>.3f) Urgent=true;
    }
    Memory=FMath::Max(Memory,Urgent?5.f:3.f);
    if (Alert!=EDockAlert::Investigate)
        Transition(Urgent?EDockAlert::Investigate:EDockAlert::Suspicious);
}

void ADockGuard::Hear(const FHitResult& Hit,uint8 Slot,bool Suppressed)
{
    if (bDown) return;
    const FVector Here=GetActorLocation()+Eyes;
    const FVector End=Hit.bBlockingHit?Hit.ImpactPoint:Hit.TraceEnd;
    const FVector LocalPass=FMath::ClosestPointOnSegment(Here,Hit.TraceStart,End);
    const double Miss=FVector::Distance(Here,LocalPass);
    const bool Near=Miss<155 && Hit.GetActor()!=this;
    React(FDockStimulus::Shot(Hit.TraceStart,Slot,Suppressed));
    if (Hit.bBlockingHit && LastVisual>2 && Memory<=0)
        React({EDockCue::Impact,End,1150,520});
    if (Near && bWarehouse && Alert==EDockAlert::Combat)
    {
        // Test just short of the closest point, which can be the cover itself.
        if (Clear(Here,LocalPass+(Here-LocalPass).GetSafeNormal()*2.))
            UnderFire(float(.24+.46*(1.-Miss/155.)));
        return;
    }
    if (Near && Hide<=0 && Cooldown<=0)
    {
        if (Vigilance<=0 && !bSaw && LastVisual>2 && Deaf<=0 && ContactAge>1.1f && (!bWarehouse || Clear(Here,LocalPass)))
        {
            Focus=(bWarehouse || Suppressed)?LocalPass.GridSnap(150.):Hit.TraceStart.GridSnap(150.);
            Memory=5.f;
            Transition(EDockAlert::Investigate);
        }
        Hide=1.65f;
        Decision=0;
    }
}

void ADockGuard::UnderFire(float Amount)
{
    ShotPressure=FMath::Min(1.f,ShotPressure+Amount*CombatLab::Gain(GetWorld(),CombatLab::Pressure));
    // Only break for real shelter against a known threat. Leave stair links,
    // paired manoeuvres and an ongoing retreat under their existing orders.
    if (ShotPressure<.48f+.34f*Boldness || RetreatDelay>0 || Hide>0 || LastVisual>.8f ||
        Duty!=EDockDuty::Defend || UsingGantry() || DrillOrderUntil>0 ||
        (!Route.IsEmpty() && Travel!=EDockMove::Fire)) return;
    RetreatDelay=Temper.FRandRange(2.8f,4.6f);
    if (!Navigate(EDockMove::Shelter,Focus)) return;
    ++CoverMoves;
    Hide=Temper.FRandRange(1.f,1.65f);
    Decision=Hide;
    Salvo=0;
}

bool ADockGuard::ReceiveShot(const FHitResult& Hit,uint8 Slot)
{
    if (Hit.GetComponent()!=Body || Hit.BoneName.IsNone()) return false;
    const ERangePart Contact=RegionAt(Hit);
    FString Effect;
    const bool Applied=RangeImpact::Apply(*this,Hit,Slot,false,false,true,Effect);
    if (Applied)
    {
        bDown|=Dead || Motion.Drop || Reaction->State==ECombatReaction::Collapsed;
        if (!bDown && Motion.Time>=0)
        {
            const FTransform Mesh=Body->GetComponentTransform();
            Motion.Sway.bAnchorFeet=UsingGantry();
            const auto& Region=FRegionProfile::Get(Contact);
            const FVector Local=Mesh.InverseTransformPosition(Hit.ImpactPoint);
            const bool Left=(Region.Arm() || Region.Leg()) ? (int32(Contact)%2==0) : Local.X>=0;
            // Use the actual spring load, including grazing angle and limb leverage.
            const float Force=float(Motion.Sway.ContactLoad);
            ShowImpact(Mesh.InverseTransformVectorNoScale((Hit.ImpactPoint-Hit.TraceStart).GetSafeNormal()),
                Local,Hit.BoneName,uint8(Region.Zone),Left?1.f:-1.f,Force);
            if (bWarehouse)
            {
                Windup=FMath::Max(Windup,.12f);
                UnderFire(FMath::Clamp(.32f+.48f*Force,.5f,1.f));
            }
        }
        ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock guard %d hit %s down=%d"),Post,*Effect,bDown);
    }
    return Applied;
}

void ADockGuard::ShowImpact_Implementation(FVector_NetQuantizeNormal LocalRay,FVector_NetQuantize LocalPoint,
    FName Bone,uint8 Zone,float Side,float Strength)
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now>=NextGasp && Strength>.35f)
    {
        NextGasp=Now+1.35;
        DockSound::Gasp(*GetWorld(),GetActorLocation()+Eyes);
    }
    // Remote proxies already receive the physical impulse. Mirror just
    // the pose springs here, never apply damage or move their roots.
    if (HasAuthority() || bDown || Reaction->State==ECombatReaction::Collapsed) return;
    if (Motion.Time<0) Motion.Sway=FImpactSway();
    if (SinceImpact>.34f || Motion.Time<0)
    {
        Motion.Time=0;
        Motion.Sway.CatchStep=FVector::ZeroVector;
        // As on the server, keep the first contact's captured motion through
        // a burst. New contacts still redirect the independent springs.
        Motion.Zone=ERangeZone(Zone);
        Motion.Side=Side;
        Motion.Strength=Strength;
        Motion.Bone=Bone;
        Motion.LocalContact=Body->GetSocketTransform(Bone).InverseTransformPosition(
            Body->GetComponentTransform().TransformPosition(LocalPoint));
    }
    SinceImpact=0;
    const FTransform Mesh=Body->GetComponentTransform();
    Motion.Sway.Add(LocalRay,LocalPoint,Mesh.InverseTransformVectorNoScale(Pace),Side,Strength,
        ERangeZone(Zone)==ERangeZone::Arm,ERangeZone(Zone)==ERangeZone::Leg,
        ERangeZone(Zone)==ERangeZone::Belly,false,false,true);
    Motion.Sway.bAnchorFeet=UsingGantry();
}

float ADockGuard::AimShock() const
{
    if (Motion.Time<0 || SinceImpact>=1.65f) return 0;
    const float Settle=FMath::Clamp(ResumeTime(),.9f,1.65f);
    return 1.f-FMath::SmoothStep(.3f,Settle,SinceImpact);
}

namespace
{
int32 Sector(int32 Post)
{
    return Post<2?0:Post<4?1:Post<7?2:Post<9?3:Post==9 || Post==11?4:5;
}
}

void ADockGuard::ReportContact(FVector Where)
{
    // In the warehouse, the floor team and upper wing share stair reports.
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    const bool Warehouse=State && State->IsNightShift();
    auto FloorTeam=[](int Id) { return Id==2 || Id==3 || Id==5 || Id==7 || (Id>=8 && Id<=11); };
    for (TActorIterator<ADockGuard> Other(GetWorld()); Other; ++Other)
    {
        if (*Other==this || Other->bDown || Other->bSaw || Other->Duty!=EDockDuty::Defend ||
            Other->LastVisual<2.f ||
            (Sector(Post)!=Sector(Other->Post) && !(Warehouse && FloorTeam(Post) && FloorTeam(Other->Post) &&
                (Post>=8)!=(Other->Post>=8) && FVector::Dist2D(Other->GetActorLocation(),Where)<2700))) continue;
        if (Warehouse)
        {
            if (Other->ContactAge<1.f || Other->Blind>0) continue;
            Other->RadioDelay=Other->Temper.FRandRange(.23f,.65f);
        }
        Other->ContactPoint=Where;
        Other->ContactAge=0;
        Other->Focus=Where;
        if (Warehouse)
        {
            Other->Vigilance=FMath::Max(Other->Vigilance,12.f);
            Other->Focus=NightHearing::Bearing(*State,Other->GetActorLocation()+Eyes,Where);
        }
        Other->Memory=FMath::Max(5.f,Other->Vigilance);
        Other->Transition(EDockAlert::Investigate);
    }
}

void ADockGuard::Sense()
{
    const FVector Origin=GetActorLocation()+Eyes;
    ACoopOperator* Best=nullptr;
    const auto& Tune=GuardTune(*this);
    double Score=Tune.Sight+100;
    FVector Seen=FVector::ZeroVector;
    bool Partial=false;
    double Strongest=0;
    FDockStimulus Footfall{EDockCue::Footstep,FVector::ZeroVector,0};
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (It->Life || !It->GetController() || Safe(It->GetActorLocation(),bWarehouse)) continue;
        const FVector To=It->GetActorLocation()-Origin;
        const double D=To.Size();
        if (D>FMath::Max(double(Tune.Sight),2150.*Tune.Hearing)) continue;
        const double Speed=It->GetVelocity().Size2D();
        if (StepIn<=0 && Speed>65 && It->GetCharacterMovement()->IsMovingOnGround())
        {
            const bool Sprint=bWarehouse && !It->bIsCrouched && Speed>315;
            const float Radius=Sprint?2150.f:It->bIsCrouched?240.f:Speed>315?1450.f:780.f;
            const float Muffled=Sprint?1450.f:Radius*.38f;
            if (D<Radius*Tune.Hearing)
            {
                const FVector Source=It->GetActorLocation();
                const bool Wall=GetWorld()->LineTraceTestByChannel(Origin,Source+(Origin-Source).GetSafeNormal()*60,
                    ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
                const double Strength=1.-D/((Wall?Muffled:Radius)*Tune.Hearing);
                if (Strength>Strongest)
                {
                    Strongest=Strength;
                    Footfall={Sprint?EDockCue::Sprint:EDockCue::Footstep,Source,Radius,Muffled};
                }
            }
        }
        if (Blind>0 || D>Tune.Sight) continue;
        const double Cone=Alert==EDockAlert::Combat?-.25:Alerted()?.01:.27;
        if (D>280 && (-GetActorForwardVector()).Dot(To.GetSafeNormal2D())<Cone) continue;
        const double Rank=D-(Threat.Get()==*It?420:0);
        if (Rank>=Score) continue;
        FVector Point=It->GetActorLocation()+FVector(0,0,22);
        const bool Obstructed=!Clear(Origin,Point,*It);
        if (Obstructed)
        {
            Point=It->GetPawnViewLocation();
            if (!Clear(Origin,Point,*It)) continue;
        }
        Partial=Obstructed;
        Score=Rank;
        Best=*It;
        Seen=Point;
    }
    if (Strongest>0 && Deaf<=0 && !bSaw)
    {
        React(Footfall);
        StepIn=.42f;
    }
    if (bWarehouse && !Recognize(Best,Seen,Partial)) Best=nullptr;
    if (bWarehouse && !Best && !bSaw && Blind<=0 && BodyScan<=0 && Vigilance<=0 &&
        LastVisual>2 && ContactAge>1.1f && Duty==EDockDuty::Defend) InspectFallen();
    if (Best)
    {
        if (!bSaw || Best!=Threat.Get())
        {
            Windup=(LastVisual<1.5f?.30f:.65f)+.08f*(Post%4);
            if (bWarehouse)
            {
                Windup=LastOpponent.Get()==Best && LastVisual<1.5f?Temper.FRandRange(.3f,.52f):Temper.FRandRange(.52f,.88f);
                Windup*=Tune.Reaction;
                Salvo=0;
                AimPoint=Seen;
                LastOpponent=Best;
            }
            if (LastVisual>2 || (Threat.IsValid() && Best!=Threat.Get())) ReportContact(Seen);
        }
        Focus=LastVisualPoint=ContactPoint=Seen;
        ContactAge=0;
        LastVisual=0;
        Memory=FMath::Max(8.f,Vigilance);
        Transition(EDockAlert::Combat);
    }
    else if (bWarehouse && Alert==EDockAlert::Combat && LastVisual>.8f) Transition(EDockAlert::Search);
    else if (Alert==EDockAlert::Combat && LastVisual>1.25f) Transition(EDockAlert::Search);
    else if (Alert==EDockAlert::Suspicious && StateAge>.65f) Transition(EDockAlert::Investigate);
    else if (Alert==EDockAlert::Investigate && StateAge>2.5f) Transition(EDockAlert::Search);
    bSaw=Best!=nullptr;
    Threat=Best;
    if (!Best && Memory<=0 && Alerted() && Duty==EDockDuty::Defend)
    {
        if (Alert!=EDockAlert::Return) Transition(EDockAlert::Return);
        else if (FMath::PointDistToSegment(GetActorLocation(),A,B)<8) Transition(EDockAlert::Patrol);
    }
}

bool ADockGuard::Navigate(EDockMove Move,FVector Target,FVector Anchor)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State || !State->Navigation || Stance.Grounded || Stance.Knee) return false;
    TArray<FVector> NewPath;
    bool Found=State->Navigation->Find(*this,Move,Target,Anchor,A,B,Obstacle,NewPath,Move==EDockMove::Flank?int32(Temper.GetUnsignedInt()):0);
    if (!Found && Move==EDockMove::Overwatch && State->Navigation->Upper &&
        GetActorLocation().Z>=377 && Target.Z<370 && !bSaw)
        Found=State->Navigation->Find(*this,Move,Target,Anchor,A,B,Obstacle,NewPath,-1);
    Obstacle=FVector::ZeroVector;
    if (!Found) return false;
    // A patrol tether can leave only bad candidates (including the wrong
    // side of a partition). Hold the angle rather than moving away from it.
    if (bWarehouse && Move==EDockMove::Investigate && Vigilance>0 &&
        (NewPath.IsEmpty() || FVector::Dist2D(NewPath.Last(),Focus)>=FVector::Dist2D(GetActorLocation(),Focus) ||
         NightHearing::Locate(NewPath.Last())!=NightHearing::Locate(GetActorLocation()))) return false;
    ++Plans;
    Travel=Move;
    Destination=Target;
    Route=MoveTemp(NewPath);
    Goal=Route[0];
    Waypoint=0;
    Blocked=0;
    Hold=0;
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("Dock nav post=%d move=%d points=%d target=%s end=%s"),Post,int32(Move),
            Route.Num(),*Target.ToCompactString(),*Route.Last().ToCompactString());
    return true;
}

bool ADockGuard::PlanFlank(FVector Contact,FVector Anchor)
{
    if (SinceImpact<.65f || Stance.Grounded || Stance.Knee || DroppedGun || Motion.Drop ||
        Hide>0 || FVector::Dist2D(GetActorLocation(),Contact)<650) return false;
    if (!Navigate(EDockMove::Flank,Contact,Anchor)) return false;
    Focus=Contact;
    Memory=8.f;
    if (!bSaw) Transition(EDockAlert::Investigate);
    return true;
}

bool ADockGuard::WantsFlank() const
{
    // Individuals vary, but even the boldest generally prefer to shoot.
    // A guard stalled behind cover has more reason to try another angle.
    const float Chance=FMath::Lerp(.12f,.30f,Boldness)+(bSaw?0.f:.12f);
    return Temper.FRand()<Chance;
}

void ADockGuard::Coordinate()
{
    if (UsingGantry() || NextPair>0 || Duty!=EDockDuty::Defend || !bSaw || !Route.IsEmpty() || Stance.Knee) return;
    ADockGuard* Mate=nullptr;
    double Best=MAX_dbl;
    for (TActorIterator<ADockGuard> It(GetWorld()); It; ++It)
    {
        if (*It==this || Sector(Post)!=Sector(It->Post) || It->bDown || It->Duty!=EDockDuty::Defend ||
            It->UsingGantry() || It->NextPair>0 || It->Stance.Grounded || It->DroppedGun || (It->bSaw && It->Threat!=Threat)) continue;
        const double Distance=FVector::Dist2D(It->GetActorLocation(),Focus);
        if (Distance<Best) { Mate=*It; Best=Distance; }
    }
    if (!Mate) return;
    // A single decision per group, never an independent roll per bullet.
    const float PairDelay=Temper.FRandRange(20.f,33.f);
    for (TActorIterator<ADockGuard> It(GetWorld()); It; ++It)
        if (Sector(It->Post)==Sector(Post)) It->NextPair=PairDelay;
    if (!Mate->WantsFlank() || !Mate->PlanFlank(Focus,GetActorLocation())) return;
    Duty=EDockDuty::Cover;
    Mate->Duty=EDockDuty::Flank;
    Partner=Mate;
    Mate->Partner=this;
    PairTime=Mate->PairTime=17.f;
    ForceNetUpdate();
    Mate->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock pair cover=%d flank=%d"),Post,Mate->Post);
}

void ADockGuard::ReleasePair()
{
    auto* Mate=Partner.Get();
    Partner.Reset();
    if (Duty==EDockDuty::Flank)
    {
        Route.Reset();
        Goal=GetActorLocation();
    }
    Duty=EDockDuty::Defend;
    NextPair=FMath::Max(NextPair,10.f);
    Decision=0;
    ForceNetUpdate();
    if (Mate && Mate->Partner.Get()==this) Mate->ReleasePair();
}

bool ADockGuard::FollowPath(float Dt)
{
    if (Duty!=EDockDuty::Defend)
    {
        PairTime-=Dt;
        auto* Mate=Partner.Get();
        if (!Mate || Mate->bDown || PairTime<=0 || DroppedGun || Stance.Grounded ||
            (Duty==EDockDuty::Cover && (LastVisual>3.f || SinceImpact<.25f))) ReleasePair();
        else if (Duty==EDockDuty::Flank && Mate->bSaw && FVector::Dist2D(Destination,Mate->Focus)>420)
        {
            // Replan from a reported sighting, never from an unseen pawn.
            if (!Navigate(EDockMove::Flank,Mate->Focus,Mate->GetActorLocation())) ReleasePair();
            else Focus=Mate->Focus;
        }
    }
    if (Route.IsEmpty()) return false;
    const bool Flank=Travel==EDockMove::Flank;
    if (FVector::Distance(GetActorLocation(),Goal)<(UsingGantry()?.01:5.))
    {
        if (Waypoint+1<Route.Num()) Goal=Route[++Waypoint];
        else if (Flank) PairTime=FMath::Min(PairTime,3.2f);
        else
        {
            Route.Reset();
            Goal=GetActorLocation();
            if (Travel==EDockMove::Patrol)
            {
                Hold=Temper.FRandRange(1.4f,3.1f);
                if (bWarehouse && PageGoal.IsZero() && DrillOrderUntil<=0)
                {
                    if (const auto* Station=NightShiftWatch::Station(*this))
                        Hold+=Station->ExtraSeconds;
                }
                Decision=0;
            }
            if (Travel==EDockMove::Shelter)
            {
                Hide=FMath::Max(Hide,.45f);
                Decision=Hide+.05f;
            }
            if (Travel==EDockMove::Return) Transition(EDockAlert::Patrol);
            return false;
        }
        Blocked=0;
    }
    else if (Pace.IsNearlyZero() && Hold<=0 && SinceImpact>.48f)
    {
        Blocked+=Dt;
        if (Blocked>.42f)
        {
            // A stopped flight keeps its current waypoint and floor. The
            // live sweep retries as soon as the blocking body clears.
            const FVector At=GetActorLocation();
            if (bWarehouse && At.Z>3 && At.Z<402) return true;
            if (!Navigate(Travel,Destination,Partner.IsValid()?Partner->GetActorLocation():GetActorLocation()))
            {
                if (Flank) ReleasePair();
                Route.Reset();
                Goal=GetActorLocation();
                Decision=.35f;
                return false;
            }
        }
    }
    else Blocked=0;
    return true;
}

bool ADockGuard::UsingGantry() const
{
    return GetActorLocation().Z>2.1 || (Travel==EDockMove::Overwatch && !Route.IsEmpty());
}

void ADockGuard::ConsiderGantry()
{
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    if (State && State->IsNightShift())
    {
        const FVector Here=GetActorLocation();
        const bool Upstairs=Here.Z>=401;
        if (RadioDelay>0 || Blind>0 || ContactAge>2 || NextClimb>0 || Duty!=EDockDuty::Defend || DroppedGun || Stance.Knee ||
            Stance.Grounded || Hide>0 || DrillOrderUntil>0 || Post>=13 ||
            (Here.Z>3 && !Upstairs) || (Upstairs && ContactPoint.Z>400)) return;
        NextClimb=Temper.FRandRange(4.f,8.f);
        // A confirmed upper contact deserves a response. On the floor,
        // keep a useful firing lane and send at most one nearby mover up.
        const bool Open=bSaw && Clear(Here+FVector(0,0,125),ContactPoint,Threat.Get());
        if (Open || (!Upstairs && ContactPoint.Z<400 && FVector::Dist2D(Here,ContactPoint)<570)) return;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (*It==this || It->bDown) continue;
            if (It->Travel==EDockMove::Overwatch && !It->Route.IsEmpty()) return;
            if (!Upstairs && It->A.Z<3 && It->GetActorLocation().Z>3) return;
        }
        if (Navigate(EDockMove::Overwatch,ContactPoint))
        {
            Focus=ContactPoint;
            ClimbTime=30.f;
        }
        return;
    }
}

void ADockGuard::Decide()
{
    const FVector Here=GetActorLocation();
    Goal=Here;
    Decision=.52f;
    if (Hide>0)
    {
        if (Navigate(EDockMove::Shelter,Focus)) ++CoverMoves;
        return;
    }
    // Keep a usable shot. Only seek a different firing position if blocked.
    if (bSaw && Clear(Here+FVector(0,0,125),Focus,Threat.Get())) return;
    Navigate(EDockMove::Fire,Focus);
}

void ADockGuard::Advance(float Dt)
{
    const FVector Here=GetActorLocation();
    const bool Stair=FMath::Abs(Goal.Z-Here.Z)>.01;
    const FVector Dir=(Goal-Here).GetSafeNormal2D();
    double Step=FMath::Min(FVector::Dist2D(Here,Goal),Dt*(Stair?148.:(DrillOrderUntil>0)?215.:Duty==EDockDuty::Flank?245.:!PageGoal.IsZero()?190.:Alerted()?180.:GuardTune(*this).Patrol));
    if (Hold>0 || SinceImpact<.48f || Stance.Grounded || Stance.Knee) Step=0;
    const bool Transit=Step>0 && (!PageGoal.IsZero() || Stair || Duty==EDockDuty::Flank || Alert==EDockAlert::Return);
    FVector Look=Transit?Dir:Alerted()?(Focus-Here).GetSafeNormal2D():Hold>0?Watch:(Dir+Watch*.90).GetSafeNormal2D();
    double BearingSpeed=245.;
    if (bWarehouse && Hold>0 && Travel==EDockMove::Patrol && PageGoal.IsZero() && DrillOrderUntil<=0)
    {
        if (const auto* Station=NightShiftWatch::Station(*this))
        {
            // Finish the check by turning back toward the aisle before walking.
            // The next alert cancels Hold and immediately restores combat turn speed.
            const bool AtA=FVector::DistSquared2D(Here,A)<FVector::DistSquared2D(Here,B);
            const FVector Task=AtA?Station->AtA:Station->AtB;
            Look=((Hold>.82f?Task:(AtA?B:A))-Here).GetSafeNormal2D();
            BearingSpeed=Hold>.82f?135.:190.;
        }
    }
    if (bWarehouse && !Transit && !bSaw && Alert==EDockAlert::Search && !Look.IsNearlyZero())
        Look=Look.RotateAngleAxis((Vigilance>0?11.:38.)*FMath::Sin(2.25*StateAge+Post),FVector::UpVector);
    if (bCoverExit && Step<.01 && FVector::Dist2D(Here,DrillGoal)<65) Look=FVector::ForwardVector;
    if (!PageGoal.IsZero() && Step<.01 && FVector::Dist2D(PageGoal,Here)<45)
        Look=Post<2?FVector(-1,0,0):FVector(0,1,0);
    // Give the captured catch sole control of yaw on initial contact.
    // Restore tracking as weight returns to the support leg.
    if (Motion.Time>=0 && SinceImpact<.48f)
        BearingSpeed*=FMath::SmoothStep(.14f,.48f,SinceImpact);
    if (!Look.IsNearlyZero())
    {
        const double Yaw=FMath::FixedTurn(GetActorRotation().Yaw,Look.Rotation().Yaw-180.,Dt*BearingSpeed);
        SetActorRotation(FRotator(0,Yaw,0));
    }
    // A fresh gun report warrants a quick move to the angle. Keep the
    // deliberate walk on stairs, during routine searches and when retreating.
    if (bWarehouse && Step>0 && !Stair && DrillOrderUntil<=0)
    {
        const bool Urgent=Duty==EDockDuty::Flank || Travel==EDockMove::Shelter ||
            Travel==EDockMove::Fire || (Travel==EDockMove::Investigate && Vigilance>16);
        if (Urgent && Alerted() && Alert!=EDockAlert::Return)
        {
            const double Forward=(-GetActorForwardVector()).Dot(Dir);
            const double Backpedal=Travel==EDockMove::Shelter?185.+28.*ShotPressure:170.;
            const double Cruise=FMath::Lerp(Backpedal,double(GuardTune(*this).Run),FMath::SmoothStep(.05,.72,Forward));
            const double Speed=FMath::FInterpConstantTo(Pace.Size2D(),Cruise,double(Dt),1850.);
            Step=FMath::Min(FVector::Dist2D(Here,Goal),Dt*Speed);
        }
    }
    // Accelerate out of the collision-checked catch after root travel ends.
    if (Motion.Time>=0 && SinceImpact<.73f)
        Step=FMath::Min(Step,Dt*(75.+1150.*FMath::Max(0.f,SinceImpact-.48f)));
    if (Step<.01) Step=0;
    const FVector Delta=Stair ? (Goal-Here)*(Step/FMath::Max(.01,FVector::Dist2D(Here,Goal))) : Dir*Step;
    if (Step>0)
    {
        // Allow one tread plus toe clearance on a stair link only.
        const FVector Height(0,0,Stair && bWarehouse?118:Stair?103:88);
        FHitResult H;
        if (GetWorld()->SweepSingleByChannel(H,Here+Height,Here+Height+Delta,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeCapsule(31,Stair?68:83),FCollisionQueryParams(NAME_None,false,this)))
        {
            Obstacle=H.ImpactPoint;
            Step=0;
        }
    }
    Pace=Dir*(Step/Dt);
    if (Step>0) SetActorLocation(Here+Delta);
}

void ADockGuard::Engage(float Dt)
{
    Blind=FMath::Max(0.f,Blind-Dt);
    Deaf=FMath::Max(0.f,Deaf-Dt);
    RadioDelay-=Dt;
    LastShot+=Dt;
    ShotPressure=FMath::Max(0.f,ShotPressure-Dt*.46f);
    RetreatDelay=FMath::Max(0.f,RetreatDelay-Dt);
    Scan-=Dt;
    Memory-=Dt;
    Hold-=Dt;
    Windup-=Dt;
    Cooldown-=Dt;
    Hide-=Dt;
    Decision-=Dt;
    StateAge+=Dt;
    LastVisual+=Dt;
    StepIn-=Dt;
    Vigilance-=Dt;
    BodyScan-=Dt;
    NextPair-=Dt;
    NextClimb-=Dt;
    ContactAge+=Dt;
    // Finish checking the reported angle without tracking an unseen pawn.
    ClimbTime-=Dt;
    if (Travel==EDockMove::Overwatch && !Route.IsEmpty() && ClimbTime>0)
        Memory=FMath::Max(Memory,3.f);
    if (Scan<=0)
    {
        Scan=.14f;
        Sense();
        if (Travel==EDockMove::Overwatch && !Route.IsEmpty())
        {
            // Break off before the stairs for a close threat. Once climbing,
            // finish the link and update the firing lane from fresh reports.
            const FVector Here=GetActorLocation();
            const auto* State=GetWorld()->GetGameState<ADock04State>();
            if (State && State->IsNightShift())
            {
                // Commit to a flight before reconsidering the target. At a
                // landing, do not cancel until clear of the stair opening.
                if ((Here.Z<3 || Here.Z>=402) && bSaw &&
                    Clear(Here+FVector(0,0,125),Focus,Threat.Get()))
                {
                    Route.Reset();
                    Goal=Here;
                }
            }
        }
        else ConsiderGantry();
    }
    if (!PageGoal.IsZero())
    {
        auto* State=GetWorld()->GetGameState<ADock04State>();
        const bool CalledOff=State->SecurityLevel>=2 || State->GetServerWorldTimeSeconds()>=State->DeliveryUntil;
        if (CalledOff || Alerted() || DrillOrderUntil>0)
        {
            PageGoal=FVector::ZeroVector;
            if (Travel==EDockMove::Patrol) { Route.Reset(); Goal=GetActorLocation(); Decision=0; }
        }
        else
        {
            bAiming=false;
            if (!FollowPath(Dt) && Decision<=0 && Hold<=0)
            {
                Decision=.6f;
                if (FVector::Dist2D(GetActorLocation(),PageGoal)>40) Navigate(EDockMove::Patrol,PageGoal);
            }
            if (Route.IsEmpty()) Goal=GetActorLocation();
            Advance(Dt);
            return;
        }
    }
    // Drill responders know the work site, never a hidden operator's position.
    // Drop the approach order on contact so normal cover and firing take over.
    if (DrillOrderUntil>0)
    {
        const bool Arrived=FVector::Dist2D(GetActorLocation(),DrillGoal)<65;
        if (bSaw || GetWorld()->GetTimeSeconds()>=DrillOrderUntil || (Arrived && !bCoverExit))
        {
            bCoverExit=false;
            DrillOrderUntil=0;
            Route.Reset();
            Decision=0;
        }
        else
        {
            if (bCoverExit && Arrived)
            {
                // Watch the approach from Bonded, never an unseen player.
                Route.Reset();
                Goal=GetActorLocation();
                Hold=.25f;
                bAiming=Blind<=0 && !DroppedGun;
                Advance(Dt);
                return;
            }
            bAiming=false;
            Memory=FMath::Max(Memory,2.f);
            if (!FollowPath(Dt) && Decision<=0)
            {
                Decision=.45f;
                Navigate(EDockMove::Patrol,DrillGoal);
            }
            if (Route.IsEmpty()) Goal=GetActorLocation();
            Advance(Dt);
            return;
        }
    }
    if (bSaw && !Route.IsEmpty() && (Travel==EDockMove::Shelter || Travel==EDockMove::Fire) &&
        FVector::Dist2D(Focus,Destination)>270)
    {
        Route.Reset();
        Decision=0;
    }
    if (bSaw && Hide>0 && Travel==EDockMove::Fire) Route.Reset();
    if (bSaw && Travel==EDockMove::Fire && Clear(GetActorLocation()+FVector(0,0,125),Focus,Threat.Get()))
        Route.Reset();
    if (!FollowPath(Dt) && Decision<=0 && Hold<=0)
    {
        const FVector Here=GetActorLocation();
        Goal=Here;
        Decision=.5f;
        if (Alert==EDockAlert::Combat) Decide();
        else if (Alert==EDockAlert::Patrol)
        {
            const FVector End=FVector::Dist2D(Here,A)>FVector::Dist2D(Here,B)?A:B;
            Navigate(EDockMove::Patrol,End);
        }
        else if (Alert==EDockAlert::Return)
            Navigate(EDockMove::Return,FMath::ClosestPointOnSegment(Here,A,B));
        else if (Alert==EDockAlert::Investigate || Alert==EDockAlert::Search)
        {
            if (bWarehouse) CheckAngle();
            else if (UsingGantry() || LastVisual<5.f)
            {
                if (!Clear(Here+Eyes,Focus+(Here-Focus).GetSafeNormal()*65))
                    Navigate(EDockMove::Fire,Focus);
            }
            else if (FVector::Dist2D(Here,Focus)>500) Navigate(EDockMove::Investigate,Focus);
            // If still processing the call, retry when that delay expires.
            // Waiting the full search interval here added a second pause.
            Decision=bWarehouse && RadioDelay>0 ? RadioDelay : 1.35f;
        }
    }
    if (Route.IsEmpty()) Goal=GetActorLocation();
    Advance(Dt);
    if (bWarehouse && bSaw) AimPoint=FMath::VInterpTo(AimPoint,Focus,Dt,(6.5f-3.5f*ShotPressure)*CombatLab::Gain(GetWorld(),CombatLab::Tracking));
    const bool Pin=ShotPressure<.6f && Duty==EDockDuty::Cover && !bSaw && LastVisual<1.f && Salvo>0;
    const float Shock=AimShock();
    // A direct hit can spoil an aimed burst without cancelling it. Blind
    // suppression still requires recovery.
    const bool ReturnFire=bSaw && Threat.IsValid() && !Threat->Life && (Hide<=0 || Shock>.55f);
    const bool CanShoot=ReturnFire || (Pin && Hide<=0 && Shock<=0);
    const bool CoverAngle=bWarehouse && !bSaw && Hide<=0 &&
        (Alert==EDockAlert::Investigate || Alert==EDockAlert::Search);
    bAiming=Blind<=0 && (CanShoot || CoverAngle) &&
        !DroppedGun && Function.Hand && Function.Grip()>=Function.MinimumGrip && !Stance.Grounded &&
        !Dead && !Motion.Drop && !bDown && Reaction->State!=ECombatReaction::Collapsed;
    if (Transfer>=0 || !CanShoot || !bAiming || Windup>0 || Ready<.9f || Cooldown>0 || !Pace.IsNearlyZero()) return;
    auto* Victim=Threat.Get();
    const FVector Origin=Muzzle->GetComponentLocation();
    // When contact breaks, finish only the current burst at the last sighting.
    // Never follow the hidden pawn or continue a shot through a blocker.
    const FVector Target=Pin?LastVisualPoint:bWarehouse?AimPoint:FVector(Focus);
    if (bWarehouse && (Crowded(Victim) || !Clear(Origin,Target,Victim))) return;
    const FVector Ray=Target-Origin;
    if (Safe(Target,bWarehouse) || Ray.Size()>4500 || (-GetActorForwardVector()).Dot(Ray.GetSafeNormal2D())<.97 ||
        !Clear(GetActorLocation()+Eyes,Origin) || (!Pin &&
        (!Clear(GetActorLocation()+Eyes,Target,Victim) || !Clear(Origin,Target,Victim)))) return;
    FHitResult H;
    float NormalSpread=Duty==EDockDuty::Cover?4.4f:2.75f;
    if (bWarehouse)
    {
        const float Unsettled=FMath::Clamp(1.f-SeenTime*.48f,0.f,1.f);
        NormalSpread=(Pin?5.3f:3.2f)+Unsettled*1.6f+.55f*Salvo;
    }
    const float Spread=FMath::Lerp(NormalSpread*CombatLab::Gain(GetWorld(),CombatLab::Spread),Motion.Zone==ERangeZone::Arm?25.f:19.f,Shock);
    const FVector Axis=FMath::Lerp(Ray.GetSafeNormal(),PistolAim.Vector(),double(Shock)).GetSafeNormal();
    const FVector Direction=FMath::VRandCone(Axis,FMath::DegreesToRadians(Spread));
    GetWorld()->LineTraceSingleByChannel(H,Origin,Origin+Direction*4600,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
    if (Cast<ADockGuard>(H.GetActor())) return;
    if (auto* State=GetWorld()->GetGameState<ADock04State>()) State->PresentStrike(H,0);
    LastShotTarget=Pin?LastOpponent.Get():Victim;
    LastShot=0;
    ++Reports;
    if (bWarehouse && Salvo==0)
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (*It!=this && It->Vigilance<=0 && !It->bDown && It->LastVisual>2 && It->ContactAge>2)
                It->React(FDockStimulus::Shot(Origin,0,false));
    if (Shock>0 && FParse::Param(FCommandLine::Get(),TEXT("Dock04Impacts")))
        UE_LOG(LogTemp,Display,TEXT("Impact shot post=%d age=%.3f spread=%.2f deviation=%.2f hit=%d"),
            Post,SinceImpact,Spread,FMath::RadiansToDegrees(FMath::Acos(Direction.Dot(Ray.GetSafeNormal()))),H.GetActor()==Victim);
    Coordinate();
    // A guard's actual blocked trace owns the hit and nearby passes. Include
    // bystanders even if the intended target ducked away during the burst.
    const FVector End=H.bBlockingHit?H.ImpactPoint:Origin+Direction*4600;
    for (auto Player=GetWorld()->GetPlayerControllerIterator();Player;++Player)
        if (auto* PC=Cast<ADock04Controller>(Player->Get()))
        {
            if (PC->GetPawn() && H.GetActor()==PC->GetPawn()) PC->GuardHit(Origin);
            else PC->CheckFlyby(Origin,End);
        }
    if (++Salvo>=(Duty==EDockDuty::Cover?(bWarehouse?3:4):2+Post%2))
    {
        Salvo=0;
        // Keep the angle while the partner is exposed. Incoming rounds
        // can still force this guard to break off and seek cover.
        const bool Duck=Duty==EDockDuty::Defend && Temper.FRand()<.42f;
        Hide=Duck?Temper.FRandRange(1.2f,2.1f):0.f;
        Cooldown=Duck?Hide+.35f:bWarehouse?Temper.FRandRange(1.15f,2.f):Temper.FRandRange(.78f,1.55f);
        Decision=0;
    }
    else Cooldown=bWarehouse?Temper.FRandRange(.36f,.54f):.36f;
    ForceNetUpdate();
}

void ADockGuard::Tick(float Dt)
{
    if (Dt<=0) return;
    if (auto* Dock=GetWorld()->GetGameState<ADock04State>(); Dock && Dock->Outcome)
    {
        Muzzle->SetIntensity(0);
        return;
    }
    if (HasAuthority())
    {
        bDown|=Dead || Motion.Drop || Reaction->State==ECombatReaction::Collapsed;
        auto* Sandbox=GetWorld()->GetGameState<ADock04State>();
        if (!bDown && Sandbox && Sandbox->bDevFreeze) { Pace=FVector::ZeroVector; bAiming=false; }
        else if (!bDown) Engage(Dt);
        else
        {
            if (Duty!=EDockDuty::Defend) ReleasePair();
            Pace=FVector::ZeroVector;
            bAiming=false;
        }
    }
    if (bDown || Reaction->State==ECombatReaction::Collapsed)
    {
        Sidearm->SetVisibility(false);
        Muzzle->SetIntensity(0);
        if (HasAuthority()) Super::Tick(Dt);
        if (Reaction->State==ECombatReaction::Collapsed && FallAge>.86f) SetActorTickEnabled(false);
        return;
    }
    if (HasAuthority()) Super::Tick(Dt);
    else if (Motion.Time>=0)
    {
        SinceImpact+=Dt;
        Motion.Sway.Advance(Dt);
        Motion.Time+=Dt;
        if (Motion.Time>=1.85f && SinceImpact>=1.65f) Motion.Time=-1;
    }
    RunVelocity=Pace;
    Moving=!Pace.IsNearlyZero();
    Engaged=true;
    LateralSpeed=Pace.Dot(GetActorRightVector());
    RunSpeed=FMath::Abs(Pace.Dot(GetActorForwardVector()));
    JogWeight=FMath::FInterpTo(JogWeight,FMath::Clamp(RunSpeed/125.f,0.f,1.f),Dt,9.f);
    Ready=FMath::FInterpConstantTo(Ready,bAiming?1.f:0.f,Dt,3.f);
    if (bWarehouse && GetNetMode()!=NM_DedicatedServer)
    {
        const double LocalTime=GetWorld()->GetTimeSeconds();
        if (Duty!=EDockDuty::Cover) SignalAt=-1;
        else if (!bWasCover) SignalAt=LocalTime+.26;
        else if (SignalAt>=0 && LocalTime>=SignalAt)
        {
            DockSound::Signal(*GetWorld(),GetActorLocation()+Eyes);
            SignalAt=-1;
        }
        bWasCover=Duty==EDockDuty::Cover;
    }
    ShotAge+=Dt;
    PistolAim=FRotator(0,GetActorRotation().Yaw+180,0);
    if (Alerted()) PistolAim.Pitch=FMath::Clamp((Focus-GetActorLocation()-Eyes).Rotation().Pitch,-40.,40.);
    PistolAim.Pitch-=32*(1-Ready);
    const float Shock=AimShock();
    if (Shock>0)
    {
        const FVector Swing=Motion.Sway.Trunk.Offset+Motion.Sway.ArmLag.Offset*.6+Motion.Sway.Flinch.Offset;
        PistolAim.Pitch+=Shock*FMath::Clamp(Swing.X*.65-5.,-15.,11.);
        PistolAim.Yaw+=Shock*FMath::Clamp(Swing.Z*.65+Swing.Y*.35,-14.,14.);
        PistolAim.Roll=Shock*FMath::Clamp(Swing.Y*1.25,-20.,20.);
    }
    if (!DroppedGun) Sidearm->SetVisibility(Function.Hand!=0);
    if (Reports!=Played && Duty==EDockDuty::Cover && FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("Dock cover fire post=%d state=%d reports=%d"),Post,int32(Alert),Reports);
    if (Reports!=Played)
    {
        Played=Reports;
        ShotAge=0;
        auto* Dock=GetWorld()->GetGameState<ADock04State>();
        if ((!Dock || !Dock->PlayReport(*this,0,Reports+Post,false)) && Report)
            UGameplayStatics::PlaySoundAtLocation(this,Report,GetActorLocation(),.24f,.94f);
    }
    Muzzle->SetIntensity(ShotAge<.06f?3200:0);
#if !UE_BUILD_SHIPPING
    if (bWarehouse && Post==0 && GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("GangmanCheck")))
        Gangman::Review(*this);
#endif
}

bool ADock04State::Strike(const FHitResult& Hit,int32 Shooter,uint8 Slot)
{
    return ResolveShot(Hit,Slot,false);
}

bool ADock04State::ResolveShot(const FHitResult& Hit,uint8 Slot,bool Suppressed)
{
    if (!HasAuthority()) return false;
    for (TActorIterator<ADockGuard> It(GetWorld()); It; ++It) It->Hear(Hit,Slot,Suppressed);
    if (IsExpedition() && !Suppressed) RaiseSecurity(Hit.TraceStart,IsNightShift());
    PresentStrike(Hit,Slot);
    auto* Guard=Cast<ADockGuard>(Hit.GetActor());
    return Guard && Guard->ReceiveShot(Hit,Slot);
}

void ADock04Controller::OnPossess(APawn* PawnToOwn)
{
    Super::OnPossess(PawnToOwn);
    if (auto* Op=Cast<ACoopOperator>(PawnToOwn))
        Op->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
}

void ADock04Controller::HealthChanged(int32 Previous)
{
    if (Health<Previous) LastDamage=GetWorld()->GetTimeSeconds();
}

void ADock04Controller::GuardHit(FVector Origin)
{
    auto* Op=Cast<ACoopOperator>(GetPawn());
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!HasAuthority() || !Op || Op->Life || !State || State->Outcome || Safe(Op->GetActorLocation(),State->IsNightShift())) return;
    LastDamage=GetWorld()->GetTimeSeconds();
    CancelHeal();
    const bool bPlate=!State->IsTraining() && (Kit&16) && PlateHitsLeft>0;
    if (bPlate) --PlateHitsLeft;
    ClientIncoming(FRotator::CompressAxisToByte((Origin-Op->EyePosition()).Rotation().Yaw),bPlate,false,FVector::ZeroVector);
    Health=FMath::Max(0,Health-(State->IsTraining()?6:bPlate?8:12));
    UE_LOG(LogTemp,Display,TEXT("Dock guard damage remaining=%d"),Health);
    if (Health<=0 && (Kit&64))
    {
        Kit&=~64;
        Health=35;
        ClientPackNotice(TEXT("Emergency injector used"));
    }
    if (Health<=0)
    {
        State->DropShipment(Op);
        Op->Life=1;
        Op->RescueEnd=State->GetServerWorldTimeSeconds()+25.f;
        Op->ApplyLife();
        Op->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock downed %s"),*GetNameSafe(Op));
    }
    ForceNetUpdate();
}
