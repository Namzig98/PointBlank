#include "CombatSystem.h"
#include "CombatMath.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

UPhysicsHitReactionComponent::UPhysicsHitReactionComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
    Drive.bIsLocalSimulation = false;
    Drive.OrientationStrength = 900;
    Drive.AngularVelocityStrength = 65;
    Drive.PositionStrength = 600;
    Drive.VelocityStrength = 55;
}

void UPhysicsHitReactionComponent::BeginPlay()
{
    Super::BeginPlay();
    Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
    if (!Mesh) return;
    Motors = NewObject<UPhysicalAnimationComponent>(GetOwner());
    Motors->RegisterComponent();
    Motors->SetSkeletalMeshComponent(Mesh);
    Motors->SetComponentTickEnabled(false);
    RefreshCollapse();
}

void UPhysicsHitReactionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Budget=GetWorld()->GetSubsystem<UPhysicsBudgetSubsystem>()) Budget->Release(this);
    if (IsValid(Motors)) Motors->DestroyComponent();
    Super::EndPlay(Reason);
}

void UPhysicsHitReactionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UPhysicsHitReactionComponent,CollapseHit);
    DOREPLIFETIME(UPhysicsHitReactionComponent,PelvisTarget);
    DOREPLIFETIME(UPhysicsHitReactionComponent,CollapseMode);
}

float UPhysicsHitReactionComponent::ApplyServerHit(const FHitResult& Result,uint8 Id,bool Armored,bool Collapse,bool Interactive,float ImpactScale)
{
    if (!GetOwner()->HasAuthority() || CollapseMode || !Mesh || !Result.bBlockingHit ||
        Result.GetComponent()!=Mesh || !Mesh->GetBodyInstance(Result.BoneName) || Result.BoneName.IsNone()
        || !UCombatCalibers::Resolve(Calibers,Id)) return 0;
    const FVector Travel = (Result.TraceEnd-Result.TraceStart).GetSafeNormal();
    if (Travel.IsNearlyZero()) return 0;
    FCaliberHitPayload Hit;
    Hit.Location = Result.ImpactPoint;
    Hit.HitBone = Result.BoneName;
    Hit.CaliberID = Id;
    Hit.Direction = Travel;
    const float Incidence = FMath::Clamp(float(-FVector::DotProduct(Travel,Result.ImpactNormal)),.2f,1.f);
    Hit.Strength = uint8(FMath::Clamp(FMath::RoundToInt(100.f*Incidence*(Armored?ArmorStagger:1.f)*FMath::Clamp(ImpactScale,.1f,2.f)),0,255));
    if (Collapse)
    {
        CollapseHit = Hit;
        CollapseMode = Interactive ? 2 : 1;
        PelvisTarget = Mesh->GetBoneLocation(Pelvis);
        GetOwner()->ForceNetUpdate();
        RefreshCollapse();
    }
    else Flinch(Hit);
    return Armored ? ArmorDamage : 1.f;
}

void UPhysicsHitReactionComponent::Push(const FCaliberHitPayload& Hit)
{
    const auto* P = UCombatCalibers::Resolve(Calibers,Hit.CaliberID);
    if (!P || !Mesh->IsSimulatingPhysics(Hit.HitBone)) return;
    const FVector Dir = Hit.Direction;
    const float Scale = Hit.Strength*.01f;
    Mesh->AddImpulseAtLocation(Dir*(P->Impulse*Scale),Hit.Location,Hit.HitBone);
    Mesh->AddAngularImpulseInRadians(FVector::CrossProduct(FVector::UpVector,Dir)*(P->Twist*Scale),Hit.HitBone);
}

void UPhysicsHitReactionComponent::SetDrive(float Scale)
{
    FPhysicalAnimationData Settings = Drive;
    Settings.OrientationStrength *= Scale;
    Settings.PositionStrength *= Scale;
    Settings.AngularVelocityStrength *= FMath::Sqrt(Scale);
    Settings.VelocityStrength *= FMath::Sqrt(Scale);
    Motors->ApplyPhysicalAnimationSettingsBelow(Branch,Settings,true);
}

void UPhysicsHitReactionComponent::Flinch_Implementation(FCaliberHitPayload Hit)
{
    if (CollapseMode || GetNetMode()==NM_DedicatedServer) return;
    const auto* P = UCombatCalibers::Resolve(Calibers,Hit.CaliberID);
    if (!P || !Mesh || !Motors || Hit.HitBone==Pelvis || !Mesh->GetBodyInstance(Hit.HitBone)
        || !Mesh->IsPhysicsCollisionEnabled())
    {
        OnFallback.Broadcast(Hit);
        return;
    }
    auto* Budget = GetWorld()->GetSubsystem<UPhysicsBudgetSubsystem>();
    if (!Branch.IsNone() && Branch!=Hit.HitBone) StopFlinch();
    if (!Budget || !Budget->Acquire(this))
    {
        StopFlinch();
        OnFallback.Broadcast(Hit);
        return;
    }
    Current = Hit;
    Age = 0;
    Hold = FMath::Clamp(P->SoftSeconds,.2f,.5f);
    Weak = FMath::Clamp(P->MotorFraction,0.f,1.f);
    if (bYieldOnImpact) Weak=FMath::Max(.10f,Weak*.68f);
    Branch = Hit.HitBone;
    if (State!=ECombatReaction::Stumble) State = ECombatReaction::Flinch;
    Motors->SetComponentTickEnabled(true);
    Mesh->SetAllBodiesBelowSimulatePhysics(Branch,true);
    SetDrive(Weak);
    Mesh->SetAllBodiesBelowPhysicsBlendWeight(Branch,bYieldOnImpact?.82f:bFollowThroughPose?.72f:1.f);
    Push(Hit);
    SetComponentTickEnabled(true);
}

