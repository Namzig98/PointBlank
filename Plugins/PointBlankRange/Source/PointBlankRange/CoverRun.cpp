#include "PointBlankRange.h"
#include "Engine/World.h"
#include "EngineUtils.h"

float ARangeDummy::Caution() const
{
    const float Injury=Function.ArmStrain()*.46f+Function.LegStrain()*.63f+FMath::Min(Load,1.f)*.24f;
    return FMath::Clamp(Injury+Pressure*.45f+ExposureRisk*.4f,0.f,1.f);
}

float ARangeDummy::SidestepTime() const
{
    const float Base=Retreating?FMath::Lerp(.34f,.235f,Caution()):.4f;
    return Base*(1.f+.38f*Function.Limp());
}

void ARangeDummy::VaryTiming()
{
    HideFor=FMath::FRandRange(.78f,1.52f);
    HideTime=ExposedTime=0;
    RoundsLeft=0;
    Retreating=false;
}

void ARangeDummy::FinishPeek(bool Blocked)
{
    Retreating=true;
    RoundsLeft=0;
    if(Blocked)
    {
        FailedEdge=PeekSpot;
        RetryEdge=4.f;
    }
}

// Called by both the lateral step and the prone push-up. Count real shots,
// so a long step or slow off-hand raise doesn't consume the firing window.
bool ARangeDummy::WantExposure(float Dt,float Extension)
{
    if(DroppedGun) return false;
    if(Retreating)
    {
        if(Extension<=.001f) VaryTiming();
        return false;
    }
    if(!Engaged || !Function.Hand || Motion.Drop || SinceImpact<ResumeTime())
    {
        if(RoundsLeft) FinishPeek(false);
        return false;
    }
    // Break exposure even before the first shot if this edge is taking fire.
    if(StayLow>0)
    {
        if(RoundsLeft || Extension>.01f) FinishPeek(false);
        return false;
    }
    if(!RoundsLeft)
    {
        if(WaitingForFire) return false;
        HideTime+=Dt;
        if(!HasEdge)
        {
            if(HideTime>1.6f) RequestSearch();
            return false;
        }
        if((!Suppressing && HideTime<HideFor+.54f*Caution()) || Delay>.32f) return false;
        // Let another visible shooter finish a volley, but never wait
        // indefinitely for a quiet moment.
        if(!Suppressing && HideTime<HideFor+.85f)
            for(TActorIterator<ARangeDummy> It(GetWorld());It;++It)
                if(*It!=this && It->Engaged && It->RoundsLeft && !It->Motion.Drop &&
                    FVector::Dist2D(It->GetActorLocation(),GetActorLocation())<1800) return false;
        BurstStart=Fired;
        RoundsLeft=Suppressing?11:Caution()>.68f?1:Caution()>.26f || Function.Grip()<.6f?2:FMath::RandRange(2,3);
    }
    if(Extension>.96f) ExposedTime+=Dt;
    if((Fired>BurstStart && Pressure>.7f && ShotAge>.14f) || ExposedTime>(Suppressing?3.95f:2.35f) ||
       (ExposedTime>.85f && Fired==BurstStart && Delay<=0 && !Stance.Clear))
    {
        FinishPeek(Fired==BurstStart);
        return false;
    }
    return true;
}

void ARangeDummy::TurnToward(float Heading,float Dt)
{
    const float Yaw=GetActorRotation().Yaw;
    const float Error=FMath::FindDeltaAngleDegrees(Yaw,Heading);
    const float Wanted=FMath::Clamp(Error*9.f,-269.f,269.f);
    TurnRate=FMath::FInterpConstantTo(TurnRate,Wanted,Dt,1520.f);
    const float Step=FMath::Clamp(TurnRate*Dt,FMath::Min(0.f,Error),FMath::Max(0.f,Error));
    SetActorRotation(FRotator(0,Yaw+Step,0));
}

