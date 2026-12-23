#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "CombatSystem.h"
#include "Animation/AnimInstance.h"
#include "RangeFunction.h"
#include "RangeRegions.h"
#include "RangeMovement.h"
#include "PointBlankRange.generated.h"

// One short cosmetic beat, played locally on each operator rig. No gameplay clock
// or inventory state depends on this pose.
enum class EOperatorGesture : uint8 { Press, Mount, Pull, Push };
struct FOperatorGesturePose
{
    EOperatorGesture Action=EOperatorGesture::Press;
    FVector Target=FVector::ZeroVector;
    double Age=1.,Release=0.,Reach=0.,Lower=0.;
    uint8 Slot=0;

    void Advance(double Dt,bool Interrupted)
    {
        if (Age>=1.) return;
        Age+=Dt;
        if (Interrupted) Age=1.;
        Reach=FMath::SmoothStep(.035,.20,Age)*(1.-FMath::SmoothStep(Release,Release+.20,Age));
        Lower=FMath::SmoothStep(0.,.17,Age)*(1.-FMath::SmoothStep(Release+.055,Release+.25,Age));
    }
};

// Signed side in Manny component space, +1 left, -1 right.
struct FRangeStance
{
    int32 Side=0, Knee=0;
    float Age=10, Bias=0, Dip=0, Step=0, Lift=0, Lower=0, Settle=0;
    bool Stumbled=false;
    bool Grounded=false, Attempted=false, Failed=false, Pulling=false;
    float GiveWay=0;
    float DragWeight=0, DragPhase=0;
    static double DragProgress(double Phase)
    {
        return .7*FMath::SmoothStep(.0,.66,Phase)+.3*FMath::SmoothStep(.52,1.,Phase);
    }
    float RiseTime=-1, RiseEffort=0, FloorBlend=0, GroundTime=0, Retreat=0, Cycle=0;
    float Roll=0, Peek=0, CoverTime=0;
    float GroundYawRate=0, StrokeWeight=0, PullSpeed=0;
    // One stroke per pulling arm. The single-arm recovery needs more time.
    static double PullDistance(double Clock,bool Both)
    {
        return FMath::FloorToDouble(Clock)+FMath::SmoothStep(.09,Both?.91:.58,FMath::Frac(Clock));
    }
    float LandingTime=0, LandingLoad=0;
    FVector FallCarry=FVector::ZeroVector;
    FVector PalmGoal[2]={}, ElbowGoal[2]={};
    float PalmWeight[2]={};
    bool Arrived=false, Protected=false, Blocked=false, Clear=false;
    bool Rising() const {return RiseTime>=0;}
    FVector Correction=FVector::ZeroVector;
    bool Stable() const {return Age>=Settle && !Rising() && !Pulling && (!Grounded || FloorBlend>=.999f);}
    const TCHAR* Label() const
    {
        if(Grounded)
        {
            if(FloorBlend<.99f) return TEXT("GOING DOWN");
            if(Roll<1) return TEXT("ROLLING");
            if(FMath::Abs(GroundYawRate)>3.f) return TEXT("TURNING");
            if(Pulling) return TEXT("CRAWLING");
            if(Blocked) return TEXT("PINNED");
            if(!Arrived) return TEXT("PRONE");
            if(Peek>.85f) return Clear?TEXT("PEEKING"):TEXT("HOLD FIRE");
            return Protected?TEXT("IN COVER"):TEXT("PRONE");
        }
        if(DragWeight>.02f) return TEXT("DRAGGING LEG");
        if(GiveWay>0 && Age<.38f) return TEXT("LEG GAVE WAY");
        if(Rising()) return Failed && RiseTime>.72f?TEXT("BUCKLING"):TEXT("STANDING UP");
        if(Knee && Attempted && Failed) return TEXT("STAYING LOW");
        if(Knee) return Lower<.99f?TEXT("KNEE DROP"):Knee>0?TEXT("LEFT KNEE"):TEXT("RIGHT KNEE");
        if(!Stable() && Stumbled) return TEXT("STUMBLE");
        if(FMath::Abs(Bias)<.5f) return TEXT("EVEN STANCE");
        return Bias<0?TEXT("WEIGHT RIGHT"):TEXT("WEIGHT LEFT");
    }
};

