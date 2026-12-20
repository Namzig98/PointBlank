#include "RangeRegions.h"
#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"

const FRegionProfile& FRegionProfile::Get(ERangePart Part)
{
    using Z=ERangeZone;
    using C=ERangeCritical;
    // Gameplay weights: functional loss, angular impulse, spring rate (rad/s).
    static const FRegionProfile Profiles[]={
        {TEXT("SKULL"),Z::Head,C::Head,"head",1.00f,1.02f,24},
        {TEXT("FACE"),Z::Head,C::Head,"head",1.08f,1.24f,21},
        {TEXT("JAW"),Z::Head,C::Head,"head",.94f,1.39f,18},
        {TEXT("NECK"),Z::Chest,C::Neck,"neck_01",1.05f,1.16f,17},
        {TEXT("L CHEST"),Z::Chest,C::None,"spine_04",.98f,1.04f,16},
        {TEXT("R CHEST"),Z::Chest,C::None,"spine_04",.98f,1.04f,16},
        {TEXT("STERNUM"),Z::Chest,C::None,"spine_03",1.13f,1.19f,20},
        {TEXT("ABDOMEN"),Z::Belly,C::None,"spine_02",.81f,.91f,12},
        {TEXT("PELVIS"),Z::Belly,C::None,"pelvis",.74f,.82f,14},
        {TEXT("HEART"),Z::Chest,C::Heart,"spine_04",1.15f,.96f,15},
        {TEXT("UPPER SPINE"),Z::Chest,C::Spine,"spine_04",1.22f,1.12f,19},
        {TEXT("LOWER SPINE"),Z::Belly,C::Spine,"spine_01",1.13f,.87f,13},
        {TEXT("L SHOULDER"),Z::Arm,C::None,"clavicle_l",1.19f,1.13f,15},
        {TEXT("R SHOULDER"),Z::Arm,C::None,"clavicle_r",1.19f,1.13f,15},
        {TEXT("L UPPER ARM"),Z::Arm,C::None,"upperarm_l",1.f,1.f,17},
        {TEXT("R UPPER ARM"),Z::Arm,C::None,"upperarm_r",1.f,1.f,17},
        {TEXT("L ELBOW"),Z::Arm,C::None,"lowerarm_l",1.28f,1.29f,22},
        {TEXT("R ELBOW"),Z::Arm,C::None,"lowerarm_r",1.28f,1.29f,22},
        {TEXT("L FOREARM"),Z::Arm,C::None,"lowerarm_l",.91f,1.11f,19},
        {TEXT("R FOREARM"),Z::Arm,C::None,"lowerarm_r",.91f,1.11f,19},
        {TEXT("L HAND"),Z::Arm,C::None,"hand_l",1.36f,1.42f,26},
        {TEXT("R HAND"),Z::Arm,C::None,"hand_r",1.36f,1.42f,26},
        {TEXT("L THIGH"),Z::Leg,C::None,"thigh_l",1.09f,.96f,13},
        {TEXT("R THIGH"),Z::Leg,C::None,"thigh_r",1.09f,.96f,13},
        {TEXT("L KNEE"),Z::Leg,C::None,"calf_l",1.46f,1.26f,16},
        {TEXT("R KNEE"),Z::Leg,C::None,"calf_r",1.46f,1.26f,16},
        {TEXT("L CALF"),Z::Leg,C::None,"calf_l",1.f,1.08f,18},
        {TEXT("R CALF"),Z::Leg,C::None,"calf_r",1.f,1.08f,18},
        {TEXT("L FOOT"),Z::Leg,C::None,"foot_l",.82f,1.37f,23},
        {TEXT("R FOOT"),Z::Leg,C::None,"foot_r",.82f,1.37f,23}
    };
    static_assert(UE_ARRAY_COUNT(Profiles)==int32(ERangePart::Count));
    return Profiles[int32(Part)];
}

float FRegionInjuries::Record(ERangePart Part,float Dose)
{
    float& Existing=Loss[int32(Part)];
    const float Applied=Dose*FRegionProfile::Get(Part).Injury*(1.f+.22f*Existing);
    Existing=FMath::Clamp(Existing+Applied,0.f,1.f);
    return Applied;
}

void FRegionInjuries::Kick(FName Joint,FVector Torque,double Rate)
{
    FJointImpact* Slot=&Joints[0];
    for(auto& J:Joints)
    {
        if(J.Bone==Joint){Slot=&J;break;}
        if(J.Bone.IsNone() || J.Angle.Speed.SizeSquared()<Slot->Angle.Speed.SizeSquared()) Slot=&J;
    }
    if(Slot->Bone!=Joint) *Slot=FJointImpact();
    Slot->Bone=Joint;
    Slot->Rate=Rate;
    Slot->Angle.Kick(Torque,540.);
}

void FRegionInjuries::Advance(double Dt)
{
    const double Time=FMath::Clamp(Dt,0.,.2);
    const int Steps=FMath::Max(1,FMath::CeilToInt(Time*120.));
    for(auto& J:Joints)
    {
        if(J.Bone.IsNone()) continue;
        for(int I=0;I<Steps;++I) J.Angle.Advance(Time/Steps,FVector::ZeroVector,J.Rate,.49,17.);
        if(J.Angle.Speed.SizeSquared()<.04 && J.Angle.Offset.SizeSquared()<.001) J=FJointImpact();
    }
}

void ARangeDummy::ImpactJoint(const FHitResult& Hit,const FRegionProfile& Profile,double Strength)
{
    const auto Frame=Body->GetComponentTransform();
    const FVector Direction=Frame.InverseTransformVectorNoScale(Hit.ImpactPoint-Hit.TraceStart).GetSafeNormal();
    const FVector Lever=Frame.InverseTransformVectorNoScale(Hit.ImpactPoint-Body->GetSocketLocation(Profile.Joint));
    // Torque about the joint plus a short flexion response on center hits.
    const FVector Up=Frame.InverseTransformVectorNoScale(Body->GetSocketLocation("neck_01")-
        Body->GetSocketLocation("pelvis")).GetSafeNormal();
    const FVector Axis=FVector::CrossProduct(Lever.GetClampedToMaxSize(27.)+Up*9.,Direction);
    const FVector Spin=Axis*(13.*Strength*Profile.Kick);
    Injuries.Kick(Profile.Joint,Spin,Profile.Frequency);
    if(Profile.Arm() || Profile.Leg())
    {
        const FName Parent=Body->GetParentBone(Profile.Joint);
        if(!Parent.IsNone()) Injuries.Kick(Parent,Spin*.32,Profile.Frequency*.83);
    }
}