void UPhysicsHitReactionComponent::StopFlinch()
{
    if (Branch.IsNone()) return;
    Mesh->SetAllBodiesBelowPhysicsBlendWeight(Branch,0);
    Mesh->SetAllBodiesBelowSimulatePhysics(Branch,false);
    Motors->SetSkeletalMeshComponent(nullptr);
    Motors->SetSkeletalMeshComponent(Mesh);
    Motors->SetComponentTickEnabled(false);
    Branch = NAME_None;
    State = ECombatReaction::Idle;
    SetComponentTickEnabled(false);
    GetWorld()->GetSubsystem<UPhysicsBudgetSubsystem>()->Release(this);
}

void UPhysicsHitReactionComponent::YieldToGravity()
{
    if (!GetOwner()->HasAuthority() || !Mesh || CollapseMode) return;
    CollapseHit=Current;
    CollapseHit.Strength=0;
    CollapseMode=1;
    GetOwner()->ForceNetUpdate();
    RefreshCollapse();
}

void UPhysicsHitReactionComponent::Recover()
{
    if (!GetOwner()->HasAuthority() || !CollapseMode) return;
    CollapseMode = 0;
    RefreshCollapse();
    GetOwner()->ForceNetUpdate();
}

void UPhysicsHitReactionComponent::RefreshCollapse()
{
    if (!Mesh || !Motors) return;
    if (!CollapseMode)
    {
        if (State!=ECombatReaction::Collapsed) return;
        SetComponentTickEnabled(false);
        SetComponentTickInterval(0);
        Mesh->SetAllBodiesPhysicsBlendWeight(0);
        Mesh->SetAllBodiesSimulatePhysics(false);
        State = ECombatReaction::Idle;
        return;
    }
    StopFlinch();
    State = ECombatReaction::Collapsed;
    if (CollapseMode==2 || GetNetMode()!=NM_DedicatedServer)
    {
        Mesh->SetAllBodiesSimulatePhysics(true);
        Mesh->SetAllBodiesPhysicsBlendWeight(1);
        if (CollapseHit.Strength) Push(CollapseHit);
        if (CollapseMode==2)
        {
            SetComponentTickInterval(GetOwner()->HasAuthority()?.2f:0.f);
            SetComponentTickEnabled(true);
        }
    }
    OnCollapse.Broadcast(CollapseHit);
}

void UPhysicsHitReactionComponent::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Type,Tick);
    if (!Mesh) return;
    if (State==ECombatReaction::Collapsed)
    {
        const FVector Here = Mesh->GetBoneLocation(Pelvis);
        if (GetOwner()->HasAuthority()) PelvisTarget = Here;
        else
        {
            const FVector Delta = FVector(PelvisTarget)-Here;
            if (Delta.SizeSquared()>25)
                Mesh->AddImpulse((Delta*4-Mesh->GetPhysicsLinearVelocity(Pelvis)).GetClampedToMaxSize(160)*FMath::Min(1.f,Dt*8),Pelvis,true);
        }
        return;
    }
    if (Branch.IsNone()) return;
    Age += Dt;
    if (State==ECombatReaction::Flinch && Mesh->DoesSocketExist(LeftFoot) && Mesh->DoesSocketExist(RightFoot))
    {
        const FTransform Frame = GetOwner()->GetActorTransform();
        auto XY = [&Frame](FVector P){return FVector2D(Frame.InverseTransformPosition(P));};
        if (!Grounded::Supported(XY(Mesh->GetSkeletalCenterOfMass()),XY(Mesh->GetSocketLocation(LeftFoot)),
                                 XY(Mesh->GetSocketLocation(RightFoot)),FootHalfSize))
        {
            State = ECombatReaction::Stumble;
            OnStumble.Broadcast(Current);
            if (Branch.IsNone()) return;
        }
    }
    if (bYieldOnImpact)
    {
        // Absorb the impulse, then gradually restore muscle drive before
        // handing the limb back to the pose. Heavier profiles take longer.
        const float End=.24f+.55f*Hold;
        const float Recover=FMath::SmoothStep(.055f,End,Age);
        SetDrive(FMath::Lerp(Weak,1.f,Recover));
        const float Fade=FMath::SmoothStep(.095f,End,Age);
        Mesh->SetAllBodiesBelowPhysicsBlendWeight(Branch,.82f*(1-Fade));
        if (Age>=End) StopFlinch();
        return;
    }
    if (bFollowThroughPose)
    {
        const float Fade = FMath::SmoothStep(.065f,.275f,Age);
        Mesh->SetAllBodiesBelowPhysicsBlendWeight(Branch,.72f*(1-Fade));
        if (Fade>=1) StopFlinch();
        return;
    }
    if (Age<=Hold) return;
    const float Alpha = FMath::SmoothStep(0.f,.4f,Age-Hold);
    SetDrive(FMath::Lerp(Weak,1.f,Alpha));
    Mesh->SetAllBodiesBelowPhysicsBlendWeight(Branch,1-Alpha);
    if (Alpha>=1) StopFlinch();
}

