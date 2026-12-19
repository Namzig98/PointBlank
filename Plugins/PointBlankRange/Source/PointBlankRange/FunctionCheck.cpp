#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckFunction(float Delta)
{
    if(Targets.Num()!=3) return;
    TestTime+=Delta;
    auto* D=Targets[0].Get();
    View->SetFieldOfView(55);
    if(TestStage>1 && TestTime>=2.48f && TestTime-Delta<2.48f)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Grip%d.png"),TestStage-1),true,false);
    if(TestTime<2.9f) return;
    TestTime=0;
    if(TestStage>1)
    {
        UE_LOG(LogTemp,Display,TEXT("Function test %d: left %.2f right %.2f hand %d fired %d down %d"),TestStage-1,D->Function.LeftArm,D->Function.RightArm,D->Function.Hand,D->Fired,D->Motion.Drop);

    }
    if(TestStage>=7){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
    if(TestStage<=5)
    {
        Select(TestStage==1?0:2);
        const FName Bone=TestStage<=3?"upperarm_r":"upperarm_l";
        Aim=(D->Body->GetSocketLocation(Bone)-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
        Aim=FRotator(-5,-25.641,0);
    }
    ++TestStage;
}

