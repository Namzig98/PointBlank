#pragma once

#include "CoreMinimal.h"

// World-space server events. Distances are cm, durations are seconds.
// A sound provides a location, never a target actor or permission to shoot.
enum class EDockCue : uint8 { Footstep, Handling, Impact, Gunshot, Suppressed, Drill, Flash, Smoke, Sprint, Fallen, Help, Clatter };
struct FDockStimulus
{
    EDockCue Kind;
    FVector Point;
    float Radius;
    float ThroughWall=0;
    float Duration=0;

    static FDockStimulus Shot(FVector Origin,uint8 Slot,bool Suppressed)
    {
        if (Suppressed) return {EDockCue::Suppressed,Origin,Slot?1700.f:1050.f,Slot?420.f:260.f};
        return {EDockCue::Gunshot,Origin,Slot?6100.f:4500.f,Slot?2450.f:1750.f};
    }
};

struct FDockSmoke
{
    FVector Center;
    float Radius;
    double Expires;
    bool Blocks(FVector From,FVector To,double Now) const
    {
        return Now<Expires && FMath::PointDistToSegment(Center,From,To)<Radius;
    }
};
