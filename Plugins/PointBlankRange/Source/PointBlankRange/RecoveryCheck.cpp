#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckRecovery(float Delta)
{
    if(Targets.Num()!=3) return;
    TestTime+=Delta;
    auto* D=Targets[0].Get();
    View->SetFieldOfView(53);
    Aim=FRotator(-9,-25.641,0);
    const int32 Case=(TestStage-1)/2;
    if(TestStage%2)
    {
        if(TestTime<(TestStage==1?1.9f:.65f)) return;
        Select(2);
        auto Strike=[&](FName Bone)
        {
            Aim=(D->Body->GetSocketLocation(Bone)-View->GetComponentLocation()).Rotation();
            View->SetRelativeRotation(Aim);
            Fire();
        };
        if(Case==3)
        {
            Strike("upperarm_l");Strike("upperarm_l");
            Strike("upperarm_r");Strike("upperarm_r");
        }
        Strike("calf_r");
        if(Case>0) Strike("calf_r");
        if(Case>1){Strike("calf_l");Strike("calf_l");}
        Aim=FRotator(-9,-25.641,0);
    }
    else
    {
        for(float T:{.52f,1.86f,3.87f,5.72f})
        {
            if(TestTime<T || TestTime-Delta>=T) continue;
            const auto& B=D->Stance;
            UE_LOG(LogTemp,Display,TEXT("Recovery %d %.2f %s height %.1f retreat %.1f shots %d state %d"),Case,T,B.Label(),
                D->Body->GetSocketLocation("pelvis").Z,B.Retreat,D->Fired,int(D->Reaction->State));
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Recover%d_%d.png"),Case,int(T)),true,false);
        }
        if(TestTime<6.12f) return;
        if(Case==3){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
        ResetTargets();
    }
    ++TestStage;
    TestTime=0;
}

