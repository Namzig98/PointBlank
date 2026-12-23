#pragma once

#include "CoopRange.h"
#include "DockImpactFX.h"
#include "DockStimulus.h"
#include "GameFramework/PlayerController.h"
#include "DockLoadout.h"
#include "DockMark.h"
#include "Dock04.generated.h"

UCLASS()
class ADock04Controller : public APlayerController
{
    GENERATED_BODY()
public:
    // Nearby speech is flavor only. No marker or speaker position goes to the HUD.
    UFUNCTION(Client,Unreliable) void ClientGuardLine(const FString& Line);
    FString GuardLine;
    double GuardLineUntil=0, NextGuardLine=0, NextMurmur=0;
    virtual void OnPossess(APawn* Pawn) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=HealthChanged) int32 Health=100;
    UFUNCTION() void HealthChanged(int32 Previous);
    // Owner only. 1..99 recognition, 100 confirmed, 101 checking, 102 suppressing.
    UPROPERTY(Replicated) uint8 Exposure=0;
    UPROPERTY(Replicated) int32 PlateHitsLeft=4;
    UPROPERTY(Replicated) double HealEnd=0;
    int32 HealStartShots=0;
    void CancelHeal();
    void TickHeal(const class ADock04State& State);
    ACoopOperator* FindReviveTarget() const;
    bool TryRevive();
    UPROPERTY(Replicated) int64 Balance=0;
    UPROPERTY(Replicated) int32 Stock=1;
    UPROPERTY(Replicated) int32 Presets[2]={};
    UFUNCTION(Server,Reliable) void ServerGear(EDockGearAction Action,int32 Index);
    void ConfirmGarageSelection(bool StashPurchase=false);
    // InputKey can receive a whole chord before PlayerInput refreshes held keys.
    uint64 GarageModifierFrame=MAX_uint64;
    uint8 GarageModifiers=0;
    UPROPERTY(Replicated) int32 Kit=1;
    UPROPERTY(Replicated) bool bReady=false;
    UPROPERTY(Replicated) bool bBankError=false;
    UPROPERTY(Replicated) bool bAccountReady=false;
    int GearDrag=INDEX_NONE, PlanRoute=0;
    FVector2D GearPointer=FVector2D::ZeroVector;
    int HQPanel=0, HQSelection=0;
    FString HQNote, AccountSlot;
    float NoteUntil=0;
    bool bRegistered=false;
    UPROPERTY(Replicated) bool bSceneReady=false;
    UFUNCTION(Server,Reliable) void ServerSceneReady();
    bool CanPlay() const;
    bool bLocalProfileError=false;
    bool bRetriedRegistration=false;
    double RegisterAgainAt=0;
#if !UE_BUILD_SHIPPING
    bool bTestDeploymentFailure=false, bTestReceiptFailure=false;
