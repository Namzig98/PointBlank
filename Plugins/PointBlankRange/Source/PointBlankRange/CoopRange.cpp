#include "CoopRange.h"
#include "SceneFinish.h"
#include "CombatLab.h"
#include "Components/ChildActorComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "PointBlankRange.h"
#include "CoopMovement.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"

namespace
{
    FCaliberBallisticsData OperatorProfile(const UWorld* World, uint8 Slot)
    {
        auto Profile=*UCombatCalibers::Resolve(nullptr,Slot);
        Profile.Rotation.Pitch*=CombatLab::Gain(World,CombatLab::Lift,Slot);
        Profile.Rotation.Yaw*=CombatLab::Gain(World,CombatLab::Drift,Slot);
        Profile.Frequency*=CombatLab::Gain(World,CombatLab::Return,Slot);
        Profile.CameraFraction*=CombatLab::Gain(World,CombatLab::Camera,Slot);
        return Profile;
    }

    constexpr int32 CrewSize = 4;
    const FVector TargetCenter(450.76, -216.36, 132);
}

ACoopRangeRig::ACoopRangeRig()
{
    bReplicates = false;
    SetReplicateMovement(false);
    AutoPossessAI = EAutoPossessAI::Disabled;
    PrimaryActorTick.bCanEverTick = false;
    SetActorEnableCollision(false);
    SetCanBeDamaged(false);
    PlayerBody->SetOnlyOwnerSee(false);
    Arms->SetOnlyOwnerSee(false);
}

void ACoopRangeRig::BeginPlay()
{
    // Skip the solo level, targets, inputs and game loop entirely.
    APawn::BeginPlay();
    TargetMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    SetupHands();
    SetupBodyClips();
}

ACoopRangeMode::ACoopRangeMode()
{
    DefaultPawnClass = ACoopOperator::StaticClass();
    GameStateClass = ACoopRangeState::StaticClass();
    HUDClass = ACoopRangeHUD::StaticClass();
}

void ACoopRangeMode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    Super::InitGame(MapName, Options, Error);
    GameSession->MaxPlayers = CrewSize;
    for (int32 Slot = 0; Slot < CrewSize; ++Slot)
    {
        const FVector Start(-130, -225 + 150 * Slot, 94);
        if (auto* Spot = GetWorld()->SpawnActor<APlayerStart>(Start, FRotator::ZeroRotator))
            Spot->PlayerStartTag = TEXT("Crew");
    }
}

void ACoopRangeMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& Error)
{
    Super::PreLogin(Options, Address, UniqueId, Error);
    if (Error.IsEmpty() && GetNumPlayers() >= CrewSize)
        Error = TEXT("PointBlank crew full");
}

AActor* ACoopRangeMode::ChoosePlayerStart_Implementation(AController* Player)
{
    for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
    {
        if (It->PlayerStartTag != TEXT("Crew")) continue;
        bool bFree = true;
        for (TActorIterator<ACoopOperator> Op(GetWorld()); Op; ++Op)
            if (FVector::Dist2D(Op->GetActorLocation(), It->GetActorLocation()) < 90)
                bFree = false;
        if (bFree) return *It;
    }
    return Super::ChoosePlayerStart_Implementation(Player);
}

void ACoopRangeState::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority()) bDemo = GetWorld()->URL.HasOption(TEXT("CoopDemo"));
    SetActorHiddenInGame(false);
    bBench = FParse::Param(FCommandLine::Get(), TEXT("CoopBench"));
    ARangeShooter::BuildRoom(this, bBench ? 10 : 7);
    if (!bBench) BuildTargets(1);
    UE_LOG(LogTemp, Display, TEXT("PB07 room ready, %s"), bBench ? TEXT("benchmark") : TEXT("one target"));
}

void ACoopRangeState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACoopRangeState, Hits);
    DOREPLIFETIME(ACoopRangeState, bDemo);
}

ACoopOperator::ACoopOperator(const FObjectInitializer& Init)
    : Super(Init.SetDefaultSubobjectClass<UCoopMovement>(ACharacter::CharacterMovementComponentName))
{
    for (int32 I=0; I<UE_ARRAY_COUNT(Magazines); ++I) Magazines[I] = RangeWeapons::Slots[I].Capacity;
    Eyes = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(RootComponent);
    Eyes->SetRelativeLocation(FVector(0,0,74));
    Eyes->bUsePawnControlRotation = true;
    Eyes->SetFieldOfView(84);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-88), FRotator(0,-90,0));
    GetMesh()->SetOwnerNoSee(true);
    auto* Move = GetCharacterMovement();
    Move->GetNavAgentPropertiesRef().bCanCrouch = true;
    Move->SetCrouchedHalfHeight(64);
    Move->MaxWalkSpeed = 285;
    Move->MaxWalkSpeedCrouched = 285 * .49f;
    Move->MaxAcceleration = 1660;
    Move->BrakingDecelerationWalking = 1510;
    Move->bUseSeparateBrakingFriction = true;
    Move->BrakingFriction = 0;
    // Keep the empty Character mesh as the network smoothing anchor.
    Presentation = CreateDefaultSubobject<UChildActorComponent>(TEXT("Presentation"));
    Presentation->SetupAttachment(GetMesh());
    Presentation->SetAbsolute(false, true, false);
    Presentation->SetRelativeLocation(FVector(0,0,163));
    ShotAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ShotAudio"));
    ShotAudio->SetupAttachment(RootComponent);
    ShotAudio->bAutoActivate = false;
    ShotAudio->SetVolumeMultiplier(.35f);
}

