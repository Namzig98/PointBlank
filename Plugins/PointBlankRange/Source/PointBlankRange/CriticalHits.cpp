#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/BodyInstance.h"

namespace
{
struct FChestFrame
{
    FVector Left,Up,Front;
    explicit FChestFrame(const USkeletalMeshComponent* Body)
    {
        Left=(Body->GetSocketLocation("upperarm_l")-Body->GetSocketLocation("upperarm_r")).GetSafeNormal();
        Up=(Body->GetSocketLocation("neck_01")-Body->GetSocketLocation("spine_02")).GetSafeNormal();
        Front=FVector::CrossProduct(Up,Left).GetSafeNormal();
        Left=FVector::CrossProduct(Front,Up).GetSafeNormal();
    }
};
}

FVector ARangeDummy::HeartCenter() const
{
    const FChestFrame Frame(Body);
    return Body->GetSocketLocation("spine_04")+Frame.Left*8.+Frame.Front*6.+Frame.Up*11.;
}

ERangeCritical ARangeDummy::CriticalAt(const FHitResult& Hit) const
{
    const FString Bone=Hit.BoneName.ToString();
    if(Bone.Contains("neck")) return ERangeCritical::Neck;
    const bool Skull=Bone.Contains("head");
    if(!Skull && !Bone.StartsWith("spine") && !Bone.Contains("clavicle"))
        return ERangeCritical::None;
    const FChestFrame Frame(Body);
    const FVector Ray=(Hit.ImpactPoint-Hit.TraceStart).GetSafeNormal();
    const FVector End=Hit.ImpactPoint+Ray*26.;
    auto Pass=[&](FVector Center){return FMath::PointDistToSegment(Center,Hit.TraceStart,End);};
    // The lower rim of the head collision shape can overlap the neck.
    const FVector Neck=Body->GetSocketLocation("neck_01");
    const FVector Head=Body->GetSocketLocation("head");
    const FVector Throat=FMath::Lerp(Neck,Head,.32);
    if(Pass(Throat)<5.2 && FVector::DotProduct(Hit.ImpactPoint-Head,Frame.Up)<-1.)
        return ERangeCritical::Neck;
    if(Skull) return ERangeCritical::Head;
    if(!Bone.StartsWith("spine")) return ERangeCritical::None;
    // Use a narrow strip on the back. Manny's spine bodies also cover the
    // whole front torso, so bone names alone cannot identify a back hit.
    if(FVector::DotProduct(Ray,Frame.Front)>.2)
    {
        FVector A=Body->GetSocketLocation("spine_01");
        for(FName Name:{FName("spine_02"),FName("spine_03"),FName("spine_04"),FName("spine_05"),FName("neck_01")})
        {
            const FVector B=Body->GetSocketLocation(Name);
            FVector OnRay,OnSpine;
            FMath::SegmentDistToSegmentSafe(Hit.ImpactPoint-Ray*3.,End,A,B,OnRay,OnSpine);
            if(FVector::Dist(OnRay,OnSpine)<4.2) return ERangeCritical::Spine;
            A=B;
        }
    }
    if(FVector::DotProduct(Ray,Frame.Front)<-.15 && Pass(HeartCenter())<4.4)
        return ERangeCritical::Heart;
    return ERangeCritical::None;
}

const TCHAR* ARangeDummy::CriticalStatus() const
{
    switch(Motion.Critical)
    {
    case ERangeCritical::Heart: return Dead?TEXT("HEART   /   DEAD"):TEXT("HEART   /   FADING");
    case ERangeCritical::Head: return TEXT("HEAD   /   DEAD");
    case ERangeCritical::Neck: return FallAge<0?TEXT("NECK   /   FALLING"):TEXT("NECK   /   DOWN");
    case ERangeCritical::Spine: return TEXT("SPINE   /   DOWN");
    default: return TEXT("");
    }
}

void ARangeDummy::HoldNeck(float Dt)
{
    if(!Motion.GuardSide || Dt<=0 || FallAge>=5.f) return;
    const FName Hand=Motion.GuardSide>0?"hand_l":"hand_r";
    const auto* Palm=Body->GetBodyInstance(Hand);
    if(!Palm || !Body->IsSimulatingPhysics(Hand)) return;
    const FChestFrame Frame(Body);
    // Free the guarding arm if the shoulder is pinned underneath the torso.
    // Apply opposite forces so rolling cannot translate the whole ragdoll.
    if(FallAge>.28f && FallAge<2.4f && Body->GetSocketLocation("pelvis").Z-GetActorLocation().Z<39.)
    {
        const double Tilt=FVector::DotProduct(Frame.Front,FVector::UpVector);
        const double Ease=FMath::SmoothStep(.28,.72,double(FallAge))*(1.-FMath::SmoothStep(1.6,2.4,double(FallAge)));
        const double Lift=FMath::Clamp((.63-Tilt)*1.6,0.,1.)*Ease;
        const double Side=FMath::Abs(Frame.Left.Z)>.24?FMath::Sign(Frame.Left.Z):double(Motion.GuardSide);
        const FVector Effort=(Frame.Front*(-Side*2350.)+FVector::UpVector*(Motion.GuardSide*380.))*Lift;
        Body->AddForce(Effort,"upperarm_l",true);
        Body->AddForce(-Effort,"upperarm_r",true);
    }
    const FVector Goal=Body->GetSocketLocation("neck_01")+Frame.Front*9.+Frame.Left*(Motion.GuardSide*4.);
    const FVector Delta=Goal-Palm->GetCOMPosition();
    const FVector Relative=Body->GetPhysicsLinearVelocity(Hand)-Body->GetPhysicsLinearVelocity("spine_05");
    const double Strength=FMath::SmoothStep(0.,.15,double(FallAge))*(1.-FMath::SmoothStep(3.7,5.,double(FallAge)));
    const FVector Force=(Delta*850.-Relative*43.).GetClampedToMaxSize(5500.)*Strength;
    Body->AddForce(Force,Hand,true);
    if(FParse::Param(FCommandLine::Get(),TEXT("CriticalCheck")) && FallAge>=2.f && FallAge-Dt<2.f)
        UE_LOG(LogTemp,Display,TEXT("Neck contact error %.1f frontZ=%.2f"),Delta.Size(),Frame.Front.Z);
}




