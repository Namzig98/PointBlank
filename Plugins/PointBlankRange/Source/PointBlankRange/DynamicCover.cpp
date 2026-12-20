#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"

// Only solid scenery counts as protection. Characters can block a physical
// route or a shot, but should never attract another pawn as portable cover.
namespace
{
FCollisionQueryParams Scenery(const ARangeDummy* D)
{
    FCollisionQueryParams Q(NAME_None,false,D);
    for(TActorIterator<ARangeDummy> It(D->GetWorld());It;++It) Q.AddIgnoredActor(*It);
    return Q;
}
}

bool ARangeDummy::PathClear(FVector A,FVector B) const
{
    const bool Low=Stance.Grounded;
    const FVector H(0,0,Low?35:90);
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(30,Low?32:86);
    const FCollisionQueryParams Q(NAME_None,false,this);
    if(GetWorld()->SweepTestByChannel(A+H,B+H,FQuat::Identity,ECC_Visibility,Shape,Q)) return false;
    const int Count=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(A,B)/65));
    for(int I=1;I<=Count;++I)
    {
        const FVector P=FMath::Lerp(A,B,double(I)/Count);
        FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,14),P-FVector(0,0,10),ECC_Visibility,Q)
           || Floor.ImpactNormal.Z<.94 || FMath::Abs(Floor.ImpactPoint.Z-P.Z)>5) return false;
    }
    return true;
}

bool ARangeDummy::RouteTo(FVector Goal,FVector& Bend) const
{
    const FVector Start=GetActorLocation();
    Bend=Goal;
    if(PathClear(Start,Goal)) return true;
    const FVector Across=FVector::CrossProduct(FVector::UpVector,(Goal-Start).GetSafeNormal2D());
    for(double Width:{85.,150.,230.,310.})
        for(double Sign:{1.,-1.})
        {
            if(Width>150. && !DroppedGun && !DeadLeg()) continue;
            const FVector Turn=(Start+Goal)*.5+Across*(Width*Sign);
            if(PathClear(Start,Turn) && PathClear(Turn,Goal)){ Bend=Turn; return true; }
        }
    return false;
}

bool ARangeDummy::EvaluateCover(FVector Spot,bool& CanFire,FVector& Edge,float& Quality) const
{
    const auto Q=Scenery(this);
    const FVector Toward=(AimPoint-Spot).GetSafeNormal2D();
    const FVector Across=FVector::CrossProduct(FVector::UpVector,Toward);
    const bool Low=Stance.Grounded;
    auto Hidden=[&](FVector Origin)
    {
        FHitResult Hit;
        return GetWorld()->LineTraceSingleByChannel(Hit,Origin,AimPoint,ECC_Visibility,Q)
            && Hit.Distance<225 && Hit.Distance>10;
    };
    const FVector Center=Spot+Toward*(Low?62.:0.)+FVector(0,0,Low?16:117);
    if(!Hidden(Center)) return false;
    const int Shoulders=int(Hidden(Center+Across*19))+int(Hidden(Center-Across*19));
    if(!Shoulders) return false;
    Quality=Shoulders*24+(Hidden(Center+FVector(0,0,Low?11:43))?35:0);
    Edge=Spot;
    CanFire=false;
    if((DroppedGun || DeadLeg()) && !Low)
    {
        // Check the full silhouette instead of looking for a firing edge.
        for(double Z:{16.,97.,185.})
            for(double W:{-36.,0.,36.})
                if(!Hidden(Spot+Across*W+FVector(0,0,Z))) return false;
        return true;
    }
    if(Low)
    {
        // Keep space for the head, reach and muzzle when prone.
        if(GetWorld()->SweepTestByChannel(Spot+FVector(0,0,21),Spot+Toward*105+FVector(0,0,21),
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(17),Q)) return false;
        CanFire=!GetWorld()->LineTraceTestByChannel(Spot+Toward*95+FVector(0,0,56),AimPoint,ECC_Visibility,Q);
    }
    else
    {
        // Prefer a protected resting pose with room for the elbows and sway.
        int Shielded=0;
        for(double Z:{35.,117.,175.})
            for(double W:{-39.,39.})
                Shielded+=int(Hidden(Spot+Across*W+FVector(0,0,Z)));
        Quality+=Shielded*7+(Shielded==6?83:0);
        const double First=(RetryEdge>0 && FVector::DotProduct(Across,FailedEdge-Spot)<0)?1.:-1.;
        for(int Pass=0;Pass<(RetryEdge>0?2:1);++Pass)
        for(double Reach:{55.,83.,110.})
            for(double Side:{First,-First})
            {
                if(RetryEdge>0 && ((Side==First)!=(Pass==0))) continue;
                const FVector Out=Spot+Across*Side*Reach;
                if(RetryEdge>0 && FVector::Dist2D(Out,FailedEdge)<35) continue;
                const FVector Chest=Out+FVector(0,0,140);
                if(!GetWorld()->LineTraceTestByChannel(Chest,AimPoint,ECC_Visibility,Q) &&
                   !GetWorld()->LineTraceTestByChannel(Chest+Across*Function.Hand*17,AimPoint,ECC_Visibility,Q) && PathClear(Spot,Out))
                {
                    Edge=Out;
                    CanFire=true;
                    return true;
                }
            }
    }
    return true;
}