void ACoopOperator::BeginPlay()
{
    Super::BeginPlay();
    Lane = GetActorLocation().Y;
    if (GetNetMode() != NM_DedicatedServer)
    {
        Presentation->SetChildActorClass(ACoopRangeRig::StaticClass());
        Rig = CastChecked<ACoopRangeRig>(Presentation->GetChildActor());
        ShotAudio->AttachToComponent(Rig->Weapon, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        ShotAudio->SetSound(LoadObject<USoundBase>(nullptr, TEXT("/Game/XRFramework/Audio/Fire01.Fire01")));
    }
    FParse::Value(FCommandLine::Get(), TEXT("CoopRounds="), TotalRounds);
    TotalRounds = FMath::Clamp(TotalRounds, 1, 720);
    bCheck = FParse::Param(FCommandLine::Get(), TEXT("CoopCheck"));
}


void ACoopOperator::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACoopOperator, bAimView, COND_SimulatedOnly);
    DOREPLIFETIME(ACoopOperator, Life);
    DOREPLIFETIME(ACoopOperator, RescueEnd);
    DOREPLIFETIME(ACoopOperator, Condition);
    DOREPLIFETIME(ACoopOperator, WeaponSlot);
    DOREPLIFETIME(ACoopOperator, Shots);
    DOREPLIFETIME(ACoopOperator, ConfirmedHits);
    DOREPLIFETIME(ACoopOperator, Reloads);
    DOREPLIFETIME(ACoopOperator, Issued);
    DOREPLIFETIME(ACoopOperator, Reserve);
    DOREPLIFETIME(ACoopOperator, Magazines);
    DOREPLIFETIME(ACoopOperator, LastShotSlot);
    DOREPLIFETIME(ACoopOperator, SprayStep);
    DOREPLIFETIME(ACoopOperator, bReloading);
}

FVector ACoopOperator::EyePosition() const
{
    return GetActorLocation() + FVector(0,0,163 - 48 * Low - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ACoopOperator::OnStartCrouch(float Adjust, float ScaledAdjust)
{
    Super::OnStartCrouch(Adjust, ScaledAdjust);
    if (Eyes) Eyes->SetWorldLocation(EyePosition());
}

void ACoopOperator::OnEndCrouch(float Adjust, float ScaledAdjust)
{
    Super::OnEndCrouch(Adjust, ScaledAdjust);
    if (Eyes) Eyes->SetWorldLocation(EyePosition());
}

void ACoopOperator::PlayInteraction(FVector Target,EOperatorGesture Action)
{
    if (HasAuthority() && !Life && !bReloading && !Target.ContainsNaN())
        ShowInteraction(Target,uint8(Action));
}

void ACoopOperator::ShowInteraction_Implementation(FVector_NetQuantize Target,uint8 Action)
{
    if (!Rig || Life || bReloading || bAimView || Action>uint8(EOperatorGesture::Push)) return;
    auto& Pose=Rig->Gesture;
    // A single transfer can stow several items. Do not reset a moving wrist.
    if (Pose.Age<Pose.Release+.25) return;
    Pose.Action=EOperatorGesture(Action);
    Pose.Target=Target;
    Pose.Age=0.;
    Pose.Slot=WeaponSlot;
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("NightCheck")))
        UE_LOG(LogTemp,Display,TEXT("NS14 interaction kind=%d local=%d"),int(Action),IsLocallyControlled());
#endif
    Pose.Release=Pose.Action==EOperatorGesture::Mount?.52:Pose.Action==EOperatorGesture::Pull?.45:
        Pose.Action==EOperatorGesture::Push?.43:.34;
}

void ACoopOperator::HoldInteraction(FVector Target,EOperatorGesture Action)
{
    if (!Rig || Life || bReloading || bAimView || Rig->SinceShot<.12f || Target.ContainsNaN()) return;
    auto& Pose=Rig->Gesture;
    // A remote observer may have missed the transient start cue. Reuse the
    // same approach. Releasing just lets Advance finish the normal recovery.
    if (Pose.Age>=1.) ShowInteraction_Implementation(Target,uint8(Action));
    if (Pose.Action!=Action || Pose.Slot!=WeaponSlot || Pose.Age>Pose.Release) return;
    Pose.Target=Target;
    Pose.Age=FMath::Min(Pose.Age,Pose.Release-.09);
}

void ACoopOperator::UpdatePresentation(float Dt)
{
    Low = FMath::FInterpConstantTo(Low, (Life || bIsCrouched) ? 1.f : 0.f, Dt, 2.2f);
    Eyes->SetWorldLocation(EyePosition());
    const auto* Move = CastChecked<UCoopMovement>(GetCharacterMovement());
    if (GetLocalRole() != ROLE_SimulatedProxy) bAimView = !Life && Move->bAim;

    PeakSpeed = FMath::Max(PeakSpeed, float(GetVelocity().Size2D()));
    if (!Rig || Dt <= 0) return;
    auto* Viewer = GetWorld()->GetFirstPlayerController();
    const bool External = !Viewer || Viewer->GetViewTarget() != this;
    if (External!=Rig->Inspection.Active && SceneFinish::Active())
    {
        // The owner has a near-camera arm rig and collapsed neck joints.
        // Only the actual assembled teammate casts a full body silhouette.
        Rig->PlayerBody->SetCastShadow(External);
        Rig->Weapon->SetCastShadow(External);
        Rig->Slide->SetCastShadow(External);
        Rig->Magazine->SetCastShadow(External);
    }
    if (!External) Rig->EndInspection();
    Rig->Inspection.Active = External;
    // Spectating a teammate must never rotate the spectator's own body.
    Rig->Aim = (GetController() ? GetControlRotation() : GetBaseAimRotation()).GetNormalized();
    Rig->View->SetWorldRotation(Rig->Aim + Spring.Camera());
    if (Rig->Caliber != WeaponSlot) bViewReload = false;
    Rig->Select(WeaponSlot);
    Rig->Zoom = bAimView && !bReloading;
    Rig->SinceShot += Dt;
    auto& Motion = Rig->Locomotion;
    const FVector Previous = Motion.Velocity;
    Motion.Depth = 48 * Low;
    Motion.Velocity = GetVelocity();
    Motion.Velocity.Z = 0;
    Motion.Present(Previous, Motion.Velocity.Size2D()*Dt, Rig->Aim.Yaw, bAimView, Dt);
    HitTime = FMath::Max(0.f, HitTime - Dt);
    if (SeenHits != ConfirmedHits)
    {
        SeenHits = ConfirmedHits;
        HitTime = .18f;
    }
    if (bReloading && !bViewReload)
    {
        ++SeenReloads;
        Rig->StartReload(true);
    }
    if (!bReloading && bViewReload) Rig->ReloadAge = -1;
    bViewReload = bReloading;
    if (!HasAuthority() && Shots != SeenShots)
    {
        if (PredictedShot != Shots) PlayShot(Shots, LastShotSlot, SprayStep);
        else if (Spring.Spray.Current() != SprayStep)
            Spring.Spray.Begin(SprayStep, OperatorProfile(GetWorld(), LastShotSlot));
        PredictedShot = 0;
    }
    SeenShots = Shots;
    Rig->Gesture.Advance(Dt,Life || bAimView || bReloading || WeaponSlot!=Rig->Gesture.Slot || Rig->SinceShot<.10f);
    Rig->Recoil->WeaponOffset = Spring.Weapon();
    Rig->UpdatePlayerBody(Dt);
    if (!External) Rig->View->SetWorldLocation(EyePosition());
    Rig->PoseWeapon(Dt);
    Eyes->SetFieldOfView(Rig->View->FieldOfView);
    if (External) Rig->PresentCharacter();
}

