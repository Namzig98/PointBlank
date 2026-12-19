#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckSquad(float Dt)
{
    TestTime+=Dt;
    if(Targets.Num()!=3) return;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    auto Shoot=[&](FVector Point){
        Aim=(Point-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
    };
    if(Cross(10)){ResetTargets();return;}
    if(Cross(1) || Cross(10.6f))
        Shoot(Targets[1]->GetActorLocation()+FVector(0,66,110));
    if(Launched && Runner.IsValid() && Support.IsValid())
    {
        if(TestTime<10 && TestStage==1 && Runner->RunSpeed>0 && Support->Fired>=StartShots+5 && Support->ShotAge<.06f)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Squad.png"),true,false);
            ++TestStage;
        }
        if(TestTime>10 && TestTime<19 && TestStage<3 && Runner->RunSpeed>0)
        {
            Shoot(Support->Body->GetSocketLocation("spine_04"));
            TestStage=3;
        }
    }
    Aim=FRotator(-4,Runner.IsValid()?(Runner->GetActorLocation().Y<0?-20:8):0,0);
    View->SetFieldOfView(112);
    if(Cross(9) || Cross(19))
        for(ARangeDummy* P:Targets)
            UE_LOG(LogTemp,Display,TEXT("Squad status %.0f %s fired=%d moving=%d goal=%s waiting=%d support=%d"),TestTime,*P->GetName(),P->Fired,P->Moving,*P->CrawlGoal.ToCompactString(),P->WaitingForFire,P->Suppressing);
    if(Cross(20)){ResetTargets();SetActorLocation(FVector(0,-275,163));return;}
    if(Cross(20.6f)) Shoot(Targets[1]->GetActorLocation()+FVector(0,66,110));
    if(TestTime>28.3f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}



