#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "PhysicsEngine/BodyInstance.h"
#include "UnrealClient.h"

// Range 09: repeat the same fall for each limb segment and caliber.
// Aim from clear angles above the target, using the normal Fire trace.
void CheckGroundHits(ARangeShooter& S,float Dt)
{
    static const FName Bones[]={"lowerarm_l","calf_r","hand_r","foot_l","upperarm_r","thigh_l"};
    const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("GroundPreview"));
    if(Preview) S.TestStage=3;
    const int Id=(S.TestStage-1)%3;
    const FName Name=Bones[(S.TestStage-1)/3];
    if(S.TestTime==0){S.EnterBay(9);S.Select(1);}
    auto* D=S.Targets[0].Get();
    S.TestTime+=Dt;
    auto Cross=[&](float T){return S.TestTime>=T && S.TestTime-Dt<T;};
    auto Aim=[&](FVector P){S.View->SetRelativeRotation((P-S.View->GetComponentLocation()).Rotation());};
    if(Cross(.65f))
    {
        Aim(D->Body->GetSocketLocation("head")+FVector(0,0,6));
        S.Fire();
        ensureAlways(D->Dead && S.LastHit);
        S.Select(Id);
    }
    const auto* BI=D->Body->GetBodyInstance(Name);
    if(!ensureAlways(BI)){CastChecked<APlayerController>(S.GetController())->ConsoleCommand(TEXT("quit"));return;}
    if(Cross(5.5f))
    {
        const FVector P=BI->GetCOMPosition();
        bool Clear=false;
        for(int I=0;I<16 && !Clear;++I)
        {
            const FVector From=P+FRotator(I<8?50.:77.,45.*I,0).Vector()*165.;
            S.SetActorLocation(From);
            Aim(P);
            FHitResult H;
            const FVector Start=S.View->GetComponentLocation();
            S.GetWorld()->LineTraceSingleByChannel(H,Start,Start+S.View->GetForwardVector()*3000,ECC_Visibility,FCollisionQueryParams(NAME_None,false));
            if(H.GetComponent()!=D->Body || H.BoneName!=Name) continue;
            Clear=true;
        }
        UE_LOG(LogTemp,Display,TEXT("Ground before %s slot=%d clear=%d awake=%d height=%.1f"),*Name.ToString(),Id,Clear,D->Body->IsAnyRigidBodyAwake(),P.Z);
        ensureAlways(!D->IsActorTickEnabled() && D->Body->bPauseAnims);
        ensureAlways(Clear);
        if(Preview) FScreenshotRequest::RequestScreenshot(TEXT("GroundBefore.png"),true,false);
    }
    if(Cross(5.65f))
    {
        S.Fire();
        ensureAlways(S.LastHit && S.Hits==2 && D->Dead);
    }
    if(Preview && Cross(5.8f)) FScreenshotRequest::RequestScreenshot(TEXT("GroundAfter.png"),true,false);
    if(Cross(5.71f) || Cross(5.85f) || Cross(13.65f))
    {
        const double Speed=BI->GetUnrealWorldVelocity().Size();
        UE_LOG(LogTemp,Display,TEXT("Ground result %s slot=%d t=%.2f speed=%.2f spin=%.2f awake=%d"),*Name.ToString(),Id,
            S.TestTime-5.65f,Speed,BI->GetUnrealWorldAngularVelocityInRadians().Size(),D->Body->IsAnyRigidBodyAwake());
        if(S.TestTime<5.8f) ensureAlways(Speed>1. || BI->GetUnrealWorldAngularVelocityInRadians().Size()>.1);
    }
    if(S.TestTime>13.75f)
    {
        S.TestTime=0;
        if(Preview || ++S.TestStage>3*UE_ARRAY_COUNT(Bones)) CastChecked<APlayerController>(S.GetController())->ConsoleCommand(TEXT("quit"));
    }
}
