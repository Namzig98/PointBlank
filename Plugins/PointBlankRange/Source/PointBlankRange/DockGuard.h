#pragma once

#include "PointBlankRange.h"
#include "DockNavigation.h"
#include "DockStimulus.h"
#include "DockTemperament.h"
#include "DockGuard.generated.h"

class ACoopOperator;
struct FGuardRecall
{
    FVector Point;
    FString Label;
    float Time;
    float Confidence;
};

UENUM()
enum class EDockAlert : uint8 { Patrol, Suspicious, Investigate, Combat, Search, Return };

UENUM()
enum class EDockDuty : uint8 { Defend, Cover, Flank };

// Alert describes what is known. Duty describes how a pair responds.
UCLASS()
class ADockGuard : public ARangeDummy
{
    GENERATED_BODY()
public:
    ADockGuard();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    static void SpawnPost(UWorld& World,int Index,FVector Start,FVector End,double Yaw);
    void Hear(const FHitResult& Hit,uint8 Slot,bool Suppressed=false);
    void React(const FDockStimulus& Event);
    void Noise(FVector Where,float Radius,float Muffled,bool Urgent=false,EDockCue Cue=EDockCue::Handling);
    UPROPERTY(Replicated) EDockAlert Alert=EDockAlert::Patrol;
    UPROPERTY(Replicated) EDockDuty Duty=EDockDuty::Defend;
    bool ReceiveShot(const FHitResult& Hit,uint8 Slot);
    UPROPERTY(Replicated) uint8 Post=0;
    // Presentation reads the same remembered point and shelter decision on every peer.
    FVector LookPoint() const { return Focus; }
    UPROPERTY(Replicated) uint8 ShelterPose=0;
    UPROPERTY(Replicated) FVector_NetQuantize100 LimbPose=FVector(1,1,0);
    bool Alerted() const { return Alert!=EDockAlert::Patrol; }
    UPROPERTY(Replicated) bool bDown=false;
    UPROPERTY(Replicated) int32 Reports=0;
    // Clockwise from forward in mesh space. Walk octants, then jog octants.
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> NightCycles;
    int32 CoverMoves=0;
    FVector A,B;
    bool YardPost() const { return bWarehouse && (Post==15 || Post==16); }
    friend class ADock04HUD;
    uint8 VisibleParts=0;
    FString SenseReason, SoundReason;
    TArray<FGuardRecall> Recall;
    void RememberCue(FVector Point,const TCHAR* Label,float Confidence);
private:
    UPROPERTY(Replicated) FVector_NetQuantize Focus;
    UPROPERTY(Replicated) FVector_NetQuantize10 Pace;
    UPROPERTY(Replicated) bool bAiming=false;
    int32 Played=0;
    double NextGasp=0, SignalAt=-1;
    bool bWasCover=false;
    float Hold=0, Scan=0, Memory=0, Windup=0, Cooldown=0, Hide=0, Decision=0;
    // Server-only pressure decays between passes, including during cooldown.
    float ShotPressure=0, RetreatDelay=0;
    void UnderFire(float Amount);
    bool SeekingCover() const;
    bool TakeCover();
    virtual bool ChooseCover() override;
    bool WithdrawInjured(float Dt);
    bool bDragging=false, bShelteredGoal=false;
    float GroundWindow=0, GroundRest=0, LimbTrauma=0;
    bool bCheckImpact=false;
    UPROPERTY(Replicated) int32 InjuryHand=-1;
    int32 RetreatAttempts=0;
    FVector InjuryBearing=FVector::ZeroVector;
    UPROPERTY(Replicated) FVector_NetQuantize100 InjuryPose;
    UPROPERTY(Replicated) FVector_NetQuantize100 InjuryStroke;
    bool ResumeFromCover();
    float CoverWait=0;
    bool bAtCover=false;
    float NextContactLine=0;
    int32 Salvo=0;
    bool bSaw=false;
    // Server orders. The point guard breaks off to engage a visible attacker.
    bool bAnsweredDrill=false;
    bool bCoverExit=false;
    FVector PageGoal=FVector::ZeroVector;
    float DrillOrderUntil=0;
    FVector DrillGoal=FVector::ZeroVector;
    FVector Goal, Watch;
    TWeakObjectPtr<ACoopOperator> Threat;
    bool bWarehouse=false;
    bool bRaidAlert=false;
    TWeakObjectPtr<ACoopOperator> Glimpse;
    float SeenTime=0,Blind=0,Deaf=0,RadioDelay=0,LastShot=100;
    FVector AimPoint=FVector::ZeroVector;
    TWeakObjectPtr<ACoopOperator> LastOpponent,LastShotTarget;
    uint8 Checks=0;
    struct FSighting
    {
        float Progress=0, Missing=0;
        bool InView=false;
    };
    TMap<TWeakObjectPtr<ACoopOperator>,FSighting> Sightings;
    float Observe(ACoopOperator* Candidate,FVector Point,bool Partial);
    bool Recognize(ACoopOperator* Candidate,FVector Point,bool Partial);
    TWeakObjectPtr<ACoopOperator> Checking;
    float CheckUntil=0;
    int FollowShots=0;
    bool Suppressing() const;
    float Vigilance=0, IncomingLook=0;
    float BodyScan=0;
    TSet<TWeakObjectPtr<ADockGuard>> KnownBodies;
    void InspectFallen();
    void CheckAngle();
    void ChooseSearchPost(float Roll);
    bool WatchSearchPost(float Dt);
    float PostSeconds=0;
    bool bRaidSearch=false;
    bool ApplySearchPolicy(int Scripted,bool Stale);
    bool bReconsiderSearch=false;
    float SearchRetreatRest=0;
    FVector PostPoint=FVector::ZeroVector;
    FVector LastStride=FVector::ZeroVector;
    void RevisitEvidence();
    bool Crowded(const ACoopOperator* Victim) const;
    void Sense();
    void Transition(EDockAlert Next);
    void ReportContact(FVector Where);
    void Coordinate();
    bool PlanFlank(FVector Contact,FVector Anchor);
    void ReleasePair();
    bool Navigate(EDockMove Move,FVector Target,FVector Anchor=FVector::ZeroVector);
    bool FollowPath(float Dt);
    bool WantsFlank() const;
    FRandomStream Temper;
#if !UE_BUILD_SHIPPING
    FRandomStream TrialSpread;
#endif
    bool bRaidPolicy=false;
    double WitnessedAt=-100;
    float RecentSight=0, RecentPressure=0, RecentGlimpse=0;
    bool ChooseCoverAction(bool Covered,bool Original);
    bool MuzzleBlocked() const;
    FGuardTemperament Temperament;
    int32 StationVisits=0;
    bool bNoticedPanel=false;
    void CheckPanel();
    float CallDelay=-1, CallRest=0;
    FVector ReportedPoint=FVector::ZeroVector;
    bool AvailableForDistraction() const;
    bool InspectClatter() const;
    bool CallOut(const TCHAR* Line,const ACoopOperator* ContactTarget=nullptr,bool Murmur=false);
    void BreakNerve();
    void AskForHelp();
    int32 Plans=0;
    EDockMove Travel=EDockMove::Patrol;
    FVector Destination=FVector::ZeroVector, Obstacle=FVector::ZeroVector;

    TWeakObjectPtr<ADockGuard> Partner;
    TArray<FVector> Route;
    int32 Waypoint=0;
    float StateAge=0, LastVisual=100, PairTime=0, NextPair=0, Blocked=0, StepIn=0;
    FVector LastVisualPoint=FVector::ZeroVector;
    friend class ADock04State;
    void Decide();
    bool UsingGantry() const;
    void ConsiderGantry();
    float NextClimb=0, ContactAge=100, ClimbTime=0;
    FVector ContactPoint=FVector::ZeroVector;
    void Advance(float Dt);
    void Engage(float Dt);
    float AimShock() const;
    UFUNCTION(NetMulticast,Unreliable)
    void ShowImpact(FVector_NetQuantizeNormal LocalRay,FVector_NetQuantize LocalPoint,
        FName Bone,uint8 Zone,float Side,float Strength);
    FVector SightOrigin() const;
    bool SeesEyes(FVector From,const ACoopOperator& Player) const;
    bool Clear(FVector Origin,FVector End,const AActor* Ignore=nullptr) const;
};
