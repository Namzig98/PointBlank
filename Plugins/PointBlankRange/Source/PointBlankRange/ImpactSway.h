#pragma once
#include "CoreMinimal.h"

// Pose-space spring. Torso and extremities use degrees, pelvis uses cm.
// Velocity persists across hits, including hits inside the reaction cooldown.
struct FRangeSpring
{
    FVector Offset=FVector::ZeroVector;
    FVector Speed=FVector::ZeroVector;

    void Kick(FVector Impulse,double Limit)
    {
        Speed=(Speed+Impulse).GetClampedToMaxSize(Limit);
    }

    void Advance(double Dt,FVector Target,double Frequency,double Damping,double Limit)
    {
        Speed+=((Target-Offset)*FMath::Square(Frequency)-Speed*(2.*Frequency*Damping))*Dt;
        Offset+=Speed*Dt;
        if(Offset.SizeSquared()>Limit*Limit)
        {
            const FVector N=Offset.GetSafeNormal();
            Offset=N*Limit;
            Speed-=N*FMath::Max(0.,FVector::DotProduct(N,Speed));
        }
    }
};

struct FImpactSway
{
    FRangeSpring Trunk,Hips,HeadLag,ArmLag,Balance,Flinch;
    // Guard balance is separate from injury and the committed fall clock.
    bool bGuardResponse=false, bAnchorFeet=false;
    FVector CatchStep=FVector::ZeroVector;
    FRangeSpring Compression;
    double Sag=0;
    double SagSpeed=0;
    FVector CatchDrive=FVector::ZeroVector;
    double CatchTime=0;
    FVector Travel=FVector::ZeroVector;
    double GuardAfter=.34;
    double ReactionScale=1.;
    double ContactLoad=1.; // Unclipped-by-travel spring input for remote pose playback.

    void Add(FVector Incoming,FVector Point,FVector TravelVelocity,double Side,
             double Strength,bool Arm,bool Leg,bool Belly,bool Head,bool Low,bool GuardResponse=false)
    {
        const double Scale=FMath::Clamp(Strength,.16,1.55)*(Low?.62:1.);
        ContactLoad=Scale;
        const FVector Direction=Incoming.GetSafeNormal2D();
        const double Across=FMath::Clamp(Point.X/25.,-1.,1.);
        const double Lever=FMath::Clamp((Point.X*Direction.Y-Point.Y*Direction.X)/24.,-1.,1.);
        const double Forward=-Direction.Y;
        const double Pitch=Belly?-126.:Leg?65.:Head?174.:Arm?104.:169.;
        const double Twist=Lever*(Arm?242.:158.)-Side*(Arm?48.:69.);
        Travel=TravelVelocity.GetClampedToMaxSize2D(315.)/300.;
        const FVector Rotation(Pitch*Forward-Travel.Y*58.,
            Direction.X*162.+Across*42.+Travel.X*69.+Side*52.,Twist);
        bGuardResponse=GuardResponse;
        if(GuardResponse)
        {
            // A short, local jolt precedes the broader swing. Carry remaining
            // velocity into another strike even during the reaction cooldown.
            const double Depth=FMath::Clamp((Point.Z-80.)/60.,.2,1.);
            // Off-centre rounds twist the shoulder before the pelvis turns.
            // Hits below the belt take more support out of the leg instead.
            const double Load=Scale*(Leg?.54:Arm?.94:1.);
            Flinch.Kick(FVector(Forward*(Belly?-228.:322.)*Depth,
                Direction.X*270.+Across*81.,Lever*(Arm?354.:305.))*Load,460.);
            Compression.Kick(FVector(0,0,-(Leg?133.:Belly?142.:Arm?70.:102.)*Scale),185.);
            if (Arm)
                ArmLag.Kick(FVector(Forward*56.,Across*88.,-Lever*94.)*Scale,172.);
            // Commit to a foot until it lands. Redirect the upper body on
            // subsequent hits rather than switching the support leg midair.
            if(CatchStep.IsNearlyZero())
            {
                const FVector Push=Direction*(Arm?16.:24.)*Scale+Travel*17.;
                CatchStep=Push.GetClampedToMaxSize2D(30.);
                if(FMath::Abs(CatchStep.X)<4.) CatchStep.X=Side*5.;
            }
        }
        Trunk.Kick(Rotation*Scale*(GuardResponse && !Leg?1.14:1.),385.);
        // The slower correction starts as weight arrives on the catching
        // leg. A second hit redirects the remaining effort without resetting it.
        const double FootSide=FMath::Abs(Direction.X)>.56?FMath::Sign(Direction.X):Side;
        const double CatchForce=Scale*(Leg?.44:Arm?.77:1.)*(1.+Travel.Size2D()*.45);
        CatchDrive=(CatchDrive+FVector(-36.,-FootSide*112.,FootSide*78.)*CatchForce).GetClampedToMaxSize(195.);
        if(CatchTime<=0) CatchTime=GuardResponse?.13+.06*Scale:.18;
        Hips.Kick((Direction*(Leg?35.:54.)+FVector(Side*26.,0,0)+Travel*89.)*Scale,147.);
        HeadLag.Kick(Rotation*(Head?.86:-.46)*Scale,185.);
        ArmLag.Kick(Rotation*(-.66*Scale),218.);
        ReactionScale=FMath::Clamp(Scale,.42,1.28);
        GuardAfter=FMath::Clamp(.27+.12*Travel.Size2D()+.05*Scale+(Arm?.045:0.),.27,.48);
    }

    void Advance(double Dt)
    {
        const int Steps=FMath::Clamp(FMath::CeilToInt(Dt*120.),1,24);
        const double H=FMath::Min(Dt,.2)/Steps;
        for(int I=0;I<Steps;++I)
        {
            if(CatchTime>0 && (CatchTime-=H)<=0)
            {
                Balance.Kick(CatchDrive,202.);
                CatchDrive=FVector::ZeroVector;
            }
            if(bGuardResponse)
                Compression.Advance(H,FVector::ZeroVector,8.5,.63,9.);
            Flinch.Advance(H,FVector::ZeroVector,34.,.59,9.);
            Sag=FMath::Min(15.,Sag+SagSpeed*H);
            SagSpeed*=FMath::Exp(-H*7.);
            Balance.Advance(H,FVector::ZeroVector,7.15,bGuardResponse?.53:.29,17.);
            Trunk.Advance(H,FVector::ZeroVector,9.3,bGuardResponse?.46:.27,27.);
            Hips.Advance(H,FVector(Trunk.Offset.Y*.22,-Trunk.Offset.X*.18,0),7.6,.36,14.);
            HeadLag.Advance(H,-(Trunk.Speed+Balance.Speed)*.046,13.8,.43,14.);
            ArmLag.Advance(H,-(Trunk.Speed+Balance.Speed)*.078,9.7,bGuardResponse?.51:.35,24.);
        }
    }
};