void ACoopOperator::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    OutResult.Location = EyePosition();
    if (!IsLocallyControlled()) OutResult.Rotation = GetBaseAimRotation();
    OutResult.Rotation += Spring.Camera();
    if (Rig && !Rig->Inspection.Active)
        Rig->View->SetWorldLocationAndRotation(OutResult.Location, OutResult.Rotation);
}

bool ACoopOperator::CanOperate() const
{
    const auto* State=GetWorld()->GetGameState<ACoopRangeState>();
    return !Life && (!State || State->OperatorAccess(*this)==EOperatorAccess::Active);
}

void ACoopOperator::ApplyLife()
{
    auto* Move=CastChecked<UCoopMovement>(GetCharacterMovement());
    if (Life)
    {
        bTriggerHeld=bLocalHeld=bAimView=bReloading=false;
        Move->bAim=Move->bJog=false;
        PredictedShot=0;
        GetWorldTimerManager().ClearTimer(ReloadTimer);
        Move->StopMovementImmediately();
        // Finish falling after a hit on a ledge. Tick locks movement on landing.
        if (!Move->IsFalling() || Life==2) Move->DisableMovement();
        if (Life==2)
        {
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if (Rig) Rig->SetActorHiddenInGame(true);
        }
    }
    else
    {
        Move->SetMovementMode(MOVE_Walking);
        if (auto* PC=Cast<APlayerController>(GetController()); PC && PC->IsLocalController())
            PC->SetViewTarget(this);
    }
}

void ACoopOperator::SupplyEmptyReserve(int32 Rounds)
{
    if (!HasAuthority() || !Issued || ReserveRounds() || Rounds<=0) return;
    Reserve[WeaponSlot]=Rounds;
    ForceNetUpdate();
}

#if !UE_BUILD_SHIPPING
void ACoopOperator::DebugRestock(int32 Gear)
{
    if (!HasAuthority()) return;
    const uint8 PreviousSlot=WeaponSlot;
    GetWorldTimerManager().ClearTimer(ReloadTimer);
    bReloading=false;
    IssueGear(Gear);
    SelectWeapon(PreviousSlot);
}

void ACoopOperator::DebugGrantWeapon(uint8 Slot)
{
    if (!HasAuthority() || Slot>=UE_ARRAY_COUNT(Magazines) || (Issued&(1<<Slot))) return;
    Issued|=1<<Slot;
    Magazines[Slot]=RangeWeapons::Slots[Slot].Capacity;
    Reserve[Slot]=Magazines[Slot]*5;
    ForceNetUpdate();
}
#endif

void ACoopOperator::IssueGear(int32 Gear)
{
    Issued=Gear;
    WeaponSlot=(Gear&4)?2:(Gear&2)?1:0;
    for (int I=0;I<3;++I)
    {
        Magazines[I]=(Gear&(1<<I))?RangeWeapons::Slots[I].Capacity:0;
        Reserve[I]=Magazines[I]*((Gear&8)?5:2);
    }
    ForceNetUpdate();
}

void ACoopOperator::ServerEquip_Implementation(uint8 Slot)
{
    if (!CanOperate() || Slot >= UE_ARRAY_COUNT(Magazines) || Slot == WeaponSlot) return;
    if (Issued && !(Issued&(1<<Slot))) return;
    GetWorldTimerManager().ClearTimer(ReloadTimer);
    bReloading = false;
    WeaponSlot = Slot;
    ForceNetUpdate();
}

void ACoopOperator::CycleView(APlayerController* PC)
{
    const auto* State=GetWorld()->GetGameState<ACoopRangeState>();
    if (Life!=2 && (!State || !State->AllowsLiveSpectating())) return;
    TArray<ACoopOperator*> Crew;
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
        if (It->GetPlayerState() && !It->Life) Crew.Add(*It);
    if (!Crew.Num()) return;
    Crew.Sort([](const ACoopOperator& A, const ACoopOperator& B) {
        return A.GetPlayerState()->GetPlayerId() < B.GetPlayerState()->GetPlayerId();
    });
    const int32 Index = Crew.IndexOfByKey(Cast<ACoopOperator>(PC->GetViewTarget()));
    PC->SetViewTarget(Crew[(Index + 1) % Crew.Num()]);
}

// Barrier per round. A client only acknowledges after taking its complete snapshot.
void ACoopOperator::ServerReady_Implementation(int32 Completed)
{
    if (!bCheck || Completed != ReadyRound + 1 || Completed >= TotalRounds) return;
    ReadyRound = Completed;
    TArray<ACoopOperator*> Crew;
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (!It->GetPlayerState() || It->ReadyRound != Completed) return;
        Crew.Add(*It);
    }
    if (Crew.Num() != CrewSize) return;
    if (auto* State = GetWorld()->GetGameState<ACoopRangeState>(); State && State->bBench)
    {
        State->bCrewReady = true;
        return;
    }
    // Only the single-PC drill shares a counter. Start all four input scripts
    // together so the listen host does not get a head start on a falling body.
    static const bool SharedClock=FParse::Param(FCommandLine::Get(),TEXT("CoopLocalClock"));
    const double Start=SharedClock ? FPlatformTime::ToSeconds64(FPlatformTime::Cycles64()) + .5 : 0.;
    for (auto* Member : Crew) Member->ClientStartRound(Completed + 1, Start);
}

