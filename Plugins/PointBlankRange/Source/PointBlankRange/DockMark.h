#pragma once

#include "CoreMinimal.h"

class ACoopOperator;

// Transient presentation only. Never retain the actor the crew pointed at.
enum class EDockMark : uint8 { Here, Door, Case, Safe, Loot, Van, Guard };
struct FDockMark
{
    TWeakObjectPtr<ACoopOperator> Caller;
    FVector Point;
    EDockMark Kind;
    float Until;
};
