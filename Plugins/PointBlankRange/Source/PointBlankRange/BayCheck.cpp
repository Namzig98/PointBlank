#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckBays(float Dt)
{
    if(TestTime==0) EnterBay(TestStage==9?1:TestStage);
    TestTime+=Dt;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    auto* D=Targets[0].Get();
    auto Snap=[&](const TCHAR* Step){
        UE_LOG(LogTemp,Display,TEXT("BayTest %d %s count=%d rail=%d y=%.1f speed=%.1f path=%.1f down=%d support=%.2f cover=%d crawl=%.1f fired=%d"),Bay,Step,Targets.Num(),Rail.IsValid(),D->GetActorLocation().Y,D->RunSpeed,D->TravelDistance,D->FallAge>=0,D->SupportAge,D->Searches,D->Stance.Retreat,D->Fired);
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Bay%d%s.png"),TestStage,Step),true,false);
    };
    if(Cross(.35f)){ Picker=TestStage==9; Snap(TEXT("Open")); }
    if(Bay==2 && Cross(1.32f)) Snap(TEXT("Turn"));
    if(Cross(Bay==2?2.62f:.8f) && Bay!=6 && TestStage!=9)
    {
        FVector At=D->Body->GetSocketLocation(Bay==3?"calf_l":"spine_04");
        if(Bay>=7) At.Z+=78;
        View->SetRelativeRotation((At-View->GetComponentLocation()).Rotation());
        Fire();
        View->SetRelativeRotation(Aim);
        Snap(TEXT("Hit"));
    }
    if(Cross(Bay==2?3.4f:2.58f)) Snap(TEXT("React"));
    if(TestTime>(Bay==6?16.f:Bay>=6?10.f:Bay==2?5.f:4.5f))
    {
        Snap(TEXT("End"));
        if(++TestStage>9){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
        TestTime=0;
    }
}

