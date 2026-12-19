#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "PhysicsEngine/BodyInstance.h"
#include "UnrealClient.h"

bool ARangeDummy::HitRagdoll(const FHitResult& Hit,int32 Id,bool Armor,bool AllowCritical)
{
    if(!HasAuthority() || Hit.GetComponent()!=Body || !Hit.bBlockingHit || Hit.BoneName.IsNone()) return false;
    const auto* Profile=UCombatCalibers::Resolve(Reaction->Calibers,Id);
    const auto* BI=Body->GetBodyInstance(Hit.BoneName);
    if(!Profile || !BI || !Body->IsSimulatingPhysics(Hit.BoneName)) return false;
    const FVector Direction=(Hit.ImpactPoint-Hit.TraceStart).GetSafeNormal();
    // Cap the change in speed of light bodies and avoid accelerating a
    // falling target indefinitely with repeated contacts.
    const double Speed=FVector::DotProduct(Body->GetPhysicsLinearVelocity(Hit.BoneName),Direction);
    const double Scale=FMath::Clamp(1.-Speed/380.,.15,1.);
    const double Impulse=FMath::Min(Profile->Impulse*(Armor?.34:.72),BI->GetBodyMass()*110.)*Scale;
    Body->AddImpulseAtLocation(Direction*Impulse,Hit.ImpactPoint,Hit.BoneName);
    if(!Dead && AllowCritical && CriticalAt(Hit)==ERangeCritical::Head)
    {
        Dead=true;
        Motion.Critical=ERangeCritical::Head;
        Motion.GuardSide=0;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("BurstCheck")))
        UE_LOG(LogTemp,Display,TEXT("Burst physics %s impulse=%.1f"),*Hit.BoneName.ToString(),Impulse);
    return true;
}

void ARangeShooter::CheckBurst(float Dt)
{
    if(TestTime==0)
    {
        if(Bay!=9) EnterBay(9);
        else ResetTargets();
        Armor=TestStage==4;
        AutoReact=TestStage!=5;
        UE_LOG(LogTemp,Display,TEXT("Burst case %d"),TestStage);
    }
    TestTime+=Dt;
    const float T=TestTime-.72f;
    auto* D=Targets[0].Get();
    auto Cross=[&](float At){return T>=At && T-Dt<At;};
    const int32 Count=TestStage==1?1:TestStage==6?2:10;
    if(Shots<Count && Cross(Shots*(TestStage==6?.48f:.1f)))
    {
        const FVector Point=TestStage==3 && !Shots?D->HeartCenter():D->Body->GetSocketLocation("spine_04");
        View->SetRelativeRotation((Point-View->GetComponentLocation()).Rotation());
        Fire();
    }
    View->SetRelativeRotation(FRotator(-9.,0.,0.));
    View->SetFieldOfView(58);
    for(float At:{.08f,.17f,.28f,.44f,.62f,.93f,1.32f,1.95f})
        if(Cross(At))
        {
            UE_LOG(LogTemp,Display,TEXT("Burst sample %d %.2f hits=%d shots=%d fall=%.3f hip=%.1f dead=%d"),TestStage,T,Hits,Shots,D->FallAge,D->Body->GetSocketLocation("pelvis").Z,D->Dead);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Burst%d_%d.png"),TestStage,FMath::RoundToInt(At*100)),true,false);
        }
    if(T>2.3f)
    {
        TestTime=0;
        if(++TestStage>6) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
    }
}
