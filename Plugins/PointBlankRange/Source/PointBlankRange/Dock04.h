#pragma once

#include "CoopRange.h"
#include "GameFramework/PlayerController.h"
#include "Dock04.generated.h"

UCLASS()
class ADock04Controller : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void OnPossess(APawn* Pawn) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=HealthChanged) int32 Health=100;
    UPROPERTY(Replicated) int32 Retries=0;
    UFUNCTION() void HealthChanged();
    float LastDamage=-100;
    void GuardHit();
    virtual void PlayerTick(float Dt) override;
    UFUNCTION(Server, Reliable) void ServerUse();
};

// The host chooses the state class before play. Joining clients construct
// the same static layout from that replicated class, including the shutter.
UCLASS()
class ADock04Mode : public ACoopRangeMode
{
    GENERATED_BODY()
public:
    ADock04Mode();
    virtual void Logout(AController* Exiting) override;
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
};

UCLASS()
class ADock04State : public ACoopRangeState
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual bool Strike(const FHitResult& Hit,int32 Shooter,uint8 Slot) override;
    void CheckGuards(ACoopOperator& Player,float Dt);
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 Progress=0;
    UPROPERTY(Replicated) uint8 Bay=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TObjectPtr<ACoopOperator> Carrier;
    UFUNCTION() void ApplyProgress();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Gate;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shipment;
    uint64 SceneBuiltFrame = 0;
    float ReviewTime = 0;
    int32 ReviewIndex = INDEX_NONE;
};

UCLASS()
class ADock04LockdownState : public ADock04State
{
    GENERATED_BODY()
};

UCLASS()
class ADock04HUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
