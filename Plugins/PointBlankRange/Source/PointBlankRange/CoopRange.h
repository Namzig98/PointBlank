#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "Animation/AnimInstance.h"
#include "CoopRange.generated.h"

UCLASS()
class UCoopPose : public UAnimInstance
{
    GENERATED_BODY()
public:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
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
    bool Strike(const FHitResult& Hit, int32 Shooter);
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
    UFUNCTION(NetMulticast, Reliable) void Impact(int32 Number, int32 Shooter, FName Bone, int32 CostUs);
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
    float StanceBlend() const { return Low; }
    UAnimSequence* CurrentClip() const { return Playing; }
    float ClipRate() const { return Rate; }
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) int32 Shots = 0;
    UPROPERTY(Replicated) int32 Reloads = 0;
    UPROPERTY(Replicated) bool bReloading = false;
    UPROPERTY(Replicated) int32 ConfirmedHits = 0;
    float HitTime = 0;
    int32 Ammo() const { return 3 - (Shots - LastRefill); }
private:
    UPROPERTY(Replicated) bool bAimView = false;
    UPROPERTY(Replicated) int32 LastRefill = 0;
    UPROPERTY() TObjectPtr<class UAnimSequence> Idle;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Strides;
    UPROPERTY() TObjectPtr<class UCameraComponent> Eyes;
    float Low = 0;
    float Rate = 1;
    float PeakSpeed = 0;
    float Lane = 0;
    FVector EyePosition() const;
    UPROPERTY() TObjectPtr<class UAnimSequence> Reload;
    UPROPERTY() TObjectPtr<class UAnimSequence> Playing;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Gun;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> ViewArms;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ViewGun;
    UPROPERTY() TObjectPtr<class UAudioComponent> ShotAudio;
    void UpdateViewWeapon(const FMinimalViewInfo& Camera);
    int32 SeenHits = 0;
    float Kick = 0;
    float ReloadTime = 0;
    float Step = 0;
    bool bViewReload = false;
    int32 SeenReloads = 0;
    int32 SeenShots = 0;
    float FlashTime = 0;
    void UpdatePresentation(float Dt);
    void CycleView(APlayerController* PC);
    void RunDrill(float Dt, APlayerController* PC, ACoopRangeState* State);
    UFUNCTION(Server, Reliable) void ServerReload();
    void FinishReload();
    UFUNCTION(Server, Reliable) void ServerReady(int32 Completed);
    UFUNCTION(Client, Reliable) void ClientStartRound(int32 Number);
    int32 LastBurst = 0;
    UFUNCTION(Server, Reliable) void ServerBurst(int32 Index);
    UFUNCTION(Server, Reliable) void ServerFire();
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
