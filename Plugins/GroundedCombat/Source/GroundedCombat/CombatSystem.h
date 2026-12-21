#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "Engine/NetSerialization.h"
#include "Subsystems/WorldSubsystem.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "CombatSystem.generated.h"

USTRUCT(BlueprintType)
struct GROUNDEDCOMBAT_API FCaliberBallisticsData
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Label = "9x19";
    // Peaks for an isolated shot, in cm and degrees.
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Kick = .6f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator Rotation = FRotator(3,.15,.25);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Frequency = 34;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CameraFraction = .28f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Impulse = 190;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Twist = 30;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SoftSeconds = .2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MotorFraction = .55f;
};

UCLASS(BlueprintType)
class GROUNDEDCOMBAT_API UCombatCalibers : public UDataAsset
{
    GENERATED_BODY()
public:
    UCombatCalibers();
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FCaliberBallisticsData> Profiles;
    static const FCaliberBallisticsData* Resolve(const UCombatCalibers* Asset, uint8 Id);
};

USTRUCT(BlueprintType)
struct GROUNDEDCOMBAT_API FCaliberHitPayload
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FVector_NetQuantize Location = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly) FVector_NetQuantizeNormal Direction = FVector::ForwardVector;
    UPROPERTY(BlueprintReadOnly) FName HitBone;
    UPROPERTY(BlueprintReadOnly) uint8 CaliberID = 0;
    UPROPERTY(BlueprintReadOnly) uint8 Strength = 100;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFireCue, uint8, Caliber, float, AimPitch);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FImpactCue, FCaliberHitPayload, Hit);

// Pure spring state shared by local prediction, authoritative rays and replicas.
struct GROUNDEDCOMBAT_API FGroundedRecoilSpring
{
    void Kick(const FCaliberBallisticsData& Profile, double Side);
    bool Advance(float Dt);
    FTransform Weapon() const { return FTransform(FRotator(Position.Y,Position.Z,Position.W),FVector(Position.X,0,0)); }
    FRotator Camera() const { return FRotator(Position.Y*CameraScale,Position.Z*CameraScale,0); }
private:
    FVector4 Position = FVector4(0,0,0,0), Velocity = FVector4(0,0,0,0);
    float Omega = 1, CameraScale = 0;
};

UCLASS(ClassGroup=Combat, meta=(BlueprintSpawnableComponent))
class GROUNDEDCOMBAT_API UProceduralRecoilComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UProceduralRecoilComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCombatCalibers> Calibers;
    UPROPERTY(BlueprintReadOnly) FTransform WeaponOffset = FTransform::Identity;
    UPROPERTY(BlueprintReadOnly) FRotator CameraOffset = FRotator::ZeroRotator;
    UPROPERTY(BlueprintAssignable) FFireCue OnRemoteFire;
    UFUNCTION(BlueprintCallable) void PredictShot(uint8 Id);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly) void ConfirmFire(uint8 Id, float Pitch);
    virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Tick) override;
private:
    UFUNCTION(NetMulticast, Unreliable) void RemoteFire(uint8 Id, uint8 Pitch);
    FGroundedRecoilSpring Spring;
    bool IsLocalShooter() const;
};

class UPhysicsHitReactionComponent;

UCLASS()
class GROUNDEDCOMBAT_API UPhysicsBudgetSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadWrite) int32 Limit = 7;
    UPROPERTY(BlueprintReadWrite) float RangeCm = 2800;
    bool Acquire(UPhysicsHitReactionComponent* Request);
    void Release(UPhysicsHitReactionComponent* Item);
private:
    TArray<TWeakObjectPtr<UPhysicsHitReactionComponent>> Active;
};

UENUM(BlueprintType)
enum class ECombatReaction : uint8 { Idle, Flinch, Stumble, Collapsed };

UCLASS(ClassGroup=Combat, meta=(BlueprintSpawnableComponent))
class GROUNDEDCOMBAT_API UPhysicsHitReactionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPhysicsHitReactionComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UCombatCalibers> Calibers;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName LeftFoot = "foot_l";
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RightFoot = "foot_r";
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Pelvis = "pelvis";
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D FootHalfSize = FVector2D(13,6);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float ArmorStagger = 1.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float ArmorDamage = .4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FPhysicalAnimationData Drive;
    UPROPERTY(BlueprintReadOnly) ECombatReaction State = ECombatReaction::Idle;
    UPROPERTY(BlueprintAssignable) FImpactCue OnFallback;
    UPROPERTY(BlueprintAssignable) FImpactCue OnStumble;
    UPROPERTY(BlueprintAssignable) FImpactCue OnCollapse;
    // Supply a server trace result. Returns a damage multiplier for the health system.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
    float ApplyServerHit(const FHitResult& Result, uint8 Id, bool Armored, bool Collapse, bool Interactive, float ImpactScale=1.f);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly) void Recover();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void StopFlinch();
    // End a delayed reaction without applying the original impact a second time.
    void YieldToGravity();
    // Opt in for armed NPCs. Leave the calibrated range targets unchanged.
    bool bYieldOnImpact=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bFollowThroughPose = false;
private:
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Mesh;
    UPROPERTY(Transient) TObjectPtr<UPhysicalAnimationComponent> Motors;
    UPROPERTY(ReplicatedUsing=RefreshCollapse) uint8 CollapseMode = 0;
    UPROPERTY(Replicated) FCaliberHitPayload CollapseHit;
    UPROPERTY(Replicated) FVector_NetQuantize PelvisTarget = FVector::ZeroVector;
    UFUNCTION() void RefreshCollapse();
    UFUNCTION(NetMulticast, Unreliable) void Flinch(FCaliberHitPayload Hit);
    FCaliberHitPayload Current;
    float Age = 0, Hold = 0, Weak = 0;
    FName Branch;
    void Push(const FCaliberHitPayload& Hit);
    void SetDrive(float Scale);
};

