#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckStride(float Dt)
{
    const bool LimpTest=FParse::Param(FCommandLine::Get(),TEXT("LimpCheck"));
    if(TestTime==0)
    {
        const int Lane=LimpTest && TestStage==5?4:2;
        if(Bay!=Lane) EnterBay(Lane);
        else ResetTargets();
    }
    auto* D=Targets[0].Get();
    if(TestTime==0 && FParse::Param(FCommandLine::Get(),TEXT("BlendCheck")))
    {
        const int32 Run=TestStage;
        D->Body->RegisterOnBoneTransformsFinalizedDelegate(
            FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(D,[D,Run]()
            {
                if(D->Motion.Time<0 || D->FallAge>.55f) return;
                auto At=[&](FName Bone){return D->Body->GetSocketLocation(Bone);};
                const FVector Hip=At("pelvis"),Chest=At("spine_04"),Head=At("head"),Hand=At("hand_l");
                UE_LOG(LogTemp,Display,TEXT("BlendSample %d %.4f %.4f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f"),
                    Run,D->Motion.Time,D->FallAge,Hip.X,Hip.Y,Hip.Z,Chest.X,Chest.Y,Chest.Z,Head.X,Head.Y,Head.Z,Hand.X,Hand.Y,Hand.Z);
            }));
    }
    TestTime+=Dt;
    const float Start=TestStage==5?2.72f:1.03f;
    const float T=TestTime-Start;
    auto Cross=[&](float At){return T>=At && T-Dt<At;};
    if(Cross(0))
    {
        const bool Left=D->PlantedSide>0;
        const FName Bone=LimpTest?(TestStage==1?"calf_l":TestStage==2?"calf_r":TestStage==3?(Left?"calf_r":"calf_l"):"head"):TestStage==1?"upperarm_l":TestStage==2?(Left?"calf_l":"calf_r"):
            TestStage==3?(Left?"calf_r":"calf_l"):TestStage==4?"spine_04":TestStage==5?"pelvis":"head";
        FHitResult H;
        H.TraceStart=View->GetComponentLocation();
        H.BoneName=Bone;
        H.ImpactPoint=D->Body->GetSocketLocation(Bone);
        if(LimpTest && TestStage>=4)
        {
            View->SetRelativeRotation((H.ImpactPoint-H.TraceStart).Rotation());
            Fire();
        }
        else if(TestStage==4 && FParse::Param(FCommandLine::Get(),TEXT("BlendCheck")))
            D->Respond(H,1,false,true,false);
        else D->Respond(H,LimpTest && TestStage<3?0:1,false,false,true);
        Focus=D;
        UE_LOG(LogTemp,Display,TEXT("Stride hit %d %s plant=%d speed=%.1f Y=%.1f drop=%d"),TestStage,*Bone.ToString(),D->PlantedSide,D->Motion.EntrySpeed,D->GetActorLocation().Y,D->Motion.Drop);
    }
    const FVector Hip=D->Body->GetSocketLocation("pelvis");
    Aim=(FVector(Hip.X,Hip.Y,87)-View->GetComponentLocation()).Rotation();
    View->SetRelativeRotation(Aim);
    View->SetFieldOfView(47);
    for(float At:{0.f,.18f,.36f,.53f,.72f,.97f,1.3f,2.25f})
        if(Cross(At))
        {
            UE_LOG(LogTemp,Display,TEXT("Stride pose %d t=%.2f hipY=%.1f Z=%.1f steps=%d path=%.1f run=%.1f down=%d"),TestStage,T,Hip.Y,Hip.Z,D->CatchSteps,D->TravelDistance,D->RunSpeed,D->FallAge>=0);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Stride%d_%d.png"),TestStage,FMath::RoundToInt(At*100)),true,false);
        }
    if(LimpTest && TestStage<=3 && T>=2.55f && T<5.9f)
    {
        UE_LOG(LogTemp,Display,TEXT("Gait %d %.3f %d %.1f %.1f %.1f %.1f"),TestStage,T,D->PlantedSide,D->RunSpeed,Hip.Z,
            D->Body->GetSocketLocation("foot_l").Z,D->Body->GetSocketLocation("foot_r").Z);
        for(int I=0;I<6;++I) if(Cross(3.5f+I*.11f))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Limp%d_%d.png"),TestStage,I),true,false);
    }
    if(T>(LimpTest && TestStage<=3?6.f:2.55f))
    {
        TestTime=0;
        if(++TestStage>(LimpTest?5:6)) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
    }
}