void ACoopOperator::ClientStartRound_Implementation(int32 Number, double LocalStart)
{
    Round = Number;
    PeakSpeed = 0;
    // Never fast-forward a late client. Movement, triggers, hit traces and
    // reloads still follow the ordinary paths, including transmission delay.
    CheckTime = LocalStart > 0
        ? float(FMath::Clamp(FPlatformTime::ToSeconds64(FPlatformTime::Cycles64()) - LocalStart, -.5, 0.))
        : 0.f;
    bWaiting = bFired = bRequestedReload = false;
}

void ACoopOperator::ServerReload_Implementation()
{
    if ((Issued && !Reserve[WeaponSlot]) || !CanOperate() || bReloading || Ammo() == Spec().Capacity) return;
    bReloading = true;
    GetWorldTimerManager().SetTimer(ReloadTimer, this, &ACoopOperator::FinishReload, Spec().ReloadSeconds, false);
    ForceNetUpdate();
}

void ACoopOperator::FinishReload()
{
    if (!CanOperate()) { bReloading=false; return; }
    const int Need=Spec().Capacity-Ammo();
    const int Fill=Issued?FMath::Min(Need,Reserve[WeaponSlot]):Need;
    Magazines[WeaponSlot]+=Fill;
    if (Issued) Reserve[WeaponSlot]-=Fill;
    ++Reloads;
    bReloading = false;
    ForceNetUpdate();
}

void ACoopOperator::RunDrill(float Dt, APlayerController* PC, ACoopRangeState* State)
{
    if (State->PlayerArray.Num() != CrewSize || bWaiting) return;
    if (!Round)
    {
        if (bCheck)
        {
            if (!GetPlayerState()) return;
            bWaiting = true;
            ServerReady(0);
            return;
        }
        Round = 1;
        // In the studio drill show all three carries across the crew.
        ServerEquip(GetPlayerState() ? GetPlayerState()->GetPlayerId() % 3 : 0);
    }
    // Background PIE can tick at 3 Hz while Chaos advances much shorter steps.
    CheckTime += FMath::Min(Dt, .05f);
    if (CheckTime < 0) return;
    const float Goal = Round % 2 ? 20.f : -130.f;
    auto* Move = CastChecked<UCoopMovement>(GetCharacterMovement());
    Move->bJog = Round % 3 == 1;
    Move->bAim = Round % 3 == 0;
    const bool CrouchRound = Round % 3 == 2;
    if (CrouchRound != Move->bWantsToCrouch)
    {
        if (CrouchRound) Crouch();
        else UnCrouch();
    }
    if (CheckTime >= .15f && CheckTime < 2.1f)
    {
        // Offset every aimed pass to exercise the diagonal blend without crossing lanes.
        const float SideGoal = Lane + (Move->bAim ? 38.f : 0.f);
        const FVector ToGoal(Goal - GetActorLocation().X, SideGoal - GetActorLocation().Y, 0);
        if (ToGoal.Size2D() > 7)
            AddMovementInput(ToGoal.GetSafeNormal2D(), FMath::Min(1., ToGoal.Size2D() / (CrouchRound ? 30. : 65.)));
    }
    // Spread the volley over the torso without changing player-controlled aim.
    const FVector AimPoint = TargetCenter + FVector(0, 0, FMath::Clamp(Lane / 16., -14., 14.));
    PC->SetControlRotation((AimPoint - EyePosition()).Rotation());
    if (!bFired && CheckTime >= 2.3f)
    {
        bFired = true;
        SetTrigger(true);
        SetTrigger(false);
    }
    if (Round % 3 == 0 && !bRequestedReload && CheckTime >= 2.8f)
    {
        bRequestedReload = true;
        ServerReload();
        if (bCheck) { SetTrigger(true); SetTrigger(false); }
    }
    // Give retransmissions time to settle on the high-loss stress profile.
    static const bool bStress = FParse::Param(FCommandLine::Get(), TEXT("CoopStress"));
    const float Interval = bCheck && bStress ? 7.f : 5.5f;
    if (CheckTime < Interval) return;
    if (!bCheck)
    {
        ++Round;
        CheckTime = 0;
        bFired = bRequestedReload = false;
        return;
    }

    for (TActorIterator<ACoopOperator> Op(GetWorld()); Op; ++Op)
        UE_LOG(LogTemp, Display, TEXT("PB07 round=%d id=%d local=%d pos=%s hits=%d shots=%d ammo=%d reloads=%d busy=%d seen=%d crouch=%d eye=%.1f peak=%.1f aim=%d fov=%.1f confirmed=%d shown=%d rig=%d"),
            Round, Op->GetPlayerState() ? Op->GetPlayerState()->GetPlayerId() : -1,
            Op->IsLocallyControlled(), *Op->GetActorLocation().ToString(), State->Hits,
            Op->Shots, Op->Ammo(), Op->Reloads, Op->bReloading, Op->SeenReloads, Op->bIsCrouched,
            Op->EyePosition().Z - Op->GetActorLocation().Z + Op->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Op->PeakSpeed, Op->bAimView, Op->Eyes->FieldOfView,
            Op->ConfirmedHits, Op->SeenShots, int32(Op->Rig && Op->Rig->Weapon->GetStaticMesh() &&
                Op->Rig->PlayerBody->GetSkinnedAsset() && Op->Rig->Arms->GetSkinnedAsset() &&
                Op->Rig->BodyClips[0] && Op->ShotAudio->GetSound() && Op->Rig->Gait.Ready));
    bWaiting = true;
    if (Round < TotalRounds) ServerReady(Round);
    else
    {
        State->Report();
        int32 Targets = 0;
        for (TActorIterator<ACoopRangeState> It(GetWorld()); It; ++It)
            Targets += It->GetComponentsByTag(UPoseableMeshComponent::StaticClass(), TEXT("PB07Dummy")).Num();
        for (TActorIterator<ARangeDummy> It(GetWorld()); It; ++It) ++Targets;
        UE_LOG(LogTemp, Display, TEXT("PB07 complete rounds=%d targets=%d"), Round, Targets);
    }
}

