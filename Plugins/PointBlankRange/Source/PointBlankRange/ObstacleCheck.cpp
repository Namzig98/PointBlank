#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

// Exercise live removal and discovery without providing locations to the AI.
void ARangeShooter::CheckObstacles(float Delta)
{
    TestTime+=Delta;
    auto Cross=[&](float T){return TestTime>=T && TestTime-Delta<T;};
    if(Targets.Num()!=3) return;
    auto* D=Targets[0].Get();
    if(Cross(1))
    {
        Aim=(D->GetActorLocation()+D->GetActorRightVector()*62+FVector(0,0,115)-GetActorLocation()).Rotation();
        View->SetRelativeRotation(Aim);
        Fire();
        Focus=D;
    }
    if(Cross(4))
    {
        TInlineComponentArray<UStaticMeshComponent*> All(this);
        for(auto* Mesh:All)
        {
            if(Mesh!=Weapon && Mesh->GetComponentLocation().Z>4)
            {
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mesh->SetVisibility(false);
            }
        }
    }
    if(Cross(7))
    {
        auto* Crate=NewObject<UStaticMeshComponent>(this);
        Crate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Crate->SetWorldLocation(FVector(290,-125,101));
        Crate->SetWorldScale3D(FVector(.31,1.25,2.02));
        Crate->SetCollisionProfileName("BlockAll");
        Crate->RegisterComponent();
        FVector TestCorner;
        const FVector A(120,-125,2),B(460,-125,2);
        const bool Routed=D->RouteTo(B,TestCorner);
        const bool Obstructed=!D->PathClear(A,B);
        UE_LOG(LogTemp,Display,TEXT("Geometry: obstructed=%d route=%d"),Obstructed,Routed);
    }
    for(float T:{3.f,6.f,11.f})
        if(Cross(T)) UE_LOG(LogTemp,Display,TEXT("Obstacle test %.0f goal=%s active=%d searches=%d"),T,*D->CrawlGoal.ToCompactString(),D->Moving || D->Hiding || D->Relocate>0,D->Searches);
    if(TestTime>11.2f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}


