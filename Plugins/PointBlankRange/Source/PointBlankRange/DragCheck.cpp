#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckDrag(float Dt)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("ProneCheck")))
    {
        if(TestTime==0)
        {
            EnterBay(6);
            auto* Target=Targets[0].Get();
            Target->Function.LeftLeg=Target->Function.RightLeg=0;
            Target->Body->RegisterOnBoneTransformsFinalizedDelegate(
                FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(Target,[Target]()
                {
                    const auto& S=Target->Stance;
                    if(S.Pulling && S.GroundTime<6.f)
                    {
                        const bool Both=Target->Function.LeftArm>=Target->Function.MinimumGrip && Target->Function.RightArm>=Target->Function.MinimumGrip;
                        const bool L=Both && int(S.Cycle)%2==1;
                        const FVector E=Target->Body->GetSocketLocation(L?"lowerarm_l":"lowerarm_r");
                        UE_LOG(LogTemp,Display,TEXT("Elbow t=%.3f cycle=%.3f pos=%s speed=%.1f"),S.GroundTime,S.Cycle,*E.ToCompactString(),S.PullSpeed);
                    }
                }));
            Target->SightTick=100.f; // Keep the moving inspection camera out of threat perception.
            if(FParse::Param(FCommandLine::Get(),TEXT("SinglePull"))) Target->Function.LeftArm=0;
            if(FParse::Param(FCommandLine::Get(),TEXT("NoPull"))) Target->Function.LeftArm=Target->Function.RightArm=0;
        }
        TestTime+=Dt;
        auto* Target=Targets[0].Get();
        const auto& B=Target->Stance;
        const FVector Center=Target->GetActorLocation()+FVector(0,0,12);
        View->SetWorldLocationAndRotation(Center+FVector(-85,0,258),FVector(85,0,-258).Rotation());
        View->SetFieldOfView(75);
        if(FMath::FloorToInt(TestTime*10)!=FMath::FloorToInt((TestTime-Dt)*10))
        {
            auto Pos=[&](FName N){return Target->Body->GetSocketTransform(N,RTS_Component).GetLocation();};
            UE_LOG(LogTemp,Display,TEXT("ProneTest %.2f yaw=%.1f pull=%.1f turn=%.2f knee=%.1f/%.1f feet=%.1f/%.1f span=%.1f arrive=%d"),TestTime,Target->GetActorRotation().Yaw,B.Retreat,B.GroundYawRate,Pos("calf_l").Z,Pos("calf_r").Z,Pos("foot_l").Z,Pos("foot_r").Z,Pos("foot_l").X-Pos("foot_r").X,B.Arrived);
        }
        for(float Time:{.65f,.92f,1.06f,1.18f,1.31f,1.46f,1.65f,1.9f,2.2f,2.6f,3.f,3.4f,4.f,4.3f,4.6f,4.9f,5.f,6.5f,8.f,10.f,12.f,14.f,16.f})
            if(TestTime>=Time && TestTime-Dt<Time)
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Prone%d.png"),FMath::RoundToInt(Time*100)),false,false);
        if(TestTime>16.5f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
        return;
    }
    if(TestTime==0) EnterBay(3);
    TestTime+=Dt;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    if(Cross(13.f)) ResetTargets();
    auto* D=Targets[0].Get();
    const bool Left=TestTime>=13.f;
    auto At=[&](FName N){return D->Body->GetSocketLocation(N);};
    for(float T:{.7f,1.f,1.3f,13.7f,14.f,14.3f,19.f,19.3f})
    {
        if(!Cross(T)) continue;
        const FName Bone=Left && T<19?"calf_l":"calf_r";
        FHitResult Hit;
        Hit.TraceStart=View->GetComponentLocation();
        Hit.BoneName=Bone;
        Hit.ImpactPoint=Hit.TraceEnd=At(Bone);
        Hit.bBlockingHit=true;
        Hit.Component=D->Body;
        Hit.ImpactNormal=(Hit.TraceStart-Hit.ImpactPoint).GetSafeNormal();
        D->NoticeShot(Hit.TraceStart);
        D->Engaged=true;
        D->Reaction->ApplyServerHit(Hit,2,false,false,false);
        D->Respond(Hit,2,false,false,true);
        Focus=D;
        ++Hits; ++Shots;
    }
    const FVector Look=At("pelvis");
    View->SetRelativeRotation((Look-View->GetComponentLocation()).Rotation());
    View->SetFieldOfView(38);
    if(Cross(3.9f))
        D->Body->RegisterOnBoneTransformsFinalizedDelegate(
            FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(D,[D]()
            {
                if(D->Stance.DragWeight>.98f && D->Stance.DragPhase<.58f)
                    UE_LOG(LogTemp,Display,TEXT("FootPlant phase=%.2f strong=%s toe=%.1f"),D->Stance.DragPhase,
                        *D->Body->GetSocketLocation("foot_l").ToCompactString(),D->Body->GetSocketLocation("ball_r").Z);
            }));
    for(float T:{2.9f,3.6f,4.f,4.25f,4.5f,4.7f,5.f,5.2f,5.4f,6.f,9.f,12.8f,16.7f,18.7f,19.29f,19.42f,19.54f,19.63f,19.7f,19.84f,20.05f,20.25f,20.6f,21.9f})
        if(Cross(T))
        {
            UE_LOG(LogTemp,Display,TEXT("Low t=%.2f knees=%.1f/%.1f ankles=%.1f/%.1f toes=%.1f/%.1f"),TestTime,At("calf_l").Z,At("calf_r").Z,At("foot_l").Z,At("foot_r").Z,At("ball_l").Z,At("ball_r").Z);
            UE_LOG(LogTemp,Display,TEXT("KneeDrop t=%.2f impact=%.3f hip=%.1f chest=%.1f elbows=%.1f/%.1f travel=%.1f"),TestTime,D->Stance.LandingTime,At("pelvis").Z,At("spine_04").Z,At("lowerarm_l").Z,At("lowerarm_r").Z,D->Stance.Retreat);
            UE_LOG(LogTemp,Display,TEXT("DragTest %.2f legs=%.2f/%.2f knee=%d weight=%.2f pos=%s goal=%s hide=%d ground=%d feet=%.1f/%.1f"),TestTime,D->Function.LeftLeg,D->Function.RightLeg,D->Stance.Knee,D->Stance.DragWeight,*D->GetActorLocation().ToCompactString(),*D->CrawlGoal.ToCompactString(),D->Hiding,D->Stance.Grounded,At("foot_l").Z,At("foot_r").Z);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Drag%d.png"),FMath::RoundToInt(T*100)),true,false);
        }
    if(TestTime>22.3f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
