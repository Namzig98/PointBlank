#pragma once

#include "CoopRange.h"
#include "DockImpactFX.h"
#include "DockStimulus.h"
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
    UPROPERTY(Replicated) int64 Balance=0;
    UPROPERTY(Replicated) int32 Stock=1;
    UPROPERTY(Replicated) int32 Kit=1;
    UPROPERTY(Replicated) bool bReady=false;
    UPROPERTY(Replicated) bool bBankError=false;
    int HQPanel=0, HQSelection=0;
    FString HQNote, AccountSlot;
    float NoteUntil=0;
    bool bRegistered=false;
    int HQHover=INDEX_NONE;
    void SetGaragePanel(int Panel);
    void GaragePointer(bool Click);
    void GarageHit(FVector2D Point,float Width,float Height,bool Click);
    bool GarageInput(const FInputKeyEventArgs& Params);
    int HQStation() const;
    void RegisterOperator();
    void SettleRaid(class ADock04State& State);
    void CheckGarage(class ADock04State& State);
    UFUNCTION(Server,Reliable) void ServerRegister(FGuid Id);
    UFUNCTION(Server,Reliable) void ServerStation(int32 Station,int32 Row);
    UFUNCTION(Server,Reliable) void ServerHeal();
    UFUNCTION(Client,Reliable) void ClientNotice(const FString& Note);
    float BuyHold=0;
    bool bStockChecked=false;
    void PrepareStock();
    bool BuyCharge();
    bool bBankChecked=false;
    float LastDamage=-100;
    void GuardHit();
    bool BreachInput();
    UFUNCTION(Server,Reliable) void ServerBreach(uint8 Mode,bool Held);
    uint8 HeldBreach=0;
    UFUNCTION(Server,Reliable) void ServerDrill();
    UPROPERTY(Replicated) int32 DialBox=-1;
    UPROPERTY(Replicated) float DialStart=0;
    UPROPERTY(Replicated) float WatchedSince=-1;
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
    UFUNCTION(Server, Reliable) void ServerUnloadCase();
    FVector ScanOrigin=FVector::ZeroVector;
    int32 ScanShots=0, ScanNumber=INDEX_NONE;
    bool bOnReader=false;
    UPROPERTY(Replicated) float DetectedAt=-100;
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
    UPROPERTY(Replicated) int32 Contract=0;
    UPROPERTY(Replicated) int32 ReadyCount=0;
    static constexpr int TrainingAward=1500;
    bool IsNightShift() const { return Contract==6 && !IsGarage(); }
    bool IsTraining() const { return Contract==5 && !IsGarage(); }
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 TrainingDoor=0;
    UPROPERTY(Replicated) float LessonUntil=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> TrainingDoors;
    void TickTraining();
    void CheckNightShift();
    bool bDevSandbox=false,bDevFreeze=false,bDevPanel=true;
    int32 DevRow=0;
    float DevDrillSeconds=22;
    void DevAction(ADock04Controller& PC,int32 Action);
    UPROPERTY(Replicated) uint8 SecurityLevel=0;
    UPROPERTY(Replicated) float EscalateAt=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bSecurityOff=false;
    UPROPERTY(Replicated) float DeliveryUntil=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LoadingBeams;
    void PageReceiving();
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint16 OpenSafes=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 ClosedRoutes=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TArray<float> DrillEnds;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> RouteShutters;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> MountedDrills;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> EscapeDoor;
    void UpdateShutters();
    bool bBackupSent=false;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bServiceOpen=false;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ServiceDoor;
    void CallNightBackup();
    uint8 DrillPushes[2]={};
    float PushRetry[2]={};
    void SendDrillGuard(int Slot);
    float SecurityPoll=0;
    float CameraPoll=0;
    FVector SecurityPoint=FVector::ZeroVector;
    void TickSecurity(float Dt);
    void TickHeist(float Dt);
    void RaiseSecurity(FVector Point,bool Loud);
    bool IsPayroll() const { return Contract==3 && !IsGarage(); }
    bool IsWiretap() const { return Contract==4 && !IsGarage(); }
    UPROPERTY(Replicated) float UploadStart=-1;
    void TickUplink();
    bool IsGarage() const;
    bool IsExpedition() const;
    void RefreshCrew(AController* Leaving=nullptr);
    virtual double ShotDistance() const override { return 6500.; }
    virtual bool Strike(const FHitResult& Hit,int32 Shooter,uint8 Slot) override;
    TSharedPtr<struct FDockNavigation> Navigation;
    bool PlayReport(const AActor& Shooter,uint8 Slot,int32 Sequence,bool Local);
    bool ResolveShot(const FHitResult& Hit,uint8 Slot,bool Suppressed);
    void EmitStimulus(const FDockStimulus& Event);
    bool Obscured(FVector From,FVector To) const;
    TArray<FDockSmoke> Smoke;
    void PresentStrike(const FHitResult& Hit,uint8 Slot);
    void CheckGuards(ACoopOperator& Player,float Dt);
    UPROPERTY(Replicated) FGuid RaidId;
    UPROPERTY(Replicated) float Deadline=0;
    UPROPERTY(Replicated) bool bLeaving=false;
    UPROPERTY(Replicated) uint8 Passengers=0;
    // 0 live, 1 extracted, 2 wiped, 3 deadline without a passenger or shipment.
    UPROPERTY(Replicated) uint8 Outcome=0;
    void TickEscape();
    // Server timestamps keep the reveal and collision in sync on all clients.
    UPROPERTY(Replicated) float RiftStart=-1;
    UPROPERTY(Replicated) bool bSealed=false;
    UPROPERTY(Replicated) float ReleasedAt=-1;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ScanSheet;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> ReaderLight;
    bool ExitLocked() const { return InRift() && ReleasedAt<0; }
    void TickInspection(float AgeSeconds,float Previous);
    bool bPreviewPlaced=false;
    UPROPERTY(Replicated) FVector_NetQuantize SpecimenDrop=FVector::ZeroVector;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> ArtifactRoot;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> SpecimenRoot;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> LabDoor;
    UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> LabBeacons;
    bool InRift() const { return RiftStart>=0; }
    float RiftAge() const { return float(GetServerWorldTimeSeconds())-RiftStart; }
    bool CanInspect(const ACoopOperator& Op) const;
    void StartSplit(ACoopOperator& Op);
    void TickRift();
    void CheckRift();
    void CheckSlice();
    bool bLabBuilt=false, bObserverVisible=false, bDoorApplied=false;
    float LastRiftAge=-1;
    static constexpr int SpecimenPrice=16000;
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
class ADockGarageState : public ADock04State
{
    GENERATED_BODY()
};
UCLASS()
class ADockExpeditionState : public ADock04State
{
    GENERATED_BODY()
};
UCLASS()
class ADockNightState : public ADock04LockdownState
{
    GENERATED_BODY()
};

// The replicated state class selects the collision layout before BeginPlay on every peer.
UCLASS()
class ADockNightShiftState : public ADockExpeditionState
{
    GENERATED_BODY()
};
UCLASS()
class ADockTrainingState : public ADockExpeditionState
{
    GENERATED_BODY()
};
UCLASS()
class ADockPayrollState : public ADockExpeditionState
{
    GENERATED_BODY()
};
UCLASS()
class ADockWiretapState : public ADockNightState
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