struct FRangeBrace
{
    FVector Target=FVector::ZeroVector, Normal=FVector::UpVector;
    float Weight=0, Hold=-1;
    bool Cover=false, Edge=false, Released=false;
    TWeakObjectPtr<UPrimitiveComponent> Surface;
};
struct FRangeMotion
{
    ERangeZone Zone=ERangeZone::Chest;
    FImpactSway Sway;
    float Time=-1, Strength=1, Side=1, Deadline=1.3f, Twist=1;
    bool Drop=false;
    float EntrySpeed=0;
    bool LoadedLeg=false;
    ERangeCritical Critical=ERangeCritical::None;
    int32 GuardSide=0;
    FVector CatchOffset=FVector::ZeroVector;
    FName Bone;
    FVector LocalContact=FVector::ZeroVector;
};

UCLASS()
class URangePose : public UAnimInstance
{
    GENERATED_BODY()
public:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

UCLASS()
class ARangeDummy : public AActor
{
    GENERATED_BODY()
public:
    ARangeDummy();
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
    UPROPERTY() TObjectPtr<UPhysicsHitReactionComponent> Reaction;
    UFUNCTION() void Fallback(FCaliberHitPayload Hit);
    UFUNCTION() void Stumble(FCaliberHitPayload Hit);
    UPROPERTY() TObjectPtr<class UAnimSequence> Idle;
    FRangeMotion Motion;
    FRegionInjuries Injuries;
    ERangePart RegionAt(const FHitResult& Hit) const;
    void ImpactJoint(const FHitResult& Hit,const FRegionProfile& Profile,double Strength);
    struct FFallSample
    {
        FTransform Last=FTransform::Identity;
        FVector Linear=FVector::ZeroVector, Angular=FVector::ZeroVector;
        bool Valid=false;
    };
    TMap<FName,FFallSample> FallSamples;
    FTimerHandle RestCheck;
    void ScheduleRestCheck(bool Confirm=false);
    FVector StaggerVelocity=FVector::ZeroVector, ImpactHeading=FVector::ZeroVector;
    FQuat ImpactFrame=FQuat::Identity;
    float TravelYaw=0, TravelDistance=0, FallAge=-1;
    bool Catching=false;
    int32 PlantedSide=0, CatchSteps=0;
    float LimpLoad=0;
    float StableTravel=0;
    int32 WeightTransfer=0;
    FVector BuckleDrift=FVector::ZeroVector;
    FRandomStream FootRolls;
    void CheckFooting(float Dt);
    FVector RunVelocity=FVector::ZeroVector;
    FVector RunHeading=FVector::ZeroVector;
    bool CarryBlocked=false;
    FVector RunningDrift(FVector Flinch,float Dt) const;
    void AdvanceStagger(float Dt);
    void SampleFall(float Dt);
    void ReleaseFall();
    bool Dead=false;
    ERangeCritical CriticalAt(const FHitResult& Hit) const;
    FVector HeartCenter() const;
    void HoldNeck(float Dt);
    const TCHAR* CriticalStatus() const;
    FRangeBrace Brace[2];
    // A support attempt keeps the last stumble pose live until the hand unloads.
    float CatchDemand=0, SupportAge=-1, SupportDuration=0;
    int32 SupportHand=INDEX_NONE;
    bool CanRise=false;
    bool TrySupport();
    void AdvanceSupport(float Dt);
    FVector FallDirection=FVector::ZeroVector;
    float ScanIn=0;
    void PrepareBrace(float Dt);
    void BlendFall(float Dt);
    FRangeStance Stance;
    void LegImpact(bool Left);
    void AdvanceStance(float Delta);
    void AdvanceGround(float Delta);

