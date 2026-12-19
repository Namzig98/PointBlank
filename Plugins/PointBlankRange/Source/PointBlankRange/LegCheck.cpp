#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// -game -RangeCheck -LegCheck. Real traces against the mesh, independent cases.
void ARangeShooter::CheckLegs(float Delta)
{
    if(Targets.Num()!=3) return;
    TestTime+=Delta;
    ARangeDummy* D=Targets[0];
    const int32 Case=(TestStage-1)/2;
    const bool Left=Case!=1 && Case!=3;
    View->SetFieldOfView(52);
    Aim=FRotator(-9.4,-25.641,0);
    if(TestStage%2)
    {
        if(TestTime<(TestStage==1?2.f:.55f)) return;
        Select(FMath::Min(Case,2));
        const FVector Point=D->Body->GetSocketLocation(Left?"calf_l":"calf_r");
        Aim=(Point-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
        Aim=FRotator(-9.4,-25.641,0);
    }
    else
    {
        auto At=[&](float T){return TestTime>=T && TestTime-Delta<T;};
        if(At(.39f) || At(2.38f))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Leg%d_%s.png"),Case,TestTime<1?TEXT("step"):TEXT("settled")),true,false);
        if(TestTime<2.84f) return;
        auto Pos=[&](FName Name){return D->Body->GetSocketTransform(Name,RTS_Component).GetLocation();};
        UE_LOG(LogTemp,Display,TEXT("Leg check %d %s fired=%d hip=%s knee=%s planted=%s"),Case,D->Stance.Label(),D->Fired,
            *Pos("pelvis").ToCompactString(),*Pos(Left?"calf_l":"calf_r").ToCompactString(),*Pos(Left?"foot_r":"foot_l").ToCompactString());
        if(Case==4)
            UE_LOG(LogTemp,Display,TEXT("Both legs test: collapsed=%d"),D->Reaction->State==ECombatReaction::Collapsed);
        if(Case==4){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
        if(Case==3)
        {
            // Continue from a right knee drop. Reduce both legs below the collapse threshold.
            for(const FName Bone:{FName("calf_r"),FName("calf_l"),FName("calf_l")})
            {
                Aim=(D->Body->GetSocketLocation(Bone)-View->GetComponentLocation()).Rotation();
                View->SetRelativeRotation(Aim);
                Fire();
            }
            ++TestStage;
        }
        else ResetTargets();
    }
    ++TestStage;
    TestTime=0;
}


