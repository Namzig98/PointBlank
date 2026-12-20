#pragma once
#include "ImpactSway.h"

enum class ERangeCritical : uint8 { None, Head, Heart, Neck, Spine };
enum class ERangeZone : uint8 { Chest, Belly, Arm, Leg, Head };

// Paired regions are always left then right, from the target's perspective.
enum class ERangePart : uint8
{
    Skull, Face, Jaw, Neck,
    ChestL, ChestR, Sternum, Abdomen, Pelvis, Heart, UpperSpine, LowerSpine,
    ShoulderL, ShoulderR, UpperArmL, UpperArmR, ElbowL, ElbowR,
    ForearmL, ForearmR, HandL, HandR,
    ThighL, ThighR, KneeL, KneeR, CalfL, CalfR, FootL, FootR, Count
};

struct FRegionProfile
{
    const TCHAR* Name;
    ERangeZone Zone;
    ERangeCritical Critical;
    FName Joint;
    float Injury, Kick, Frequency;
    bool Arm() const { return Zone==ERangeZone::Arm; }
    bool Leg() const { return Zone==ERangeZone::Leg; }
    bool Protected() const { return Critical!=ERangeCritical::Neck && (Zone==ERangeZone::Chest || Zone==ERangeZone::Belly); }
    static const FRegionProfile& Get(ERangePart Part);
};

struct FJointImpact
{
    FName Bone;
    FRangeSpring Angle;
    double Rate=0;
};

struct FRegionInjuries
{
    float Loss[int32(ERangePart::Count)]={};
    FJointImpact Joints[6];
    float At(ERangePart Part) const {return Loss[int32(Part)];}
    float Record(ERangePart Part,float Dose);
    void Kick(FName Joint,FVector Torque,double Rate);
    void Advance(double Dt);
};
