#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PrimitiveComponent.h"

bool ARangeDummy::TrySupport()
{
    if(CatchDemand>1.65f || Stance.Grounded || Stance.Knee || Motion.Zone==ERangeZone::Head) return false;
    float Best=-1;
    for(int I=0;I<2;++I)
    {
        const auto& B=Brace[I];
        const float Grip=I?Function.RightArm:Function.LeftArm;
        if(!B.Cover || !B.Surface.IsValid() || B.Weight<.65f || Grip<Function.MinimumGrip) continue;
        const double Error=FVector::Dist(Body->GetSocketLocation(I?"hand_r":"hand_l"),B.Target);
        if(Error>15) continue;
        const float Quality=Grip-(B.Edge?0.f:.08f)-.006f*Error;
        if(Quality<=Best) continue;
        SupportHand=I;
        Best=Quality;
    }
    if(SupportHand==INDEX_NONE) return false;
    const float Legs=.5f*(Function.LeftLeg+Function.RightLeg);
    const float Capacity=.53f+.43f*Legs+.25f*Best;
    CanRise=CatchDemand<=Capacity && Legs>.56f;
    SupportDuration=1.85f+FMath::Clamp(CatchDemand-Capacity+.4f,0.f,.8f)*1.5f;
    StaggerVelocity=FVector::ZeroVector;
    SupportAge=0;
    if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
        UE_LOG(LogTemp,Display,TEXT("Support caught hand=%d demand=%.2f capacity=%.2f rise=%d"),SupportHand,CatchDemand,Capacity,CanRise);
    return true;
}

void ARangeDummy::AdvanceSupport(float Dt)
{
    auto& B=Brace[SupportHand];
    const float Grip=SupportHand?Function.RightArm:Function.LeftArm;
    const float T=SupportAge/SupportDuration;
    const double Distance=FVector::Dist(Body->GetSocketLocation(SupportHand?"upperarm_r":"upperarm_l"),B.Target);
    if(!B.Surface.IsValid() || CatchDemand>1.65f || Grip<Function.MinimumGrip ||
        (!CanRise && T>.39f) || (T<.61f && Distance>62))
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
            UE_LOG(LogTemp,Display,TEXT("Support slipped age=%.2f reach=%.1f"),SupportAge,Distance);
        for(auto& Hand:Brace) if(Hand.Cover) Hand.Released=true;
        ReleaseFall();
        return;
    }
    SupportAge+=Dt;
    SinceImpact+=Dt;
    Motion.Sway.Advance(Dt);
    Catching=true;
    UpdateReturnFire(Dt);
    if(SupportAge<SupportDuration) return;
    if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
        UE_LOG(LogTemp,Display,TEXT("Support stood age=%.2f hip=%.1f"),SupportAge,Body->GetSocketLocation("pelvis").Z);
    SupportAge=-1;
    SupportHand=INDEX_NONE;
    for(auto& Hand:Brace) Hand=FRangeBrace();
    FallSamples.Reset();
    FallDirection=FVector::ZeroVector;
    ScanIn=0;
    Motion=FRangeMotion();
    Load=FMath::Max(.35f,Load-.55f);
    SinceImpact=1.22f;
    Delay=.48f;
}

