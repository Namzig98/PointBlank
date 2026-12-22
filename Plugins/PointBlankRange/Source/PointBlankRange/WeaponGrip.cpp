#include "PointBlankRange.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

void ARangeDummy::ChangeGrip(int32 PriorHand)
{
    if(DroppedGun || !PriorHand) return;
    Ready=0;
    Muzzle->SetIntensity(0);
    if(!Function.Hand)
    {
        if(!Sidearm->IsVisible() || GunStamp<0)
        {
            Sidearm->SetWorldLocationAndRotation(Body->GetSocketLocation(PriorHand>0?"hand_l":"hand_r"),Body->GetComponentQuat());
            GunSpeed=FVector::ZeroVector;
        }
        ReleaseGun();
        return;
    }
    GivingHand=PriorHand;
    Transfer=0;
    Delay=FMath::Max(Delay,1.65f);
}

void ARangeDummy::UpdateGrip(float Dt)
{
    if(DroppedGun) return;
    GripTime+=Dt;
    if(Transfer>=0)
    {
        Transfer+=Dt;
        if(Transfer>=1.52f) Transfer=-1;
    }
    const float Strain=Function.ArmStrain();
    const float Fatigue=FMath::SmoothStep(.04f,.83f,Strain);
    const float Slip=FMath::Pow(FMath::Max(0.f,FMath::Sin(GripTime*4.7f+.58f*FMath::Sin(GripTime*2.3f))),4.f);
    const float Shock=Motion.Time>=0 && Motion.Zone==ERangeZone::Arm?
        1.f-FMath::SmoothStep(.17f,.86f,SinceImpact):0.f;
    const float Goal=Transfer>=0?.82f:FMath::Clamp(Fatigue*(.23f+.82f*Slip)+Shock*.84f,0.f,1.f);
    GripDip=FMath::Lerp(GripDip,Goal,1.f-FMath::Exp(-Dt*14.f));
    GripShake=Strain*(.6f*FMath::Sin(GripTime*28.f)+.4f*FMath::Sin(GripTime*42.f));
}

// Wait for the final physics-blended wrist transforms. The actor tick still
// sees last frame's hands, which can trail a sudden shoulder recoil.
void ARangeDummy::PlaceGun()
{
    if(DroppedGun || !Sidearm || !Sidearm->IsVisible() || !Function.Hand) return;
    auto Palm=[&](int32 S)
    {
        const FVector Wrist=Body->GetSocketLocation(S>0?"hand_l":"hand_r");
        const FVector Finger=Body->GetSocketLocation(S>0?"middle_01_l":"middle_01_r");
        return FMath::Lerp(Wrist,Finger,.76);
    };
    const double Mix=Transfer<0?1.:FMath::SmoothStep(.64,.94,double(Transfer));
    const FVector Center=Mix>=1.?Palm(Function.Hand):FMath::Lerp(Palm(GivingHand),Palm(Function.Hand),Mix);
    const FQuat Direction=PistolAim.Quaternion();
    // Gangman's metacarpals sit behind the grip. Mirror the palm offset
    // through the transfer so the pistol stays between the receiving fingers.
    const double HandSide=Mix>=1.?double(Function.Hand):FMath::Lerp(double(GivingHand),double(Function.Hand),Mix);
    const FVector Offset=Body->ComponentHasTag(TEXT("Gangman"))?
        FVector(0.,HandSide*2.,-1.5):FVector(1.,0.,3.);
    const FVector Position=Center+Direction.RotateVector(Offset);
    const FQuat Rotation=Direction*FRotator(0,-90,0).Quaternion();
    Sidearm->SetWorldLocationAndRotation(Position,Rotation);
    Muzzle->SetWorldLocation(Position+PistolAim.Vector()*17.);
    const double Now=GetWorld()->GetTimeSeconds();
    if(GunStamp>=0 && Now>GunStamp && Now-GunStamp<.1)
        GunSpeed=FMath::Lerp(GunSpeed,((Position-LastGun)/(Now-GunStamp)).GetClampedToMaxSize(235.),.44);
    LastGun=Position;
    GunStamp=Now;
}

void ARangeDummy::ReleaseGun()
{
    Transfer=-1;
    Moving=Hiding=HasBend=Replan=false;
    Relocate=TravelSpeed=0;
    RoundsLeft=0;
    Think=0;
    Retreating=false;
    HasEdge=false;
    Ready=0;
    Muzzle->SetIntensity(0);
    Sidearm->SetVisibility(true);
    // Use a lightweight collision proxy even when the weapon asset has no
    // simple collision. It belongs to the target, so resetting clears it.
    const FBoxSphereBounds Bounds=Sidearm->CalcBounds(FTransform::Identity);
    const FTransform Gun=Sidearm->GetComponentTransform();
    DroppedGun=NewObject<UBoxComponent>(this);
    DroppedGun->SetBoxExtent(Bounds.BoxExtent.ComponentMax(FVector(1.6)));
    DroppedGun->SetWorldLocationAndRotation(Gun.TransformPosition(Bounds.Origin),Gun.GetRotation());
    DroppedGun->SetCollisionObjectType(ECC_PhysicsBody);
    DroppedGun->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
    DroppedGun->SetCollisionResponseToAllChannels(ECR_Ignore);
    DroppedGun->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    DroppedGun->SetLinearDamping(.2f);
    DroppedGun->SetAngularDamping(1.4f);
    DroppedGun->RegisterComponent();
    Sidearm->AttachToComponent(DroppedGun,FAttachmentTransformRules::KeepWorldTransform);
    DroppedGun->SetSimulatePhysics(true);
    DroppedGun->SetPhysicsLinearVelocity(GunSpeed.GetClampedToMaxSize(42.)-GetActorForwardVector()*28.+FVector(0,0,-35));
    DroppedGun->SetPhysicsAngularVelocityInDegrees(Gun.GetRotation().GetAxisY()*255.+GetActorRightVector()*95.+FVector(0,0,72));
}

