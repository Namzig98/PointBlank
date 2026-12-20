#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "DrawDebugHelpers.h"

void ARangeDummy::UpdateBalance(float Delta)
{
    if(Delta<=0 || Reaction->State==ECombatReaction::Collapsed) return;
    const FVector Center=Body->GetSkeletalCenterOfMass();
    const FVector Feet=.5*(Body->GetSocketLocation("foot_l")+Body->GetSocketLocation("foot_r"));
    // Short prediction horizon, sampled after the previous physics step. Freeze before foot contact.
    const FVector Velocity=((Center-LastCenter)/Delta).GetClampedToMaxSize(155);
    LastCenter=Center;
    FVector Predicted=Body->GetComponentTransform().InverseTransformVectorNoScale(Center-Feet+Velocity*.12);
    Predicted.Z=0;
    if(Stance.Age<.28f && Stance.Stumbled && !Stance.Knee)
        Stance.Correction=FMath::VInterpTo(Stance.Correction,Predicted.GetClampedToMaxSize(8),Delta,14);
    Motion.CatchOffset=FMath::VInterpTo(Motion.CatchOffset,Predicted.GetClampedToMaxSize(12),Delta,12);
}

void ARangeDummy::UpdateReturnFire(float Delta)
{
    Delay=FMath::Max(0.f,Delay-Delta);
    ShotAge+=Delta;
    const bool Down=Reaction->State==ECombatReaction::Collapsed || Motion.Drop;
    const bool Active=Engaged && !Down && Function.Hand!=0;
    if(DroppedGun){Ready=0; Stance.Clear=false; Muzzle->SetIntensity(0);return;}
    const bool Raise=Active && Transfer<0 && CanShoot() && Stance.Stable() && SinceImpact>ResumeTime() &&
        (!Stance.Grounded || (Stance.Arrived && Stance.Peek>.44f));
    Stance.Clear=false;
    const bool Left=Function.Hand>0;
    const float Shoulder=Injuries.At(Left?ERangePart::ShoulderL:ERangePart::ShoulderR);
    const float Elbow=Injuries.At(Left?ERangePart::ElbowL:ERangePart::ElbowR);
    const float LiftRate=Function.RaiseRate()/(1.f+.75f*Shoulder+.56f*Elbow);
    Ready=FMath::FInterpConstantTo(Ready,Raise?1.f:0.f,Delta,Raise?LiftRate:3.45f);
    const bool Carry=Active && !Stance.Grounded && !Stance.Knee && SinceImpact>ResumeTime() && (Moving || AtCover());
    const bool Handling=!Down && Function.Hand && (Bay==3 || DeadLeg() || Transfer>=0 ||
        (Engaged && (Carry || Ready>.12f || (!Stance.Grounded && Function.ArmStrain()>0))));
    Sidearm->SetVisibility(Handling);
    Muzzle->SetIntensity(0);
    if(!Handling) return;
    const double T=GetWorld()->GetTimeSeconds();
    const FVector Wrist=Body->GetSocketLocation(Function.Hand>0?"hand_l":"hand_r");
    const float Forearm=Injuries.At(Left?ERangePart::ForearmL:ERangePart::ForearmR);
    const float Drift=Function.Sway()+Forearm*2.5f+Elbow*.85f+(Stance.Grounded?1.1f:0.f);
    FRotator Dir=(AimPoint-Wrist).Rotation();
    const double AimBlend=FMath::SmoothStep(0.,1.,double(Ready));
    if(Carry || DeadLeg() || Stance.Grounded)
    {
        const float Facing=GetActorRotation().Yaw+180;
        Dir.Yaw=Facing+AimBlend*FMath::FindDeltaAngleDegrees(double(Facing),Dir.Yaw);
    }
    Dir.Yaw+=Drift*FMath::Sin(T*4.1);
    Dir.Pitch+=Drift*FMath::Cos(T*3.3)-36*(1-AimBlend);
    Dir.Pitch-=GripDip*16.+GripShake*3.;
    if(Stance.Grounded)
        Dir.Pitch=FMath::Lerp(Dir.Pitch,1.,(1.-AimBlend)*double(Stance.Roll));
    const double GripSide=Transfer<0?double(Function.Hand):FMath::Lerp(double(GivingHand),double(Function.Hand),FMath::SmoothStep(.64,.94,double(Transfer)));
    Dir.Roll=GripSide*(GripDip*23.+GripShake*9.);
    const FVector Bore=Wrist+Dir.Vector()*24;
    const FCollisionQueryParams Query(NAME_None,false,this);
    if(Raise && !Hiding && (LastSeen<.7f || ContactAge<1.1f || (Suppressing && ContactAge<4.f)) && (!AtCover() || ExposedTime>.28f) && Ready>.98f && (!Stance.Grounded || Stance.Peek>.94f))
    {
        Stance.Clear=!GetWorld()->LineTraceTestByChannel(Wrist,AimPoint,ECC_Visibility,Query)
            && !GetWorld()->LineTraceTestByChannel(Wrist,Bore+Dir.Vector()*FVector::Dist(Bore,AimPoint),ECC_Visibility,Query);
    }
    if(Stance.Clear && Delay<=0 && HasAuthority())
    {
        ShotAge=0;
        ++Fired;
        Delay=Function.Interval()+(Stance.Grounded?.48f:Stance.Knee?.23f:0.f);
        if(RoundsLeft>0)
        {
            if(--RoundsLeft==0) FinishPeek(false);
            else Delay=FMath::FRandRange(.27f,.38f)+.36f*(Function.Interval()-.76f)+(Stance.Grounded?.11f:0.f);
        }
        if(Report) UGameplayStatics::PlaySoundAtLocation(this,Report,Wrist,.46f,FMath::FRandRange(.79f,.9f));
        if(FParse::Param(FCommandLine::Get(),TEXT("EngagementCheck")))
            UE_LOG(LogTemp,Display,TEXT("Response %s count=%d left=%d extend=%.2f pressure=%.2f sound=%d"),*GetName(),Fired,RoundsLeft,Relocate,Pressure,Report!=nullptr);
        const FVector Start=Wrist+Dir.Vector()*24;
        const FVector End=Start+Dir.Vector()*2400;
        FHitResult Hit;
        GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
        const double VisibleLength=FMath::Min(FVector::Dist(Start,AimPoint)*.82,Hit.bBlockingHit?double(Hit.Distance):2400.);
        DrawDebugLine(GetWorld(),Start,Start+Dir.Vector()*VisibleLength,FColor(255,184,72),false,.09f,0,.32f);
    }
    Dir.Pitch+=(1-FMath::SmoothStep(.025f,.21f,ShotAge))*(6.+Function.ArmStrain()*5.);
    PistolAim=Transfer>=0?FMath::RInterpTo(PistolAim,Dir,Delta,9.f):Dir;
    if(ShotAge<.085f)
    {
        Muzzle->SetIntensity(520*FMath::Max(0.f,1-ShotAge/.085f));

    }
}











