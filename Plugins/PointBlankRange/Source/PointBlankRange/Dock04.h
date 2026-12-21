#pragma once

#include "CoopRange.h"
#include "DockImpactFX.h"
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
    bool TryRevive();
    int64 Balance=0;
    float BuyHold=0;
    bool bStockChecked=false;
    void PrepareStock();
    bool BuyCharge();
    bool bBankChecked=false, bBankError=false;
    float LastDamage=-100;
    void GuardHit();
    bool BreachInput();
    UFUNCTION(Server,Reliable) void ServerBreach(uint8 Mode,bool Held);
    uint8 HeldBreach=0;
    virtual void PawnLeavingGame() override;
    virtual void OnUnPossess() override;
    UFUNCTION(Server, Reliable) void ServerDropShipment();
    virtual void PlayerTick(float Dt) override;
    UFUNCTION(Server, Reliable) void ServerUse();
    UFUNCTION(Server, Reliable) void ServerPack(uint8 Item,bool Drop,uint8 Place=255,bool Move=false);
    UFUNCTION(Server, Reliable) void ServerStoreFind(uint8 Item,uint8 BoxId,uint8 Target);
    int32 DragBox=INDEX_NONE;
    FIntPoint GrabCell=FIntPoint::ZeroValue;
    bool bRotateItem=false;
    UFUNCTION(Client, Reliable) void ClientInspect();
    UFUNCTION(Client, Reliable) void ClientPackNotice(const FString& Message);
    void UseNearby(uint8 Requested,uint8 Place=255);
    void CheckUse();
    void SetPacking(bool Open);
    bool PackInput();
    UFUNCTION(Server,Reliable) void ServerRummage(uint8 Item);
    UFUNCTION(Client,Reliable) void ClientRummaged(uint8 Item,bool Success);
    void AdvanceRummage();
    void StartRummage(uint8 Item);
    FTimerHandle RummageTimer;
    uint8 Searching=0, PendingSearch=0;
    float SearchStart=0, ServerStart=0;
    TSet<uint8> Identified;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    UPROPERTY(Transient) TObjectPtr<class UDockProof> Proof;
    void ToggleProof();
    void UpdatePackPointer(bool Pressed,bool Released);
    void PackPointer(FVector2D Point,bool Pressed,bool Released,bool QuickTake=false);
    bool bPacking=false, bDragOut=false, bSuppressShot=false;
    int32 LootPage=0;
    uint8 DragItem=0;
    FVector2D PackCursor=FVector2D::ZeroVector;
    FString PackMessage;
    float MessageUntil=0;
    UFUNCTION(Server, Reliable) void ServerDepart();
    UPROPERTY(ReplicatedUsing=PaymentChanged) int32 Payout=0;
    // 0 pending, 1 aboard, 2 missed, 3 dead, 4 failed job.
    UPROPERTY(ReplicatedUsing=PaymentChanged) uint8 ExitResult=0;
    UFUNCTION() void PaymentChanged();
};

// The host chooses the state class before play. Joining clients construct
// the same static layout from that replicated class, including the shutter.
UCLASS()
class ADock04Mode : public ACoopRangeMode
{
    GENERATED_BODY()
public:
    ADock04Mode();
    virtual void PreLogin(const FString& Options, const FString& Address,
        const FUniqueNetIdRepl& UniqueId, FString& Error) override;
    virtual void Logout(AController* Exiting) override;
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
};

USTRUCT()
struct FDockFind
{
    GENERATED_BODY()
    UPROPERTY() uint8 Type=0;
    UPROPERTY() uint8 Cell=0;
    UPROPERTY() uint8 BoxId=0;
    UPROPERTY() uint8 BoxCell=0;
    UPROPERTY() TObjectPtr<ACoopOperator> Holder=nullptr;
    UPROPERTY() FVector_NetQuantize Drop=FVector::ZeroVector;
    UPROPERTY() bool Stowed=false;
};