    FVector CrawlGoal=FVector::ZeroVector;
    virtual bool ChooseCover();
    bool EvaluateCover(FVector Spot, bool& CanFire, FVector& Edge, float& Quality) const;
    bool RouteTo(FVector Goal,FVector& Bend) const;
    bool PathClear(FVector Start,FVector End) const;
    float ReportIn=-1, SightTick=0, LastSeen=99, ContactAge=99, TurnRate=0, TravelSpeed=0;
    FVector ReportPoint=FVector::ZeroVector;
    bool SawLastSample=false;
    void TurnToward(float Heading,float Dt);
    UPROPERTY() TObjectPtr<UAnimSequence> PistolPose;
    void NoticeShot(FVector Origin);
    void UpdateThreat(float Dt);
    void RunToCover(float Dt);
    bool bExternalOrders=false;
    int32 Bay=8;
    int32 RunSign=1;
    void Shuttle(float Dt);
    void RequestSearch();
    UPROPERTY() TObjectPtr<UAnimSequence> Jog;
    UPROPERTY() TObjectPtr<UAnimSequence> StepLeft;
    UPROPERTY() TObjectPtr<UAnimSequence> StepRight;
    float LateralSpeed=0, HideFor=1, ExposedTime=0, RetryEdge=0;
    int32 RoundsLeft=0, BurstStart=0;
    bool Retreating=false;
    FVector FailedEdge=FVector::ZeroVector;
    bool WantExposure(float Dt,float Extension);
    bool AtCover() const {return Stance.Grounded?Stance.Arrived:(Hiding || Relocate>0);}
    void FinishPeek(bool Blocked);
    void VaryTiming();
    FVector BendPoint=FVector::ZeroVector, PeekSpot=FVector::ZeroVector, LastThreat=FVector::ZeroVector;
    bool NeedCover=false, Moving=false, Hiding=false, HasEdge=false, Replan=false, HasBend=false;
    // Short-term defensive response. Threat position still comes from
    // perception and nearby shots, never the player's hidden location.
    float FlinchGuard=0, StayLow=0, ExposureRisk=0;
    float Caution() const;
    float SidestepTime() const;
    float Think=0,Pressure=0,JogWeight=0,RunSpeed=0,Relocate=0,HideTime=0;
    int32 Searches=0;
    bool CanShoot() const {return !Moving && (!AtCover() || (RoundsLeft>0 && !Retreating));}
    void InterruptRise();
    float ResumeTime() const;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FRangeFunction Function;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sidearm;
    UPROPERTY() TObjectPtr<class UBoxComponent> DroppedGun;
    float Transfer=-1, GripTime=0, GripDip=0, GripShake=0;
    int32 GivingHand=0;
    FVector EscapeFrom=FVector::ZeroVector;
    bool DeadLeg() const
    {
        const float Weak=FMath::Min(Function.LeftLeg,Function.RightLeg);
        return !Stance.Grounded && Stance.Knee &&
            (Weak<=.001f || (bExternalOrders && (Weak<Function.RiseMinimum || (Stance.Failed && !Stance.Rising()))))
            && FMath::Max(Function.LeftLeg,Function.RightLeg)>=.32f;
    }
    void RunAway(float Dt);
    void FollowRoute(float Dt);
    bool WeakLeft=false, WeakRight=false;
    FRotator PistolAim=FRotator::ZeroRotator;
    FVector GunSpeed=FVector::ZeroVector, LastGun=FVector::ZeroVector;
    double GunStamp=-1;
    void PlaceGun();
    void ReleaseGun();
    void ChangeGrip(int32 PriorHand);
    void UpdateGrip(float Dt);
    UPROPERTY() TObjectPtr<class UPointLightComponent> Muzzle;
    UPROPERTY() TObjectPtr<class USoundBase> Report;
    bool Engaged=false, Suppressing=false, WaitingForFire=false;
    float Ready=0,Delay=0,ShotAge=10;
    int32 Fired=0;
    FVector LastCenter=FVector::ZeroVector;
    FVector AimPoint=FVector::ZeroVector;
    void UpdateReturnFire(float Delta);
    void UpdateBalance(float Delta);
    float Load=0, SinceImpact=10;
    float BurstLoad=0, TorsoGap=10, CollapseIn=-1;
    int32 TorsoHits=0;
    bool HitRagdoll(const FHitResult& Hit,int32 Id,bool Armor,bool AllowCritical);
    FString Respond(const FHitResult& Hit,int32 Id,bool Armor,bool ForceDrop,bool Auto,ERangePart Part=ERangePart::Count);
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
};

namespace RangeWeapons
{
    struct FSpec
    {
        int32 Capacity;
        float ReloadSeconds, RepeatSeconds, SoundPitch;
        bool bAutomatic;
    };
    inline constexpr FSpec Slots[] = {
        {15, 1.56f, 0.f,   1.3f, false},
        {30, 1.98f, .095f, 1.f,  true},
        {30, 1.86f, .14f,  .8f, false}
    };
    inline constexpr double TraceLength = 3000.;
}

UCLASS()
class ARangeShooter : public APawn
{
    GENERATED_BODY()
public:
    ARangeShooter();
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
    void CheckPosture(float Dt);
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    UPROPERTY() TObjectPtr<class UCameraComponent> View;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Weapon;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Magazine;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Slide;
    UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Arms;
    UPROPERTY() TObjectPtr<class UPoseableMeshComponent> PlayerBody;
    UPROPERTY(Transient) TObjectPtr<UPoseableMeshComponent> OperatorHead;
    void UpdatePlayerBody(float Dt);
    void PosePlayerSpine(const FTransform& Hip,const FVector& Travel,const FVector& Load);
    void CheckPlayerBody(float Dt);
    struct FCharacterView
    {
        bool Active=false, Raw=false;
        double Azimuth=130., Elevation=12., Distance=325.;
    } Inspection;
    void EndInspection();
    void InspectCamera(FMinimalViewInfo& OutResult) const;
    void PresentCharacter();
    void CheckCharacterView(float Dt);
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> BodyClips[11];
    void SetupBodyClips();
    bool SampleBodyClips(const FVector& Travel,double Distance,double Dt,FTransform (&CrouchFeet)[2]);
    struct FPlayerStep
    {
        double Yaw=0, Phase=0, IdleTime=0;
        double Sprint=0, ShoulderSwing=0, LowReady=0;
        double Carry=0, CarryRate=0;
        double Weights[11]={}, PhaseOffset[11]={};
        int32 Dominant=INDEX_NONE;
        FVector LastPosition=FVector::ZeroVector;
        bool Ready=false;
    } Gait;
    TArray<FTransform> ArmBind;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> FirstPersonReloads[3];
    TArray<int32> ReloadArmBones;
    void SetupHands();
    void PoseHands(double T,const FTransform& ReloadReference);
    void PoseProceduralHands(double T);
    float SightRate=0;
    int Ammo[3]={RangeWeapons::Slots[0].Capacity,RangeWeapons::Slots[1].Capacity,RangeWeapons::Slots[2].Capacity};
    float ReloadAge=-1, Sight=0;
    int Capacity() const {return RangeWeapons::Slots[Caliber].Capacity;}
    float ReloadDuration() const {return RangeWeapons::Slots[Caliber].ReloadSeconds;}
    double CharacterReloadWeight(double Phase) const
    {
        return FMath::SmoothStep(0.,.27,Phase)*(1.-FMath::SmoothStep(.72,1.,Phase));
    }
    void StartReload(bool Preview=false);
    void PoseWeapon(float Dt);
    // Co-op presentation only. The authoritative recoil spring stays separate.
    void AddDischarge(uint8 Slot,int32 Number);
    void UpdateBrass(float Dt);
    struct FDischarge
    {
        int32 Slot=INDEX_NONE;
        float Age=1, Side=0, Power=1;
    };
    FDischarge Pulses[3];
    FOperatorGesturePose Gesture;
    double StrikeTime=-1;
    float StrikeStrength=0, StrikeSide=0;
    struct FEjectedCase
    {
        FVector Speed=FVector::ZeroVector;
        float Spin=0, Life=0;
        int Bounces=0;
    };
    FEjectedCase Brass[8];
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Casings[8];
    int32 NextCase=0, PendingCase=0;
    void CheckWeapons(float Dt);
    UPROPERTY() TObjectPtr<UProceduralRecoilComponent> Recoil;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;
    UPROPERTY() TObjectPtr<class USoundBase> Shot;
    UPROPERTY() TArray<TObjectPtr<ARangeDummy>> Targets;
    FRotator Aim = FRotator(-1.25,0,0);
    int32 Caliber=1, Shots=0, Hits=0;
    float SinceShot=1, Power=1, TestTime=0;
    bool AutoReact=true, Armor=false, Collapse=false, LastHit=false, Zoom=false;
    FString Result=TEXT("READY");
    int32 TestStage=0;
    bool Duel=true;
    TWeakObjectPtr<ARangeDummy> Focus;
    FRangeMovement Locomotion;
    void MovePlayer(FVector Input,bool Jog,float Dt);
    void ResetMovement();
    void CheckMovement(float Dt);
    void CheckFunction(float Delta);
    void CheckLegs(float Delta);
    void CheckRecovery(float Delta);
    void CheckCrawl(float Delta);
    TWeakObjectPtr<ARangeDummy> Support,Runner;
    FVector Destination,Corner,NewEdge,SharedThreat;
    float SquadTimer=0, PlanAge=0;
    int32 StartShots=0, RunShots=0;
    bool Launched=false;
    void Coordinate(float Delta);
    void ClearPlan(float Pause);
    void CheckBrace(float Dt);
    void ToggleRail();
    void CheckSupport(float Dt);
    TWeakObjectPtr<UStaticMeshComponent> Rail;
    void CheckMomentum(float Dt);
    void CheckPolish(float Dt);
    void CheckSquad(float Delta);
    void ToggleDuel();
    void CheckEngagement(float Delta);
    void CheckDynamic(float Delta);
    void CheckObstacles(float Delta);

