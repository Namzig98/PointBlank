#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckMomentum(float Dt)
{
    TestTime+=Dt;
    auto Cross=[&](float At){return TestTime>=At && TestTime-Dt<At;};
    if(Targets.Num()!=3) return;
    if(Cross(3.3f) || Cross(6.4f) || Cross(9.6f) || Cross(12.8f))
    {
        ResetTargets();
        ++TestStage;
        return;
    }
    auto* D=Targets[0].Get();
    const float Start=TestStage==1?1.f:TestStage==2?4.f:TestStage==3?7.f:TestStage==4?10.3f:13.5f;
    AutoReact=TestStage==5;
    Duel=TestStage==4;
    auto Shoot=[&](FVector Target){
        Aim=(Target-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
    };
    if(Cross(Start))
    {
        Select(1);
        if(TestStage==4) Shoot(D->GetActorLocation()+D->GetActorRightVector()*64+FVector(0,0,118));
        else Shoot(D->Body->GetSocketLocation(TestStage==2?"upperarm_r":"spine_04"));
    }
    if(TestStage==3 && (Cross(Start+.14f)||Cross(Start+.34f))) Shoot(D->Body->GetSocketLocation("spine_04"));
    if(TestStage==4 && D->Fired==0 && D->RunSpeed>138 && D->Motion.Time<0) Shoot(D->Body->GetSocketLocation("spine_04"));
    Aim=(D->GetActorLocation()+FVector(0,0,102)-View->GetComponentLocation()).Rotation();
    View->SetFieldOfView(57);
    const auto& M=D->Motion;
    if(M.Time>=0 && D->Reaction->State!=ECombatReaction::Collapsed)
    {
        for(float T:{.12f,.25f,.42f,.62f,.8f,1.12f,1.65f})
        {
            if(M.Time<T || M.Time-Dt>=T) continue;
            const auto& S=M.Sway;
            const FVector Head=D->Body->GetSocketTransform("head",RTS_Component).GetLocation();
            const FVector Wrist=D->Body->GetSocketLocation((M.Zone==ERangeZone::Arm?-M.Side:M.Side)>0?"hand_l":"hand_r");
            const FVector Contact=D->Body->GetSocketTransform(M.Bone).TransformPosition(M.LocalContact);
            UE_LOG(LogTemp,Display,TEXT("Sway %d %.2f pitch=%.1f yaw=%.1f hips=%.1f headY=%.1f hand=%.1f travel=%.2f"),
                TestStage,T,S.Trunk.Offset.X,S.Trunk.Offset.Z,S.Hips.Offset.Size(),Head.Y,FVector::Dist(Wrist,Contact),S.Travel.Size());
            if(TestStage==1 || TestStage==4)
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sway%d_%d.png"),TestStage,FMath::RoundToInt(T*100)),true,false);
        }
    }
    if(TestTime>16) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