// Real client drives the same input edges as mouse/keyboard. Inspect the
// replicated magazines on both ends, including an interrupted reload.
void ACoopOperator::CheckWeapons(float Dt, APlayerController* PC)
{
    ACoopOperator* Shooter = this;
    if (HasAuthority())
    {
        Shooter = nullptr;
        for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
            if (*It != this && It->GetPlayerState()) Shooter = *It;
        if (!Shooter)
        {
            if (CheckTime>20) PC->ConsoleCommand(TEXT("quit"));
            return;
        }
    }
    CheckTime += Dt;
    const float T = CheckTime;
    auto Cross = [&](float At){ return T>=At && T-Dt<At; };
    if (!HasAuthority())
    {
        PC->SetControlRotation(FRotator(0,0,0));
        CastChecked<UCoopMovement>(GetCharacterMovement())->bAim = T>6.1f && T<10.f;
        if (Cross(.4f)) ServerReload();
        if (Cross(.8f)) SetTrigger(true);
        if (Cross(1.5f)) SetTrigger(false);
        for (int32 I=0; I<14; ++I)
            if (Cross(1.7f+I*.13f)) { SetTrigger(true); SetTrigger(false); }
        if (Cross(3.7f)) { SetTrigger(true); SetTrigger(false); }
        if (Cross(4.f)) ServerReload();
        if (Cross(4.5f)) { SetTrigger(true); SetTrigger(false); }
        if (Cross(6.f)) ServerEquip(1);
        if (Cross(6.4f)) SetTrigger(true);
        if (Cross(10.5f)) SetTrigger(false);
        if (Cross(10.7f)) ServerReload();
        if (Cross(11.f)) ServerEquip(2);
        if (Cross(11.4f)) SetTrigger(true);
        if (Cross(12.1f)) SetTrigger(false);
        for (int32 I=0; I<29; ++I)
            if (Cross(12.3f+I*.21f)) { SetTrigger(true); SetTrigger(false); }
        if (Cross(19.4f)) ServerReload();
        if (Cross(21.7f)) ServerEquip(1);
        // Leave a stable observation window on each side of the switch.
        if (Cross(22.9f)) ServerReload();
    }
    else PC->SetControlRotation((Shooter->EyePosition()-EyePosition()).Rotation());
    if (FParse::Param(FCommandLine::Get(), TEXT("CoopWeaponImages")))
        for (int32 N : {9, 31, 48, 72, 91, 124, 165, 183, 218, 234})
            if (Cross(N*.1f)) FScreenshotRequest::RequestScreenshot(
                FString::Printf(TEXT("CrewGun%s%d.png"), HasAuthority()?TEXT("Host"):TEXT("Client"), N), true, false);

    auto Verify = [&](float At, int32 Slot, int32 Count, int32 Rounds, bool Busy)
    {
        if (!Cross(At)) return;
        UE_LOG(LogTemp,Display,TEXT("PB07 weapon t=%.2f slot=%d shots=%d ammo=%d busy=%d reloads=%d"),
            T,Shooter->WeaponSlot,Shooter->Shots,Shooter->Ammo(),Shooter->bReloading,Shooter->Reloads);
        ensureAlways(Shooter->WeaponSlot==Slot && Shooter->Shots==Count && Shooter->Ammo()==Rounds && Shooter->bReloading==Busy);
    };
    Verify(1.4f,0,1,14,false);
    Verify(3.9f,0,15,0,false);
    Verify(5.3f,0,15,0,true);
    Verify(5.9f,0,15,15,false);
    Verify(10.4f,1,45,0,false);
    Verify(11.95f,2,46,29,false); // Holding through multiple cooldowns fires once.
    Verify(19.f,2,75,0,false);
    Verify(21.f,2,75,0,true);
    Verify(21.6f,2,75,30,false);
    Verify(22.3f,1,75,0,false);
    Verify(24.5f,1,75,0,true);
    Verify(25.4f,1,75,30,false);
    if (Cross(7.6f) || Cross(13.f))
    {
        const double Kick = Shooter->Spring.Camera().Pitch;
        UE_LOG(LogTemp,Display,TEXT("PB07 firing slot=%d rounds=%d pitch=%.3f"),Shooter->WeaponSlot,Shooter->Ammo(),Kick);
        ensureAlways(Kick>0. && Shooter->Ammo()>0 && Shooter->Ammo()<30);
    }
    if (Cross(25.5f))
    {
        ensureAlways(Shooter->Reloads==3 && Shooter->SeenShots==75 && Shooter->Spring.Camera().IsNearlyZero());
        UE_LOG(LogTemp,Display,TEXT("PB07 weapons complete"));
    }
    if (!bCheck && T>(HasAuthority()?29.f:27.f)) PC->ConsoleCommand(TEXT("quit"));
}

