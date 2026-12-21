#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CoopMovement.generated.h"

UCLASS()
class UCoopMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    bool bJog = false;
    bool bAim = false;
    virtual float GetMaxSpeed() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};
