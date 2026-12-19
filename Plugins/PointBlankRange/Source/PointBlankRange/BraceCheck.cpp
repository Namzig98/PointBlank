#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckBrace(float Dt)
{
    TestTime+=Dt;
    if(Targets.Num()!=3 || TestStage>4) return;
    auto* D=Targets[0].Get();
    const bool Fixture=TestStage==2 || TestStage==3;
    if(TestTime>=.6f && TestTime-Dt<.6f)
    {
        Duel=false;
        AutoReact=false;
        Collapse=true;
        if(Fixture)
        {
            const double Height=TestStage==2?111.:183.;
            auto* Box=NewObject<UStaticMeshComponent>(this);
            Box->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Box->SetWorldLocation(D->GetActorLocation()+FVector(50,57,Height*.5));
            Box->SetWorldScale3D(FVector(1.20,.21,Height*.01));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Box->SetCollisionResponseToAllChannels(ECR_Block);
            Box->ComponentTags.Add("BraceFixture");
            Box->RegisterComponent();
        }
        if(TestStage==4){D->Function.LeftArm=0; D->Function.Hand=-1;}
        Aim=(D->Body->GetSocketLocation("spine_04")-View->GetComponentLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
    }
    Aim=FRotator(-10.,-25.64,0);
    View->SetFieldOfView(65);
    if(D->FallAge>=0 && D->FallAge<.51)
    {
        const FVector Hip=D->Body->GetSocketLocation("pelvis");
        const FVector Chest=D->Body->GetSocketLocation("spine_05");
        UE_LOG(LogTemp,Display,TEXT("Transition %d %.4f %.2f %.2f %.2f %.2f %.2f %.2f"),TestStage,D->FallAge,Hip.X,Hip.Y,Hip.Z,Chest.X,Chest.Y,Chest.Z);
        for(float T:{0.f,.1f,.25f,.45f})
            if(D->FallAge>=T && D->FallAge-Dt<T)
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Brace%d_%d.png"),TestStage,FMath::RoundToInt(T*100)),true,false);
    }
    if(TestTime>3.65f)
    {
        TInlineComponentArray<UStaticMeshComponent*> All(this);
        for(auto* C:All) if(C->ComponentHasTag("BraceFixture")) C->DestroyComponent();
        if(++TestStage>4){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
        ResetTargets();
        TestTime=0;
    }
}
