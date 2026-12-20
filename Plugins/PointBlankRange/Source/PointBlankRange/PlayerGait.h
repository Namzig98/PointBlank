#pragma once
#include "CoreMinimal.h"

// Travel per complete cycle in player space (cm). The baker and playback
// must agree on these distances, including the different WASD diagonals.
namespace PlayerGait
{
    // Compress horizontal travel and advance the same clips by the
    // corresponding distance to retain the speed of the planted shoe.
    inline double StrideScale(double Low) {return 1.-.44*Low;}
    inline double CrouchLift(double Low) {return 14.*Low;}

    // Let the existing look arcs take over as the weapon goes vertical.
    inline double CrouchLean(double Low,double Pitch)
    {
        return Low*(1.-FMath::SmoothStep(8.,65.,FMath::Abs(Pitch)));
    }

    struct FCycle
    {
        const TCHAR* Asset;
        double Forward,Right;
        double Contact; // fraction of a cycle per shoe
        bool Sprint=false;
        double Length() const {return FMath::Sqrt(Forward*Forward+Right*Right);}
    };
    inline constexpr FCycle Cycles[]={
        {TEXT("ShotgunAimIdle"),0,0,1},
        {TEXT("ShotgunAimWalk"),150,0,.40},
        {TEXT("Sprint"),220,0,.26,true},
        {TEXT("Left"),0,-118,.24},
        {TEXT("Right"),0,118,.24},
        {TEXT("WalkLeft"),114,-98,.28},
        {TEXT("WalkRight"),114,98,.28},
        {TEXT("SprintLeft"),166,-95,.24,true},
        {TEXT("SprintRight"),166,95,.24,true},
        {TEXT("BackLeft"),-86,-100,.27},
        {TEXT("BackRight"),-86,100,.27}
    };
}