bool ARangeDummy::ChooseCover()
{
    const FVector Here=GetActorLocation();
    const bool Low=Stance.Grounded;
    const auto Q=Scenery(this);
    const FVector Start=Here+FVector(0,0,Low?26:120);
    double Best=-BIG_NUMBER;
    TArray<FVector> Seen;
    ++Searches;
    VaryTiming();
    const bool Escape=(DroppedGun || DeadLeg()) && !Low;
    // Fan out from the character. Project surface samples into their shadow
    // relative to the last observed threat, independent of prop names or tags.
    for(int I=0;I<64;++I)
    {
        const FVector Ray=FRotator(0,I*5.625,0).Vector();
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Ray*(Escape?940.:530.),ECC_Visibility,Q)
            || FMath::Abs(Hit.ImpactNormal.Z)>.42) continue;
        FVector P=Hit.ImpactPoint;
        P.Z=Here.Z;
        const FVector Away=(P-AimPoint).GetSafeNormal2D();
        if(!Escape && FVector::DotProduct(Away,Hit.ImpactNormal)<.12) continue;
        for(double Offset:{0.,28.,58.})
        for(double Slide:{0.,-32.,32.})
        {
            if(Slide!=0 && (Offset!=0 || Escape || Low)) continue;
            const FVector Goal=P+Away*((Low?132.:56.)+Offset)+FVector::CrossProduct(FVector::UpVector,Away)*Slide;
            const double Distance=FVector::Dist2D(Goal,Here);
            if(Distance>(Escape?1040.:500.) || Seen.ContainsByPredicate([&](const FVector& V){return FVector::DistSquared2D(V,Goal)<144;})) continue;
            Seen.Add(Goal);
            bool Fire=false;
            float Quality=0;
            FVector Edge,Turn;
            if(!EvaluateCover(Goal,Fire,Edge,Quality)) continue;
            double Score=Quality+(Fire && Function.Hand && !DroppedGun?260.:0.)-Distance*(Low?.59:.39);
            if(!Escape && !Low)
            {
                const double Risk=Caution();
                // Under pressure prefer a short approach with head and both
                // shoulders shielded, even if a longer route has a firing lane.
                Score+=Risk*(Quality*1.45-Distance*.26-(Fire?75.:0.));
                if(RetryEdge>0 && Fire && FVector::Dist2D(Edge,FailedEdge)<85.) Score-=100.;
            }
            if(Escape)
            {
                const double Gain=FVector::Dist2D(Goal,AimPoint)-FVector::Dist2D(Here,AimPoint);
                Score+=FMath::Clamp(Gain*.25,-160.,76.);
            }
            if(Score<=Best || !RouteTo(Goal,Turn)) continue;
            if(!Turn.Equals(Goal,1.))
            {
                Score-=64;
                if(Escape)
                {
                    const double Detour=FVector::Dist2D(Here,Turn)+FVector::Dist2D(Turn,Goal)-Distance;
                    Score-=Detour*.52;
                }
            }
            // Penalize crossing exposed ground and destinations already claimed.
            const FVector Half=(Goal+Here)*.5+FVector(0,0,Low?18:113);
            if(!GetWorld()->LineTraceTestByChannel(Half,AimPoint,ECC_Visibility,Q)) Score-=22.+Caution()*33.;
            for(TActorIterator<ARangeDummy> It(GetWorld());It;++It)
                if(*It!=this && (It->Moving || It->Hiding || It->Stance.Grounded) &&
                   FVector::DistSquared2D(Goal,It->CrawlGoal)<105*105) Score-=260;
            if(Score<=Best) continue;
            Best=Score;
            CrawlGoal=Goal;
            BendPoint=Turn;
            HasBend=!Turn.Equals(Goal,1.);
            PeekSpot=Edge;
            HasEdge=Fire;
        }
    }
    if(Best==-BIG_NUMBER) HasEdge=false;
    LastThreat=AimPoint;
    Think=Best>-BIG_NUMBER?.43f:1.15f;
    Replan=false;
    if(FParse::Param(FCommandLine::Get(),TEXT("DynamicCheck")) || FParse::Param(FCommandLine::Get(),TEXT("ObstacleCheck")))
        UE_LOG(LogTemp,Display,TEXT("Cover search %d low=%d samples=%d from=%s threat=%s goal=%s valid=%d peek=%d bend=%d"),Searches,Low,Seen.Num(),*Here.ToCompactString(),*AimPoint.ToCompactString(),*CrawlGoal.ToCompactString(),Best>-BIG_NUMBER,HasEdge,HasBend);
    return Best>-BIG_NUMBER;
}