#endif
    int HQHover=INDEX_NONE;
    void SetGaragePanel(int Panel);
    void GaragePointer(bool Click);
    void GarageHit(FVector2D Point,float Width,float Height,bool Click);
    bool GarageInput(const FInputKeyEventArgs& Params);
    int HQStation() const;
    void RegisterOperator();
    void ReturnToGarage(bool AllowUnsaved=false);
    bool CommitRaidSave(class UDockBank& Bank,const FString& Slot,bool Loaner,bool Receipt);
    bool ConsumePick();
    void SettleRaid(class ADock04State& State);
    void CheckGarage(class ADock04State& State);
    UFUNCTION(Server,Reliable) void ServerRegister(FGuid Id);
    UFUNCTION(Server,Reliable) void ServerStation(int32 Station,int32 Row);
    UFUNCTION(Server,Reliable) void ServerReady(uint32 PlanSeen,int32 KitSeen,bool bWantsReady);
    UFUNCTION(Server,Reliable) void ServerHeal();
    UFUNCTION(Client,Reliable) void ClientNotice(const FString& Note);
    float LastDamage=-100;
    // Owner-only sensory cues. An unreliable event never changes damage or aim.
    UFUNCTION(Client,Unreliable) void ClientIncoming(uint8 Bearing,bool bPlate,bool bPass,FVector_NetQuantize Point);
    void GuardHit(FVector Origin);
    void CheckFlyby(FVector Origin,FVector End);
    void TickDistress(const ACoopOperator& Op);
    double NextBreath=0, NextFlyby=0, NextPulse=0, LastPulse=-100, LastFlyby=-100, LastStrike=-100;
    float StrikeYaw=0, FlybyYaw=0;
    bool bPlateHit=false;
    float BlinkFrom=0, BlinkPeak=0;
    float NearMissBlink(double Now) const;
    float FirePressure=0; // Local sensory response only. Never changes aim or health.
    UFUNCTION(Server,Reliable) void ServerDrill();
    UFUNCTION(Server,Unreliable) void ServerBrace(bool Held);
    double NextBraceInput=0, NextBraceRequest=0;
    UFUNCTION(Server,Reliable) void ServerMark(FVector_NetQuantizeNormal Sight);
    void RequestMark();
    double NextMarkInput=0, NextMarkRequest=0;
    UPROPERTY(Replicated) bool bBoltSpent=false;
    UFUNCTION(Server,Reliable) void ServerTossBolt(FVector_NetQuantizeNormal Sight);
    UFUNCTION(Client,Unreliable) void ClientBoltBlocked();
    double BoltBlockedUntil=0, NextBoltTry=0;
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
    void UpdatePackPointer(bool Pressed,bool Released);
    void PackPointer(FVector2D Point,bool Pressed,bool Released,bool QuickTake=false);
    bool bPacking=false, bDragOut=false, bSuppressShot=false;
    int32 LootPage=0;
    uint8 DragItem=0;
    FVector2D PackCursor=FVector2D::ZeroVector;
    FString PackMessage;
    float MessageUntil=0;
    UFUNCTION(Server, Reliable) void ServerDepart();
    float ReportAge=0;
    UPROPERTY(Replicated) int32 BestRaidCut=0;
    UPROPERTY(Replicated) int32 LastRaidNet=0;
    UPROPERTY(Replicated) int32 SettledRuns=0;
    UPROPERTY(Replicated) bool bTrained=false;
    UPROPERTY(Replicated) int32 Extractions=0;
    UPROPERTY(Replicated) int32 OrderBonus=0;
    UPROPERTY(Replicated) int32 StyleBonus=0;
    UPROPERTY(Replicated) bool bNewBest=false;
    UPROPERTY(Replicated) int32 Payout=0;
    UPROPERTY(Replicated) int32 LostKit=0;
    UPROPERTY(Replicated) int32 SpentKit=0;
    UPROPERTY(Replicated) int32 LostLoot=0;
    int32 IssuedPersonalKit=0; // Server snapshot before burning supplies.
    // 0 pending, 1 aboard, 2 missed, 3 dead, 4 failed job.
    UPROPERTY(Replicated) uint8 ExitResult=0;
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
    // Only the server attributes abandoned finds. A subsequent pickup clears the claim.
    TWeakObjectPtr<ACoopOperator> DroppedBy;
};

// A result belongs to a profile, even if its controller leaves between a
// failed disk write and the host's retry. Never retain a departed pawn.
struct FDockSettlement
{
    bool bBoarded;
    int32 Payout,Kit,ReplacementCost;
    bool Write(const ADock04State& State,const FString& Slot,ADock04Controller* Recipient);
};

