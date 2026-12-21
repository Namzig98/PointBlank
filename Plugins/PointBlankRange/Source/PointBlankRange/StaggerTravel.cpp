#include "PointBlankRange.h"
#include "TravelKeys.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/BodyInstance.h"

namespace
{
FVector Trajectory(const FRangeMotion& M,double Time)
{
    const int Index=M.Zone==ERangeZone::Chest?0:M.Zone==ERangeZone::Belly?1:
        M.Zone==ERangeZone::Head?2:M.Zone==ERangeZone::Arm?(M.Side>0?3:4):(M.Side>0?5:6);
    const double Duration=Index==2?(M.Drop?M.Deadline:.77):1.55;
    const double F=FMath::Clamp(Time/Duration,0.,1.)*9.;
    const int A=FMath::Min(8,FMath::FloorToInt(F));
    const auto& Keys=RangeTravel::Keys[Index];
    auto Read=[&](int I){
        const auto& K=Keys[FMath::Clamp(I,0,9)];
        return FVector(K[0],K[1],K[2]);
    };
    return FMath::CubicInterp(Read(A),.5*(Read(A+1)-Read(A-1)),Read(A+1),.5*(Read(A+2)-Read(A)),F-A);
}
}

// Conserve the along-track part of a stride. A successful catch brakes
// over successive contacts. A trip keeps moving until ground contact.
FVector ARangeDummy::RunningDrift(FVector Flinch,float Dt) const
{
    const auto& M=Motion;
    const double T=M.Time+Dt*.5;
    const bool Leg=M.Zone==ERangeZone::Leg;
    const double Brake=M.Zone==ERangeZone::Arm?.86:Leg?.98:1.12;
    const double Progress=FMath::SmoothStep(.04,M.Drop?double(M.Deadline):Brake,T);
    const double Retained=M.Critical==ERangeCritical::Heart?.12:M.Drop?(Leg?.68:.55):0.;
    const double ForwardSpeed=M.EntrySpeed*FMath::Lerp(1.,Retained,Progress);
    const FVector Across=FVector::VectorPlaneProject(Flinch,RunHeading);
    const double Fade=M.Drop?1.:1.-FMath::SmoothStep(.57,1.15,T);
    return RunHeading*ForwardSpeed+Across*(FMath::SmoothStep(0.,.19,T)*Fade*.74);
}

