#pragma once

#include "GameFramework/SaveGame.h"
#include "DockBank.generated.h"

// One local account per profile. Only completed server awards enter the journal.
UCLASS()
class UDockBank : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int64 Cash=0;
    UPROPERTY() bool bStoredCharge=false;
    UPROPERTY() TArray<FGuid> Receipts;
};