UCLASS()
class ADock04State : public ACoopRangeState
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual double ShotDistance() const override { return 6500.; }
    virtual bool Strike(const FHitResult& Hit,int32 Shooter,uint8 Slot) override;
    TSharedPtr<struct FDockNavigation> Navigation;
    bool PlayReport(const AActor& Shooter,uint8 Slot,int32 Sequence,bool Local);
    void PresentStrike(const FHitResult& Hit,uint8 Slot);
    void CheckGuards(ACoopOperator& Player,float Dt);
    UPROPERTY(Replicated) FGuid RaidId;
    UPROPERTY(Replicated) float Deadline=0;
    UPROPERTY(Replicated) bool bLeaving=false;
    UPROPERTY(Replicated) uint8 Passengers=0;
    // 0 live, 1 extracted, 2 wiped, 3 deadline without a passenger or shipment.
    UPROPERTY(Replicated) uint8 Outcome=0;
    void TickEscape();
    // 0 on shelf, 1 in cartel custody, 2 intercepted, 3 stored at the depot.
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 Transit=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TObjectPtr<class ADockGuard> Courier;
    void TickTransfer(float Dt);
    FVector CashTarget() const;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bBreached=false;
    // 0 idle, 1 placing, 2 scanning, 3 committed countdown, 4 failed scan
    UPROPERTY(Replicated) uint8 BreachPhase=0;
    UPROPERTY(Replicated) float BreachStart=0;
    UPROPERTY(Replicated) TObjectPtr<ACoopOperator> Breacher;
    bool CanBreach(const ACoopOperator& Op) const;
    void TickBreach(float Dt);
    UFUNCTION(NetMulticast,Unreliable) void BreachCue(bool Loud);
    void TickSurvival(float Dt);
    void CheckRaid(float Dt);
    void CheckDistrict(float Dt);
    void CheckPack(float Dt);
    static constexpr int ChargePrice=6000;
    // The cartel starts loading with 12 minutes left on a normal contract.
    static constexpr int DispatchRemaining=12*60;
    UPROPERTY(Replicated) bool bHasCharge=false;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bHasBadge=false;
    bool SpendCharge();
    bool AtVan(const ACoopOperator& Op) const;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 Progress=0;
    static constexpr int32 Capacity=2;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TArray<FDockFind> Finds;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LooseFinds;
    void CheckFinds(float Dt);
    int32 CargoValue() const;
    int32 LoadedCount() const;
    bool HasBonus(const ACoopOperator* Holder) const;
    // One slot is reserved for cash. Claiming either side case reserves the other slot.
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 Route=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bSwapCases=false;
    UPROPERTY(Replicated) uint8 CashCell=0;
    UPROPERTY(Replicated) uint8 BonusCell=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 BonusKind=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bBonusLoaded=false;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TObjectPtr<ACoopOperator> BonusCarrier;
    UPROPERTY(ReplicatedUsing=ApplyProgress) FVector_NetQuantize GoodsDrop=FVector::ZeroVector;
    UPROPERTY(ReplicatedUsing=ApplyProgress) FVector_NetQuantize JewelDrop=FVector::ZeroVector;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 Bay=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TObjectPtr<ACoopOperator> Carrier;
    // Zero means the original counting-house position.
    UPROPERTY(ReplicatedUsing=ApplyProgress) FVector_NetQuantize DropPoint=FVector::ZeroVector;
    void DropShipment(ACoopOperator* Holder,bool bManual=false,bool bBonusOnly=false,int32 FindIndex=INDEX_NONE);
    UFUNCTION() void ApplyProgress();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
private:
    bool bReview=false;
    TWeakObjectPtr<class ADockGuard> Escort;
    int32 TransferStage=0, EscortStage=0;
    float StationaryTime=0;
    FVector LastTransferPoint=FVector::ZeroVector;
    bool bCheckedTransfer=false;
    void OpenBreach(bool Loud);
    void SetBreach(uint8 Phase,ACoopOperator* Actor=nullptr);
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> GateReader;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> GateCharge;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> GateLight;
    int32 BreachHealth=0;
    float FlashLeft=0;
    FDockImpactFX Impacts;
    void LoadReports();
    UPROPERTY(Transient) TObjectPtr<USoundBase> ShotGraph;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> ShotBank;
    UFUNCTION(NetMulticast,Unreliable)
    void ImpactCue(FVector_NetQuantize10 Point,FVector_NetQuantizeNormal Normal,uint8 Surface,uint8 Slot);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Gate;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shipment;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GoodsCase;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> JewelCase;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CodeBook;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Badge;
    friend class ADock04Controller;
    TSet<TWeakObjectPtr<ACoopOperator>> CargoClaims;
    void CheckCrewCargo(ADock04Controller& OwnerPC, ACoopOperator& Local, float Dt);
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
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> GearIcons;
public:
    UPROPERTY(Transient) TObjectPtr<class UDockRedlineWidget> Redline;
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
