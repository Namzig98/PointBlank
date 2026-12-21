#include "CoopRange.h"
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

namespace
{
    constexpr int32 CrewSize = 4;
    const FVector TargetCenter(450.76, -216.36, 132);

    void Dress(USkeletalMeshComponent* Mesh)
    {
        Mesh->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
        Mesh->PlayAnimation(LoadObject<UAnimSequence>(nullptr,
            TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle")), true);
    }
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
    Gun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangePistol"));
    Gun->SetupAttachment(GetMesh());
    Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Gun->SetOwnerNoSee(true);
    ViewArms = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ViewArms"));
    ViewArms->SetupAttachment(Eyes);
    ViewGun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ViewPistol"));
    ViewGun->SetupAttachment(ViewArms);
    for (UMeshComponent* Part : {static_cast<UMeshComponent*>(ViewArms), static_cast<UMeshComponent*>(ViewGun)})
    {
        Part->SetOnlyOwnerSee(true);
        Part->SetCastShadow(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
    }
    ShotAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ShotAudio"));
    ShotAudio->SetupAttachment(Gun);
    ShotAudio->bAutoActivate = false;
    ShotAudio->SetVolumeMultiplier(.35f);
    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("ShotFlash"));
    Flash->SetupAttachment(Gun);
    Flash->SetRelativeLocation(FVector(0,17,0));
    Flash->SetAttenuationRadius(120);
    Flash->SetLightColor(FLinearColor(1,.46f,.14f));
    Flash->SetCastShadows(false);
    Flash->SetIntensity(0);
}

void ACoopOperator::BeginPlay()
{
    Super::BeginPlay();
    Dress(GetMesh());
    Gun->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol")));
    Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"));
    // Clockwise octants match atan2(local right, local forward).
    for (const TCHAR* Gait : {TEXT("Walk"), TEXT("Jog")})
        for (const TCHAR* Dir : {TEXT("Fwd"), TEXT("Fwd_Right"), TEXT("Right"), TEXT("Bwd_Right"),
            TEXT("Bwd"), TEXT("Bwd_Left"), TEXT("Left"), TEXT("Fwd_Left")})
        {
            const FString Name = FString::Printf(TEXT("MF_Pistol_%s_%s"), Gait, Dir);
            const FString Path = FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Pistol/%s/%s.%s"), Gait, *Name, *Name);
            Strides.Add(LoadObject<UAnimSequence>(nullptr, *Path));
        }
    Playing = Idle;
    GetMesh()->SetAnimInstanceClass(UCoopPose::StaticClass());
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    GetMesh()->AddTickPrerequisiteActor(this);
    Lane = GetActorLocation().Y;
    Reload = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Reload.MM_Pistol_Reload"));
    ShotAudio->SetSound(LoadObject<USoundBase>(nullptr, TEXT("/Game/XRFramework/Audio/Fire01.Fire01")));
    ViewArms->SetSkeletalMeshAsset(GetMesh()->GetSkeletalMeshAsset());
    ViewArms->HideBoneByName(TEXT("neck_01"), PBO_None);
    ViewArms->PlayAnimation(Idle, true);
    ViewGun->SetStaticMesh(Gun->GetStaticMesh());
    FParse::Value(FCommandLine::Get(), TEXT("CoopRounds="), TotalRounds);
    TotalRounds = FMath::Clamp(TotalRounds, 1, 720);
    bCheck = FParse::Param(FCommandLine::Get(), TEXT("CoopCheck"));
}


void ACoopOperator::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACoopOperator, bAimView, COND_SimulatedOnly);
    DOREPLIFETIME(ACoopOperator, Shots);
    DOREPLIFETIME(ACoopOperator, ConfirmedHits);
    DOREPLIFETIME(ACoopOperator, Reloads);
    DOREPLIFETIME(ACoopOperator, LastRefill);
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

void ACoopOperator::UpdatePresentation(float Dt)
{
    Low = FMath::FInterpConstantTo(Low, bIsCrouched ? 1.f : 0.f, Dt, 2.2f);
    Eyes->SetWorldLocation(EyePosition());
    const auto* Move = CastChecked<UCoopMovement>(GetCharacterMovement());
    if (GetLocalRole() != ROLE_SimulatedProxy) bAimView = Move->bAim;
    Eyes->SetFieldOfView(FMath::FInterpTo(Eyes->FieldOfView, bAimView ? 64.f : 84.f, Dt, 14.f));
    const FVector Travel = GetActorRotation().UnrotateVector(GetVelocity());
    const float Speed = Travel.Size2D();
    PeakSpeed = FMath::Max(PeakSpeed, Speed);
    UAnimSequence* Clip = Idle;
    Rate = 1;
    if (bReloading)
    {
        Clip = Reload;
        if (Clip) Rate = Clip->GetPlayLength() / 1.1f;
    }
    else if (Speed > 10 && Strides.Num() == 16)
    {
        const int32 Direction = (FMath::RoundToInt(FMath::Atan2(Travel.Y, Travel.X) * 4 / PI) + 8) % 8;
        const bool Jog = Speed > 300;
        Clip = Strides[Direction + (Jog ? 8 : 0)];
        Rate = FMath::Clamp(Speed / ((Jog ? 430.f : 245.f) * (1.f - .44f * Low)), .5f, 1.45f);
    }
    if (Clip && Clip != Playing)
    {
        if (bReloading) ++SeenReloads;
        Playing = Clip;
    }
    const FVector Palm = FMath::Lerp(GetMesh()->GetSocketLocation(TEXT("hand_r")),
        GetMesh()->GetSocketLocation(TEXT("middle_01_r")), .76);
    const FQuat Aim = GetBaseAimRotation().Quaternion();
    Gun->SetWorldLocationAndRotation(Palm + Aim.RotateVector(FVector(3,-3,-1.5)), Aim * FRotator(0,-90,0).Quaternion());
    Step = FMath::Fmod(Step + Dt * Speed * .043f, 2.f * PI);
    Kick = FMath::Max(0.f, Kick - Dt * 5.f);
    HitTime = FMath::Max(0.f, HitTime - Dt);
    if (SeenHits != ConfirmedHits)
    {
        SeenHits = ConfirmedHits;
        HitTime = .18f;
    }
    if (bViewReload != bReloading)
    {
        bViewReload = bReloading;
        ReloadTime = 0;
        ViewArms->PlayAnimation(bViewReload ? Reload : Idle, !bViewReload);
        ViewArms->SetPlayRate(bViewReload && Reload ? Reload->GetPlayLength() / 1.1f : 1.f);
    }
    if (bViewReload) ReloadTime = FMath::Min(1.f, ReloadTime + Dt / 1.1f);
    if (SeenShots != Shots)
    {
        SeenShots = Shots;
        Kick = 1;
        if (!bCheck && ShotAudio->GetSound())
            ShotAudio->Play();
        FlashTime = .10f;
        Flash->SetIntensity(2400);
    }
    if (FlashTime > 0 && (FlashTime -= Dt) <= 0)
    {
        Flash->SetIntensity(0);
        if (!bCheck) ShotAudio->FadeOut(.18f, 0.f);
    }
}

void ACoopOperator::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    OutResult.Location = EyePosition();
    if (!IsLocallyControlled()) OutResult.Rotation = GetBaseAimRotation();
    UpdateViewWeapon(OutResult);
}

