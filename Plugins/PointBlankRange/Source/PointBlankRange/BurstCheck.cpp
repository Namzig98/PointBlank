#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "PhysicsEngine/BodyInstance.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
// A single support query on limb contact. Keep the normal airborne
// response for a hanging limb, even if the pelvis has already landed.
bool GroundedLimbImpact(ARangeDummy& D,FBodyInstance& Bone,const FHitResult& Hit,
    const FRegionProfile& Region,FVector Direction,double Power)
{
    if((!Region.Arm() && !Region.Leg()) || D.FallAge<.5f || Power<=0.) return false;
    const FVector Center=Bone.GetCOMPosition();
    const double Clearance=Bone.IsInstanceAwake()?9.:16.;
    const double Reach=FMath::Clamp(Bone.GetBodyBounds().GetExtent().Z+Clearance,12.,34.);
    FHitResult Floor;
    if(!D.GetWorld()->LineTraceSingleByObjectType(Floor,Center+FVector::UpVector*2.,Center-FVector::UpVector*Reach,
        FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,&D)) ||
        Floor.bStartPenetrating || Floor.ImpactNormal.Z<.55) return false;

    const FVector Normal=Floor.ImpactNormal;
    const FVector Along=FVector::VectorPlaneProject(Direction,Normal);
    const FVector Lever=Hit.ImpactPoint-Center;
    const FVector Radial=FVector::VectorPlaneProject(Lever,Normal).GetClampedToMaxSize(5.)/5.;
    // A downward shot against a supporting surface produces a short
    // localized rebound and a sweep away from the edge of contact.
    const double Down=FMath::Max(0.,-Direction.Dot(Normal));
    const FVector Kick=Along-Radial*(.32*Down)+Normal*(.21+.36*Down);
    const double Mass=FMath::Max(.1,double(Bone.GetBodyMass()));
    const double Response=FMath::Clamp(FMath::Sqrt(2.5/Mass),.62,1.24);
    const double Energy=FMath::Sqrt(Power/490.)*Region.Kick*Response;
    const double Speed=FMath::Max(0.,Bone.GetUnrealWorldVelocity().Dot(Kick.GetSafeNormal()));
    // Soft saturation retains caliber differences on the lightest bones.
    const double Uncapped=165.*Energy;
    const double Delta=Uncapped/FMath::Sqrt(1.+FMath::Square(Uncapped/285.))*
        (1.-.9*FMath::SmoothStep(75.,320.,Speed));
    Bone.WakeInstance();
    Bone.AddImpulseAtPosition(Kick*(Mass*Delta),Hit.ImpactPoint);
    if(FParse::Param(FCommandLine::Get(),TEXT("GroundHitCheck")))
        UE_LOG(LogTemp,Display,TEXT("Ground kick %s mass=%.2f power=%.0f delta=%.1f"),Region.Name,Mass,Power,Delta);
    return true;
}
}

void ARangeDummy::ScheduleRestCheck(bool Confirm)
{
    // A constrained limb can keep jittering just above Chaos's sleep
    // threshold. Check twice, only after a quiet gap. A fresh hit replaces
    // the pending timer, so even an automatic burst uses one timer.
    GetWorldTimerManager().SetTimer(RestCheck,FTimerDelegate::CreateWeakLambda(this,[this,Confirm]()
    {
        if(!Dead || Reaction->State!=ECombatReaction::Collapsed || !Body->IsAnyRigidBodyAwake()) return;
        for(const auto* B:Body->Bodies)
        {
            if(!B || !B->IsInstanceAwake()) continue;
            if(B->GetUnrealWorldVelocity().SizeSquared()>36. ||
               B->GetUnrealWorldAngularVelocityInRadians().SizeSquared()>.36) return;
        }
        if(Confirm) Body->PutAllRigidBodiesToSleep();
        else ScheduleRestCheck(true);
    }),Confirm?.45f:3.f,false);
}

