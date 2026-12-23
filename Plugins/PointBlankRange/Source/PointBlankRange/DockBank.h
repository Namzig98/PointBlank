#pragma once

#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DockBank.generated.h"

UCLASS()
class UDockManifest : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    TMap<FString,int32> Outbound;
    // Return travel has no loadout transaction. Remember only the expected seats.
    TSet<FString> Returning;
};

// One local account per profile. Only completed server awards enter the journal.
UCLASS()
class UDockBank : public USaveGame
{
    GENERATED_BODY()
public:
    static UDockBank* OpenLocal(FString& Slot);
    static UDockBank* OpenOrCreate(const FString& Slot);
    static UDockBank* LoadExisting(const FString& Slot);
    bool SaveTo(const FString& Slot,bool SimulateLostAck=false,bool SimulateShortWrite=false);
    bool EnsureSaved(const FString& Slot);

    UPROPERTY() bool bTrained=false;
    UPROPERTY() FGuid OperatorId;
    UPROPERTY() int32 Stock=3;
    UPROPERTY() int32 Presets[2]={};
    UPROPERTY() int32 Kit=3;
    UPROPERTY() int64 Cash=0;
    UPROPERTY() int32 BestRaidCut=0;
    UPROPERTY() int32 LastRaidNet=0;
    UPROPERTY() int32 SettledRuns=0;
    UPROPERTY() int32 Extractions=0;
    UPROPERTY() TArray<FGuid> Receipts;
};
