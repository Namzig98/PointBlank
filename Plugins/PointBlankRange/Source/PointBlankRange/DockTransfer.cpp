#include "Dock04.h"
#include "DockGuard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
// Navigation still sweeps every leg against movable obstructions. The point
// guard starts outside the teller screens and clears the exit ahead of cash.
const FVector Stations[]={
    {12460,-550,2},{12460,-1070,2},{11310,-1070,2},{11310,-1510,2},
    {10820,-1510,2},{10820,-1030,2},{9680,-1030,2},{9680,0,2},
    // Sweep only the next stretch of the lane. A full-street sweep would
    // treat the moving point guard a block ahead as a permanent obstruction.
    {8700,0,2},{8700,-500,2},{8700,-1000,2},{8700,-1500,2},{8700,-2000,2},
    {8700,-2500,2},{8700,-3000,2},{8700,-3500,2},{8700,-4000,2},{8700,-4500,2},
    {8700,-5000,2},{8700,-5500,2},{8700,-6000,2},{8700,-6400,2},{10000,-6400,2}
};
constexpr int32 Depot=UE_ARRAY_COUNT(Stations)-1;
constexpr int32 Lobby=7;

FVector CaseFloor(const ADockGuard& Actor)
{
    const FVector Here=Actor.GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GuardCash),false,&Actor);
    for (int I=0; I<8; ++I)
    {
        const FVector P=Here+FRotator(0,I*45.,0).Vector()*103.+FVector(0,0,17);
        if (!Actor.GetWorld()->SweepTestByChannel(Here+FVector(0,0,17),P,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeBox(FVector(29,34,16)),Query)) return P;
    }
    // The courier stays on the ground floor. His last position is walkable.
    return Here+FVector(0,0,17);
}
}

FVector ADock04State::CashTarget() const
{
    if (Transit==1 && IsValid(Courier.Get()))
        return Courier->GetActorLocation()+Courier->GetActorForwardVector()*23.+FVector(0,0,111);
    return DropPoint.IsZero()?FVector(12550,0,120):FVector(DropPoint);
}