bool ARangeDummy::HitRagdoll(const FHitResult& Hit,int32 Id,bool Armor,bool AllowCritical)
{
    if(!HasAuthority() || Hit.GetComponent()!=Body || !Hit.bBlockingHit || Hit.BoneName.IsNone()) return false;
    const auto* Profile=UCombatCalibers::Resolve(Reaction->Calibers,Id);
    auto* BI=Body->GetBodyInstance(Hit.BoneName);
    if(!Profile || !BI || !Body->IsSimulatingPhysics(Hit.BoneName)) return false;
    const FVector Direction=(Hit.ImpactPoint-Hit.TraceStart).GetSafeNormal();
    if(Direction.IsNearlyZero()) return false;
    // Keep the existing fall velocities. Limit additional acceleration
    // along the shot, without damping the whole impulse during free fall.
    const bool HeadFall=Dead && Motion.Critical==ERangeCritical::Head;
    const double Speed=FVector::DotProduct(BI->GetUnrealWorldVelocity(),Direction);
    const double Scale=HeadFall?1.-.85*FMath::SmoothStep(240.,540.,Speed):FMath::Clamp(1.-Speed/380.,.15,1.);
    const auto& Region=FRegionProfile::Get(RegionAt(Hit));
    if(Dead) ScheduleRestCheck();
    if(GroundedLimbImpact(*this,*BI,Hit,Region,Direction,Profile->Impulse)) return true;
    const double ImpulseScale=Armor && Region.Protected()?(HeadFall?.51:.34):(HeadFall?1.08:.72);
    const double Requested=Profile->Impulse*Region.Kick*ImpulseScale;
    const double Impulse=FMath::Min(Requested,BI->GetBodyMass()*(HeadFall?165.:110.))*Scale;
    // Apply at the actual surface point so off-center hits also rotate
    // the struck segment. Never restart the collapse or re-pose the body.
    BI->WakeInstance();
    BI->AddImpulseAtPosition(Direction*Impulse,Hit.ImpactPoint);
    if(!Dead && AllowCritical && Region.Critical==ERangeCritical::Head)
    {
        Dead=true;
        Motion.Critical=ERangeCritical::Head;
        Motion.GuardSide=0;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("BurstCheck")) || FParse::Param(FCommandLine::Get(),TEXT("HeadFollowCheck")))
        UE_LOG(LogTemp,Display,TEXT("Burst physics %s impulse=%.1f"),*Hit.BoneName.ToString(),Impulse);
    return true;
}

void ARangeShooter::CheckBurst(float Dt)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("HeadFollowCheck")))
    {
        // Same opening shot each time. Compare an uninterrupted fall with
        // three follow-up calibers, tracing the moving physics bodies.
        if(TestTime==0){EnterBay(9);Select(1);}
        auto* D=Targets[0].Get();
        TestTime+=Dt;
        const float Age=TestTime-.65f;
        auto Cross=[&](float At){return Age>=At && Age-Dt<At;};
        auto AimAt=[&](FVector P){View->SetRelativeRotation((P-View->GetComponentLocation()).Rotation());};
        if(Cross(0))
        {
            AimAt(D->Body->GetSocketLocation("head")+FVector(0,0,6));
            Fire();
            ensureAlways(LastHit && D->Dead && D->Motion.Critical==ERangeCritical::Head);
            if(TestStage>1) Select(TestStage-2);
        }
        if(Age>=0)
        {
            ensureAlways(D->Dead && D->Reaction->State==ECombatReaction::Collapsed && D->Body->IsSimulatingPhysics("head"));
            const auto* Rib=D->Body->GetBodyInstance("spine_04");
            if(!ensureAlways(Rib)){CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;}
            if(TestStage>1 && (Cross(.10f) || Cross(.25f) || Cross(.40f)))
            {
                const auto* Bone=Age<.18f?Rib:D->Body->GetBodyInstance(Age<.33f?"upperarm_l":"pelvis");
                const float Before=D->FallAge;
                AimAt(Bone?Bone->GetCOMPosition():Rib->GetCOMPosition());
                Fire();
                ensureAlways(LastHit && D->FallAge==Before && D->Motion.Critical==ERangeCritical::Head);
            }
            if(Cross(.15f) || Cross(.30f) || Cross(.45f) || Cross(.8f))
                UE_LOG(LogTemp,Display,TEXT("Follow case=%d t=%.3f hits=%d ribX=%.2f vx=%.2f hipZ=%.2f"),
                    TestStage,Age,Hits,Rib->GetCOMPosition().X,Rib->GetUnrealWorldVelocity().X,D->Body->GetSocketLocation("pelvis").Z);
            if(Age>1.25f)
            {
                ensureAlways(Hits==(TestStage==1?1:4));
                TestTime=0;
                if(++TestStage>4) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
            }
        }
        return;
    }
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