void ARangeDummy::RequestSearch()
{
    VaryTiming();
    Replan=true;
    Relocate=0;
    Stance.Peek=0;
    Stance.Clear=false;
    Stance.Protected=false;
    Moving=false;
    Hiding=false;
}

void ARangeDummy::NoticeShot(FVector Origin)
{
    if(Motion.Drop || Reaction->State==ECombatReaction::Collapsed) return;
    if((DroppedGun || DeadLeg()) && !Stance.Grounded)
    {
        EscapeFrom=Origin;
        Think=0;
        return;
    }
    ReportIn=-1;
    ContactAge=0;
    if(!NeedCover)
    {
        Think=FMath::FRandRange(.26f,.49f);
        Delay=FMath::Max(Delay,Think+.45f);
    }
    // A close pass is a bearing, not a continuous position feed.
    if(!NeedCover || LastSeen>.55f)
        AimPoint=Origin+FVector(0,FMath::FRandRange(-23.f,23.f),0);
    NeedCover=true;
    Pressure=FMath::Min(1.45f,Pressure+.48f);
    if(Bay==7 || Bay==8 || Stance.Grounded)
    {
        FlinchGuard=1;
        const bool Showing=RoundsLeft>0 || Relocate>.12f || Stance.Peek>.12f;
        if(Showing && !Retreating) ExposureRisk=FMath::Min(1.f,ExposureRisk+.45f);
        if(Pressure>.73f || (Showing && Caution()>.63f))
        {
            StayLow=FMath::Max(StayLow,.45f+.75f*Caution());
            if(Showing && !Retreating)
            {
                // Keep the old route until fully withdrawn. Only exclude
                // the exposed firing position on the next search.
                FinishPeek(!Stance.Grounded);
                RetryEdge=FMath::Max(RetryEdge,6.5f);
                if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
                    UE_LOG(LogTemp,Display,TEXT("Cover break %s exposure=%.2f pressure=%.2f hold=%.2f"),*GetName(),Relocate,Pressure,StayLow);
            }
        }
    }
    if(FVector::DistSquared2D(AimPoint,LastThreat)>95*95 && Searches>0) RequestSearch();
}

void ARangeDummy::UpdateThreat(float Dt)
{
    if(Motion.Drop || Reaction->State==ECombatReaction::Collapsed) return;
    if(ReportIn>=0 && (ReportIn-=Dt)<=0)
    {
        ReportIn=-1;
        NeedCover=Engaged=true;
        AimPoint=ReportPoint;
        ContactAge=0;
        Delay=FMath::Max(Delay,.64f);
    }
    Pressure=FMath::Max(0.f,Pressure-Dt);
    FlinchGuard=FMath::Max(0.f,FlinchGuard-Dt*1.9f);
    StayLow=FMath::Max(0.f,StayLow-Dt);
    ExposureRisk=FMath::Max(0.f,ExposureRisk-Dt*.13f);
    Think-=Dt;
    RetryEdge=FMath::Max(0.f,RetryEdge-Dt);
    if(!NeedCover) return;
    LastSeen+=Dt;
    ContactAge+=Dt;
    SightTick-=Dt;
    if(SightTick<=0)
    {
        SightTick=FMath::FRandRange(.15f,.26f);
        bool Visible=false;
        if(auto* PC=GetWorld()->GetFirstPlayerController())
        {
            FVector Eye;
            FRotator View;
            PC->GetPlayerViewPoint(Eye,View);
            // The orbiting inspection camera is never the target.
            if(const auto* Shooter=Cast<ARangeShooter>(PC->GetPawn()); Shooter && Shooter->Inspection.Active)
                Eye=Shooter->View->GetComponentLocation();
            const FVector Head=Body->GetSocketLocation("head");
            Visible=FVector::DotProduct(-GetActorForwardVector(),(Eye-Head).GetSafeNormal2D())>.53 &&
                !GetWorld()->LineTraceTestByChannel(Head,Eye,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
            if(Visible && SawLastSample)
            {
                AimPoint=FMath::Lerp(AimPoint,Eye,.58);
                ContactAge=LastSeen=0;
            }
        }
        SawLastSample=Visible;
    }
    if(Think>0 || Searches==0 || (Retreating && Relocate>0)) return;
    if(FVector::DistSquared2D(LastThreat,AimPoint)>95*95 || Stance.Blocked) RequestSearch();
    if(!Replan && (Stance.Arrived || Moving || Hiding || Stance.Grounded))
    {
        bool Fire=false;
        float Rating=0;
        FVector Edge;
        if(!EvaluateCover(CrawlGoal,Fire,Edge,Rating)) RequestSearch();
        else if(!Retreating && !RoundsLeft && Relocate<=.001f) {HasEdge=Fire;PeekSpot=Edge;}
    }
    // Leave the timer expired for a runner without a destination. RunToCover
    // owns the slower retry after an unsuccessful search.
    if(!Replan && (Moving || Hiding || Relocate>0 || Stance.Grounded)) Think=.39f;
}






