#include "PointBlankRange.h"
#include "Engine/World.h"

namespace
{
bool Fit(const ARangeDummy* P,bool Committed=false)
{
    return IsValid(P) && P->Engaged && (Committed || P->ContactAge<6.f) && !P->Motion.Drop && P->Reaction->State!=ECombatReaction::Collapsed &&
        !P->DroppedGun && P->StayLow<=0 && P->Function.Hand && !P->Replan && !P->Stance.Knee && !P->Stance.Grounded &&
        P->Stance.Stable() && P->SinceImpact>1.8f && P->HasEdge;
}

double Spread(FVector Eye,FVector A,FVector B)
{
    return FMath::Abs(FMath::FindDeltaAngleDegrees((A-Eye).Rotation().Yaw,(B-Eye).Rotation().Yaw));
}
}

void ARangeShooter::ClearPlan(float Pause)
{
    if(auto* A=Support.Get())
    {
        A->Suppressing=false;
        if(A->RoundsLeft>0) A->FinishPeek(false);
    }
    if(auto* B=Runner.Get()) B->WaitingForFire=false;
    Support.Reset();
    Runner.Reset();
    Launched=false;
    SquadTimer=Pause;
    PlanAge=0;
}

void ARangeShooter::Coordinate(float Delta)
{
    SquadTimer-=Delta;
    if(SquadTimer>0) return;
    auto* A=Support.Get();
    auto* B=Runner.Get();
    if(A || B)
    {
        PlanAge+=Delta;
        // A second shooter can take over mid-crossing, including from a normal peek.
        if(Duel && Launched && Fit(B,true) && B->Moving && PlanAge<3.2f &&
           (!Fit(A) || A->Retreating || A->ShotAge>.81f))
        {
            for(ARangeDummy* Reserve:Targets)
            {
                if(Reserve==A || Reserve==B || !Fit(Reserve) || !Reserve->AtCover() ||
                    Reserve->Retreating || Reserve->Pressure>.45f || Reserve->Delay>.52f ||
                    FVector::Dist2D(Reserve->AimPoint,SharedThreat)>75 ||
                    Spread(SharedThreat,Reserve->PeekSpot,NewEdge)<22) continue;
                const int32 PreviousShots=A?A->Fired-RunShots:0;
                if(A)
                {
                    A->Suppressing=false;
                    if(A->RoundsLeft>0) A->FinishPeek(false);
                }
                A=Reserve;
                Support=A;
                A->Suppressing=true;
                if(A->RoundsLeft) A->RoundsLeft=6;
                // Carry the previous shooter's contribution into this volley.
                RunShots=Reserve->Fired-PreviousShots;
                StartShots=A->Fired;
                if(TestStage) UE_LOG(LogTemp,Display,TEXT("Squad relief %s"),*A->GetName());
                break;
            }
        }
        if(!Duel || !Fit(A) || !Fit(B,Launched) || A->Moving || A->Retreating || PlanAge>5.5f ||
           FVector::Dist2D(A->AimPoint,SharedThreat)>75 || FVector::Dist2D(B->AimPoint,SharedThreat)>75 ||
           (Launched && A->Fired>StartShots && A->ShotAge>.81f))
        {
            // A committed runner finishes the physical route using normal cover logic.
            if(TestStage) UE_LOG(LogTemp,Display,TEXT("Squad release launched=%d"),Launched);
            ClearPlan(1.25f);
            return;
        }
        if(!Launched)
        {
            if(PlanAge>2.6f){ClearPlan(.75f);return;}
            if(A->Fired<=StartShots || A->ShotAge>.16f) return;
            float Rating;
            bool Fire;
            if(!B->Hiding || !B->EvaluateCover(Destination,Fire,NewEdge,Rating) || !Fire ||
                !B->RouteTo(Destination,Corner)){ClearPlan(.8f);return;}
            B->WaitingForFire=false;
            B->VaryTiming();
            B->CrawlGoal=Destination;
            B->PeekSpot=NewEdge;
            B->BendPoint=Corner;
            B->HasBend=!Corner.Equals(Destination,1.);
            B->Moving=true;
            B->Hiding=false;
            B->Think=.35f;
            Launched=true;
            RunShots=A->Fired;
            if(TestStage) UE_LOG(LogTemp,Display,TEXT("Squad depart support=%s runner=%s liveAge=%.3f distance=%.0f"),*A->GetName(),*B->GetName(),A->ShotAge,FVector::Dist2D(B->GetActorLocation(),Destination));
        }
        else if(!B->Moving)
        {
            if(B->Hiding && FVector::Dist2D(B->GetActorLocation(),Destination)<4)
            {
                B->HideFor=.14f;
                B->HideTime=.12f;
                if(TestStage) UE_LOG(LogTemp,Display,TEXT("Squad arrived runner=%s shotsDuringMove=%d firedBefore=%d"),*B->GetName(),A->Fired-RunShots,B->Fired);
            }
            ClearPlan(5.5f);
        }
        return;
    }
    if(!Duel) return;
    SquadTimer=.32f;
    TArray<ARangeDummy*> Available;
    for(ARangeDummy* P:Targets)
        if(Fit(P) && P->Hiding && P->Relocate==0 && !P->Retreating && !P->RoundsLeft)
            Available.Add(P);
    if(Available.Num()<2) return;

    double Best=-BIG_NUMBER;
    for(auto* M:Available)
    {
        const double Speed=300.*FMath::Min(M->Function.LeftLeg,M->Function.RightLeg);
        if(Speed<220 || M->Pressure>.65f || M->Caution()>.56f) continue;
        const FVector Here=M->GetActorLocation(), Eye=M->AimPoint;
        const FVector Origin=Here+FVector(0,0,120);
        FCollisionQueryParams Query(NAME_None,false,M);
        for(ARangeDummy* P:Targets) Query.AddIgnoredActor(P);
        TArray<FVector> Samples;
        for(int I=0;I<72;++I)
        {
            FHitResult Hit;
            const FVector Ray=FRotator(0,I*5.,0).Vector();
            if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Origin+Ray*555,ECC_Visibility,Query) ||
               Hit.Distance<100 || FMath::Abs(Hit.ImpactNormal.Z)>.4) continue;
            FVector Goal=Hit.ImpactPoint+(Hit.ImpactPoint-Eye).GetSafeNormal2D()*78;
            Goal.Z=Here.Z;
            const double Distance=FVector::Dist2D(Here,Goal);
            if(Distance<185 || Distance>Speed*1.65 || Spread(Eye,Here,Goal)<13 ||
               Samples.ContainsByPredicate([&](FVector V){return FVector::Dist2D(V,Goal)<22;})) continue;
            Samples.Add(Goal);
            bool Taken=false;
            for(ARangeDummy* P:Targets)
                if(P!=M && IsValid(P) && (FVector::Dist2D(Goal,P->GetActorLocation())<135 ||
                    (P->NeedCover && FVector::Dist2D(Goal,P->CrawlGoal)<135))) Taken=true;
            if(Taken) continue;
            FVector Edge,Bend;
            bool Fire;
            float Rating;
            if(!M->EvaluateCover(Goal,Fire,Edge,Rating) || !Fire || !M->RouteTo(Goal,Bend)) continue;
            const double Travel=FVector::Dist2D(Here,Bend)+FVector::Dist2D(Bend,Goal);
            if(Travel>Speed*1.8) continue;
            for(auto* S:Available)
            {
                if(S==M || S->Pressure>.45f || S->Delay>.5f || FVector::Dist2D(Eye,S->AimPoint)>75) continue;
                // Do not send the runner through the covering pistol's line of fire.
                auto CutsFire=[&](FVector U,FVector V){
                    FVector X,Y;
                    FVector End=S->PeekSpot;
                    End.Z=U.Z;
                    const FVector Source(Eye.X,Eye.Y,U.Z);
                    FMath::SegmentDistToSegmentSafe(U,V,Source,End,X,Y);
                    return FVector::DistSquared2D(X,Y)<45*45;
                };
                if(CutsFire(Here,Bend) || (!Bend.Equals(Goal,1.) && CutsFire(Bend,Goal))) continue;
                const double Gain=Spread(Eye,S->PeekSpot,Edge)-Spread(Eye,S->PeekSpot,M->PeekSpot);
                if(Gain<10) continue;
                const double Score=Gain+Rating*.14+S->Function.Grip()*10-Travel/Speed*12-S->Pressure*15;
                if(Score<=Best) continue;
                Best=Score;
                Destination=Goal;
                Corner=Bend;
                NewEdge=Edge;
                Support=S;
                Runner=M;
                SharedThreat=Eye;
            }
        }
    }
    if(!Runner.IsValid()) return;
    A=Support.Get();
    B=Runner.Get();
    A->Suppressing=true;
    B->WaitingForFire=true;
    StartShots=A->Fired;
    SquadTimer=0;
    PlanAge=0;
    if(TestStage) UE_LOG(LogTemp,Display,TEXT("Squad plan %s -> %s spread %.1f to %.1f"),*A->GetName(),*B->GetName(),
        Spread(SharedThreat,A->PeekSpot,B->PeekSpot),Spread(SharedThreat,A->PeekSpot,NewEdge));
}