// Anchor the animated grip in camera space. Cosmetic recoil never changes the server ray.
void ACoopOperator::UpdateViewWeapon(const FMinimalViewInfo& Camera)
{
    const float Ads = FMath::Clamp((84.f - Camera.FOV) / 20.f, 0.f, 1.f);
    const float Bob = FMath::Min(1.f, float(GetVelocity().Size2D()) / 285.f) * (1 - .75f * Ads);
    const float Dip = FMath::Sin(PI * ReloadTime);
    const float Impulse = Kick * Kick;
    FVector Grip = FMath::Lerp(FVector(44, 13, -16), FVector(47, 3, -10.5), Ads);
    Grip += FVector(-4 * Impulse - 7 * Dip, Bob * FMath::Sin(Step) + 4 * Dip,
        .6f * Bob * FMath::Cos(2 * Step) + 2 * Impulse - 5 * Dip);
    const FQuat Pose = Camera.Rotation.Quaternion() *
        FRotator(10 * Impulse + 18 * Dip, -12 * Dip, -32 * Dip).Quaternion();
    const FVector Anchor = Camera.Location + Camera.Rotation.RotateVector(Grip);
    const FQuat MeshRotation = Pose * FRotator(0,-90,0).Quaternion();
    const FVector Hand = FMath::Lerp(ViewArms->GetSocketTransform(TEXT("hand_r"), RTS_Component).GetLocation(),
        ViewArms->GetSocketTransform(TEXT("middle_01_r"), RTS_Component).GetLocation(), .76);
    ViewArms->SetWorldLocationAndRotation(Anchor - MeshRotation.RotateVector(Hand), MeshRotation);
    ViewGun->SetRelativeLocationAndRotation(Hand + FVector(3,3,-1.5), FRotator::ZeroRotator);
}

void ACoopOperator::CycleView(APlayerController* PC)
{
    TArray<ACoopOperator*> Crew;
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
        if (It->GetPlayerState()) Crew.Add(*It);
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
    for (auto* Member : Crew) Member->ClientStartRound(Completed + 1);
}