void ARangeDummy::RunToCover(float Dt)
{
    auto& B=Stance;
    JogWeight=FMath::FInterpTo(JogWeight,FMath::SmoothStep(0.f,175.f,RunSpeed)*(1.f-.7f*Function.Limp()),Dt,14);
    if(!Moving) TravelSpeed=0;
    if(!Moving && !Hiding && Relocate<=0) TurnRate=0;
    RunVelocity=FVector::ZeroVector;
    RunSpeed=0;
    LateralSpeed=0;
    // Allow a mobile survivor to turn the recoil into an escape step.
    // Leave the full catch window for leg hits and scripted falls.
    const float Gather=Motion.Zone==ERangeZone::Arm?.44f:Motion.Zone==ERangeZone::Leg?1.78f:.79f;
    if(!NeedCover || Motion.Drop || B.Grounded || B.Knee || !B.Stable() || SinceImpact<Gather)
    {
        if(!B.Grounded && (Moving || Hiding || Relocate>0)) RequestSearch();
        return;
    }
    if(Think<=0 && (Replan || (!Moving && !Hiding && Relocate<=0)))
    {
        if(!ChooseCover())
        {
            HideTime=0;
            Relocate=0;
            TurnToward((GetActorLocation()-AimPoint).Rotation().Yaw,Dt);
            return;
        }
        Moving=true;
        Hiding=false;
        HideTime=0;
        Relocate=0;
    }
    if(Replan || (!Moving && !Hiding && Relocate==0)) return;
    const FVector Here=GetActorLocation();
    const float Face=(Here-AimPoint).Rotation().Yaw;
    if(!Moving)
    {
        const bool Show=WantExposure(Dt,Relocate);
        if(Replan) return;
        const float Span=FMath::Max(1.f,float(FVector::Dist2D(CrawlGoal,PeekSpot)));
        const int Pairs=FMath::CeilToInt(Span/32.f);
        Relocate=FMath::FInterpConstantTo(Relocate,Show?1.f:0.f,Dt,1.f/(SidestepTime()*Pairs));
        const float Progress=Relocate*Pairs;
        const float Phase=FMath::Frac(Progress);
        const float Step=(FMath::FloorToFloat(Progress)+FMath::Lerp(Phase,FMath::SmoothStep(0.f,1.f,Phase),.52f))/Pairs;
        const FVector Next=FMath::Lerp(CrawlGoal,PeekSpot,Step);
        if(!PathClear(Here,Next)){RequestSearch();return;}
        LateralSpeed=FVector::DotProduct(Next-Here,GetActorRightVector())/FMath::Max(.001f,Dt);
        SetActorLocation(Next);
        TurnToward(Face,Dt);
        Hiding=Relocate<.99f;
        return;
    }
    FollowRoute(Dt);
}

void ARangeDummy::RunAway(float Dt)
{
    JogWeight=FMath::FInterpTo(JogWeight,FMath::SmoothStep(0.f,175.f,RunSpeed)*(1.f-.7f*Function.Limp()),Dt,14);
    RunVelocity=FVector::ZeroVector;
    RunSpeed=LateralSpeed=Relocate=0;
    const bool Launch=!DeadLeg() && Motion.Zone==ERangeZone::Arm && SinceImpact>.28f;
    if(Motion.Drop || (Motion.Time>=0 && !Launch) || (Stance.Knee && !DeadLeg()) || !Stance.Stable())
    {
        Moving=false;
        TravelSpeed=TurnRate=0;
        return;
    }
    NeedCover=true;
    AimPoint=EscapeFrom;
    Think-=Dt;
    if(Think<=0)
    {
        FVector Edge;
        float Rating=0;
        bool Fire=false;
        if(Hiding || Moving)
        {
            if(!EvaluateCover(Hiding?GetActorLocation():CrawlGoal,Fire,Edge,Rating))
                Moving=Hiding=false;
            Think=.37f;
        }
        if(!Moving && !Hiding)
        {
            if(!ChooseCover()){TravelSpeed=TurnRate=0;return;}
            if(Launch && Motion.Time>=0)
                TravelSpeed=FMath::Clamp(float(StaggerVelocity.Size2D())*1.6f,64.f,255.f);
            Moving=true;
        }
    }
    if(!Moving){TravelSpeed=TurnRate=0;return;}
    // Cut a corner only once the whole capsule can clear the obstacle.
    if(HasBend && FVector::Dist2D(GetActorLocation(),BendPoint)<110. && PathClear(GetActorLocation(),CrawlGoal))
        HasBend=false;
    FollowRoute(Dt);
    if(Hiding){Think=0;TurnRate=0;}
}

