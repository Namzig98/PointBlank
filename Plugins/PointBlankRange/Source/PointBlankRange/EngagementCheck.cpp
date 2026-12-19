#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Engine/World.h"

void ARangeShooter::CheckEngagement(float Dt)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("SurvivalCheck")))
    {
        if(TestTime==0) EnterBay(7);
        auto* Subject=Targets[0].Get();
        TestTime+=Dt;
        const FVector Eye=View->GetComponentLocation();
        const FVector Chest=Subject->Body->GetSocketLocation("spine_04");
        View->SetRelativeRotation((Chest-Eye).Rotation());
        View->SetFieldOfView(47);
        if(TestTime>=.8f && TestTime-Dt<.8f)
        {
            Subject->NoticeShot(Eye);
            Subject->Engaged=true;
        }
        if(TestStage==1 && Subject->Relocate>.91f && Subject->Fired>0 && !Subject->Retreating)
        {
            ++TestStage;
            SinceShot=0;
            UE_LOG(LogTemp,Display,TEXT("Survival exposed t=%.2f shots=%d edge=%s"),TestTime,Subject->Fired,*Subject->PeekSpot.ToCompactString());
            FScreenshotRequest::RequestScreenshot(TEXT("SurvivalExposed.png"),true,false);
        }
        if(TestStage>=2 && TestStage<=12 && SinceShot>=(TestStage-2)*.17f)
        {
            Subject->NoticeShot(Eye);
            ++TestStage;
        }
        if(TestStage==13 && Subject->Hiding && Subject->Relocate<.05f)
        {
            ++TestStage;
            FCollisionQueryParams SightQuery(NAME_None,false,Subject);
            // The range shooter owns the cover meshes, so retain those in the query.
            int Visible=0;
            for(FName Bone: TArray<FName>{"head","spine_04","pelvis","lowerarm_l","lowerarm_r","hand_l","hand_r","foot_l","foot_r"})
                if(!GetWorld()->LineTraceTestByChannel(Eye,Subject->Body->GetSocketLocation(Bone),ECC_Visibility,SightQuery))
                {
                    ++Visible;
                    UE_LOG(LogTemp,Display,TEXT("Survival exposed bone %s"),*Bone.ToString());
                }
            UE_LOG(LogTemp,Display,TEXT("Survival sheltered t=%.2f shots=%d visible=%d"),TestTime,Subject->Fired,Visible);
            FScreenshotRequest::RequestScreenshot(TEXT("SurvivalShelter.png"),true,false);
        }
        if(TestStage==14 && Subject->ShotAge<.1f && Subject->Relocate>.9f)
        {
            ++TestStage;
            UE_LOG(LogTemp,Display,TEXT("Survival resumed t=%.2f shots=%d edge=%s"),TestTime,Subject->Fired,*Subject->PeekSpot.ToCompactString());
            FScreenshotRequest::RequestScreenshot(TEXT("SurvivalResume.png"),true,false);
        }
        if(TestStage==15 && Subject->Relocate>.9f)
        {
            FHitResult Hit;
            Hit.TraceStart=Eye;
            Hit.BoneName="upperarm_l";
            Hit.ImpactPoint=Subject->Body->GetSocketLocation(Hit.BoneName);
            Subject->Respond(Hit,0,false,false,true);
            Subject->NoticeShot(Eye);
            ++TestStage;
        }
        if(TestStage==16 && Subject->Moving && Subject->RunSpeed>5)
        {
            UE_LOG(LogTemp,Display,TEXT("Survival moving after hit %.3f"),Subject->SinceImpact);
            ++TestStage;
        }
        if(TestStage==17 && Subject->Hiding && Subject->Relocate<.01f)
        {
            UE_LOG(LogTemp,Display,TEXT("Survival back after hit %.3f"),Subject->SinceImpact);
            ++TestStage;
        }
        if(FMath::FloorToInt(TestTime*4)!=FMath::FloorToInt((TestTime-Dt)*4))
            UE_LOG(LogTemp,Display,TEXT("SurvivalTick %.2f stage=%d pos=%s ext=%.2f hold=%.2f shots=%d age=%.1f"),TestTime,TestStage,*Subject->GetActorLocation().ToCompactString(),Subject->Relocate,Subject->StayLow,Subject->Fired,SinceShot);
        if(TestTime>19) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
        return;
    }
    TestTime+=Dt;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    if(Targets.Num()!=3) return;
    auto* D=Targets[0].Get();
    auto ShootAt=[&](FVector Point){
        Aim=(Point-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
    };
    for(int I=0;I<3;++I)
    {
        auto* P=Targets[2-I].Get();
        if(Cross(1.f+.35f*I)) ShootAt(P->GetActorLocation()+P->GetActorRightVector()*62+FVector(0,0,115));
        if(FMath::FloorToInt(TestTime)!=FMath::FloorToInt(TestTime-Dt))
            UE_LOG(LogTemp,Display,TEXT("Live %d lane=%d alert=%d moving=%d hidden=%d edge=%d step=%.2f shots=%d"),int(TestTime),2-I,P->Engaged,P->Moving,P->Hiding,P->HasEdge,P->Relocate,P->Fired);
    }
    if(Cross(8) || Cross(10)) ToggleDuel();
    if(TestTime>10.5f && TestTime<15 && SinceShot>.16f && D->HasEdge)
        ShootAt(D->CrawlGoal+FVector(0,0,110));
    Aim=(D->GetActorLocation()+FVector(0,0,112)-View->GetComponentLocation()).Rotation();
    View->SetRelativeRotation(Aim);
    View->SetFieldOfView(61);
    if(TestStage==1 && D->ShotAge<.05f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Respond.png"),true,false);
        ++TestStage;
    }
    if(TestStage==2 && D->Hiding && D->Relocate==0 && D->ShotAge>.62f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Duck.png"),true,false);
        ++TestStage;
    }
    if(TestTime>16.2f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}