UCLASS()
class ADock04State : public ACoopRangeState
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(Replicated) uint8 BriefRoute=0;
    UPROPERTY(Replicated) uint32 PlanRevision=0;
    UPROPERTY(Replicated) int32 Contract=0;
    UPROPERTY(Replicated) int32 ReadyCount=0;
    // Separate from the crew's voluntary departure vote and immutable payroll size.
    UPROPERTY(Replicated) uint8 SceneSeats=0;
    UPROPERTY(Replicated) uint8 ScenesReady=0;
    UPROPERTY(Replicated) uint8 InitialGuards=0;
    UPROPERTY(Replicated) double SceneStartAt=0;
    bool bSceneStarted=false;
    void BeginArrival();
    bool TickArrival();
    UFUNCTION(NetMulticast,Reliable) void MarkCue(ACoopOperator* Caller,FVector_NetQuantize Point,uint8 Kind,float Until);
    TArray<FDockMark,TInlineAllocator<4>> CrewMarks;
    void TickMarks();
    TSharedPtr<struct FDockBolts> Bolts;
    void TickBolts(float Dt);
    uint8 LastBoltId=0;
    UFUNCTION(NetMulticast,Reliable) void ShowBolt(uint8 BoltId,FVector_NetQuantize10 Start,FVector_NetQuantize10 Velocity,float Flight);
    UFUNCTION(NetMulticast,Reliable) void BoltClatter(uint8 BoltId,FVector_NetQuantize10 Point);
    TSharedPtr<struct FDockArrival> Arrival;
    static constexpr int TrainingAward=1500;
    bool IsNightShift() const { return Contract==6 && !IsGarage(); }
    bool IsTraining() const { return Contract==5 && !IsGarage(); }
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 TrainingDoor=0;
    UPROPERTY(Replicated) float LessonUntil=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> TrainingDoors;
    void TickTraining();
    void CheckNightShift();
#if !UE_BUILD_SHIPPING
    TSharedPtr<struct FDockSessionReview> SessionReview;
#endif
    bool bDevSandbox=false,bDevFreeze=false,bDevPanel=true;
    int32 DevRow=0;
    float DevDrillSeconds=22;
    void DevAction(ADock04Controller& PC,int32 Action);
    UPROPERTY(Replicated) uint8 SecurityLevel=0;
    UPROPERTY(Replicated) float EscalateAt=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) bool bSecurityOff=false;
    UPROPERTY(Transient) TObjectPtr<class UTextRenderComponent> SecurityDisplay;
    UPROPERTY(Replicated) float DeliveryUntil=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LoadingBeams;
    void PageReceiving();
    UPROPERTY(Replicated) float DyeAt=0;
    TSharedPtr<struct FDockSoundscape> Soundscape;
    void TickSoundscape();
    void TickShiftCues();
    UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> WarningLights;
    float NextShiftCue=0, NextMotor=0, LastDrillEnd=0;
    uint8 LastSignal=0, LastBarriers=0;
    bool bHeardCall=false,bHeardCut=false,bHeardLoad=false;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint16 OpenSafes=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 ClosedRoutes=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TArray<float> DrillEnds;
    UPROPERTY(Replicated) TObjectPtr<ACoopOperator> Driller=nullptr;
    UPROPERTY(Replicated) double BraceSince=0;
    double DrillStarted=0, BraceUntil=0, BraceVerified=0;
    int32 BraceShots=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> RouteShutters;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> MountedDrills;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> CaseHatches;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DisconnectHandle;
    UPROPERTY(Replicated) uint8 InspectedCases=0;
    float HatchPhase[8]={};
    float SwitchPhase=0, MountPhase=0, LoadPhase=0;
    void TickHandling(float Dt);
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> EscapeDoor;
    void UpdateShutters();
    bool bBackupSent=false;
    bool bYardCalled=false;
    void CallYardGuards();
    bool bExitOrdered=false;
    bool bWestChecked=false;
    UPROPERTY(Replicated) bool bWestOrdered=false;
    static constexpr int32 NightSeconds=600;
    UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> TailLamps;
    FString DriverLine;
    float DriverUntil=0, NextEngineBeat=0;
    uint16 DriverEvents=0;
    bool PostDefender(FVector PostPoint);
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
    bool IsGarage() const;
    bool IsExpedition() const;
    void RefreshCrew(AController* Leaving=nullptr);
    virtual EOperatorAccess OperatorAccess(const ACoopOperator& Op) const override;
    virtual bool CapturesOperatorInput(const APlayerController& Controller) const override;
    virtual bool AllowsLiveSpectating() const override { return false; }
    virtual bool AllowsBenchmark() const override { return false; }
    virtual double ShotDistance() const override { return 6500.; }
    virtual bool Strike(const FHitResult& Hit,int32 Shooter,uint8 Slot) override;
    TSharedPtr<struct FDockNavigation> Navigation;
    virtual bool PlayReport(const AActor& Shooter,uint8 Slot,int32 Sequence,bool Local) override;
    bool ResolveShot(const FHitResult& Hit,uint8 Slot,bool Suppressed);
    void EmitStimulus(const FDockStimulus& Event);
    bool Obscured(FVector From,FVector To) const;
    UFUNCTION(NetMulticast,Reliable) void AddSmoke(FVector_NetQuantize10 Center,float Radius,double Expires);
    TArray<FDockSmoke> Smoke;
    void PresentStrike(const FHitResult& Hit,uint8 Slot);
    UPROPERTY(Replicated) FGuid RaidId;
    UPROPERTY(Replicated) float Deadline=0;
    float RaidStartedAt=0;
    UPROPERTY(Replicated) int32 CrewPaid=0;
    UPROPERTY(Replicated) int32 GuardsDown=0;
    UPROPERTY(Replicated) int32 ElapsedSeconds=0;
    UPROPERTY(Replicated) int32 AlarmSeconds=-1;
    UPROPERTY(Replicated) int32 DeployedCrew=1;
    // Operators still registered for this split. Payroll size is fixed at dispatch.
    UPROPERTY(Replicated) uint8 PayoutCrew=1;
    UPROPERTY(Replicated) int32 Survived=0;
    UPROPERTY(Replicated) bool bLeaving=false;
    UPROPERTY(Replicated) uint8 Passengers=0;
    // 0 live, 1 extracted, 2 wiped, 3 deadline without a passenger or shipment.
    UPROPERTY(Replicated) uint8 Outcome=0;
    void TickEscape();
    // Stop a normal return from throwing away a failed guest save.
    UPROPERTY(Replicated) bool bSettlementPending=false;
    TMap<FString,FDockSettlement> PendingSettlements;
    double RetryPaymentsAt=0;
    void RetrySettlements();
    void CheckSlice();
    void TickSurvival(float Dt);
    bool AtVan(const ACoopOperator& Op) const;
    UPROPERTY(ReplicatedUsing=ApplyProgress) uint8 Progress=0;
    static constexpr int32 Capacity=1;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TArray<FDockFind> Finds;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LooseFinds;
    static constexpr int32 PayrollPerOperator=4500;
    int32 PayrollValue() const;
    int32 AbandonedValue(const ACoopOperator& Op) const;
    UPROPERTY(Replicated) TArray<uint8> OrderTypes;
    static constexpr int32 OrderReward=750;
    bool OrderFilled() const;
    int32 CargoValue() const;
    int32 LoadedCount() const;
    UPROPERTY(Replicated) uint8 CashCell=0;
    UPROPERTY(ReplicatedUsing=ApplyProgress) TObjectPtr<ACoopOperator> Carrier;
    // Zero means the payroll safe.
    UPROPERTY(ReplicatedUsing=ApplyProgress) FVector_NetQuantize DropPoint=FVector::ZeroVector;
    void DropShipment(ACoopOperator* Holder,bool bManual=false,int32 FindIndex=INDEX_NONE);
    UFUNCTION() void ApplyProgress();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
