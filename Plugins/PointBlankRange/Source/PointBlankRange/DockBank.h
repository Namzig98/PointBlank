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
};

// One local account per profile. Only completed server awards enter the journal.
UCLASS()
class UDockBank : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() bool bTrained=false;
    UPROPERTY() FGuid OperatorId;
    UPROPERTY() int32 Stock=3;
    UPROPERTY() int32 Kit=3;
    UPROPERTY() int64 Cash=0;
    UPROPERTY() bool bStoredCharge=false;
    UPROPERTY() TArray<FGuid> Receipts;
};
