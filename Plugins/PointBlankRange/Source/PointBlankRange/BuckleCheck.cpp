#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckBuckle(float Dt)
{
    if(TestTime==0)
    {
        if(Bay!=2) EnterBay(2); else ResetTargets();
        auto* Target=Targets[0].Get();
        Focus=Target;
        // Repeat the same low roll on the first eligible contact in each case.
        for(int Seed=1;Seed<10000;++Seed)
        {
            FRandomStream R(Seed);
            if(R.FRand()<.055f && R.FRand()<.35f)
            {
                Target->FootRolls.Initialize(Seed);
                break;
            }
        }
        if(TestStage==3) Target->Function.LeftLeg=.38f;
        UE_LOG(LogTemp,Display,TEXT("Buckle case %d"),TestStage);
    }
    TestTime+=Dt;
    auto* D=Targets[0].Get();
    if(TestStage<3 && TestTime>=1.f && TestTime-Dt<1.f)
    {
        FHitResult H;
        H.TraceStart=View->GetComponentLocation();
        H.BoneName=TestStage==1?"calf_l":D->PlantedSide>0?"calf_r":"calf_l";
        H.ImpactPoint=D->Body->GetSocketLocation(H.BoneName);
        // Use the same residual function across changes to caliber defaults.
        D->Function.LightLimbLoss=.30f;
        D->Function.MediumLimbLoss=.44f;
        D->Respond(H,TestStage-1,false,false,true);
    }
    Aim=(D->GetActorLocation()+FVector(0,0,80)-View->GetComponentLocation()).Rotation();
    View->SetRelativeRotation(Aim);
    View->SetFieldOfView(46);
    const auto& B=D->Stance;
    if(B.GiveWay>0)
    {
        for(float At:{.06f,.24f,.55f,1.f,3.8f,4.36f})
            if(B.Age>=At && B.Age-Dt<At)
            {
                UE_LOG(LogTemp,Display,TEXT("Buckle sample %d %.2f %s hip=%.1f"),TestStage,B.Age,B.Label(),D->Body->GetSocketLocation("pelvis").Z);
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Buckle%d_%d.png"),TestStage,FMath::RoundToInt(At*100)),true,false);
            }
    }
    if(TestTime>(TestStage==1?6.6f:TestStage==2?11.f:8.f))
    {
        UE_LOG(LogTemp,Display,TEXT("Buckle end %d %s speed=%.1f knee=%d failed=%d"),TestStage,B.Label(),D->RunSpeed,B.Knee,B.Failed);
        TestTime=0;
        if(++TestStage>4) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
    }
}

