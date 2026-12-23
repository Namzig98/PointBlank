#pragma once
#include "DockImpactFX.h"

namespace DockSound
{
    // Local listener feedback. The caller schedules one pulse per beat.
    void NearMiss(UWorld& World,FVector Point);
    void Hurt(UWorld& World,bool Armor);
    void Pulse(UWorld& World);
    void Breath(UWorld& World);
    void Gasp(UWorld& World,FVector Point);
    void Signal(UWorld& World,FVector Point);
    void Mark(UWorld& World,bool Local);

    void Contact(UWorld& World,FVector Point,EDockSurface Surface,uint8 Slot);
}