    UPROPERTY() TObjectPtr<USkeletalMesh> TargetMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> TargetWeapon;
    UPROPERTY() TObjectPtr<UAnimSequence> TargetIdle;
    UPROPERTY() TObjectPtr<UAnimSequence> TargetAim;
    UPROPERTY() TObjectPtr<UAnimSequence> TargetJog;
    UPROPERTY() TObjectPtr<UAnimSequence> TargetLeft;
    UPROPERTY() TObjectPtr<UAnimSequence> TargetRight;
    void ResetTargets();
    void Select(int32 Id);
    FHitResult CrosshairTrace() const;
    void Fire();
    static void BuildRoom(AActor* OwnerActor, int32 RoomBay);
    int32 Bay=8;
    bool Picker=false;
    void EnterBay(int32 Number);
    void CheckBays(float Dt);
    void CheckStride(float Dt);
    void CheckBuckle(float Dt);
    void CheckCritical(float Dt);
    void CheckRegions(float Dt);
    void CheckBurst(float Dt);
    void CheckLimbs(float Dt);
    void CheckDrag(float Dt);
    void CheckTransfer(float Dt);
    bool ShowBack=false;
    FRotator StartAim() const;
    static const TCHAR* BayName(int32 N);
    static const TCHAR* BayHint(int32 N);
};

UCLASS()
class ARangeDisplay : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class APointBlankRangeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APointBlankRangeMode();
};






















