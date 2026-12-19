#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckTransfer(float Dt)
{
    if(TestTime==0) EnterBay(3);
    TestTime+=Dt;

    auto Cross=[&](float At){return TestTime>=At && TestTime-Dt<At;};
    if(Cross(7.75f)) ResetTargets();
    auto* D=Targets[0].Get();
    auto At=[&](FName Bone){return D->Body->GetSocketLocation(Bone);};
    for(float T:{1.f,8.2f,11.8f,12.5f,13.6f})
    {
        if(!Cross(T)) continue;
        const FName Bone=T<2?"hand_r":T<12.f?"upperarm_r":"upperarm_l";
        FHitResult Hit;
        Hit.TraceStart=View->GetComponentLocation();
        Hit.BoneName=Bone;
        Hit.ImpactPoint=At(Bone);
        Hit.TraceEnd=Hit.ImpactPoint;
        Hit.bBlockingHit=true;
        Hit.Component=D->Body;
        Hit.ImpactNormal=(Hit.TraceStart-Hit.ImpactPoint).GetSafeNormal();
        if(T<2)
        {
            FHitResult Trace;
            const FVector PalmCenter=FMath::Lerp(At("hand_r"),At("middle_01_r"),.65);
            GetWorld()->LineTraceSingleByChannel(Trace,Hit.TraceStart,Hit.TraceStart+(PalmCenter-Hit.TraceStart).GetSafeNormal()*3000.,
                ECC_Visibility,FCollisionQueryParams(NAME_None,false));
            UE_LOG(LogTemp,Display,TEXT("Grip trace %s"),*Trace.BoneName.ToString());
            if(Trace.BoneName==Bone) Hit=Trace;
        }
        D->NoticeShot(Hit.TraceStart);
        D->Engaged=true;
        D->Reaction->ApplyServerHit(Hit,2,false,false,false);
        D->Respond(Hit,2,false,false,true);
        Focus=D;
        ++Hits; ++Shots;
        Result=Bone.ToString().ToUpper();
    }
    const FVector Gun=D->Sidearm->GetComponentLocation();
    const FVector Look=D->DroppedGun?At("pelvis"):FMath::Lerp(At("spine_04"),Gun,.22);
    View->SetRelativeRotation((Look-View->GetComponentLocation()).Rotation());
    View->SetFieldOfView(D->DroppedGun?FMath::Clamp(21000./FVector::Dist(Look,View->GetComponentLocation()),14.,45.):29.);
    for(float T:{.8f,1.24f,1.34f,1.45f,1.58f,1.73f,2.1f,2.6f,3.7f,5.f,7.55f,8.5f,8.86f,9.05f,9.42f,11.2f,13.1f,16.f})
        if(Cross(T))
        {
            int Visible=0;
            for(FName Part:{FName("head"),FName("spine_04"),FName("hand_l"),FName("hand_r"),FName("foot_l"),FName("foot_r")})
                Visible+=!GetWorld()->LineTraceTestByChannel(View->GetComponentLocation(),At(Part),ECC_Visibility,FCollisionQueryParams(NAME_None,false,D));
            UE_LOG(LogTemp,Display,TEXT("Hide %.2f at=%s goal=%s yaw=%.1f speed=%.1f hiding=%d visible=%d"),TestTime,*D->GetActorLocation().ToCompactString(),*D->CrawlGoal.ToCompactString(),D->GetActorRotation().Yaw,D->RunSpeed,D->Hiding,Visible);
            UE_LOG(LogTemp,Display,TEXT("Escape speed=%.1f range=%.1f gun=%s"),D->RunSpeed,FVector::Dist2D(D->GetActorLocation(),View->GetComponentLocation()),*Gun.ToString());
            UE_LOG(LogTemp,Display,TEXT("GripCheck %.2f visible=%d transfer=%.2f hand=%d distanceL=%.1f distanceR=%.1f gunZ=%.1f sim=%d fired=%d"),
                TestTime,D->Sidearm->IsVisible(),D->Transfer,D->Function.Hand,
                FVector::Dist(Gun,At("hand_l")),FVector::Dist(Gun,At("hand_r")),Gun.Z,
                D->DroppedGun && D->DroppedGun->IsSimulatingPhysics(),D->Fired);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pass%d.png"),FMath::RoundToInt(T*100)),true,false);
        }
    if(TestTime>16.5f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
