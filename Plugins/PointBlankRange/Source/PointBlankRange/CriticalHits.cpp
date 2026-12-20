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
    const FVector End=Hit.ImpactPoint+Ray*24.;
    auto Pass=[&](FVector Center){return FMath::PointDistToSegment(Center,Hit.ImpactPoint-Ray*3.,End);};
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

ERangePart ARangeDummy::RegionAt(const FHitResult& Hit) const
{
    using P=ERangePart;
    const FString Name=Hit.BoneName.ToString();
    const bool Left=Name.EndsWith("_l");
    auto Side=[Left](P L){return P(int32(L)+(Left?0:1));};
    auto At=[this](FName N){return Body->GetSocketLocation(N);};
    const FVector Point=Hit.ImpactPoint;
    const FVector Ray=(Point-Hit.TraceStart).GetSafeNormal();
    // Refine only the first blocking body. A joint can straddle the two
    // adjacent capsules, especially during a bend or a planted step.
    auto Near=[&](FName Joint,double Radius)
    {
        return FMath::PointDistToSegment(At(Joint),Point,Point+Ray*6.)<Radius;
    };
    if(Name.Contains("hand") || Name.StartsWith("index_") || Name.StartsWith("middle_") ||
       Name.StartsWith("pinky_") || Name.StartsWith("ring_") || Name.StartsWith("thumb_")) return Side(P::HandL);
    if(Name.Contains("arm"))
    {
        const bool Upper=Name.Contains("upperarm");
        if(Near(Left?"lowerarm_l":"lowerarm_r",5.8)) return Side(P::ElbowL);
        if(Upper && Near(Left?"upperarm_l":"upperarm_r",8.)) return Side(P::ShoulderL);
        return Side(Upper?P::UpperArmL:P::ForearmL);
    }
    if(Name.Contains("foot") || Name.StartsWith("ball_") || Name.Contains("toe")) return Side(P::FootL);
    if(Name.Contains("thigh") || Name.Contains("calf"))
    {
        if(Near(Left?"calf_l":"calf_r",7.)) return Side(P::KneeL);
        return Side(Name.Contains("thigh")?P::ThighL:P::CalfL);
    }
    if(Name=="pelvis") return P::Pelvis;
    const FChestFrame Frame(Body);
    const ERangeCritical Critical=CriticalAt(Hit);
    if(Critical==ERangeCritical::Heart) return P::Heart;
    if(Critical==ERangeCritical::Neck) return P::Neck;
    if(Critical==ERangeCritical::Head)
    {
        // Resolve the face in Manny's reference axes even when he looks
        // away from the chest direction or lies on his side.
        const auto& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
        FTransform Bind=FTransform::Identity;
        for(int I=Ref.FindBoneIndex("head");I!=INDEX_NONE;I=Ref.GetParentIndex(I))
            Bind*=Ref.GetRefBonePose()[I];
        const FVector Offset=Bind.TransformVectorNoScale(Body->GetSocketTransform("head").InverseTransformPosition(Point));
        const double Height=Offset.Z;
        if(Offset.Y<2. || Height>10.) return P::Skull;
        return Height<3.5?P::Jaw:P::Face;
    }
    if(Name.Contains("clavicle")) return Side(P::ShoulderL);
    const FVector Center=At("spine_03");
    const double Height=(Point-Center).Dot(Frame.Up);
    if(Critical==ERangeCritical::Spine) return Height<0?P::LowerSpine:P::UpperSpine;
    if(Name=="spine_01" || Name=="spine_02" || (Name=="spine_03" && Height<0)) return P::Abdomen;
    const double Across=(Point-At("spine_04")).Dot(Frame.Left);
    if(FMath::Abs(Across)<4. && (Point-Center).Dot(Frame.Front)>0.) return P::Sternum;
    return Across>0?P::ChestL:P::ChestR;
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




