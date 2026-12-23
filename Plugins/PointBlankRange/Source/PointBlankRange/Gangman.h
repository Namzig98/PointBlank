#pragma once

#include "DockGuard.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "TimerManager.h"

namespace Gangman
{
inline constexpr const TCHAR* MeshPath=TEXT("/Game/PointBlank/Characters/Gangman/SK_PB_Gangman.SK_PB_Gangman");

// The stock body owns damage traces, grip, physical animation and ragdoll.
inline void Dress(USkeletalMeshComponent& Body)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("StockGuards"))) return;
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,MeshPath,nullptr,LOAD_NoWarn);
    if (!Mesh || !Body.GetSkeletalMeshAsset()) return;
    const auto& Ref=Mesh->GetRefSkeleton();
    for (int32 I=0; I<Ref.GetNum(); ++I)
        if (Body.GetBoneIndex(Ref.GetBoneName(I))==INDEX_NONE)
        {
            UE_LOG(LogTemp,Warning,TEXT("Gangman missing driver bone %s"),*Ref.GetBoneName(I).ToString());
            return;
        }
    auto* Skin=NewObject<USkeletalMeshComponent>(Body.GetOwner(),TEXT("Gangman"));
    Skin->SetupAttachment(&Body);
    Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Skin->SetGenerateOverlapEvents(false);
    Skin->SetCanEverAffectNavigation(false);
    Skin->SetSkeletalMeshAsset(Mesh);
    Skin->RegisterComponent();
    Skin->SetLeaderPoseComponent(&Body);
    Skin->PrestreamTextures(12.f,true);
    // Keep all grip bones available while the visible mesh reduces at distance.
    Skin->bIgnoreLeaderPoseComponentLOD=true;
    Body.SetForcedLOD(1);
    Body.ComponentTags.AddUnique(TEXT("Gangman"));
    Body.SetVisibility(false,false);
    UE_LOG(LogTemp,Display,TEXT("Gangman equipped %s bones=%d"),*GetNameSafe(Body.GetOwner()),Ref.GetNum());
}

#if !UE_BUILD_SHIPPING
// Disposable solo review. Keep the normal patrol and combat code in control.
inline void Review(ADockGuard& Guard)
{
    UWorld* World=Guard.GetWorld();
    auto* PC=World->GetFirstPlayerController();
    if (!PC || !PC->GetPawn()) return;
    static TWeakObjectPtr<ACameraActor> View;
    static double Start;
    static int Stage;
    if (!View.IsValid())
    {
        View=World->SpawnActor<ACameraActor>();
        if (!View.IsValid()) return;
        Start=World->GetTimeSeconds();
        Stage=0;
        PC->GetPawn()->SetActorTickEnabled(false);
        PC->SetViewTarget(View.Get());
        FTimerHandle Quit;
        World->GetTimerManager().SetTimer(Quit,FTimerDelegate::CreateWeakLambda(PC,
            [PC] { PC->ConsoleCommand(TEXT("quit")); }),8.f,false);
    }
    const double Time=World->GetTimeSeconds()-Start;
    const FVector Origin=Guard.GetActorLocation();
    const FVector Forward=-Guard.GetActorForwardVector();
    const FVector Right=Guard.GetActorRightVector();
    const bool Close=Time>3.32;
    const FVector Target=Close?Guard.Sidearm->GetComponentLocation():Origin+FVector(0,0,100);
    const FVector Eye=Close?Target+Right*85+Forward*40+FVector(0,0,21):
        Origin+Forward*208+Right*90+FVector(0,0,140);
    View->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    View->GetCameraComponent()->SetFieldOfView(Close?42:84);
    if (Stage==1 && Time>2)
    {
        PC->GetPawn()->SetActorLocation(Origin+Forward*245+FVector(0,0,90),false,nullptr,ETeleportType::TeleportPhysics);
        ++Stage;
    }
    if ((Stage==0 && Time>1.4) || (Stage==2 && Time>3.1) || (Stage==3 && Time>3.65))
    {
        const FString Name=FString::Printf(TEXT("Gangman_%s_%d.png"),
            Guard.Body->IsVisible()?TEXT("stock"):TEXT("fit"),Stage);
        FScreenshotRequest::RequestScreenshot(Name,false,false);
        UE_LOG(LogTemp,Display,TEXT("Gangman review %s shots=%d distance=%.1f"),*Name,Guard.Reports,FVector::Dist2D(Guard.A,Origin));
        ++Stage;
    }
    if (Stage==4 && Time>6)
    {
        ++Stage;
        const FVector Head=Guard.Body->GetSocketLocation(TEXT("head"));
        FHitResult Hit;
        const bool Contact=World->LineTraceSingleByChannel(Hit,Head+Forward*55,Head-Forward*25,ECC_Visibility);
        const bool Applied=Contact && Guard.ReceiveShot(Hit,2);
        const FVector Floor=Origin+FVector(0,0,32);
        const FVector Above=Floor+Right*170+Forward*65+FVector(0,0,165);
        View->GetCameraComponent()->SetFieldOfView(84);
        View->SetActorLocationAndRotation(Above,(Floor-Above).Rotation());
        FTimerHandle Capture;
        World->GetTimerManager().SetTimer(Capture,FTimerDelegate::CreateWeakLambda(PC,
            [Name=Guard.Body->IsVisible()?FString(TEXT("Gangman_stock_down.png")):FString(TEXT("Gangman_fit_down.png"))]
            { FScreenshotRequest::RequestScreenshot(Name,false,false); }),1.2f,false);
        UE_LOG(LogTemp,Display,TEXT("Gangman review impact bone=%s applied=%d down=%d"),
            *Hit.BoneName.ToString(),Applied,Guard.bDown);
    }
}
#endif
}