void ACoopOperator::ClientStartRound_Implementation(int32 Number)
{
    Round = Number;
    PeakSpeed = 0;
    CheckTime = 0;
    bWaiting = bFired = bRequestedReload = false;
}

void ACoopOperator::ServerReload_Implementation()
{
    if (bReloading || Ammo() == 3) return;
    bReloading = true;
    FTimerHandle Handle;
    GetWorldTimerManager().SetTimer(Handle, this, &ACoopOperator::FinishReload, 1.1f, false);
    ForceNetUpdate();
}

void ACoopOperator::FinishReload()
{
    LastRefill = Shots;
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
    }
    // Background PIE can tick at 3 Hz while Chaos advances much shorter steps.
    CheckTime += FMath::Min(Dt, .05f);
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
        ServerFire();
    }
    if (Round % 3 == 0 && !bRequestedReload && CheckTime >= 2.8f)
    {
        bRequestedReload = true;
        if (bCheck) ServerFire(); // Empty magazine
        ServerReload();
        if (bCheck) ServerFire(); // Reliable RPCs on this pawn execute in order
    }
    // Give retransmissions time to settle on the high-loss stress profile.
    static const bool bStress = FParse::Param(FCommandLine::Get(), TEXT("CoopStress"));
    const float Interval = bCheck && bStress ? 7.f : 5.f;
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
            Op->ConfirmedHits, Op->SeenShots, int32(Op->ViewGun->GetStaticMesh() && Op->ViewArms->GetSkeletalMeshAsset() &&
                Op->Idle && Op->Reload && Op->ShotAudio->GetSound() && Op->ViewArms->GetBoneIndex(TEXT("hand_r")) != INDEX_NONE));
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

void ACoopOperator::Tick(float Dt)
{
    Super::Tick(Dt);
    UpdatePresentation(Dt);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;
    auto* State = GetWorld()->GetGameState<ACoopRangeState>();
    if (!State) return;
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
    Move->bAim = PC->GetViewTarget() == this && PC->IsInputKeyDown(EKeys::RightMouseButton);
    if (PC->GetViewTarget() != this) return;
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
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) ServerFire();
}

void ACoopOperator::ServerBurst_Implementation(int32 Index)
{
    if (auto* State = GetWorld()->GetGameState<ACoopRangeState>()) State->Burst(this, Index);
}

void ACoopOperator::ServerFire_Implementation()
{
    auto* State = GetWorld()->GetGameState<ACoopRangeState>();
    const double Now = GetWorld()->GetTimeSeconds();
    if (!State || !GetController()) return;
    if (bReloading || Ammo() <= 0 || Now < NextShot)
    {
        if (bCheck) UE_LOG(LogTemp, Display, TEXT("PB07 blocked %s shooter=%d"),
            bReloading ? TEXT("reloading") : Ammo() <= 0 ? TEXT("empty") : TEXT("cooldown"),
            GetPlayerState()->GetPlayerId());
        return;
    }
    ++Shots;
    ForceNetUpdate();
    NextShot = Now + 0.15;
    const FVector Start = EyePosition();
    FHitResult Hit;
    GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + GetControlRotation().Vector() * 3500,
        ECC_Visibility, FCollisionQueryParams(NAME_None, false, this));
    if (State->Strike(Hit, GetPlayerState() ? GetPlayerState()->GetPlayerId() : -1))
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
    DrawText(FString::Printf(TEXT("RAGDOLL   %d impacts this target   %d falls   %s"),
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
        const FString Label = FString::Printf(TEXT("%s %d    %s    %d/3    RELOADS %d"),
            bObserver ? TEXT("VIEW") : TEXT("PLAYER"), Id,
            View->bReloading ? TEXT("RELOADING") : TEXT("PISTOL"), View->Ammo(), View->Reloads);
        DrawText(Label, FLinearColor::White, 26, 53);
        const double Speed = View->GetVelocity().Size2D();
        const TCHAR* Gait = View->bIsCrouched ? TEXT("CROUCH") : Speed > 300 ? TEXT("JOG") :
            Speed > 10 ? TEXT("WALK") : TEXT("STAND");
        DrawText(Gait,
            FLinearColor::White, 26, 71);
        DrawText(State->bDemo ? TEXT("DRILL   |   Tab: view    Home: return    Shift: jog    C: crouch    RMB: aim    R: reload")
                             : TEXT("Tab: view    Home: return    Shift: jog    C: crouch    RMB: aim    R: reload"),
            FLinearColor::White, 26, Canvas->SizeY - 40);
    }
    DrawRect(FLinearColor::White, Canvas->SizeX * .5f - 2, Canvas->SizeY * .5f - 2, 4, 4);
}
