#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "PointBlankRange.h"
#include "OperatorRecoil.h"
#include "CoopRange.generated.h"

// One local render rig per network operator. Never possessed or replicated.
UCLASS(Transient, NotBlueprintable)
class ACoopRangeRig final : public ARangeShooter
{
    GENERATED_BODY()
public:
    ACoopRangeRig();
    virtual void BeginPlay() override;
};

UCLASS()
class ACoopRangeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACoopRangeMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
    virtual void PreLogin(const FString& Options, const FString& Address,
        const FUniqueNetIdRepl& UniqueId, FString& Error) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};

// A separate channel per target lets the driver coalesce stale poses independently.
UCLASS()
class ACoopBodyFrame : public AActor
{
    GENERATED_BODY()
public:
    ACoopBodyFrame();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(ReplicatedUsing=ReceiveFrame) TArray<uint16> Packet;
    UFUNCTION() void ReceiveFrame();
};

class ACoopOperator;
enum class EOperatorAccess : uint8 { Active, WalkOnly, Inactive };

UCLASS()
class ACoopRangeState : public AGameStateBase
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(Replicated) bool bDemo = false;
    UPROPERTY(Replicated) int32 Hits = 0;
    ACoopRangeState();
    virtual void Tick(float Dt) override;
    // Gameplay permissions are evaluated on both peers. UI capture is local only.
    virtual EOperatorAccess OperatorAccess(const ACoopOperator&) const { return EOperatorAccess::Active; }
    virtual bool CapturesOperatorInput(const APlayerController&) const { return false; }
    virtual bool AllowsLiveSpectating() const { return true; }
    virtual bool PlayReport(const AActor&,uint8,int32,bool) { return false; }
    virtual bool AllowsBenchmark() const { return true; }
    virtual double ShotDistance() const { return RangeWeapons::TraceLength; }
    virtual bool Strike(const FHitResult& Hit, int32 Shooter, uint8 Slot = 0);
    void Report() const;
    FString Perf;
    FString Last;
    int32 Impacts = 0;
    int32 Volley = 0;
    int32 Drops = 0;
private:
    UPROPERTY() TArray<TObjectPtr<class ARangeDummy>> Bodies;
    UPROPERTY() TArray<TObjectPtr<class UPoseableMeshComponent>> Mirrors;
    UPROPERTY() TArray<TObjectPtr<ACoopBodyFrame>> Channels;
    // The playable range has a single moving target. The load benchmark
    // retains its compact, fixed-origin bone streams.
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> MirrorGun;
    TArray<FTransform> DisplayPose, GoalPose;
    float BlendRemaining = 0;
    void UpdateMirror(float Dt);
    TArray<int32> Received;
    TArray<float> Timers;
    TArray<int32> Sequences;
    TSet<int32> Fallen, Fired;
    float StageTime = 0, Warmup = 0;
    int32 Stage = 0, PeakAwake = 0;
    uint32 InStart = 0, OutStart = 0;
    double Measured = 0, Cpu = 0, Gpu = 0;
    int32 GpuSamples = 0;
    TArray<float> Intervals;
    void BuildTargets(int32 Count);
    void Benchmark(float Dt, double Now);
    UFUNCTION(NetMulticast, Reliable) void Wave(int32 Index, int32 Count);
    UFUNCTION(NetMulticast, Reliable) void FinishWave();
public:
    bool bBench = false;
    bool bCrewReady = false;
    int32 PendingWave() const { return Stage <= 10 && StageTime >= 1.f ? Stage : 0; }
    void Burst(class ACoopOperator* Player, int32 Index);
private:
    void ResetDummy();
    UFUNCTION(NetMulticast, Reliable) void Impact(int32 Number, int32 Shooter, FName Bone, int32 CostUs, const FString& Response);
    friend class ACoopBodyFrame;
    void Pose(int32 Number, int32 Slot, int32 Sequence, const TArray<uint16>& Data);
    int32 VolleyGeneration = 0, Generation = 0, Sent = 0, Frames = 0, Poses = 0, PeakUs = 0;
    float Age = -1, Window = 0, Worst = 0;
    double LastFrame = 0;
    bool bDropped = false;
    TArray<float> Samples, ActiveSamples;
    double ActiveUntil = 0;
};

