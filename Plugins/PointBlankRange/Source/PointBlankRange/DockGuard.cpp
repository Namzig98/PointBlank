#include "DockGuard.h"
#include "CombatLab.h"
#include "GuardLab.h"
#include "GuardPolicy.h"
#include "DockSound.h"
#include "Dock04.h"
#include "DockDevTuning.h"
#include "Camera/CameraActor.h"
#include "Dock04Layout.h"
#include "DockFruitMarkers.h"
#include "RangeImpact.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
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
constexpr double GuardFireRangeCm=4500.;

const FGuardSearchPolicy* RaidSearchPolicy()
{
    static const TOptional<FGuardSearchPolicy> Policy=[]() -> TOptional<FGuardSearchPolicy>
    {
        FGuardSearchPolicy Model;
        if (Model.LoadWeights(FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04/GuardNS11D1.txt"),TEXT("NS11D1")))
        {
            const float Probe[]={.2f,.7f,.6f,.4f,1,0,1,0,.8f,.5f,.4f,.3f};
            const float Expected[]={-.2121464f,.4213632f,-.03393202f,.48139626f,.48561701f,-.46818107f};
            float Q[6];
            bool Valid=Model.Select(Probe,63,Q)==4;
            for (int I=0;I<6;++I) Valid &= FMath::IsNearlyEqual(Q[I],Expected[I],.00005f);
            if (Valid)
            {
                UE_LOG(LogTemp,Display,TEXT("NS11D raid policy NS11D1 verified"));
                return TOptional<FGuardSearchPolicy>(MoveTemp(Model));
            }
        }
        UE_LOG(LogTemp,Warning,TEXT("NS11D raid model missing or invalid. Using scripted search."));
        return {};
    }();
    return Policy.IsSet()?&Policy.GetValue():nullptr;
}

const FGuardPolicy* RaidGuardPolicy()
{
    static const TOptional<FGuardPolicy> Policy=[]() -> TOptional<FGuardPolicy>
    {
        FGuardPolicy Model;
        if (Model.LoadPolicy(FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04/GuardNS11B2.txt")))
        {
            const float Probe[]={1,0,.5f,.25f,.625f,.75f,0,.375f,.3f,.8f,.25f};
            float Q[2];
            Model.Predict(Probe,Q);
            if (FMath::IsNearlyEqual(Q[0],-.09074655f,.00005f) && FMath::IsNearlyEqual(Q[1],-.71273929f,.00005f))
            {
                UE_LOG(LogTemp,Display,TEXT("NS11B raid policy NS11B2 verified"));
                return TOptional<FGuardPolicy>(MoveTemp(Model));
            }
        }
        UE_LOG(LogTemp,Warning,TEXT("NS11B raid model missing or invalid. Using scripted guard decisions."));
        return {};
    }();
    return Policy.IsSet()?&Policy.GetValue():nullptr;
}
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
    bool Reverse=(Index==3 || Index==7 || Index==10) &&
        World.GetGameState<ADockNightShiftState>() && FMath::RandBool();
#if !UE_BUILD_SHIPPING
    if (GuardLab::Active(&World) && (Index==3 || Index==7 || Index==10))
        Reverse=FRandomStream(GuardLab::Trial.Seed^Index).FRand()<.5f;
#endif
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

namespace
{
constexpr const TCHAR* GuardPistolPath=TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol");
}

void ADockTrainingState::BeginPlay()
{
    Super::BeginPlay();
    // Start the first guard's visual load while the crew reads the briefing.
    // Hold references only for this world. Spawn timing and the guard's normal
    // asset lookup remain independent of when streaming completes.
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    TArray<FSoftObjectPath> Paths{FSoftObjectPath(GuardPistolPath)};
    if (!FParse::Param(FCommandLine::Get(),TEXT("StockGuards"))) Paths.Emplace(Gangman::MeshPath);
    DoorAssets=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
}

bool ADockTrainingState::LessonAssetsReady() const
{
    return !DoorAssets || DoorAssets->HasLoadCompleted() || DoorAssets->WasCanceled();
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
    Sidearm->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,GuardPistolPath));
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
#if !UE_BUILD_SHIPPING
    if (GuardLab::Active(GetWorld()))
    {
        Temper.Initialize(GuardLab::Trial.Seed^(Post*3571));
        TrialSpread.Initialize(GuardLab::Trial.Seed^(Post*6271+47));
    }
#endif
    if (HasAuthority() && bWarehouse)
    {
#if !UE_BUILD_SHIPPING
        if (!FParse::Param(FCommandLine::Get(),TEXT("CombatLab")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("GuardBaseline")))
#endif
        {
            bRaidPolicy=RaidGuardPolicy()!=nullptr;
            bRaidSearch=RaidSearchPolicy()!=nullptr;
        }
        auto& Seed=GetWorld()->GetGameState<ADockNightShiftState>()->GuardSeed;
        if (!Seed.IsSet())
        {
            int32 Value=FMath::Rand();
#if !UE_BUILD_SHIPPING
            FParse::Value(FCommandLine::Get(),TEXT("GuardSeed="),Value);
#endif
            Seed=Value;
        }
        Temperament.Init(Seed.GetValue(),Post);
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
            UE_LOG(LogTemp,Display,TEXT("NS11 seed=%d post=%d attitude=%s burst=%d"),Seed.GetValue(),Post,Temperament.Name(),Temperament.Burst());
    }
    else if (!bWarehouse) Temperament.Nerve=Temper.FRand();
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
    DOREPLIFETIME(ADockGuard,ShelterPose);
    DOREPLIFETIME(ADockGuard,LimbPose);
    DOREPLIFETIME(ADockGuard,InjuryPose);
    DOREPLIFETIME(ADockGuard,InjuryStroke);
    DOREPLIFETIME(ADockGuard,InjuryHand);
    DOREPLIFETIME(ADockGuard,bAiming);
}

#include "DockNightBehavior.inl"
#include "DockRoutine.inl"

bool ADockGuard::Clear(FVector Origin,FVector End,const AActor* Ignore) const
{
    FCollisionQueryParams Q(NAME_None,false,this);
    if (Ignore) Q.AddIgnoredActor(Ignore);
    if (bWarehouse && GetWorld()->GetGameState<ADock04State>()->Obscured(Origin,End)) return false;
    return !GetWorld()->LineTraceTestByChannel(Origin,End,ECC_Visibility,Q);
}

FVector ADockGuard::SightOrigin() const
{
    const FVector Root=GetActorLocation();
    // The Manny head joint is below the eyes. Use the evaluated pose even
    // while reacting to a hit. Reject stale transforms after a spawn/warp.
    if (bWarehouse && Body && Body->DoesSocketExist(TEXT("head")))
    {
        const FVector Eye=Body->GetSocketLocation(TEXT("head"))+FVector(0,0,6);
        const FVector Local=Eye-Root;
        if (Stance.Grounded && Local.Z>3 && Local.Z<205 && Local.SizeSquared2D()<135.*135.) return Eye;
        if (Local.Z>25 && Local.Z<205 && Local.SizeSquared2D()<85.*85.) return Eye;
    }
    return Stance.Grounded?Root-GetActorForwardVector()*55+FVector(0,0,25):Root+Eyes;
}

bool ADockGuard::SeesEyes(FVector From,const ACoopOperator& Player) const
{
    const FVector To=Player.EyePosition();
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State || State->Obscured(From,To)) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GuardSight),false,this);
    Query.AddIgnoredActor(&Player);
    // A tiny clearance margin rejects seams and barely grazing slivers. Test
    // the camera end as well so a one-sided surface cannot expose the player.
    return !GetWorld()->SweepTestByChannel(From,To,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeSphere(3.f),Query) &&
        !GetWorld()->LineTraceTestByChannel(To,From,ECC_Visibility,Query);
}

