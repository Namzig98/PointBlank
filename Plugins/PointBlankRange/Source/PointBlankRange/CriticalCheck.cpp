#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckCritical(float Dt)
{
    if(TestTime==0)
    {
        if(Bay!=9) EnterBay(9);
        ShowBack=TestStage==4;
        ResetTargets();
    }
    TestTime+=Dt;
    auto* D=Targets[0].Get();
    auto At=[&](FName N){return D->Body->GetSocketLocation(N);};
    const float T=TestTime-.75f;
    if(T>=-.28f && T-Dt<-.28f)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Guide%d.png"),TestStage),true,false);
    if(T>=0 && T-Dt<0)
    {
        FVector Goal=TestStage==1?At("head")+FVector(0,0,6):TestStage==2?D->HeartCenter():
            TestStage==3?FMath::Lerp(At("neck_01"),At("head"),.32):At("spine_04");
        UE_LOG(LogTemp,Display,TEXT("Critical aim %d %s neck=%s head=%s heart=%s"),TestStage,*Goal.ToCompactString(),*At("neck_01").ToCompactString(),*At("head").ToCompactString(),*D->HeartCenter().ToCompactString());
        View->SetRelativeRotation((Goal-View->GetComponentLocation()).Rotation());
        Fire();
    }
    const FVector Center=FMath::Lerp(At("pelvis"),At("neck_01"),.55);
    View->SetRelativeRotation((Center-View->GetComponentLocation()).Rotation());
    View->SetFieldOfView(55);
    for(float Age:{.1f,.55f,1.25f,1.65f,2.75f,3.65f})
        if(T>=Age && T-Dt<Age)
        {
            UE_LOG(LogTemp,Display,TEXT("Critical sample %d %.2f %s dead=%d fall=%.2f hip=%.1f"),TestStage,T,D->CriticalStatus(),D->Dead,D->FallAge,At("pelvis").Z);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Crit%d_%d.png"),TestStage,FMath::RoundToInt(Age*100)),true,false);
        }
    if(T>3.95f)
    {
        TestTime=0;
        if(++TestStage>5) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
    }
}