private:
    FDockImpactFX Impacts;
    void LoadReports();
    UPROPERTY(Transient) TObjectPtr<USoundBase> ShotGraph;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> ShotBank;
    UFUNCTION(NetMulticast,Unreliable)
    void ImpactCue(FVector_NetQuantize10 Point,FVector_NetQuantizeNormal Normal,uint8 Surface,uint8 Slot);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shipment;
    friend class ADock04Controller;
    float ReviewTime = 0;
    int32 ReviewIndex = INDEX_NONE;
};

UCLASS()
class ADockGarageState : public ADock04State
{
    GENERATED_BODY()
public:
    void ResolveStations();
    int NearbyStation(FVector Position) const;
private:
    TArray<FVector> StationPoints[4];
};
UCLASS()
class ADockExpeditionState : public ADock04State
{
    GENERATED_BODY()
};
// The replicated state class selects the collision layout before BeginPlay on every peer.
UCLASS()
class ADockNightShiftState : public ADockExpeditionState
{
    GENERATED_BODY()
public:
    TOptional<int32> GuardSeed; // Chosen once on the server, including later responders.
};
UCLASS()
class ADockTrainingState : public ADockExpeditionState
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    bool LessonAssetsReady() const;
private:
    TSharedPtr<struct FStreamableHandle> DoorAssets;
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
