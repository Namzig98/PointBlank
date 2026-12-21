#pragma once

#include "PointBlankRange.h"

namespace RangeImpact
{
    // The caller owns the trace, scoring and presentation. Apply the same
    // injury, support and physics transitions for both kinds of range.
    inline bool Apply(ARangeDummy& Target, const FHitResult& Hit, int32 Caliber,
        bool Armor, bool ForceDrop, bool AutoReact, FString& Result)
    {
        const ERangePart Part = Target.RegionAt(Hit);
        const auto& Region = FRegionProfile::Get(Part);
        if (Target.Reaction->State == ECombatReaction::Collapsed)
        {
            if (!Target.HitRagdoll(Hit, Caliber, Armor, AutoReact || ForceDrop)) return false;
            Result = FString::Printf(TEXT("%s / DOWN"), Region.Name);
            return true;
        }
        if (Target.Reaction->ApplyServerHit(Hit, Caliber, Armor && Region.Protected(),
            false, false, Region.Kick) <= 0) return false;
        Result = Target.Respond(Hit, Caliber, Armor, ForceDrop, AutoReact, Part);
        if (Target.Dead) Result += TEXT(" / DEAD");
        else if (Region.Critical != ERangeCritical::None && Target.Motion.Critical == Region.Critical)
            Result += Region.Critical == ERangeCritical::Heart ? TEXT(" / FADING") : TEXT(" / DOWN");
        else Result += FString::Printf(TEXT(" / %d%% INJURY"), FMath::RoundToInt(100*Target.Injuries.At(Part)));
        return true;
    }
}
