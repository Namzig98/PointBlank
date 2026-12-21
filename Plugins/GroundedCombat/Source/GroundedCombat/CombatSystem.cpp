#include "CombatSystem.h"
#include "CombatMath.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

UCombatCalibers::UCombatCalibers()
{
    Profiles.SetNum(3);
    auto& Rifle = Profiles[1];
    Rifle.Label = "5.56x45";
    Rifle.Kick = 1.8f;
    Rifle.Rotation = FRotator(1.35,.2,.18);
    Rifle.Frequency = 26;
    Rifle.Impulse = 490;
    Rifle.Twist = 320;
    Rifle.SoftSeconds = .32f;
    Rifle.MotorFraction = .28f;
    auto& Heavy = Profiles[2];
    Heavy.Label = "7.62x39";
    Heavy.Kick = 3.1f;
    Heavy.Rotation = FRotator(4.1,.85,.5);
    Heavy.Frequency = 16;
    Heavy.Impulse = 780;
    Heavy.Twist = 640;
    Heavy.SoftSeconds = .43f;
    Heavy.MotorFraction = .14f;
}

const FCaliberBallisticsData* UCombatCalibers::Resolve(const UCombatCalibers* Asset, uint8 Id)
{
    const auto& List = (Asset ? Asset : GetDefault<UCombatCalibers>())->Profiles;
    return List.IsValidIndex(Id) ? &List[Id] : nullptr;
}

UProceduralRecoilComponent::UProceduralRecoilComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UProceduralRecoilComponent::IsLocalShooter() const
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    return Pawn && Pawn->IsPlayerControlled() && Pawn->IsLocallyControlled();
}

void UProceduralRecoilComponent::PredictShot(uint8 Id)
{
    const auto* P = UCombatCalibers::Resolve(Calibers,Id);
    if (!P || !IsLocalShooter()) return;
    Spring.Kick(*P, FMath::FRandRange(-1.f,1.f));
    SetComponentTickEnabled(true);
}

void FGroundedRecoilSpring::Kick(const FCaliberBallisticsData& P, double Side)
{
    Omega = FMath::Clamp(P.Frequency,1.f,100.f);
    CameraScale = FMath::Clamp(P.CameraFraction,0.f,1.f);
    Velocity += FVector4(-P.Kick,P.Rotation.Pitch,Side*P.Rotation.Yaw,Side*P.Rotation.Roll)
        * (2.718281828459 * Omega);
}

bool FGroundedRecoilSpring::Advance(float Dt)
{
    Grounded::Step(Position,Velocity,Omega,Dt);
    if (Position.SizeSquared() >= 1.e-7 || Velocity.SizeSquared() >= 1.e-5) return true;
    Position = Velocity = FVector4(0,0,0,0);
    return false;
}

void UProceduralRecoilComponent::ConfirmFire(uint8 Id, float Pitch)
{
    if (GetOwner()->HasAuthority() && UCombatCalibers::Resolve(Calibers,Id))
        RemoteFire(Id,FRotator::CompressAxisToByte(Pitch));
}

void UProceduralRecoilComponent::RemoteFire_Implementation(uint8 Id, uint8 Pitch)
{
    if (GetNetMode()!=NM_DedicatedServer && !IsLocalShooter())
        OnRemoteFire.Broadcast(Id,FRotator::NormalizeAxis(FRotator::DecompressAxisFromByte(Pitch)));
}

void UProceduralRecoilComponent::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Type,Tick);
    if (!IsLocalShooter()) Spring = FGroundedRecoilSpring();
    if (!Spring.Advance(Dt)) SetComponentTickEnabled(false);
    WeaponOffset = Spring.Weapon();
    CameraOffset = Spring.Camera();
}

void UPhysicsBudgetSubsystem::Release(UPhysicsHitReactionComponent* Item)
{
    Active.RemoveAllSwap([Item](const auto& P){return !P.IsValid() || P.Get()==Item;});
}

bool UPhysicsBudgetSubsystem::Acquire(UPhysicsHitReactionComponent* Request)
{
    Release(Request);
    auto* PC = UGameplayStatics::GetPlayerController(GetWorld(),0);
    if (!PC || Limit<=0) return false;
    FVector Eye;
    FRotator View;
    PC->GetPlayerViewPoint(Eye,View);
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    auto Score = [&](const UPhysicsHitReactionComponent* C)
    {
        const FVector Point = C->GetOwner()->GetActorLocation();
        const double Dist = FVector::Distance(Point,Eye);
        FVector2D Pixel;
        const bool Visible = PC->ProjectWorldLocationToScreen(Point,Pixel)
            && Pixel.X>=0 && Pixel.Y>=0 && Pixel.X<Width && Pixel.Y<Height;
        return Dist + (Visible ? 0.0 : RangeCm);
    };
    if (FVector::Distance(Eye,Request->GetOwner()->GetActorLocation())>RangeCm) return false;
    while (Active.Num()>=Limit)
    {
        int32 Worst=0;
        for (int32 I=1; I<Active.Num(); ++I)
            if (Score(Active[I].Get())>Score(Active[Worst].Get())) Worst=I;
        if (Score(Request)>=Score(Active[Worst].Get())) return false;
        auto* Old=Active[Worst].Get();
        Active.RemoveAtSwap(Worst);
        Old->StopFlinch();
    }
    Active.Add(Request);
    return true;
}
