#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckDynamic(float Dt)
{
    TestTime+=Dt;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    if(Targets.Num()!=3) return;
    auto* D=Targets[0].Get();
    if(Cross(1.5f))
    {
        Select(2);
        for(int I=2;I>=0;--I)
        {
            auto* Pawn=Targets[I].Get();
            for(FName Name:{FName("calf_r"),FName("calf_l")})
            {
                Aim=(Pawn->Body->GetSocketLocation(Name)-View->GetComponentLocation()).Rotation();
                View->SetRelativeRotation(Aim);
                Fire();
                Fire();
            }
        }
        for(ARangeDummy* P:Targets) P->Engaged=true;
    }
    if(Cross(11.8f))
    {
        SetActorLocation(FVector(0,-275,163));
        D->NoticeShot(View->GetComponentLocation());
    }
    if(Cross(25.f)){SetActorLocation(FVector(0,0,163));ResetTargets();return;}
    if(Cross(26.f))
    {
        for(ARangeDummy* P:Targets){P->Engaged=true;P->NoticeShot(GetActorLocation());}
        Focus=D;
    }
    Aim=(D->GetActorLocation()+FVector(0,0,TestTime<25?25:105)-View->GetComponentLocation()).Rotation();
    View->SetFieldOfView(65);
    for(float T:{4.f,8.f,11.f,14.f,24.f,27.f,29.f,35.f})
    {
        if(!Cross(T)) continue;
        for(int I=0;I<3;++I)
        {
            auto* P=Targets[I].Get();
            UE_LOG(LogTemp,Display,TEXT("Decision %.1f lane=%d loc=%s goal=%s %s moving=%d hiding=%d protected=%d fired=%d"),T,I,*P->GetActorLocation().ToCompactString(),*P->CrawlGoal.ToCompactString(),P->Stance.Label(),P->Moving,P->Hiding,P->Stance.Protected,P->Fired);
        }
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Choice%d.png"),int(T)),true,false);
    }
    if(TestTime>35.5f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}

