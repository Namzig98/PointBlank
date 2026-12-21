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

UCLASS()
class ACoopRangeState : public AGameStateBase
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(Replicated) bool bDemo = false;
    UPROPERTY(Replicated) int32 Hits = 0;
    UPROPERTY() TObjectPtr<class UBoxComponent> Target;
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