void ACoopOperator::Tick(float Dt)
{
    Super::Tick(Dt);
    Spring.Advance(Dt);
    if (Life && GetCharacterMovement()->IsMovingOnGround()) GetCharacterMovement()->DisableMovement();
    if (HasAuthority() && bTriggerHeld && Spec().bAutomatic && Ammo() && !bReloading
        && GetWorld()->GetTimeSeconds() > NextShot)
        Fire();
    UpdatePresentation(Dt);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;
    auto* State = GetWorld()->GetGameState<ACoopRangeState>();
    if (!State) return;
    if (State->CapturesOperatorInput(*PC))
    {
        auto* Movement=CastChecked<UCoopMovement>(GetCharacterMovement());
        Movement->bJog=Movement->bAim=false;
        SetTrigger(false);
        return;
    }
    if (State->OperatorAccess(*this)==EOperatorAccess::WalkOnly)
    {
        float X,Y;
        PC->GetInputMouseDelta(X,Y);
        PC->AddYawInput(X);
        PC->AddPitchInput(-Y);
        AddMovementInput(GetActorForwardVector(),PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S));
        AddMovementInput(GetActorRightVector(),PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A));
        return;
    }
    if (!CanOperate())
    {
        auto* Target=Cast<ACoopOperator>(PC->GetViewTarget());
        if (Life==2 && (!Target || Target->Life || PC->WasInputKeyJustPressed(EKeys::Tab))) CycleView(PC);
        return;
    }
    // Two-player inspection through normal authority traces. Aim at the
    // current sockets, including when a fall has moved them off the mark.
    if (FParse::Param(FCommandLine::Get(), TEXT("CoopReactionCheck")))
    {
        if (State->PlayerArray.Num()<2)
        {
            if (CheckTime>9) PC->ConsoleCommand(TEXT("quit"));
            return;
        }
        USkinnedMeshComponent* Target = nullptr;
        if (HasAuthority())
        {
            for (TActorIterator<ARangeDummy> It(GetWorld()); It; ++It)
                if (IsValid(*It)) Target = It->Body;
        }
        else
        {
            for (auto* Part : State->GetComponentsByTag(UPoseableMeshComponent::StaticClass(), TEXT("PB07Dummy")))
                Target = Cast<UPoseableMeshComponent>(Part);
        }
        if (!Target || !Target->IsVisible()) return;
        CheckTime += Dt;
        const float T = CheckTime;
        auto Cross = [&](float At){ return T>=At && T-Dt<At; };
        auto At = [&](FName Bone){ return Target->GetSocketLocation(Bone); };
        const FVector Hip = At("pelvis");
        PC->SetControlRotation((Hip+FVector(0,0,-42)-EyePosition()).Rotation());
        CastChecked<UCoopMovement>(GetCharacterMovement())->bAim = true;
        if (HasAuthority())
        {
            auto Shoot = [&](FVector Point)
            {
                PC->SetControlRotation((Point-EyePosition()).Rotation()-Spring.Camera());
                SetTrigger(true);
                SetTrigger(false);
            };
            if (Cross(1.f)) Shoot((At("lowerarm_l")+At("hand_l"))*.5);
            if (Cross(1.38f)) Shoot(At("head")+FVector(0,0,7));
            if (Cross(1.55f)) Shoot(At("spine_03"));
            if (Cross(5.1f)) ServerEquip(1);
            if (Cross(5.8f)) Shoot((At("calf_r")+At("foot_r"))*.5);
            if (Cross(5.95f)) ServerEquip(2);
            if (Cross(6.1f) || Cross(6.28f) || Cross(6.46f)) Shoot(At("spine_03"));
        }
        for (int N : {8,12,15,17,21,25,31,51,60,63,66,72,78,82})
        {
            if (!Cross(.1f*N)) continue;
            UE_LOG(LogTemp,Display,TEXT("PB07 inspect %d hits=%d falls=%d hip=%s"),N,State->Hits,State->Drops,*Hip.ToCompactString());
            if (N==12 && HasAuthority()) ensureAlways(State->Hits==1 && State->Drops==0 && Hip.Z>50);
            if (N==51) ensureAlways(State->Drops==1 && Hip.Z>65);
            if (N==82) ensureAlways(State->Drops==2 && Hip.Z<50);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("CrewReaction%s%d.png"),
                HasAuthority()?TEXT("Host"):TEXT("Client"),N),true,false);
        }
        if (T>(HasAuthority()?14.f:10.5f)) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("CoopWeaponCheck")))
    {
        CheckWeapons(Dt, PC);
        return;
    }
    // Two-process visual check. Use the normal network camera and inputs,
    // so the observer sees an actual remote pawn rather than a posed copy.
    if (FParse::Param(FCommandLine::Get(), TEXT("CoopHeadCheck")))
    {
        ACoopOperator* Other = nullptr;
        for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
            if (*It != this && It->GetPlayerState()) Other = *It;
        if (!Other || !GetPlayerState())
        {
            if (CheckTime > 11.6f) PC->ConsoleCommand(TEXT("quit"));
            return;
        }
        CheckTime += Dt;
        const float T = CheckTime;
        auto Cross = [&](float At) { return T >= At && T-Dt < At; };
        FRotator Look = (Other->EyePosition()-EyePosition()).Rotation();
        if (HasAuthority())
        {
            if (Cross(1.6f)) ServerEquip(1);
            if (Cross(5.5f)) ServerEquip(2);
            CastChecked<UCoopMovement>(GetCharacterMovement())->bAim = T>2.f && T<6.7f;
            if (T>1.6f && T<3.6f) Look.Yaw += 85.;
            if (T>3.6f && T<4.55f) Look.Pitch = -40.;
            if (T>4.55f && T<5.4f) Look.Pitch = 40.;
            if (Cross(5.5f)) Crouch();
            if (Cross(6.8f)) UnCrouch();
            if (T>5.6f && T<6.2f) AddMovementInput(FVector::ForwardVector);
            if (Cross(7.1f)) { SetTrigger(true); SetTrigger(false); }
            if (Cross(7.45f)) ServerReload();
            if (T>8.7f && T<9.8f) Look = FRotator::ZeroRotator;
            CastChecked<UCoopMovement>(GetCharacterMovement())->bJog = T>9.f && T<9.7f;
            if (T>9.f && T<9.7f) AddMovementInput(FVector::ForwardVector);
        }
        PC->SetControlRotation(Look);
        if (Cross(10.f)) CycleView(PC);
        if (Cross(11.f)) PC->SetViewTarget(this);
        for (int N : {12,28,42,51,60,65,80,95,106,116})
        {
            if (!Cross(.1f*N)) continue;
            const auto* BodyRig = Other->Rig.Get();
            ensureAlways(BodyRig && BodyRig->Inspection.Active == (N != 106));
            if (BodyRig && N != 106)
            {
                ensureAlways(BodyRig->OperatorHead && !BodyRig->OperatorHead->bHiddenInGame);
                ensureAlways(BodyRig->PlayerBody->GetSocketTransform("head").GetScale3D().IsNearlyZero());
                ensureAlways(BodyRig->Arms->bHiddenInGame);
                if (!HasAuthority())
                {
                    ensureAlways(BodyRig->Caliber == (N<16 ? 0 : N<55 ? 1 : 2));
                    if (N==28 || N==42 || N==51) ensureAlways(BodyRig->Sight>.95f);
                    if (N==95) ensureAlways(BodyRig->Gait.Sprint>.5);
                }
                const int32 Head = BodyRig->PlayerBody->GetBoneIndex("head");
                const FQuat Rotation = BodyRig->PlayerBody->GetSocketQuaternion("head") *
                    BodyRig->ArmBind[Head].GetRotation().Inverse();
                const double Gaze = Rotation.RotateVector(FVector::RightVector).Rotation().Pitch;
                UE_LOG(LogTemp,Display,TEXT("PB07 pose %d slot=%d sight=%.2f aim=%.2f gaze=%.2f sprint=%.2f"),
                    N,BodyRig->Caliber,BodyRig->Sight,BodyRig->Aim.Pitch,Gaze,BodyRig->Gait.Sprint);
                if (N==12 || N==28 || N==42 || N==51)
                    ensureAlways(FMath::Abs(Gaze - BodyRig->Aim.Pitch)<2.);
            }
            else if (BodyRig)
            {
                ensureAlways(!BodyRig->Arms->bHiddenInGame && BodyRig->OperatorHead && BodyRig->OperatorHead->bHiddenInGame);
            }
            ensureAlways(PC->GetViewTarget() == (N==106 ? Other : this));
            UE_LOG(LogTemp,Display,TEXT("PB07 head %d remote=%d crouch=%d reload=%d speed=%.1f"),
                N,Other->GetPlayerState()->GetPlayerId(),Other->bIsCrouched,Other->bReloading,Other->GetVelocity().Size2D());
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("CrewHead%s%d.png"),
                HasAuthority()?TEXT("Host"):TEXT("Client"), N),true,false);
        }
        // Let the observing client disconnect before closing the server.
        if (T > (HasAuthority() ? 16.f : 13.f)) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if (State->bBench)
    {
        if (!bWaiting && State->PlayerArray.Num()==CrewSize && GetPlayerState())
        {
            bWaiting = true;
            ServerReady(0);
        }
        const int32 Index = State->PendingWave();
        if (Index > LastBurst && GetPlayerState())
        {
            LastBurst = Index;
            ServerBurst(Index);
        }
        return;
    }
    if (!bCheck)
    {
        if (PC->WasInputKeyJustPressed(EKeys::Tab)) CycleView(PC);
        if (PC->WasInputKeyJustPressed(EKeys::Home) || !Cast<ACoopOperator>(PC->GetViewTarget()))
            PC->SetViewTarget(this);
    }
    if (bCheck || (State->bDemo && !HasAuthority()))
    {
        RunDrill(Dt, PC, State);
        return;
    }
    auto* Move = CastChecked<UCoopMovement>(GetCharacterMovement());
    Move->bJog = PC->GetViewTarget() == this && PC->IsInputKeyDown(EKeys::LeftShift);
    Move->bAim = PC->GetViewTarget() == this && !bReloading && PC->IsInputKeyDown(EKeys::RightMouseButton);
    if (PC->GetViewTarget() != this) { SetTrigger(false); return; }
    if (PC->WasInputKeyJustPressed(EKeys::One)) ServerEquip(0);
    if (PC->WasInputKeyJustPressed(EKeys::Two)) ServerEquip(1);
    if (PC->WasInputKeyJustPressed(EKeys::Three)) ServerEquip(2);
    if (PC->WasInputKeyJustPressed(EKeys::C) || PC->WasInputKeyJustPressed(EKeys::LeftControl))
    {
        if (Move->bWantsToCrouch) UnCrouch();
        else Crouch();
    }
    if (PC->WasInputKeyJustPressed(EKeys::R)) ServerReload();
    float X, Y;
    PC->GetInputMouseDelta(X, Y);
    PC->AddYawInput(X);
    PC->AddPitchInput(-Y);
    AddMovementInput(GetActorForwardVector(), PC->IsInputKeyDown(EKeys::W) - PC->IsInputKeyDown(EKeys::S));
    AddMovementInput(GetActorRightVector(), PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A));
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) SetTrigger(true);
    SetTrigger(PC->IsInputKeyDown(EKeys::LeftMouseButton));
}