UCLASS()
class ACoopOperator : public ACharacter
{
    GENERATED_BODY()
public:
    ACoopOperator(const FObjectInitializer& Init);
    virtual void OnStartCrouch(float Adjust, float ScaledAdjust) override;
    virtual void OnEndCrouch(float Adjust, float ScaledAdjust) override;
    // Authority retains possession through the rescue window, including while spectating.
    UPROPERTY(ReplicatedUsing=ApplyLife) uint8 Life = 0; // 0 active, 1 awaiting rescue, 2 dead
    UPROPERTY(Replicated) float RescueEnd = 0;
    // Health as teammates see it. Display only, so the owner's controller stays the source of truth.
    UPROPERTY(Replicated) uint8 Condition = 100;
    UFUNCTION() void ApplyLife();
    UPROPERTY(Replicated) uint8 WeaponSlot = 0;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) int32 Shots = 0;
    UPROPERTY(Replicated) int32 Reloads = 0;
    UPROPERTY(Replicated) bool bReloading = false;
    UPROPERTY(Replicated) int32 ConfirmedHits = 0;
    float HitTime = 0;
    void IssueGear(int32 Gear);
    // Call on authority only after a successful action, in world centimetres.
    void PlayInteraction(FVector Target,EOperatorGesture Action);
    // A presentation-only hold. The caller owns the replicated action state.
    void HoldInteraction(FVector Target,EOperatorGesture Action);
    bool IsAiming() const { return bAimView; }
    FVector EyePosition() const;
    FVector SightDirection() const { return (GetControlRotation()+Spring.Camera()).Vector(); }
    int32 GearMask() const { return Issued; }
    int32 ReserveRounds() const { return Reserve[WeaponSlot]; }
    void SupplyEmptyReserve(int32 Rounds);
#if !UE_BUILD_SHIPPING
    void DebugCycleView(APlayerController* PC) { CycleView(PC); }
    void DebugRestock(int32 Gear);
    void DebugGrantWeapon(uint8 Slot);
    void DebugFireOnce() { if (HasAuthority()) { ServerTrigger(true); ServerTrigger(false); } }
#endif
    void SelectWeapon(uint8 Slot) { ServerEquip(Slot); }
    int32 LoadedRounds(uint8 Slot) const { return Slot<UE_ARRAY_COUNT(Magazines)?Magazines[Slot]:0; }
    int32 Ammo() const { return Magazines[WeaponSlot]; }
    const RangeWeapons::FSpec& Spec() const { return RangeWeapons::Slots[WeaponSlot]; }
    // Cosmetic impulse on the view rig only, independent of the shot trace.
    void ReactToStrike(float Strength, float Side)
    {
        if (!Rig) return;
        Rig->StrikeTime=GetWorld()->GetTimeSeconds();
        Rig->StrikeStrength=Strength;
        Rig->StrikeSide=Side;
    }
    float Sight() const { return Rig ? Rig->Sight : 0; }
    float ReloadProgress() const { return Rig ? FMath::Clamp(Rig->ReloadAge / Spec().ReloadSeconds, 0.f, 1.f) : 0; }
private:
    UPROPERTY(Replicated) bool bAimView = false;
    UPROPERTY(Replicated) uint8 Magazines[3];
    UPROPERTY(Replicated) uint8 LastShotSlot = 0;
    UPROPERTY(Replicated) uint8 SprayStep = 0;
    FTimerHandle ReloadTimer;
    bool CanOperate() const;
    FOperatorRecoil Spring;
    UFUNCTION(NetMulticast, Unreliable) void ShowInteraction(FVector_NetQuantize Target,uint8 Action);
    void PlayShot(int32 Number, uint8 Slot, uint8 Step);
    void CheckWeapons(float Dt, APlayerController* PC);
    bool bTriggerHeld = false;
    bool bLocalHeld = false;
    int32 PredictedShot = 0;
    UPROPERTY(Replicated) int32 Reserve[3]={};
    UPROPERTY(Replicated) int32 Issued=0;
    void SetTrigger(bool Held);
    UFUNCTION(Server, Reliable) void ServerTrigger(bool Held);
    UPROPERTY() TObjectPtr<class UChildActorComponent> Presentation;
    UPROPERTY(Transient) TObjectPtr<ACoopRangeRig> Rig;
    UFUNCTION(Server, Reliable) void ServerEquip(uint8 Slot);
    UPROPERTY() TObjectPtr<class UCameraComponent> Eyes;
    float Low = 0;
    float PeakSpeed = 0;
    float Lane = 0;
    UPROPERTY() TObjectPtr<class UAudioComponent> ShotAudio;
    int32 SeenHits = 0;
    bool bViewReload = false;
    int32 SeenReloads = 0;
    int32 SeenShots = 0;

    void UpdatePresentation(float Dt);
    void CycleView(APlayerController* PC);
    void RunDrill(float Dt, APlayerController* PC, ACoopRangeState* State);
    UFUNCTION(Server, Reliable) void ServerReload();
    void FinishReload();
    UFUNCTION(Server, Reliable) void ServerReady(int32 Completed);
    UFUNCTION(Client, Reliable) void ClientStartRound(int32 Number, double LocalStart);
    int32 LastBurst = 0;
    UFUNCTION(Server, Reliable) void ServerBurst(int32 Index);
    void Fire();
    double NextShot = 0;
    float CheckTime = 0;
    bool bCheck = false;
    bool bWaiting = false;
    bool bFired = false;
    bool bRequestedReload = false;
    int32 Round = 0;
    int32 ReadyRound = -1;
    int32 TotalRounds = 12;
};

UCLASS()
class ACoopRangeHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