void ADockGuard::Transition(EDockAlert Next)
{
    if (Next==Alert) return;
    PostSeconds=0;
    bReconsiderSearch=false;
    if (Next!=EDockAlert::Search) SearchRetreatRest=0;
    const FVector At=GetActorLocation();
    const bool Crossing=bWarehouse && At.Z>3 && At.Z<402 && !Route.IsEmpty();
    // The act of reaching cover breaks sight. A change in perception alone
    // must not discard the route that led there.
    const bool KeepCover=SeekingCover() && (Next==EDockAlert::Search || Next==EDockAlert::Combat ||
        Next==EDockAlert::Investigate);
    if (Next==EDockAlert::Patrol || Next==EDockAlert::Return) bAtCover=false;
    if (!KeepCover && !Crossing && Duty!=EDockDuty::Flank && !(Travel==EDockMove::Overwatch && Next!=EDockAlert::Return))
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
    const FVector Origin=GetActorLocation()+Eyes;
    const double D=FVector::Distance(Origin,Where);
    const bool Steps=bWarehouse && (Cue==EDockCue::Footstep || Cue==EDockCue::Sprint);
    if (Steps) SoundReason=TEXT("Occupied");
    if (bDown || (Deaf>0 && Cue!=EDockCue::Fallen) || bSaw || IncomingLook>0 || SeekingCover() ||
        Duty!=EDockDuty::Defend || (bWarehouse && Suppressing())) return;
    // Nearby movement can displace an old callout. Never interrupt a visible
    // contact or redirect the remainder of a burst toward a sound.
    const bool CloseStep=Steps && D<380 && FMath::Abs(Origin.Z-Where.Z)<180;
    if (!CloseStep && ((bWarehouse && ContactAge<1.1f) || (Memory>0 && LastVisual<2.f))) return;
    const bool ShotCue=Cue==EDockCue::Gunshot || Cue==EDockCue::Suppressed;
    const bool Strong=bWarehouse && (ShotCue || Cue==EDockCue::Sprint || Cue==EDockCue::Fallen || Cue==EDockCue::Help);
    if (bWarehouse && Cue==EDockCue::Gunshot) Muffled=Radius>5000?3550.f:2850.f;
    if (Cue!=EDockCue::Fallen)
    {
        const float Factor=GuardTune(*this).Hearing;
        if (!Factor) return;
        Radius*=Factor;
        Muffled*=Factor;
    }
    if (Steps) SoundReason=TEXT("Outside earshot");
    if (D>Radius) return;
    if (Steps) SoundReason=TEXT("Prior threat");
    if (Vigilance>0 && !Strong && !CloseStep) return;
    // Smoke attenuates sight only. Use the physical world for acoustics.
    const bool Open=!GetWorld()->LineTraceTestByChannel(Origin,Where+(Origin-Where).GetSafeNormal()*60,
        ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
    if (Steps) SoundReason=TEXT("Muffled");
    if (!Open && (D>Muffled || (CloseStep && !Strong && (Vigilance>0 || LastVisual<2)))) return;
    if (Steps) SoundReason=Cue==EDockCue::Sprint?TEXT("Running"):TEXT("Steps");
    if (Strong)
    {
        FVector Bearing=NightHearing::Bearing(*GetWorld()->GetGameState<ADock04State>(),Origin,Where);
        // The upper galleries are open to the floor below. Don't point at
        // an upstairs door when the muzzle report has a direct path.
        if (ShotCue && Open && FMath::Abs(Origin.Z-Where.Z)>225.)
            Bearing=Where.GridSnap(100.);
        else Bearing.Z=Origin.Z-16;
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
        RememberCue(Bearing,ShotCue?TEXT("Gunfire"):Cue==EDockCue::Sprint?TEXT("Running"):
            Cue==EDockCue::Fallen?TEXT("Casualty"):TEXT("Call for help"),Open?.78f:.57f);
        Vigilance=FMath::Max(Vigilance,Cue==EDockCue::Sprint?8.f:24.f);
        Memory=FMath::Max(Memory,Vigilance);
        return;
    }
    // A rough bearing is enough to inspect the sound. No live target handle.
    if (CloseStep && Open) Urgent=true;
    if (bWarehouse && !Urgent && Alert==EDockAlert::Search && Memory>1)
    {
        if (Steps) SoundReason=TEXT("Searching");
        return;
    }
    Focus=Where.GridSnap(Open?100.:300.);
    if (bWarehouse)
    {
        if (!Open) Focus+=FVector(Temper.FRandRange(-110.f,110.f),Temper.FRandRange(-110.f,110.f),0);
        RememberCue(Focus,Steps?TEXT("Footsteps"):Cue==EDockCue::Drill?TEXT("Drill"):
            Cue==EDockCue::Clatter?TEXT("Clatter"):Cue==EDockCue::Impact?TEXT("Impact"):TEXT("Noise"),Open?.55f:.32f);
        if (CloseStep && Open) RadioDelay=0;
        else if (!Alerted()) RadioDelay=Temper.FRandRange(.18f,.52f);
        if (!Urgent && Alert==EDockAlert::Suspicious && StateAge>.3f) Urgent=true;
    }
    // Spend a few beats inspecting the two metal taps. Actual sight,
    // orders and gunfire still interrupt the search immediately.
    Memory=FMath::Max(Memory,Cue==EDockCue::Clatter?12.f-2.f*Temperament.Nerve:Urgent?5.f:3.f);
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
    // A hit or a round passing through the open space beside us is more
    // urgent than another guard's report. Look back along the incoming ray,
    // with no actor reference, range estimate or permission to fire.
    const bool Struck=Hit.GetActor()==this;
    const bool AcrossFloors=FMath::Abs(Here.Z-Hit.TraceStart.Z)>225.;
    if (bWarehouse && !bSaw && (Struck || (Near && AcrossFloors && Deaf<=0 &&
        !GetWorld()->LineTraceTestByChannel(Here,LocalPass+(Here-LocalPass).GetSafeNormal()*2.,
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))))
    {
        const FVector Direction=(Hit.TraceStart-End).GetSafeNormal();
        if (!Direction.IsNearlyZero())
        {
            if (Duty!=EDockDuty::Defend) ReleasePair();
            bAtCover=false;
            const bool OnFlight=GetActorLocation().Z>3 && GetActorLocation().Z<401;
            if (!OnFlight)
            {
                Route.Reset();
                Goal=GetActorLocation();
            }
            Transition(EDockAlert::Investigate);
            Focus=Here+Direction*750.;
            IncomingLook=1.45f;
            Vigilance=FMath::Max(Vigilance,24.f);
            Memory=FMath::Max(Memory,Vigilance);
            Hold=RadioDelay=0;
            Decision=Checks=0;
            if (Near) Hide=FMath::Max(Hide,.32f);
            return;
        }
    }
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
    if (ShotPressure<Temperament.ShelterThreshold() || RetreatDelay>0 || Hide>0 || LastVisual>.8f ||
        Duty!=EDockDuty::Defend || UsingGantry() || DrillOrderUntil>0 ||
        (!Route.IsEmpty() && Travel!=EDockMove::Fire)) return;
    RetreatDelay=Temper.FRandRange(2.8f,4.6f);
    AskForHelp();
    if (!TakeCover()) return;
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
        const auto& HitRegion=FRegionProfile::Get(Contact);
        if (bWarehouse && !bDown && (HitRegion.Leg() || HitRegion.Arm()))
        {
            // Accumulate even after the struck limb has bottomed out.
            // Keep this independent of the rapidly recovering torso stagger.
            LimbTrauma+=Function.CaliberLoss(Slot);
            const bool NoGrip=Function.LeftArm<Function.MinimumGrip && Function.RightArm<Function.MinimumGrip;
            if (NoGrip || LimbTrauma>=3.2f)
            {
                bDown=Dead=Motion.Drop=true;
                CollapseIn=.09f;
                bAiming=false;
                Effect+=NoGrip?TEXT(" / BOTH ARMS DOWN"):TEXT(" / LIMB TRAUMA");
            }
            else if (Stance.Grounded)
            {
                bCheckImpact=true;
                GroundWindow=0;
            }
            InjuryHand=DroppedGun?0:Function.Hand;
        }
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
                if (Region.Leg() || Stance.Grounded || Stance.Knee)
                {
                    // Infer the bearing from the impact once. Do not follow a hidden shooter.
                    InjuryBearing=Hit.TraceStart;
                    RetreatAttempts=0;
                    if (!bSaw && !Suppressing())
                    {
                        Focus=Hit.TraceStart.GridSnap(125.);
                        RememberCue(Focus,TEXT("Hit direction"),.8f);
                        Memory=FMath::Max(Memory,6.f);
                        if (!Alerted() || Alert==EDockAlert::Return) Transition(EDockAlert::Investigate);
                    }
                    if (Stance.Grounded || DeadLeg()) { Replan=true; Think=0; Hiding=false; }
                }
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
    if (Post==15 || Post==16) return 6;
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
            if (Other->SeekingCover() || Other->IncomingLook>0 || Other->ContactAge<1.f || Other->Blind>0 || Other->Deaf>0) continue;
            Other->RadioDelay=Other->Temper.FRandRange(.23f,.65f);
        }
        Other->ContactPoint=Warehouse?Where.GridSnap(100.):Where;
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
    const FVector Origin=SightOrigin();
    ACoopOperator* Best=nullptr;
    const auto& Tune=GuardTune(*this);
    double Score=Tune.Sight+100;
    FVector Seen=FVector::ZeroVector;
    bool Partial=false;
    for (auto& Pair:Sightings) Pair.Value.InView=false;
    double Strongest=0, EdgeRange=1800;
    FVector Edge=FVector::ZeroVector;
    VisibleParts=0;
    SenseReason=TEXT("No subject");
    if (StepIn<=0) SoundReason=TEXT("Quiet");
    const APlayerController* Local=nullptr;
#if !UE_BUILD_SHIPPING
    if (GuardLab::Active(GetWorld())) Local=GetWorld()->GetFirstPlayerController();
#endif
    FDockStimulus Footfall{EDockCue::Footstep,FVector::ZeroVector,0};
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        const bool Inspect=bWarehouse && Local && It->GetController()==Local;
        if (Inspect) SenseReason=TEXT("Inactive / safe");
        if (It->Life || !It->GetController() || Safe(It->GetActorLocation(),bWarehouse)) continue;
        if (YardPost() && It->GetActorLocation().Y>=1350) continue;
        if (Inspect) SenseReason=TEXT("Out of range");
        const FVector To=It->GetActorLocation()-Origin;
        const double D=To.Size();
        if (D>FMath::Max(double(Tune.Sight),2150.*Tune.Hearing)) continue;
        const double Speed=It->GetVelocity().Size2D();
        if (StepIn<=0 && Speed>65 && It->GetCharacterMovement()->IsMovingOnGround())
        {
            const bool Sprint=bWarehouse && !It->bIsCrouched && Speed>315;
            const float Radius=Sprint?2150.f:It->bIsCrouched?240.f:Speed>315?1450.f:780.f;
            const float Muffled=Sprint?1450.f:Radius*.38f;
            if (Inspect) SoundReason=TEXT("Outside earshot");
            if (D<Radius*Tune.Hearing)
            {
                const FVector Source=It->GetActorLocation();
                const bool Wall=GetWorld()->LineTraceTestByChannel(Origin,Source+(Origin-Source).GetSafeNormal()*60,
                    ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
                const double Strength=1.-D/((Wall?Muffled:Radius)*Tune.Hearing);
                if (Inspect && Strength<=0) SoundReason=TEXT("Muffled");
                if (Strength>Strongest)
                {
                    Strongest=Strength;
                    Footfall={Sprint?EDockCue::Sprint:EDockCue::Footstep,Source,Radius,Muffled};
                }
            }
        }
        if (Blind>0 || D>Tune.Sight)
        {
            if (Inspect && Blind>0) SenseReason=TEXT("Blinded");
            continue;
        }
        // Ease into peripheral vision within the same room. The rear remains
        // blind, so quiet approaches from behind still work.
        double Cone=Alert==EDockAlert::Combat?-.25:Alerted()?.01:.27;
        if (bWarehouse)
        {
            const double Near=1.-FMath::SmoothStep(180.,850.,D);
            Cone=FMath::Lerp(Cone,Speed>65?-.48:-.30,Near);
        }
        if ((bWarehouse || D>280) && (-GetActorForwardVector()).Dot(To.GetSafeNormal2D())<Cone)
        {
            if (Inspect) SenseReason=TEXT("Outside view");
            continue;
        }
        // Let a partial sighting finish when two operators cross paths.
        // A much closer threat can still interrupt. Both must pass sight tests.
        const double Rank=D-(Threat.Get()==*It?420:bWarehouse && Glimpse.Get()==*It?180:0);
        if (!bWarehouse && Rank>=Score) continue;
        // An exposed torso alone cannot identify a player behind a corner.
        // This test runs independently for every guard/operator pair.
        const FVector Center=It->GetActorLocation();
        FVector Point=Center+FVector(0,0,22);
        const bool Obstructed=!Clear(Origin,Point,*It);
        if (bWarehouse)
        {
            const bool EyesOpen=SeesEyes(Origin,**It);
            uint8 Parts=(EyesOpen?1:0)|(Obstructed?0:8);
            // Sample capsule-interior landmarks, scaled to actual crouch.
            // A limb outside cover can prompt a look, never a firing solution.
            if (Inspect || D<1800)
            {
                const double Half=It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                const FVector Shoulder=Center+FVector(0,0,Half*.46);
                const FVector Side=It->GetActorRightVector()*18.;
                auto Probe=[&](FVector Sample,uint8 Bit)
                {
                    if (Clear(Origin,Sample,*It) && Clear(Sample,Origin,*It)) Parts|=Bit;
                };
                Probe(Shoulder-Side,2);
                Probe(Shoulder+Side,4);
                Probe(Center-FVector(0,0,Half*.10),16);
                Probe(Center-FVector(0,0,Half*.59),32);
            }
            if (Inspect)
            {
                VisibleParts=Parts;
                SenseReason=EyesOpen?TEXT("Observing"):Parts?TEXT("Partial outline"):TEXT("Occluded");
            }
            if (!EyesOpen)
            {
                if (Parts && D<EdgeRange && (Speed>25 || D<500 || (Parts&8)))
                {
                    EdgeRange=D;
                    Edge=Point.GridSnap(100.);
                }
                continue;
            }
        }
        if (Obstructed)
        {
            Point=bWarehouse?It->EyePosition():It->GetPawnViewLocation();
            if (!Clear(Origin,Point,*It)) continue;
        }
        if (bWarehouse)
        {
            const float Progress=Observe(*It,Point,Obstructed);
            if (Rank>=Score || (Best && bSaw && Best==Threat.Get() && Progress<1.f)) continue;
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
    for (auto It=Sightings.CreateIterator();It;++It)
    {
        auto& Sight=It.Value();
        if (!It.Key().IsValid()) { It.RemoveCurrent(); continue; }
        if (Sight.InView) continue;
        Sight.Missing+=.14f;
        if (Sight.Missing>.28f) Sight.Progress-=.105f;
        if (Sight.Progress<=0) It.RemoveCurrent();
    }
    if (!Best && !Edge.IsZero() && !bSaw && IncomingLook<=0 && !SeekingCover() && !Suppressing() &&
        (Alert==EDockAlert::Patrol || Alert==EDockAlert::Return))
    {
        Focus=Edge;
        Memory=FMath::Max(Memory,4.f);
        RememberCue(Edge,TEXT("Movement"),.42f);
        Transition(EDockAlert::Suspicious);
    }
    if (bWarehouse && !Recognize(Best,Seen,Partial)) Best=nullptr;
    if (Best && Best->GetController()==Local && bWarehouse) SenseReason=TEXT("Identified");
    if (bWarehouse && bSaw && !Best)
    {
        // A confirmed sighting, never a sound or a silhouette, grants one
        // short continuation. The point is frozen until sight returns.
        FollowShots=Temperament.Nerve>.6f?2:1;
        Focus=LastVisualPoint;
    }
    if (bWarehouse && Blind<=0 && BodyScan<=0)
    {
        InspectFallen();
        if (!Best && !Alerted() && PageGoal.IsZero() && DrillOrderUntil<=0) CheckPanel();
    }
    if (Best)
    {
        if (!bSaw || Best!=Threat.Get())
        {
            Windup=(LastVisual<1.5f?.30f:.65f)+.08f*(Post%4);
            if (bWarehouse)
            {
                Windup=LastOpponent.Get()==Best && LastVisual<1.5f?Temper.FRandRange(.3f,.52f):Temper.FRandRange(.52f,.88f);
                if (LastVisual>=1.5f) Windup+=Temperament.Hesitation();
                Windup*=Tune.Reaction*(bRaidAlert?.81f:1.f);
                Salvo=0;
                AimPoint=Seen;
                LastOpponent=Best;
            }
            if (LastVisual>2 || (Threat.IsValid() && Best!=Threat.Get()))
            {
                if (!bWarehouse) ReportContact(Seen);
                else if (CallDelay<0)
                {
                    // A guard needs time to shout. A takedown before then stops the report.
                    ReportedPoint=Seen;
                    CallDelay=.17f+Temperament.Hesitation();
                }
            }
        }
        IncomingLook=0;
        Checking.Reset();
        FollowShots=0;
        Focus=LastVisualPoint=ContactPoint=Seen;
        ContactAge=0;
        LastVisual=0;
        Memory=FMath::Max(8.f,Vigilance);
        Transition(EDockAlert::Combat);
    }
    else if (bWarehouse && Alert==EDockAlert::Combat && LastVisual>.8f && !Suppressing())
    {
        Transition(EDockAlert::Search);
        ChooseSearchPost(Temper.FRand());
    }
    else if (!bWarehouse && Alert==EDockAlert::Combat && LastVisual>1.25f) Transition(EDockAlert::Search);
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
    // Inspection changes only the distance to stop at. Keep the existing
    // investigate movement, interruption and coordination rules.
    const auto Plan=Move==EDockMove::Investigate && InspectClatter()?EDockMove::Inspect:Move;
    bool Found=State->Navigation->Find(*this,Plan,Target,Anchor,A,B,Obstacle,NewPath,Move==EDockMove::Flank?int32(Temper.GetUnsignedInt()):0);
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
    if (Move==EDockMove::Fire && (bAtCover || PostSeconds>0) &&
        (NewPath.Num()!=1 || FVector::Dist2D(GetActorLocation(),NewPath.Last())>245)) return false;
    bAtCover=false;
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
    if (!bWarehouse) return Temper.FRand()<FMath::Lerp(.12f,.30f,Temperament.Nerve)+(bSaw?0.f:.12f);
    return Temper.FRand()<Temperament.FlankChance()*(bSaw?1.f:1.3f);
}

void ADockGuard::Coordinate()
{
    if ((bWarehouse && Temperament.Shaken()) || UsingGantry() || NextPair>0 || Duty!=EDockDuty::Defend || !bSaw || !Route.IsEmpty() || Stance.Knee) return;
    ADockGuard* Mate=nullptr;
    double Best=MAX_dbl;
    for (TActorIterator<ADockGuard> It(GetWorld()); It; ++It)
    {
        if (*It==this || Sector(Post)!=Sector(It->Post) || It->bDown || It->Duty!=EDockDuty::Defend ||
            It->UsingGantry() || It->SeekingCover() || It->bAtCover || It->NextPair>0 || It->Stance.Grounded || It->DroppedGun || (It->bSaw && It->Threat!=Threat)) continue;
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
                    {
                        ++StationVisits;
                        Hold+=Station->ExtraSeconds+Temperament.PatrolPause();
                    }
                }
                Decision=0;
            }
            if (Travel==EDockMove::Shelter)
            {
                if (bWarehouse)
                {
                    bAtCover=true;
#if !UE_BUILD_SHIPPING
                    if (GuardLab::Active(GetWorld())) ++GuardLab::Trial.Arrivals;
#endif
                    CoverWait=.38f+1.05f*(1.f-Temperament.Nerve)+.55f*ShotPressure;
                    if (SearchRetreatRest>0)
                    {
                        CoverWait=FMath::Max(CoverWait,SearchRetreatRest);
                        SearchRetreatRest=0;
                    }
                    Hide=CoverWait;
                    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
                        UE_LOG(LogTemp,Display,TEXT("NS11 sheltered post=%d pause=%.2f"),Post,CoverWait);
                }
                else Hide=FMath::Max(Hide,.45f);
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
                PostSeconds=0;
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
        if (SeekingCover() || bAtCover || IncomingLook>0 || RadioDelay>0 || Blind>0 || ContactAge>2 || NextClimb>0 || Duty!=EDockDuty::Defend || DroppedGun || Stance.Knee ||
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
        TakeCover();
        return;
    }
    // Keep a usable shot. Only seek a different firing position if blocked.
    if (bSaw &&
        !MuzzleBlocked() &&
        Clear(Here+FVector(0,0,125),Focus,Threat.Get())) return;
    Navigate(EDockMove::Fire,Focus);
}

void ADockGuard::Advance(float Dt)
{
    const FVector Here=GetActorLocation();
    const bool Stair=FMath::Abs(Goal.Z-Here.Z)>.01;
    const FVector Dir=(Goal-Here).GetSafeNormal2D();
    double Step=FMath::Min(FVector::Dist2D(Here,Goal),Dt*(Stair?148.:(DrillOrderUntil>0)?(bRaidAlert?305.:215.):Duty==EDockDuty::Flank?245.:!PageGoal.IsZero()?190.:Alerted()?(bRaidAlert?228.:180.):GuardTune(*this).Patrol));
    if (Hold>0 || SinceImpact<.48f || Stance.Grounded || Stance.Knee) Step=0;
    const bool Transit=Step>0 && (DrillOrderUntil>0 || !PageGoal.IsZero() || Stair || Duty==EDockDuty::Flank || Alert==EDockAlert::Return);
    FVector Look=Transit?Dir:Alerted()?(Focus-Here).GetSafeNormal2D():Hold>0?Watch:(Dir+Watch*.90).GetSafeNormal2D();
    double BearingSpeed=245.;
    if (bWarehouse && !Alerted() && Hold>0 && Travel==EDockMove::Patrol && PageGoal.IsZero() && DrillOrderUntil<=0)
    {
        if (const auto* Station=NightShiftWatch::Station(*this))
        {
            // Finish the check by turning back toward the aisle before walking.
            // The next alert cancels Hold and immediately restores combat turn speed.
            const bool AtA=FVector::DistSquared2D(Here,A)<FVector::DistSquared2D(Here,B);
            const FVector Task=AtA?Station->AtA:Station->AtB;
            Look=GuardRoutine::Look(*this,Task,AtA?B:A,Hold,Temperament.Shaken(),Temperament.Nerve,StationVisits);
            BearingSpeed=Hold>.82f?135.:190.;
        }
    }
    if (bWarehouse && Blind<=0 && Alerted() && Alert!=EDockAlert::Return)
    {
        // Turn toward close contact even while on a route. Keep the feet
        // following the original path and preserve the physical hit reaction.
        if ((bSaw || (Checking.IsValid() && CheckUntil>4.65f) ||
            (!Recall.IsEmpty() && GetWorld()->GetTimeSeconds()-Recall[0].Time<.65)) &&
            FVector::Dist2D(Here,Focus)<360)
        {
            Look=(Focus-Here).GetSafeNormal2D();
            BearingSpeed=360.;
        }
        else if (!Transit && !bSaw && PostSeconds<=0 && Alert==EDockAlert::Search && !Look.IsNearlyZero() &&
            IncomingLook<=0 && StateAge>.85f)
        {
            // Pause on each side of the opening rather than continuously
            // sweeping back and forth. FixedTurn below limits the yaw rate.
            const int Beat=FMath::FloorToInt((StateAge-.85f)/.95f)%4;
            const double Side=(Post%2?1.:-1.)*(Beat==0?1.:Beat==2?-1.:0.);
            Look=Look.RotateAngleAxis((Vigilance>0?13.:34.)*Side,FVector::UpVector);
        }
    }
    if (DrillOrderUntil>0 && Step<.01 && FVector::Dist(Here,DrillGoal)<65)
        Look=bCoverExit?FVector::ForwardVector:(FruitCo::Objective_Payroll-Here).GetSafeNormal2D();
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

#include "DockInjured.inl"

void ADockGuard::Engage(float Dt)
{
    if (bWarehouse)
    {
        const auto* Raid=GetWorld()->GetGameState<ADock04State>();
        bRaidAlert=Raid && Raid->SecurityLevel>=2 && !Raid->bDevSandbox;
    }
    Blind=FMath::Max(0.f,Blind-Dt);
    Deaf=FMath::Max(0.f,Deaf-Dt);
    RadioDelay-=Dt;
    LastShot+=Dt;
    if (bWarehouse)
    {
        {
            RecentSight=FMath::Lerp(RecentSight,float(bSaw),1.f-FMath::Exp(-Dt/2.f));
            RecentPressure=FMath::Max(ShotPressure,RecentPressure-Dt*.25f);
            RecentGlimpse=FMath::Max(0.f,RecentGlimpse-Dt*.25f);
        }
        const float NowRecall=GetWorld()->GetTimeSeconds();
        while (!Recall.IsEmpty() && NowRecall-Recall.Last().Time>12.f)
            Recall.Pop(EAllowShrinking::No);
        CallRest-=Dt;
        NextContactLine-=Dt;
        if (bAtCover) CoverWait-=Dt;
        const bool WasShaken=Temperament.Shaken();
        Temperament.Tick(Dt,ShotPressure);
        if (!WasShaken && Temperament.Shaken()) BreakNerve();
        if (CallDelay>=0) CallDelay=FMath::Max(0.f,CallDelay-Dt);
        if (CallDelay==0)
        {
            CallDelay=-1;
            if (Blind<=0 && !Motion.Drop)
            {
                // A different operator may have crossed the lane during the windup.
                // Warn the current target. The other guards only get the original report.
                if (NextContactLine<=0 && CallOut(Temperament.ContactLine(),bSaw?Threat.Get():nullptr))
                    NextContactLine=16.f;
                ReportContact(ReportedPoint);
            }
        }
    }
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
    CheckUntil-=Dt;
    StepIn-=Dt;
    Vigilance-=Dt;
    IncomingLook=FMath::Max(0.f,IncomingLook-Dt);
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
        Scan=bRaidAlert?.10f:.14f;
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
        else if (!Suppressing() && PostSeconds<=0) ConsiderGantry();
    }
    if (PostSeconds>0 && WatchSearchPost(Dt)) return;
    if (bWarehouse && (DeadLeg() || Stance.Grounded))
    {
        if (WithdrawInjured(Dt)) return;
    }
    else
    {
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
            const bool Arrived=FVector::Dist(GetActorLocation(),DrillGoal)<65;
            const bool HoldPost=bCoverExit || bAnsweredDrill;
            if (bSaw || GetWorld()->GetTimeSeconds()>=DrillOrderUntil || (Arrived && !HoldPost))
            {
                bCoverExit=false;
                DrillOrderUntil=0;
                Route.Reset();
                Decision=0;
            }
            else
            {
                if (HoldPost && Arrived)
                {
                    // Face an assigned doorway or the noisy drill, never a hidden player.
                    Route.Reset();
                    Goal=GetActorLocation();
                    Hold=.25f;
                    bAiming=Blind<=0 && !DroppedGun;
                    Advance(Dt);
                    return;
                }
                bAiming=bRaidAlert && Blind<=0 && !DroppedGun;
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
        // Reconsider shelter if the threat has actually come around the side.
        const bool ChangedSide=bWarehouse && Travel==EDockMove::Shelter &&
            (FVector(Focus)-GetActorLocation()).GetSafeNormal2D().Dot((Destination-GetActorLocation()).GetSafeNormal2D())<.72;
        if (bSaw && !Route.IsEmpty() && (Travel==EDockMove::Shelter || Travel==EDockMove::Fire) &&
            (ChangedSide || FVector::Dist2D(Focus,Destination)>(SeekingCover()?540:270)))
        {
            Route.Reset();
            Decision=0;
        }
        if (bSaw && Hide>0 && Travel==EDockMove::Fire) Route.Reset();
        if (bSaw && Travel==EDockMove::Fire &&
            !MuzzleBlocked() &&
            Clear(GetActorLocation()+FVector(0,0,125),Focus,Threat.Get()))
            Route.Reset();
        if (!FollowPath(Dt) && Decision<=0 && Hold<=0 && !(bAtCover && ResumeFromCover()))
        {
            const FVector Here=GetActorLocation();
            Goal=Here;
            Decision=.5f;
            if (Alert==EDockAlert::Combat && !Suppressing()) Decide();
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
    }
    if (bWarehouse && bSaw) AimPoint=FMath::VInterpTo(AimPoint,Focus,Dt,(6.5f-3.5f*ShotPressure)*CombatLab::Gain(GetWorld(),CombatLab::Tracking));
    const bool Low=Stance.Grounded;
    const bool Pin=!Low && (bWarehouse?Suppressing():ShotPressure<.6f && Duty==EDockDuty::Cover && !bSaw && LastVisual<1.f && Salvo>0);
    const float Shock=AimShock();
    // A direct hit can spoil an aimed burst without cancelling it. Blind
    // suppression still requires recovery.
    const bool ReturnFire=bSaw && Threat.IsValid() && !Threat->Life && (Low || Hide<=0 || Shock>.55f);
    const bool CanShoot=ReturnFire || (Pin && Hide<=0 && Shock<=0);
    const bool CoverAngle=bWarehouse && !bSaw && Hide<=0 &&
        (Alert==EDockAlert::Investigate || Alert==EDockAlert::Search);
    bAiming=Blind<=0 && (CanShoot || CoverAngle) &&
        !DroppedGun && Function.Hand && Function.Grip()>=Function.MinimumGrip && (!Low || (Stance.Clear && bSaw)) &&
        !Dead && !Motion.Drop && !bDown && Reaction->State!=ECombatReaction::Collapsed;
    if (Transfer>=0 || !CanShoot || !bAiming || Windup>0 || Ready<.9f || Cooldown>0 || !Pace.IsNearlyZero()) return;
    auto* Victim=Pin?LastOpponent.Get():Threat.Get();
    const FVector Origin=Muzzle->GetComponentLocation();
    // When contact breaks, finish only the current burst at the last sighting.
    // Never follow the hidden pawn or continue a shot through a blocker.
    const FVector Target=Pin?LastVisualPoint:bWarehouse?AimPoint:FVector(Focus);
    // A player can duck behind a crate between two perception scans.
    // Suppression uses only the saved point and the real projectile trace.
    if (bWarehouse && !Pin && (!Victim || !SeesEyes(SightOrigin(),*Victim)))
    {
        Scan=0;
        return;
    }
    if (bWarehouse && (Crowded(Victim) || !Clear(Origin,Target,Victim))) return;
    const FVector Ray=Target-Origin;
    if ((YardPost() && Victim && Victim->GetActorLocation().Y>=1350) || Safe(Target,bWarehouse) || Ray.Size()>GuardFireRangeCm || (-GetActorForwardVector()).Dot(Ray.GetSafeNormal2D())<.97 ||
        !Clear(SightOrigin(),Origin) || (!Pin &&
        (!Clear(SightOrigin(),Target,Victim) || !Clear(Origin,Target,Victim)))) return;
    FHitResult H;
    float NormalSpread=Duty==EDockDuty::Cover?4.4f:2.75f;
    if (bWarehouse)
    {
        const float Unsettled=FMath::Clamp(1.f-SeenTime*.48f,0.f,1.f);
        NormalSpread=(Pin?5.3f:3.2f)+Unsettled*1.6f+.55f*Salvo;
    }
    const float Spread=Low?16.f+4.f*Function.ArmStrain()+Shock*6.f:FMath::Lerp(NormalSpread*CombatLab::Gain(GetWorld(),CombatLab::Spread),Motion.Zone==ERangeZone::Arm?25.f:19.f,Shock);
    const FVector Axis=FMath::Lerp(Ray.GetSafeNormal(),PistolAim.Vector(),double(Shock)).GetSafeNormal();
    const FVector Direction=
#if !UE_BUILD_SHIPPING
        GuardLab::Active(GetWorld())?TrialSpread.VRandCone(Axis,FMath::DegreesToRadians(Spread)):
#endif
        FMath::VRandCone(Axis,FMath::DegreesToRadians(Spread));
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
    if (bWarehouse && Salvo==0 && FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("NS11 firing post=%d attitude=%s shaken=%d planned=%d"),Post,Temperament.Name(),Temperament.Shaken(),Temperament.Burst());
    if (Low)
    {
        Salvo=0;
        GroundWindow=.17f;
        Cooldown=Temper.FRandRange(1.45f,2.15f);
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
            UE_LOG(LogTemp,Display,TEXT("NS11C ground fire hand=%d spread=%.2f deviation=%.2f"),Function.Hand,Spread,
                FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Direction.Dot(Ray.GetSafeNormal()),-1.,1.))));
        return;
    }
    if (Pin && bWarehouse)
    {
        --FollowShots;
        Salvo=0;
        Cooldown=FollowShots?.38f:Temperament.Pause();
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
            UE_LOG(LogTemp,Display,TEXT("NS11 suppression post=%d remaining=%d point=%s age=%.2f"),Post,FollowShots,*Target.ToString(),LastVisual);
        ForceNetUpdate();
        return;
    }
    const int BurstSize=bWarehouse?Temperament.Burst():(Duty==EDockDuty::Cover?4:2+Post%2);
    if (++Salvo>=BurstSize)
    {
        Salvo=0;
        // Keep the angle while the partner is exposed. Incoming rounds
        // can still force this guard to break off and seek cover.
        const float DuckChance=bWarehouse?FMath::Lerp(.84f,.13f,Temperament.Nerve):.42f;
        bool Duck=Duty==EDockDuty::Defend && Temper.FRand()<DuckChance;
        if (bWarehouse && Duty==EDockDuty::Defend && !SeekingCover() && !bAtCover)
            Duck=ChooseCoverAction(false,Duck);
        Hide=Duck?Temper.FRandRange(1.2f,2.1f)*(bRaidAlert?.78f:1.f):0.f;
        const float Pause=bWarehouse?Temperament.Pause()+Temper.FRandRange(-.21f,.24f):Temper.FRandRange(.78f,1.55f);
        Cooldown=(Duck?FMath::Max(Hide+.35f,Pause):Pause)*(bRaidAlert?.86f:1.f);
        Decision=0;
    }
    else Cooldown=bWarehouse?Temper.FRandRange(.36f,.54f):.36f;
    ForceNetUpdate();
}

void ADockGuard::Tick(float Dt)
{
    if (Dt<=0) return;
    if (auto* Dock=GetWorld()->GetGameState<ADock04State>(); Dock && (!Dock->bSceneStarted || Dock->Outcome))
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
    if (HasAuthority())
    {
        const FVector Before=GetActorLocation();
        Super::Tick(Dt);
        if (Stance.Grounded) Pace=(GetActorLocation()-Before)/Dt;
        // Replicate the injured pose, never run cover planning on a client.
        ShelterPose=Hide>0?2:bAtCover?1:0;
        LimbPose=FVector(Function.LeftLeg,Function.RightLeg,0);
        InjuryPose=FVector(Stance.Knee,Stance.Lower,Stance.Grounded?1.:0.);
        InjuryStroke=Stance.Grounded?FVector(Stance.Roll,Stance.StrokeWeight,FMath::Fmod(Stance.Cycle,2.f)):
            FVector(Stance.DragWeight,Stance.DragPhase,0);
    }
    else
    {
        Function.Hand=InjuryHand;
        Function.LeftLeg=LimbPose.X;
        Function.RightLeg=LimbPose.Y;
        Stance.Knee=int32(InjuryPose.X);
        if (Stance.Knee) Stance.Side=Stance.Knee;
        Stance.Lower=InjuryPose.Y;
        Stance.Grounded=InjuryPose.Z>0;
        if (Stance.Grounded)
        {
            Stance.Roll=InjuryStroke.X;
            Stance.FloorBlend=FMath::Min(1.f,Stance.FloorBlend+Dt*2);
            Stance.StrokeWeight=InjuryStroke.Y;
            Stance.Cycle=InjuryStroke.Z;
            Stance.DragWeight=0;
        }
        else
        {
            Stance.DragWeight=InjuryStroke.X;
            Stance.DragPhase=InjuryStroke.Y;
        }
    }
    if (!HasAuthority() && Motion.Time>=0)
    {
        SinceImpact+=Dt;
        Motion.Sway.Advance(Dt);
        Motion.Time+=Dt;
        if (Motion.Time>=1.85f && SinceImpact>=1.65f) Motion.Time=-1;
    }
    RunVelocity=Pace;
    Moving=bDragging || !Pace.IsNearlyZero();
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
    if (Stance.Grounded)
    {
        const FVector Wrist=Body->GetSocketLocation(Function.Hand>0?TEXT("hand_l"):TEXT("hand_r"));
        PistolAim.Pitch=FMath::Clamp((Focus-Wrist).Rotation().Pitch,-30.,50.)*Ready;
        if (!HasAuthority()) Stance.Peek=Ready;
    }
    else
    {
        if (Alerted()) PistolAim.Pitch=FMath::Clamp((Focus-GetActorLocation()-Eyes).Rotation().Pitch,-40.,40.);
        PistolAim.Pitch-=32*(1-Ready);
    }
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