void ARangeDummy::FollowRoute(float Dt)
{
    const FVector Here=GetActorLocation();
    const FVector Goal=HasBend?BendPoint:CrawlGoal;
    const double Left=FVector::Dist2D(Here,Goal);
    if(Left<2)
    {
        if(!HasBend) TravelSpeed=0;
        if(HasBend) HasBend=false;
        else {Moving=false;Hiding=true;}
        return;
    }
    FVector Direction=(Here-Goal).GetSafeNormal2D();
    if(!DeadLeg() && HasBend && Left<105.)
    {
        const FVector Exit=(Goal-CrawlGoal).GetSafeNormal2D();
        Direction=FMath::Lerp(Direction,Exit,1.-FMath::SmoothStep(0.,105.,Left)).GetSafeNormal2D();
    }
    const float Heading=Direction.Rotation().Yaw;
    TurnToward(Heading,Dt);
    const float Turn=GetActorRotation().Yaw;

    const float Error=FMath::Abs(FMath::FindDeltaAngleDegrees(Turn,Heading));
    if(DeadLeg())
    {
        // Advance over the loaded good foot, then swing it through while the
        // other toe trails. Share the stroke curve with the foot solver.
        auto& B=Stance;
        if(B.DragWeight<.6f || Error>48.f) return;
        const float Strength=FMath::Max(Function.LeftLeg,Function.RightLeg);
        const double Before=B.DragPhase;
        const double After=Before+Dt*(.83+.91*Strength);
        const double Progress=FMath::FloorToDouble(After)+B.DragProgress(FMath::Frac(After))-B.DragProgress(Before);
        const FVector Next=Here+(Goal-Here).GetSafeNormal2D()*FMath::Min(Left,43.*Progress);
        if(!PathClear(Here,Next)){RequestSearch();Think=0;return;}
        B.DragPhase=FMath::Frac(After);
        SetActorLocation(Next);
        return;
    }
    if(Bay==2 && !DroppedGun && Error>24) return;
    const float Limp=Function.Limp();
    const float PushOff=FMath::Max(Injuries.At(ERangePart::FootL),Injuries.At(ERangePart::FootR));
    const float SpeedLimit=(DroppedGun?345.f:300.f)*FMath::Min(Function.LeftLeg,Function.RightLeg)*
        (1.f-.28f*Limp)*(1.f-.22f*PushOff-.12f*Injuries.At(ERangePart::Pelvis));
    const float Brake=FMath::Sqrt(2.f*1120.f*float(Left)+(HasBend?145.f*145.f:0.f));
    TravelSpeed=FMath::FInterpConstantTo(TravelSpeed,FMath::Min(SpeedLimit,Brake),Dt,1050.f*(1.f-.67f*Limp));
    // Hesitate under load without braking the underlying route planner.
    // Push off sideways during the turn and lengthen the stride as the hips align.
    const float Drive=DroppedGun || Bay!=2?1.f-.68f*FMath::SmoothStep(12.f,122.f,Error):1.f;
    RunSpeed=TravelSpeed*(1.f-.46f*LimpLoad)*Drive;
    const FVector Next=Here+(Goal-Here).GetSafeNormal2D()*FMath::Min(Left,double(Dt*RunSpeed));
    if(!PathClear(Here,Next)){RequestSearch();return;}
    RunVelocity=(Next-Here)/FMath::Max(.001f,Dt);
    SetActorLocation(Next);
}














