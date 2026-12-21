#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

const TCHAR* ARangeShooter::BayName(int32 N)
{
    static const TCHAR* Names[]={TEXT("MOMENTUM"),TEXT("CROSSING RUN"),TEXT("LIMBS & BALANCE"),
        TEXT("FALL & LANDING"),TEXT("SUPPORTED RISE"),TEXT("CRAWL"),TEXT("SOLO COVER"),TEXT("SQUAD"),TEXT("CRITICAL HITS")};
    return Names[N-1];
}

const TCHAR* ARangeShooter::BayHint(int32 N)
{
    static const TCHAR* Hints[]={
        TEXT("Compare stumble distance and recovery on the open pad."),
        TEXT("Time a hit between the orange lines. F changes the outcome."),
        TEXT("Repeat hits on one limb. Compare grip, aim and knee recovery."),
        TEXT("Watch the hands and hips through the forced fall."),
        TEXT("Tap the chest once. Compare 2 and 3. B toggles the rail."),
        TEXT("Both legs start disabled. Watch the crawl and return fire."),
        TEXT("Fire near the target to trigger a search for cover."),
        TEXT("Watch for suppression and flanking across three lanes."),
        TEXT("Hold H for hit zones. B turns and resets the target.")};
    return Hints[N-1];
}

FRotator ARangeShooter::StartAim() const
{
    return FRotator(Bay==8?-1.25:Bay==6?-12.:Bay==2?-5.:-6.,Bay>=5 && Bay<=7?-25.64:0.,0.);
}

void ARangeShooter::EnterBay(int32 Number)
{
    EndInspection();
    Bay=FMath::Clamp(Number,1,9);
    ResetMovement();
    ShowBack=false;
    Picker=false;
    if(Rail.IsValid()) ToggleRail();
    TInlineComponentArray<UActorComponent*> Old(this);
    for(auto* C:Old) if(C->ComponentHasTag("BayScenery")) C->DestroyComponent();
    SetActorLocation(FVector(0,0,163));
    Aim=StartAim();
    View->SetRelativeRotation(Aim);
    View->SetFieldOfView(84);
    Power=1;
    Armor=Zoom=false;
    Duel=Bay==3 || (Bay>=6 && Bay<=8);
    Collapse=Bay==4;
    AutoReact=Bay==2 || Bay>=5;
    Recoil->Calibers->Profiles=GetDefault<UCombatCalibers>()->Profiles;
    Select(Bay==3?2:1);
    Flash->SetIntensity(0);
    SinceShot=1;
    BuildRoom(this, Bay);
    if(Bay==5) ToggleRail();
    ResetTargets();
}

void ARangeDummy::Shuttle(float Dt)
{
    const bool ReadyToRun=Motion.Time<0 && Stance.Stable() && !Stance.Knee && !Stance.Grounded;
    if(ReadyToRun)
    {
        if(RunSign*GetActorLocation().Y>=328.) RunSign=-RunSign;
        CrawlGoal=FVector(720,330.*RunSign,2);
        NeedCover=Moving=true;
        HasBend=Hiding=Replan=false;
        Relocate=0;
    }
    else
    {
        NeedCover=Moving=Hiding=false;
        TravelSpeed=0;
    }
    RunToCover(Dt);
}




