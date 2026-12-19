#include "PointBlankRange.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::ToggleRail()
{
    if(Rail.IsValid()){ Rail->DestroyComponent(); Rail.Reset(); return; }
    auto* Box=NewObject<UStaticMeshComponent>(this);
    Box->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Box->SetWorldLocation(FVector(501,-159,57.5));
    Box->SetWorldScale3D(FVector(1.2,.21,1.11));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Box->SetCollisionResponseToAllChannels(ECR_Block);
    Box->RegisterComponent();
    Rail=Box;
}

void ARangeShooter::CheckSupport(float Dt)
{
    TestTime+=Dt;
    if(Targets.Num()!=3 || TestStage>5) return;
    auto* D=Targets[0].Get();
    auto Cross=[&](float T){return TestTime>=T && TestTime-Dt<T;};
    if(Cross(.5f))
    {
        Duel=false;
        AutoReact=true;
        Collapse=false;
        if(!Rail.IsValid()) ToggleRail();
        Select(TestStage==2?2:1);
        if(TestStage==4) D->Function.LeftArm=0;
        View->SetRelativeRotation((D->Body->GetSocketLocation("spine_04")-View->GetComponentLocation()).Rotation());
        Fire();
    }
    if(TestStage==5 && Cross(2.35f))
    {
        View->SetRelativeRotation((D->Body->GetSocketLocation("spine_04")-View->GetComponentLocation()).Rotation());
        Fire();
    }
    if(TestStage==3 && Cross(2.24f)) ToggleRail();
    Aim=FRotator(-10.,-25.64,0);
    View->SetFieldOfView(65);
    for(float T:{1.8f,2.1f,2.6f,3.1f,3.55f,4.25f})
        if(Cross(T))
        {
            UE_LOG(LogTemp,Display,TEXT("Support sample %d t=%.2f pelvis=%.1f wrist=%.1f drop=%d"),TestStage,T,
                D->Body->GetSocketLocation("pelvis").Z,D->SupportHand<0?-1.:FVector::Dist(D->Body->GetSocketLocation(D->SupportHand?"hand_r":"hand_l"),D->Brace[D->SupportHand].Target),D->Motion.Drop);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Rise%d_%d.png"),TestStage,FMath::RoundToInt(T*100)),true,false);
        }
    if(TestTime>4.65f)
    {
        if(++TestStage>5){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
        ResetTargets();
        TestTime=0;
    }
}


