#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void ARangeDummy::InterruptRise()
{
    if(!Stance.Rising()) return;
    Stance.RiseTime=-1;
    Stance.Attempted=false;
    Stance.Failed=false;
    Stance.Age=0;
    Stance.Settle=1.1f;
}

void ARangeDummy::AdvanceGround(float Delta)
{
    auto& B=Stance;
    const int32 Arms=int32(Function.LeftArm>=Function.MinimumGrip)+int32(Function.RightArm>=Function.MinimumGrip);
    if(B.GroundTime==0 || (Replan && Think<=0))
    {
        Moving=Hiding=false;
        Relocate=0;
        B.Blocked=!ChooseCover();
        // Avoid two full turns for a few centimetres of extra cover.
        if(!B.Blocked && B.Roll>=1 && FVector::Dist2D(GetActorLocation(),CrawlGoal)<25)
        {
            bool Open=false;
            float Score=0;
            FVector Edge;
            if(EvaluateCover(GetActorLocation(),Open,Edge,Score) && Open)
            {
                CrawlGoal=GetActorLocation();
                PeekSpot=Edge;
                HasBend=false;
                HasEdge=true;
            }
        }
        B.Arrived=false;
        B.CoverTime=0;
        B.Protected=false;
    }
    B.GroundTime+=Delta;
    if(B.LandingTime>0 && !Motion.Drop)
    {
        const float T=B.GroundTime/B.LandingTime;
        // Fall from the supported hip height, catch on the forearms and
        // absorb the remaining velocity before bearing weight again.
        B.FloorBlend=FMath::Min(1.f,T*T);
        B.Roll=FMath::SmoothStep(.08f,1.f,T);
        const float SinceContact=FMath::Max(0.f,B.GroundTime-B.LandingTime);
        B.LandingLoad=FMath::Exp(-SinceContact*10.f)*FMath::Sin(SinceContact*23.f);
        const FVector Carry=B.FallCarry*(Delta*(1.f-FMath::SmoothStep(.58f,1.19f,T)));
        if(!Carry.IsNearlyZero() && PathClear(GetActorLocation(),GetActorLocation()+Carry))
            AddActorWorldOffset(Carry);
        else B.FallCarry=FVector::ZeroVector;
    }
    else
    {
        B.FloorBlend=FMath::SmoothStep(.04f,.85f,B.GroundTime);
        B.Roll=FMath::SmoothStep(.59f,1.55f,B.GroundTime);
    }
    B.StrokeWeight=FMath::FInterpConstantTo(B.StrokeWeight,B.Pulling?1.f:0.f,Delta,5.f);
    B.Pulling=false;
    if(Motion.Drop) return;
    if(bExternalOrders)
    {
        B.Peek=FMath::FInterpConstantTo(B.Peek,B.Clear?1.f:0.f,Delta,3.f);
        if(B.Clear || B.Peek>0)
        {
            B.GroundYawRate=B.PullSpeed=0;
            return;
        }
    }
    const FVector Here=GetActorLocation();
    const FVector Target=HasBend?BendPoint:CrawlGoal;
    const double Remaining=FVector::Dist2D(Target,Here);
    const float Face=(Here-AimPoint).Rotation().Yaw;
    if(!Arms || B.Blocked || Replan)
    {
        B.GroundYawRate=B.PullSpeed=0;
        B.Peek=FMath::FInterpConstantTo(B.Peek,0.f,Delta,3);
        return;
    }

    // The heading has inertia independent of the hand exchange. Begin
    // steering as the chest descends, then draw the hips into the pull.
    const bool Both=Arms==2;
    const float Contact=FMath::SmoothStep(.22f,.76f,B.Roll);
    const float Current=GetActorRotation().Yaw;
    const float Travel=(Here-Target).Rotation().Yaw;
    // Start looking back during the last pull into shelter, while the
    // existing route still controls translation and collision.
    const float Finish=HasBend?0.f:1.f-FMath::SmoothStep(0.f,19.f,float(Remaining));
    const float Heading=B.Arrived?Face:Travel+Finish*FMath::Clamp(FMath::FindDeltaAngleDegrees(Travel,Face),-30.f,30.f);
    const float Error=FMath::FindDeltaAngleDegrees(Current,Heading);
    const float MaxRate=Both?83.f:54.f;
    const bool Free=SinceImpact>.35f && Ready<.1f &&
        (B.LandingTime<=0 || B.GroundTime>B.LandingTime+.14f);
    const float Desired=Free?Contact*FMath::Clamp(Error*3.f,-MaxRate,MaxRate):0.f;
    const float Prev=B.GroundYawRate;
    B.GroundYawRate+=(Desired-Prev)*(1.f-FMath::Exp(-Delta*12.f));
    float StepYaw=(Prev+B.GroundYawRate)*.5f*Delta;
    if(Error*StepYaw>=0 && FMath::Abs(StepYaw)>=FMath::Abs(Error))
    {
        StepYaw=Error;
        B.GroundYawRate=0;
    }
    if(!FMath::IsNearlyZero(StepYaw)) SetActorRotation(FRotator(0,Current+StepYaw,0));

    const float Steer=FMath::Min(1.f,FMath::Abs(B.GroundYawRate)/MaxRate);
    const float Align=1.f-FMath::SmoothStep(12.f,78.f,FMath::Abs(Error));
    const float Effort=Free?Contact*FMath::Max(Steer,B.Arrived?0.f:Align):0.f;
    const float Before=B.Cycle;
    if(Effort>.01f || FMath::Abs(B.GroundYawRate)>2.f)
    {
        B.Pulling=true;
        B.Cycle+=Delta*(Both?1.68f:1.14f)*(1.f+.26f*Steer);
    }
    // Integrate only the loaded portion of each elbow stroke. During the
    // recovery reach the actor holds position while the shoulders advance.
    const double Loaded=B.PullDistance(B.Cycle,Both)-B.PullDistance(Before,Both);
    const float Brake=HasBend?1.f:.35f+.65f*FMath::SmoothStep(0.f,16.f,float(Remaining));
    const double Draw=Loaded*(Both?24.:18.)*Align*Brake*
        FMath::SmoothStep(.59f,.95f,B.Roll)*B.StrokeWeight;
    B.PullSpeed=Delta>0 && !B.Arrived?Draw/Delta:0;
    if(!B.Arrived)
    {
        if(Remaining<2.){if(HasBend) HasBend=false; else B.Arrived=true; return;}
        if(B.PullSpeed<.01f) return;
        const double Step=FMath::Min(Remaining,double(B.PullSpeed*Delta));
        const FVector Move=(Target-Here).GetSafeNormal2D()*Step;
        const FVector Z(0,0,36);
        if(GetWorld()->SweepTestByChannel(Here+Z,Here+Z+Move,FQuat::Identity,ECC_Visibility,
              FCollisionShape::MakeSphere(30),FCollisionQueryParams(NAME_None,false,this)))
        {
            B.Blocked=true;
            return;
        }
        AddActorWorldOffset(Move);
        B.Retreat+=Step;
        if(Remaining-Step<.1){if(HasBend) HasBend=false; else B.Arrived=true;}
        return;
    }
    B.CoverTime+=Delta;
    if(B.Roll<1 || SinceImpact<.48f || FMath::Abs(Error)>3.f || FMath::Abs(B.GroundYawRate)>5.f)
    {
        B.CoverTime=0;
        B.Peek=FMath::FInterpConstantTo(B.Peek,0.f,Delta,4);
        return;
    }
    const FVector Low=Here-GetActorForwardVector()*62+FVector(0,0,13);
    B.Protected=GetWorld()->LineTraceTestByChannel(Low,AimPoint,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
    const bool Expose=!bExternalOrders && WantExposure(Delta,B.Peek);
    B.Peek=FMath::FInterpConstantTo(B.Peek,Expose?1.f:0.f,Delta,2.65f);
}









