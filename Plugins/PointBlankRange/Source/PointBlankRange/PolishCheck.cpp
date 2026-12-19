#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckPolish(float Dt)
{
    TestTime+=Dt;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    if(Targets.Num()!=3) return;
    auto* P=Targets[1].Get();
    if(Cross(1))
    {
        Aim=(P->GetActorLocation()+FVector(0,66,110)-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
    }
    if(Cross(10)) SetActorLocation(FVector(0,-260,163));
    Aim=(P->GetActorLocation()+FVector(0,0,110)-View->GetComponentLocation()).Rotation();
    View->SetFieldOfView(39);
    for(float T:{1.1f,1.7f,2.4f,3.2f,5.f,9.f,10.1f,13.f,17.f})
        if(Cross(T))
            for(ARangeDummy* D:Targets)
                UE_LOG(LogTemp,Display,TEXT("Sense %.1f %s alert=%d speed=%.0f seen=%.2f aimY=%.0f fired=%d"),T,*D->GetName(),D->Engaged,D->RunSpeed,D->LastSeen,D->AimPoint.Y,D->Fired);
    if(TestStage==1 && P->RunSpeed>155)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("PolishRun.png"),true,false);
        TestStage=2;
    }
    if(TestStage<=2 && P->Ready>.99f && P->Relocate>.99f && P->ExposedTime>.22f && P->ShotAge>.25f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("PolishAim.png"),true,false);
        TestStage=3;
    }
    if(TestStage==3 && P->Fired && P->Hiding && P->Relocate<.12f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("PolishBack.png"),true,false);
        TestStage=4;
    }
    if(TestTime>17.3f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}

