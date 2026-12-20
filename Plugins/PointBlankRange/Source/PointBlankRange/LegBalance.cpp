#include "PointBlankRange.h"

void ARangeDummy::CheckFooting(float Dt)
{
    const int32 Foot=WeightTransfer;
    WeightTransfer=0;
    auto& B=Stance;
    if(B.GiveWay>0)
    {
        if(B.Age<.32f && !B.Grounded && Motion.Time<0)
        {
            const FVector From=GetActorLocation();
            const FVector To=From+BuckleDrift*Dt*(1.-FMath::SmoothStep(0.,.32,double(B.Age)));
            if(PathClear(From,To)) SetActorLocation(To);
            else BuckleDrift=FVector::ZeroVector;
        }
        if(!B.Knee && B.Stable()) B.GiveWay=0;
        return;
    }
    if(B.Grounded || B.Knee || !B.Stable() || Motion.Time>=0 || !Moving ||
       RunSpeed<32.f || RunVelocity.IsNearlyZero() || SinceImpact<1.85f) return;
    StableTravel+=Dt;
    if(!Foot || StableTravel<.62f) return;
    const float Strength=Foot>0?Function.LeftLeg:Function.RightLeg;
    const float Other=Foot>0?Function.RightLeg:Function.LeftLeg;
    if(Strength>=.84f) return;
    const float Risk=FMath::SmoothStep(.16f,.68f,1.f-Strength);
    const float Joint=Injuries.At(Foot>0?ERangePart::KneeL:ERangePart::KneeR);
    const float Chance=Risk*(.37f+.09f*FMath::Min(1.f,RunSpeed/165.f)+.19f*(1.f-Other)+.32f*Joint);
    if(FootRolls.FRand()>=Chance) return;
    const float KneeChance=FMath::SmoothStep(.27f,.59f,1.f-Strength+.18f*(1.f-Other)+.16f*Joint);
    const bool Down=FootRolls.FRand()<KneeChance;
    B.Side=Foot;
    B.Knee=Down?Foot:0;
    B.Stumbled=true;
    B.Attempted=B.Failed=false;
    B.RiseTime=-1;
    B.RiseEffort=0;
    B.Age=B.Lower=B.Step=B.Lift=0;
    B.GiveWay=.56f+.44f*Risk;
    B.Settle=Down?1.6f:1.17f;
    B.Correction=FVector::ZeroVector;
    BuckleDrift=RunVelocity;
    StableTravel=-2.4f;
    if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
        UE_LOG(LogTemp,Display,TEXT("Buckle foot=%d strength=%.2f speed=%.1f knee=%d"),Foot,Strength,RunSpeed,Down);
}

void ARangeDummy::LegImpact(bool Left)
{
    auto& B=Stance;
    const float Remaining=Left?Function.LeftLeg:Function.RightLeg;
    const bool AlreadyLow=B.Knee!=0;
    if(!AlreadyLow)
    {
        B.Attempted=B.Failed=false;
        B.Side=Left?1:-1;
        const float Foot=Injuries.At(Left?ERangePart::FootL:ERangePart::FootR);
        const float Joint=Injuries.At(Left?ERangePart::KneeL:ERangePart::KneeR);
        B.Stumbled=Remaining<Function.StepBelow || Foot>.15f;
        if(Remaining<Function.KneelBelow+.17f*Joint) B.Knee=B.Side;
    }
    // Don't swap knees or restart the descent when another round arrives.
    if(!AlreadyLow || B.Lower>.99f)
    {
        B.Age=0;
        B.Settle=(B.Knee?(AlreadyLow?1.08f:1.57f):B.Stumbled?.94f:.64f)
            +.52f*(1.f-Remaining)+.34f*Function.LegStrain();
    }
}

float ARangeDummy::ResumeTime() const
{
    return Motion.Zone==ERangeZone::Leg?Stance.Settle:1.04f+.45f*Injuries.At(ERangePart::Sternum)+.28f*Injuries.At(ERangePart::Abdomen);
}

void ARangeDummy::AdvanceStance(float Delta)
{
    auto& B=Stance;
    if(!B.Side || Reaction->State==ECombatReaction::Collapsed) return;
    B.Age+=Delta;
    if(B.Grounded)
    {
        AdvanceGround(Delta);
        return;
    }
    auto Ramp=[&](float Start,float End){return FMath::SmoothStep(Start,End,B.Age);};
    const float LegBrace=Ramp(.03f,.25f)*(1-Ramp(.42f,B.Stumbled?1.19f:.84f));
    const float Weakness=1.f-(B.Side>0?Function.LeftLeg:Function.RightLeg);
    const float Shift=FMath::Clamp((Function.LeftLeg-Function.RightLeg)*14.f,-8.f,8.f);
    B.Bias=FMath::FInterpTo(B.Bias,Shift-B.Side*LegBrace*(3.f+Weakness*7.f),Delta,18);
    B.Dip=FMath::FInterpTo(B.Dip,LegBrace*(5.f+Weakness*18.f+B.GiveWay*12.f)+FMath::Abs(Shift)*.75f,Delta,18);
    if(B.Knee)
    {
        if(!B.Rising())
        {
            B.RiseEffort=FMath::FInterpConstantTo(B.RiseEffort,0.f,Delta,3);
            B.Lower=FMath::FInterpConstantTo(B.Lower,FMath::Max(B.Lower,Ramp(.14f,.92f)),Delta,2.5f);
            const float Wait=B.GiveWay>0?Function.StandWait*(.63f+.55f*Function.Limp()):Function.StandWait+Function.LegStrain()*1.1f;
            if(DeadLeg())
            {
                B.Side=B.Knee=Function.LeftLeg<Function.RightLeg?1:-1;
                B.Attempted=B.Failed=true;
            }
            if(!Motion.Drop && !B.Attempted && B.Age>=Wait && SinceImpact>=Function.StandWait)
            {
                B.Attempted=true;
                B.RiseTime=0;
                const float Weak=B.Knee>0?Function.LeftLeg:Function.RightLeg;
                const float Strong=B.Knee>0?Function.RightLeg:Function.LeftLeg;
                B.Failed=Weak<Function.RiseMinimum || Strong<Function.SupportMinimum ||
                    (B.GiveWay>0 && Weak+.45f*Strong<.86f);
            }
        }
        if(B.Rising())
        {
            B.RiseTime+=Delta;
            const float T=B.RiseTime;
            B.RiseEffort=FMath::SmoothStep(0.f,.36f,T)*(1-FMath::SmoothStep(.6f,1.42f,T));
            float Lift=FMath::SmoothStep(.28f,B.Failed?.73f:1.38f,T);
            if(B.Failed) Lift*=.37f*(1-FMath::SmoothStep(.76f,1.15f,T));
            B.Lower=1-Lift;
            if(T>=1.48f)
            {
                B.RiseTime=-1;
                B.RiseEffort=0;
                if(!B.Failed){B.Knee=0;B.Stumbled=false;}
            }
        }
        B.Step=FMath::FInterpTo(B.Step,0.f,Delta,9);
    }
    else if(B.Stumbled)
    {
        B.Step=FMath::FInterpTo(B.Step,Ramp(.07f,.42f)-Ramp(.81f,1.16f),Delta,28);
    }
    B.Lift=FMath::Sin(PI*B.Step);
}