void ADock04State::TickTransfer(float Dt)
{
    if (IsPayroll() || IsWiretap() || !Shipment || !Gate || Outcome) return;
    if (HasAuthority() && !bCheckedTransfer)
    {
        bCheckedTransfer=true;
        if (Carrier || !DropPoint.IsZero() || (Progress&8) ||
            (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("Dock04District")))) return;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (It->Post==7) Escort=*It;
            if (It->Post==8) Courier=*It;
        }
        if (Courier)
        {
            Transit=1;
            LastTransferPoint=Courier->GetActorLocation();
            ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("Dock transfer started courier=%s"),*Courier->GetName());
        }
    }

    if (HasAuthority() && Transit==1)
    {
        // The courier's shift proceeds even if players never touch security.
        // Existing access stays open behind the convoy so nobody gets trapped.
        if (!bBreached && Gate->IsVisible() && Deadline>0 && !bLeaving && BreachPhase!=3 &&
            GetServerWorldTimeSeconds()<Deadline && Deadline-GetServerWorldTimeSeconds()<=DispatchRemaining)
        {
            OpenBreach(false);
            UE_LOG(LogTemp,Display,TEXT("Dock transfer scheduled dispatch"));
        }
        ADockGuard* Runner=Courier.Get();
        ADockGuard* Lead=Escort.Get();
        auto Order=[](ADockGuard& Guard,FVector Target)
        {
            Guard.bEvacuating=true;
            Guard.TransferGoal=Target;
            Guard.Goal=Guard.GetActorLocation();
            Guard.Route.Reset();
            Guard.Hold=Guard.Decision=0;
        };
        auto Arrived=[](const ADockGuard& Guard,int32 Waypoint)
        {
            return FVector::Dist2D(Guard.GetActorLocation(),Stations[Waypoint])<48;
        };
        const bool Active=IsValid(Runner) && !Runner->bDown && Runner->SinceImpact>.45f;
        if (Active && !Runner->bEvacuating && Gate->GetCollisionEnabled()==ECollisionEnabled::NoCollision)
        {
            Order(*Runner,Stations[0]);
            if (Lead && !Lead->bDown && !Lead->bSaw)
            {
                EscortStage=Lobby;
                Order(*Lead,Stations[Lobby]);
            }
            UE_LOG(LogTemp,Display,TEXT("Dock transfer gate open"));
        }

        bool Delivered=false;
        if (Active && Runner->bEvacuating)
        {
            if (FVector::Dist2D(LastTransferPoint,Runner->GetActorLocation())>50)
            {
                LastTransferPoint=Runner->GetActorLocation();
                StationaryTime=0;
            }
            else StationaryTime+=Dt;
            if (StationaryTime>=2.f && StationaryTime-Dt<2.f)
                UE_LOG(LogTemp,Display,TEXT("Dock transfer delayed leg=%d pos=%s target=%s lead=%s"),
                    TransferStage,*Runner->GetActorLocation().ToCompactString(),*Runner->TransferGoal.ToCompactString(),
                    Lead?*Lead->GetActorLocation().ToCompactString():TEXT("none"));
            if (Arrived(*Runner,TransferStage))
            {
                UE_LOG(LogTemp,Display,TEXT("Dock transfer waypoint=%d"),TransferStage);
                if (TransferStage==Depot) Delivered=true;
                else Order(*Runner,Stations[++TransferStage]);
            }
            if (Lead && !Lead->bDown && Lead->bEvacuating && Arrived(*Lead,EscortStage))
            {
                // Leapfrog through the lobby and long yard legs. Stop at the
                // crossing until the courier comes into supporting distance.
                // Vacate the next waypoint before the pathfinder tests the courier's
                // final sweep. An escort standing on the destination blocks that path.
                if (TransferStage<EscortStage &&
                    FVector::Dist2D(Lead->GetActorLocation(),Runner->GetActorLocation())>720)
                    Lead->Hold=.2f;
                else if (EscortStage<Depot-1)
                    Order(*Lead,Stations[++EscortStage]);
                else
                {
                    Lead->bEvacuating=false;
                    Lead->A=Stations[Depot-1]+FVector(0,-180,0);
                    Lead->B=FVector(9600,-6580,2);
                }
            }
        }

        if (Delivered || !Active || StationaryTime>5.f)
        {
            Transit=Delivered?3:2;
            if (Lead && Lead->bEvacuating)
            {
                Lead->bEvacuating=false;
                Lead->Route.Reset();
                Lead->A=Lead->GetActorLocation();
                Lead->B=Lead->A+FVector(0,160,0);
            }
            if (IsValid(Runner))
            {
                DropPoint=CaseFloor(*Runner);
                Runner->bEvacuating=false;
                Runner->Route.Reset();
                Runner->A=Runner->GetActorLocation();
                Runner->B=Delivered?FVector(9300,-6400,2):Runner->A+FVector(0,180,0);
            }
            else DropPoint=LastTransferPoint+FVector(0,0,17);
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
                It->Noise(DropPoint,2200,900,true);
            Courier=nullptr;
            ApplyProgress();
            ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("Dock transfer %s location=%s stopped=%.1f"),
                Delivered?TEXT("delivered"):TEXT("intercepted"),*DropPoint.ToCompactString(),StationaryTime);
        }
    }

    // One case mesh throughout. The actor already replicates its transform,
    // so no per-frame multicast or second pickup authority is needed.
    if (Transit==1 && IsValid(Courier.Get()))
    {
        Shipment->SetWorldLocationAndRotation(CashTarget(),Courier->GetActorRotation());
        Shipment->SetWorldScale3D(FVector(.19,.43,.52));
    }
    else if (Transit>1 && Shipment->GetComponentScale().X<.4)
    {
        Shipment->SetWorldRotation(FRotator::ZeroRotator);
        Shipment->SetWorldScale3D(FVector(.58,.68,.36));
    }
}
