#pragma once
#include "CoreMinimal.h"

// Planar movement in cm and seconds. Keep momentum in world space as the view turns.
struct FRangeMovement
{
    FVector Velocity=FVector::ZeroVector;
    FVector WallNormal=FVector::ZeroVector;
    FVector Load=FVector::ZeroVector;
    FVector WeaponOffset=FVector::ZeroVector;
    FVector EyeOffset=FVector::ZeroVector;
    double Step=0, Weight=0, Focus=0;
    enum class EPosture { Standing, Crouched };
    EPosture Posture=EPosture::Standing;
    double Depth=0, CrawlPhase=0, Pull=0, Glance=0;
    // The left hand bears weight for the first 62% of each stroke.
    static constexpr double ContactEnd=.62;
    FVector PlantPoint=FVector::ZeroVector, CrawlHand=FVector::ZeroVector;
    double PlantYaw=0, HandYaw=0;
    bool HasPlant=false;
    double Stroke() const {return CrawlPhase/(2.*PI);}
    double Recovery() const {return FMath::SmoothStep(ContactEnd,1.,Stroke());}
    // Eye drop in cm. Carry vertical velocity into an interrupted transition.
    double DropStart=0, DropRate=0, StartRate=0, DropTime=0, DropDuration=0;
    double Brace=0;
    FVector HipLag=FVector::ZeroVector;
    bool LookingBack=false;
    static constexpr double CrouchDepth=48.;
    double Low() const {return FMath::SmoothStep(0.,CrouchDepth,Depth);}
    double Flat() const {return FMath::SmoothStep(48.,124.,Depth);}
    double DropGoal() const {return Posture==EPosture::Crouched?CrouchDepth:0.;}
    void Toggle(EPosture Requested)
    {
        Posture=Posture==Requested?EPosture::Standing:Requested;
        DropStart=Depth;
        DropTime=0;
        DropDuration=.18+.0058*FMath::Abs(DropGoal()-Depth);
        StartRate=FMath::Clamp(DropRate,-3.*Depth/DropDuration,3.*(CrouchDepth-Depth)/DropDuration);
    }

    static FVector Desired(FVector Input,bool Jog,bool Zoom,double Yaw)
    {
        Input=Input.GetClampedToMaxSize(1.);
        const double Forward=Input.X<0?210.:Jog && !Zoom?430.:285.;
        const FVector Target(Input.X*Forward,Input.Y*245.,0);
        return FRotator(0,Yaw,0).RotateVector(Target)*(Zoom?.52:1.);
    }

    FVector Advance(FVector Target,double Dt,const FVector& Right)
    {
        const FVector Change=Target-Velocity;
        const double Gap=Change.Size();
        if(Gap<.001) {Velocity=Target;return Target*Dt;}
        // Braking into a reversal loads the leading foot before push-off.
        const bool Braking=FVector::DotProduct(Velocity,Change)<0.;
        const double Lateral=FMath::Square(FVector::DotProduct(Change,Right)/Gap);
        const double SideRate=Braking?(Target.IsNearlyZero()?1510.:1830.):1560.;
        const double Rate=FMath::Lerp(Braking?2180.:Target.SizeSquared()>300.*300.?1660.:1490.,SideRate,Lateral);
        const double Ramp=FMath::Min(Dt,Gap/Rate);
        const FVector Old=Velocity;
        Velocity+=Change*(Ramp*Rate/Gap);
        return (Old+Velocity)*(.5*Ramp)+Velocity*(Dt-Ramp);
    }

    void Present(FVector Previous,double Distance,double Yaw,bool Zoom,double Dt)
    {
        const double Speed=Distance/Dt;
        const double Drive=FMath::Clamp(Speed/285.,0.,1.3);
        const double StepLength=FMath::Lerp(61.,112.,FMath::SmoothStep(100.,435.,Speed));
        Step=FMath::Fmod(Step+PI*Distance/StepLength,2.*PI);
        Weight+=(Drive-Weight)*(1.-FMath::Exp(-Dt*16.));
        Focus+=((Zoom?1.:0.)-Focus)*(1.-FMath::Exp(-Dt*17.));
        // Filter in world space so rotating the mouse alone never adds a kick.
        const FVector Force=((Velocity-Previous)/(Dt*1800.)).GetClampedToMaxSize(1.);
        Load+=(Force-Load)*(1.-FMath::Exp(-Dt*15.));
        const FVector Local=FRotator(0,Yaw,0).UnrotateVector(Load);
        const double Scale=1.-.78*Focus;
        // The eyes lead a sidestep. Let the pelvis trail, then carry through braking.
        const FRotator Heading(0,Yaw,0);
        const FVector Right=Heading.RotateVector(FVector::RightVector);
        const double SideSpeed=FVector::DotProduct(Velocity,Right)/245.;
        const double Lead=1.8*SideSpeed+1.2*Local.Y;
        const FVector Trail=Right*(4.1*SideSpeed+5.5*Local.Y)*(1.-Flat());
        HipLag+=(Trail-HipLag)*(1.-FMath::Exp(-Dt*16.));
        const double Sway=Weight*FMath::Sin(Step), Bounce=Weight*FMath::Sin(2.*Step);
        EyeOffset=Heading.RotateVector(FVector(0,.32*Sway+Lead*(1.-Flat()),.52*Bounce-.48*Local.SizeSquared()))*Scale;
        WeaponOffset=FVector(-1.5*Local.X,-1.75*Local.Y+.68*Sway,.64*Bounce-.8*Weight-.6*Local.X)*Scale;
    }
};
