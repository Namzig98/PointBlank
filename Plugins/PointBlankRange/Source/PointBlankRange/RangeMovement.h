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

    static FVector Desired(FVector Input,bool Jog,bool Zoom,double Yaw)
    {
        Input=Input.GetClampedToMaxSize(1.);
        const double Forward=Input.X<0?210.:Jog && !Zoom?430.:285.;
        const FVector Target(Input.X*Forward,Input.Y*245.,0);
        return FRotator(0,Yaw,0).RotateVector(Target)*(Zoom?.52:1.);
    }

    FVector Advance(FVector Target,double Dt)
    {
        const FVector Change=Target-Velocity;
        const double Gap=Change.Size();
        if(Gap<.001) {Velocity=Target;return Target*Dt;}
        // Braking into a reversal loads the leading foot before push-off.
        const bool Braking=FVector::DotProduct(Velocity,Change)<0.;
        const double Rate=Braking?2180.:Target.SizeSquared()>300.*300.?1660.:1490.;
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
        const double Sway=Weight*FMath::Sin(Step), Bounce=Weight*FMath::Sin(2.*Step);
        EyeOffset=FRotator(0,Yaw,0).RotateVector(FVector(0,.32*Sway,.52*Bounce-.48*Local.SizeSquared()))*Scale;
        WeaponOffset=FVector(-1.5*Local.X,-1.75*Local.Y+.68*Sway,.64*Bounce-.8*Weight-.6*Local.X)*Scale;
    }
};
