#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckCrawl(float Delta)
{
    if(Targets.Num()!=3) return;
    TestTime+=Delta;
    if(TestStage==1)
    {
        if(TestTime<1.8f) return;
        Select(2);
        for(int I=2;I>=0;--I)
        {
            ARangeDummy* D=Targets[I];
            auto Strike=[&](FName Bone)
            {
                Aim=(D->Body->GetSocketLocation(Bone)-View->GetComponentLocation()).Rotation();
                View->SetRelativeRotation(Aim);
                Fire();
                Fire();
            };
            if(I==1) Strike("upperarm_r");
            Strike("calf_r");
            Strike("calf_l");
        }
        for(ARangeDummy* D:Targets) D->Engaged=true;
        TestTime=0;
        ++TestStage;
    }
    auto* Near=Targets[0].Get();
    Aim=(Near->GetActorLocation()+FVector(0,0,26)-View->GetComponentLocation()).Rotation();
    View->SetFieldOfView(49);
    for(float T:{1.2f,2.7f,4.65f,6.6f,8.1f,11.8f,14.2f})
    {
        if(TestTime<T || TestTime-Delta>=T) continue;
        for(int I=0;I<3;I++)
        {
            ARangeDummy* D=Targets[I];
            auto& B=D->Stance;
            UE_LOG(LogTemp,Display,TEXT("Crawl %d t=%.1f %s moved %.1f protected=%d fired=%d hand=%d head=%s"),I,T,B.Label(),B.Retreat,B.Protected,D->Fired,D->Function.Hand,*D->Body->GetSocketTransform("head",RTS_Component).GetLocation().ToCompactString());
        }
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Crawl%d.png"),int(T)),true,false);
    }
    if(TestTime>14.6f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