void ACoopOperator::ServerBurst_Implementation(int32 Index)
{
    if (auto* State = GetWorld()->GetGameState<ACoopRangeState>(); State && State->AllowsBenchmark())
        State->Burst(this, Index);
}

// Only trigger edges cross the network. The server owns automatic repeats,
// per-weapon magazines and recoil on the trace, including on a dedicated host.
void ACoopOperator::SetTrigger(bool Held)
{
    if (Held == bLocalHeld) return;
    bLocalHeld = Held;
    if (Held && !HasAuthority() && Ammo() && !bReloading && !PredictedShot
        && (Spec().RepeatSeconds==0 || GetWorld()->GetTimeSeconds() >= NextShot))
    {
        PredictedShot = Shots + 1;
        PlayShot(PredictedShot, WeaponSlot, WeaponSlot == 1 ? Spring.Spray.Next() : 0);
    }
    ServerTrigger(Held);
}

void ACoopOperator::ServerTrigger_Implementation(bool Held)
{
    if (Held && !CanOperate()) return;
    if (Held == bTriggerHeld) return;
    bTriggerHeld = Held;
    if (Held && (Spec().RepeatSeconds==0 || GetWorld()->GetTimeSeconds() >= NextShot)) Fire();
}

void ACoopOperator::PlayShot(int32 Number, uint8 Slot, uint8 Step)
{
    // Carbine direction comes from the burst. Other weapons share a seeded kick.
    if (!HasAuthority()) NextShot = GetWorld()->GetTimeSeconds() + RangeWeapons::Slots[Slot].RepeatSeconds;
    if (FParse::Param(FCommandLine::Get(),TEXT("CoopWeaponCheck")))
        UE_LOG(LogTemp,Display,TEXT("PB07 kick number=%d slot=%d pitchBefore=%.4f"),Number,Slot,Spring.Camera().Pitch);
    FRandomStream Random(Number);
    const auto Profile=OperatorProfile(GetWorld(), Slot);
    Spring.Spray.Begin(Step, Profile);
    Spring.Kick(Profile, Slot == 1 ? 0.f : Random.FRandRange(-1.f,1.f));
    if (!Rig) return;
    Rig->SinceShot = 0;
    Rig->AddDischarge(Slot,Number);
    if (!bCheck)
        if (auto* State=GetWorld()->GetGameState<ACoopRangeState>())
            if (State->PlayReport(*this,Slot,Number,IsLocallyControlled())) return;
    if (!bCheck && ShotAudio->GetSound())
    {
        ShotAudio->SetPitchMultiplier(RangeWeapons::Slots[Slot].SoundPitch);
        ShotAudio->Play();
    }
}

