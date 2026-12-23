#include "CoopMovement.h"
#include "CoopRange.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "RangeMovement.h"

// Keep modifiers with the exact input frame, including moves replayed after correction.
namespace
{
class FCrewMove final : public FSavedMove_Character
{
    uint8 Modifiers = 0;
public:
    virtual void Clear() override
    {
        Super::Clear();
        Modifiers = 0;
    }

    virtual void SetMoveFor(ACharacter* C, float Dt, const FVector& Accel,
        FNetworkPredictionData_Client_Character& Data) override
    {
        Super::SetMoveFor(C, Dt, Accel, Data);
        const auto* Move = CastChecked<UCoopMovement>(C->GetCharacterMovement());
        Modifiers = (Move->bJog ? FLAG_Custom_0 : 0) | (Move->bAim ? FLAG_Custom_1 : 0);
    }

    virtual uint8 GetCompressedFlags() const override
    {
        return Super::GetCompressedFlags() | Modifiers;
    }

    virtual bool CanCombineWith(const FSavedMovePtr& Other, ACharacter* C, float Dt) const override
    {
        return GetCompressedFlags() == Other->GetCompressedFlags() && Super::CanCombineWith(Other, C, Dt);
    }
private:
    using Super = FSavedMove_Character;
};

class FCrewPrediction final : public FNetworkPredictionData_Client_Character
{
public:
    explicit FCrewPrediction(const UCharacterMovementComponent& Move)
        : FNetworkPredictionData_Client_Character(Move) {}
    virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FCrewMove); }
};
}

FNetworkPredictionData_Client* UCoopMovement::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
        const_cast<UCoopMovement*>(this)->ClientPredictionData = new FCrewPrediction(*this);
    return ClientPredictionData;
}

void UCoopMovement::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    bJog = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
    bAim = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

float UCoopMovement::GetMaxSpeed() const
{
    if (!CharacterOwner || !IsMovingOnGround()) return Super::GetMaxSpeed();
    // Enforce the same session permission when replaying a client's saved moves.
    if (const auto* Op=Cast<ACoopOperator>(CharacterOwner))
        if (const auto* Rules=GetWorld()->GetGameState<ACoopRangeState>();
            Rules && Rules->OperatorAccess(*Op)==EOperatorAccess::Inactive) return 0.f;
    FVector Input = Acceleration.GetSafeNormal2D();
    if (Input.IsNearlyZero()) Input = CharacterOwner->GetActorForwardVector();
    const FVector Local = CharacterOwner->GetActorRotation().UnrotateVector(Input);
    const bool Low = IsCrouching();
    return FRangeMovement::Desired(Local, bJog && !Low, bAim, 0).Size2D() * (Low ? .49f : 1.f);
}