void ARangeDummy::AdvanceStagger(float Dt)
{
    if(Dt<=0 || Motion.Time>=1.73f || Stance.Grounded || Stance.Knee || Motion.Time<0) return;
    Catching=true;
    const auto& M=Motion;
    const double T=M.Time;
    const bool Head=M.Zone==ERangeZone::Head, Leg=M.Zone==ERangeZone::Leg;
    // Dock navigation resumes after the catch. Never add captured root
    // travel on top of resumed path motion or push a guard off a stair.
    const bool GuardCatch=bExternalOrders && !M.Drop;
    if(GuardCatch && (M.Sway.bAnchorFeet || T>=.48))
    {
        StaggerVelocity=FVector::ZeroVector;
        Catching=false;
        return;
    }
    const FVector Key=Trajectory(M,T+Dt);
    const FVector Rate=(Key-Trajectory(M,T))/Dt;
    const double Power=FMath::Clamp(M.Sway.ReactionScale,.45,1.16);
    // Split recorded sideways travel from inferred depth. In the range the
    // backpedal follows the incoming trace, even for an oblique moving hit.
    const double Back=FMath::Clamp(Rate.Y*1.85,-45.,100.)+
        (Leg?26.:65.)*FMath::SmoothStep(0.,.13,T)*(1.-FMath::SmoothStep(.22,.65,T));
    FVector Local=FVector(Rate.X*(Head?1.25:Leg?1.42:2.1),0,0)+ImpactHeading*Back;
    if(M.Drop)
    {
        const double Tip=FMath::SmoothStep(.48,1.,T/M.Deadline);
        const FVector TipVelocity=M.Critical==ERangeCritical::Neck?
            ImpactHeading*95.+FVector(M.Side*27.,0,0):FVector(M.Side*74.,Head?-51.:84.,0);
        Local=FMath::Lerp(Local,TipVelocity,Tip*.81);
    }
    const FVector Wanted=ImpactFrame.RotateVector(Local*Power).GetClampedToMaxSize(165.);
    StaggerVelocity=FMath::Lerp(StaggerVelocity,Wanted,1.-FMath::Exp(-Dt*(T<.18?5.8:12.)));
    if(M.EntrySpeed>0 && !CarryBlocked)
        StaggerVelocity=RunningDrift(Wanted,Dt);
    const FVector Here=GetActorLocation();
    FVector Move=StaggerVelocity*Dt;
    if(GuardCatch) Move*=1.-FMath::SmoothStep(.15,.48,T+Dt*.5);
    if(!PathClear(Here,Here+Move))
    {
        CarryBlocked=true;
        // Stop the blocked component while allowing a sidestep along cover.
        const FVector X(Move.X,0,0),Y(0,Move.Y,0);
        Move=PathClear(Here,Here+Y)?Y:PathClear(Here,Here+X)?X:FVector::ZeroVector;
        StaggerVelocity=Move/Dt;
    }
    SetActorLocation(Here+Move);
    TravelDistance+=Move.Size2D();
    const float GoalYaw=FMath::Clamp(float(Key.Z*.43+M.Sway.Trunk.Offset.Z*.24),-26.f,26.f);
    const float NewYaw=FMath::FInterpTo(TravelYaw,GoalYaw,Dt,9);
    AddActorWorldRotation(FRotator(0,NewYaw-TravelYaw,0));
    TravelYaw=NewYaw;
    if(T<1.7 && T+Dt>=1.7 && FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
        UE_LOG(LogTemp,Display,TEXT("Catch path zone=%d length=%.1f yaw=%.1f"),int(M.Zone),TravelDistance,TravelYaw);
}

// Called before this frame's actor movement. The skeletal mesh has finished
// the previous animation/physics blend, so the samples include locomotion.
void ARangeDummy::SampleFall(float Dt)
{
    const UPhysicsAsset* Asset=Body->GetPhysicsAsset();
    if(!Asset) return;
    for(const USkeletalBodySetup* Setup:Asset->SkeletalBodySetups)
    {
        if(!Setup || !Body->DoesSocketExist(Setup->BoneName)) continue;
        FFallSample& S=FallSamples.FindOrAdd(Setup->BoneName);
        const FTransform Now=Body->GetSocketTransform(Setup->BoneName);
        if(S.Valid && Dt>0 && Dt<.15f)
        {
            FQuat Change=Now.GetRotation()*S.Last.GetRotation().Inverse();
            Change.Normalize();
            if(Change.W<0) Change=Change*(-1.);
            const double Blend=1.-FMath::Exp(-Dt*22.);
            S.Linear=FMath::Lerp(S.Linear,((Now.GetLocation()-S.Last.GetLocation())/Dt).GetClampedToMaxSize(480.),Blend);
            S.Angular=FMath::Lerp(S.Angular,(Change.ToRotationVector()/Dt).GetClampedToMaxSize(12.),Blend);
        }
        S.Last=Now;
        S.Valid=true;
    }
}

void ARangeDummy::ReleaseFall()
{
    // Keep the presentation frame fixed. The simulated pelvis already
    // carries the body's translation and rotation through the blend.
    Body->PhysicsTransformUpdateMode=EPhysicsTransformUpdateMode::ComponentTransformIsKinematic;
    Reaction->YieldToGravity();
    if(Reaction->State!=ECombatReaction::Collapsed) return;
    FallAge=0;
    if(Motion.Critical==ERangeCritical::Heart) Dead=true;
    Body->SetEnablePhysicsBlending(false);
    // Rotate the moving body around its center. Giving each body the matching
    // tangential velocity avoids a kick confined to one joint.
    const bool Running=Motion.Zone!=ERangeZone::Head && Motion.EntrySpeed>0 && !CarryBlocked && SupportAge<0;
    const FVector Center=Body->GetSocketLocation("pelvis");
    const double Speed=FMath::Max(0.,FVector::DotProduct(StaggerVelocity,RunHeading));
    const FVector Axis=FVector::CrossProduct(FVector::UpVector,RunHeading);
    const double Pitch=Motion.Zone==ERangeZone::Leg?2.85:1.48;
    const bool Guarding=Motion.Critical==ERangeCritical::Neck && Motion.EntrySpeed<110 && !Stance.Grounded && !Stance.Knee;
    const FVector Roll=Guarding?GetActorRightVector()*1.55:Running?(Axis*Pitch+RunHeading*(Motion.Side*1.65))*FMath::Min(1.,Speed/190.):FVector::ZeroVector;
    int Count=0;
    for(const auto& Pair:FallSamples)
    {
        FBodyInstance* BI=Body->GetBodyInstance(Pair.Key);
        if(!BI || !Body->IsSimulatingPhysics(Pair.Key)) continue;
        const auto& S=Pair.Value;
        const FVector Radius=BI->GetCOMPosition()-S.Last.GetLocation();
        const FVector Spin=Guarding?S.Angular*.34:S.Angular;
        const FVector Drift=Guarding?FMath::Lerp(S.Linear,StaggerVelocity-FVector(0,0,90),.72):S.Linear;
        const FVector Velocity=Drift+FVector::CrossProduct(Spin,Radius)
            +FVector::CrossProduct(Roll,BI->GetCOMPosition()-Center);
        BI->SetLinearVelocity(Velocity.GetClampedToMaxSize(510.),false);
        BI->SetAngularVelocityInRadians(Spin+Roll,false);
        ++Count;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
        UE_LOG(LogTemp,Display,TEXT("Gravity handoff %.2f state=%d bodies=%d travel=%.1f pelvis=%s vel=%s spin=%s"),
            Motion.Time,int(Reaction->State),Count,TravelDistance,*Body->GetSocketLocation("pelvis").ToCompactString(),
            *Body->GetPhysicsLinearVelocity("pelvis").ToCompactString(),*Body->GetPhysicsAngularVelocityInRadians("spine_03").ToCompactString());
    BlendFall(0);
    FallSamples.Reset();
}