void ACoopOperator::Fire()
{
    auto* State = GetWorld()->GetGameState<ACoopRangeState>();
    const double Now = GetWorld()->GetTimeSeconds();
    if (!State || !GetController() || !CanOperate()) return;
    if (bReloading || Ammo() <= 0)
    {
        if (bCheck) UE_LOG(LogTemp, Display, TEXT("PB07 blocked %s shooter=%d"),
            bReloading ? TEXT("reloading") : TEXT("empty"),
            GetPlayerState()->GetPlayerId());
        return;
    }
    --Magazines[WeaponSlot];
    LastShotSlot = WeaponSlot;
    SprayStep = WeaponSlot == 1 ? Spring.Spray.Next() : 0;
    PlayShot(++Shots, WeaponSlot, SprayStep);
    ForceNetUpdate();
    NextShot = Now + Spec().RepeatSeconds;
    const FVector Start = EyePosition();
    FHitResult Hit;
    GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + SightDirection() * State->ShotDistance(),
        ECC_Visibility, FCollisionQueryParams(NAME_None, false, this));
    if (FParse::Param(FCommandLine::Get(),TEXT("CoopWeaponCheck")))
    {
        const auto Direction = (Hit.TraceEnd-Hit.TraceStart).Rotation();
        ensureAlways(Direction.Equals(Spring.Camera(), .1));
        if (WeaponSlot == 1)
        {
            ensureAlways(SprayStep == 30 - Ammo());
            if (SprayStep == 1) ensureAlways(Direction.IsNearlyZero(.01));
            if (SprayStep == 14) ensureAlways(Direction.Yaw > .4);
            if (SprayStep == 24) ensureAlways(Direction.Yaw < -.4);
            if (SprayStep == 30) ensureAlways(Direction.Yaw > .1);
        }
    }
    if (State->Strike(Hit, GetPlayerState() ? GetPlayerState()->GetPlayerId() : -1, WeaponSlot))
    {
        ++ConfirmedHits;
        ++State->Hits;
        State->ForceNetUpdate();
    }
    UE_LOG(LogTemp, Display, TEXT("PB07 shot %s hits=%d shooter=%d"), Hit.GetActor() && Hit.GetActor()->IsA<ARangeDummy>() ? TEXT("SharedTarget") : *GetNameSafe(Hit.GetComponent()), State->Hits, GetPlayerState() ? GetPlayerState()->GetPlayerId() : -1);
}

void ACoopRangeHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* State = GetWorld()->GetGameState<ACoopRangeState>();
    if (!State || !Canvas) return;
    DrawText(FString::Printf(TEXT("RANGE 07    CREW %d/4    TEAM HITS %d"),
        State->PlayerArray.Num(), State->Hits), FLinearColor::White, 26, 26, nullptr, 1.4f);
    DrawRect(FLinearColor(0,0,0,.65f), 20, 88, 590, 42);
    DrawText(State->Perf, FLinearColor::White, 26, 91);
    DrawText(FString::Printf(TEXT("TARGET   %d impacts   %d falls   %s"),
        State->Volley, State->Drops, *State->Last), FLinearColor(1,.65f,.25f), 26, 110);
    if (auto* View = Cast<ACoopOperator>(GetOwningPlayerController()->GetViewTarget()))
    {
        if (View->HitTime > 0)
        {
            const FVector2D Center(Canvas->SizeX * .5, Canvas->SizeY * .5);
            for (int X : {-1,1})
                for (int Y : {-1,1})
                    DrawLine(Center.X + X*5, Center.Y + Y*5, Center.X + X*10, Center.Y + Y*10,
                        FLinearColor(1,.55f,.15f), 2);
        }
        const int32 Id = View->GetPlayerState() ? View->GetPlayerState()->GetPlayerId() : -1;
        const bool bObserver = View != GetOwningPlayerController()->GetPawn();
        const FString Label = FString::Printf(TEXT("%s %d    %s    %d/%d    RELOADS %d"),
            bObserver ? TEXT("VIEW") : TEXT("PLAYER"), Id,
            View->bReloading ? TEXT("RELOADING") : !View->Ammo() ? TEXT("R  RELOAD") : View->WeaponSlot==1 ? TEXT("5.56") : View->WeaponSlot==2 ? TEXT("7.62") : TEXT("PISTOL"), View->Ammo(), View->Spec().Capacity, View->Reloads);
        DrawText(Label, FLinearColor::White, 26, 53);
        if (View->bReloading) DrawRect(FLinearColor(1,.55f,.15f),26,68,230*View->ReloadProgress(),2);
        const double Speed = View->GetVelocity().Size2D();
        const TCHAR* Gait = View->bIsCrouched ? TEXT("CROUCH") : Speed > 300 ? TEXT("JOG") :
            Speed > 10 ? TEXT("WALK") : TEXT("STAND");
        DrawText(Gait,
            FLinearColor::White, 26, 71);
        DrawText(State->bDemo ? TEXT("DRILL   |   1/2/3: weapon    Tab: view    Home: return    Shift: jog    C: crouch    RMB: aim    R: reload")
                             : TEXT("1/2/3: weapon    Tab: view    Home: return    Shift: jog    C: crouch    RMB: aim    R: reload"),
            FLinearColor::White, 26, Canvas->SizeY - 40);
        if (View->bReloading || View->Sight()>.65f) return;
    }
    DrawRect(FLinearColor::White, Canvas->SizeX * .5f - 2, Canvas->SizeY * .5f - 2, 4, 4);
}
