#include "Dock04.h"
#include "Dock04Layout.h"
#include "DockGuard.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"

// Review-only driver. No live profile writes are permitted by ReadBank in check mode.
void ADock04State::CheckDistrict(float Dt)
{
    auto* PC=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    const bool Solo=GetNetMode()==NM_Standalone;
    const bool Live=FParse::Param(FCommandLine::Get(),TEXT("DistrictLive"));
    const bool Paid=FParse::Param(FCommandLine::Get(),TEXT("DistrictPaid"));
    if (!PC || !Op || !RaidId.IsValid() || (!Solo && PlayerArray.Num()!=4)) return;
    ReviewTime+=Dt;
    auto Cross=[&](float Time){ return ReviewTime>=Time && ReviewTime-Dt<Time; };
    auto Photo=[&](const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Photos")))
            FScreenshotRequest::RequestScreenshot(FString(Name),false,false);
    };
    if (!HasAuthority())
    {
        if (ReviewIndex<0 && (Live?Transit==1 && IsValid(Courier.Get()):Paid?bHasCharge:bHasBadge))
        {
            UE_LOG(LogTemp,Display,TEXT("District peer observed courier=%d charge=%d card=%d"),Transit,bHasCharge,bHasBadge);
            ReviewIndex=0;
        }
        if (ReviewIndex==0 && (Live?Transit>1 && !DropPoint.IsZero():bBreached && !bHasCharge)
            && Gate->GetCollisionEnabled()==ECollisionEnabled::NoCollision)
        {
            UE_LOG(LogTemp,Display,TEXT("District verified peer transit=%d breach=%d"),Transit,bBreached);
            ReviewIndex=1;
        }
        return;
    }
    auto Move=[&](FVector P, double Yaw=0.)
    {
        ensureAlways(Op->TeleportTo(P,FRotator(0,Yaw,0)));
        PC->SetControlRotation(FRotator(0,Yaw,0));
    };
    if (Live)
    {
        if (Solo && FParse::Param(FCommandLine::Get(),TEXT("Dock04Photos")) && Courier)
        {
            auto* Camera=Cast<ACameraActor>(PC->GetViewTarget());
            if (!Camera)
            {
                Camera=GetWorld()->SpawnActor<ACameraActor>();
                PC->SetViewTarget(Camera);
            }
            const FVector Where=Courier->GetActorLocation();
            const FVector Eye=Where+FVector(-120.,-248.,165.);
            Camera->SetActorLocationAndRotation(Eye,(Where+FVector(0,0,90)-Eye).Rotation());
            if (Cross(1.25f)) Photo(TEXT("DistrictCourier"));
            if (Cross(5.f)) Photo(TEXT("DistrictRun"));
        }
        if (Cross(2))
        {
            ensureAlways(Transit==1 && Courier && Escort.IsValid());
            if (FParse::Param(FCommandLine::Get(),TEXT("DistrictSchedule")))
                Deadline=GetServerWorldTimeSeconds()+DispatchRemaining+.5f;
            else Progress=23;
            ApplyProgress();
            ForceNetUpdate();
        }
        if (Cross(6) && FParse::Param(FCommandLine::Get(),TEXT("DistrictSchedule")))
            ensureAlways(bBreached && !Progress && Gate->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
        if (Cross(8) && FParse::Param(FCommandLine::Get(),TEXT("DistrictStop")) && Courier)
            Courier->SinceImpact=0;
        if (ReviewIndex<0 && Transit>=2 && ReviewTime>2)
        {
            const bool Intercept=FParse::Param(FCommandLine::Get(),TEXT("DistrictStop"));
            if (ensureAlways(Transit==(Intercept?2:3) && !DropPoint.IsZero() && !Courier))
                UE_LOG(LogTemp,Display,TEXT("District verified delivery transit=%d time=%.2f"),Transit,ReviewTime);
            ReviewIndex=0;
            if (Solo)
            {
                const FVector P=DropPoint;
                Move({P.X,P.Y,92});
                PC->CheckUse();
                ensureAlways(Carrier==Op);
                Move(Dock04::LoadingPoint());
                PC->CheckUse();
                if (ensureAlways(!Carrier && CargoValue()==18000))
                    UE_LOG(LogTemp,Display,TEXT("District recovered shipment"));
                PC->ConsoleCommand(TEXT("quit"));
            }
        }
        if (ReviewTime>125 && Solo) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if (Cross(.23f)) Photo(TEXT("DistrictStore"));
    if (Cross(.4f))
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DistrictProbe),false,Op);
        for (TActorIterator<ACoopOperator> It(GetWorld());It;++It) Q.AddIgnoredActor(*It);
        auto Path=[&](const TCHAR* Name,TArray<FVector2D> Points)
        {
            bool Clear=true;
            for (int I=1;I<Points.Num();++I)
            {
                const double Z=Op->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3;
                FHitResult Hit;
                if (GetWorld()->SweepSingleByChannel(Hit,FVector(Points[I-1],Z),FVector(Points[I],Z),
                    FQuat::Identity,ECC_Pawn,Op->GetCapsuleComponent()->GetCollisionShape(),Q))
                {
                    Clear=false;
                    UE_LOG(LogTemp,Warning,TEXT("District blocked %s leg=%d at %s"),Name,I,*Hit.ImpactPoint.ToCompactString());
                }
            }
            ensureAlways(Clear);
        };
        for (const double Side : {-1.,1.})
        {
            const double Street=Side<0?-3800:3400;
            for (double X : {1460.,3750.,6320.,7900.,10400.})
            {
                for (double Offset : {0.,-135.,220.})
                {
                    const double Y=Street+Side*Offset;
                    ensureAlways(GetWorld()->LineTraceTestByChannel({X-400,Y,160},{X+400,Y,160},ECC_Visibility,Q));
                }
                for (double Lane : {-1.,1.})
                {
                    const double Y=Street+Lane*310;
                    Path(TEXT("checkpoint"),{{X-420,Street},{X-151,Street},{X-151,Y},
                        {X+151,Y},{X+151,Street},{X+420,Street}});
                }
            }
        }
        Path(TEXT("admin"),{{-1000,0},{-1000,3400},{1040,3400}});
        Path(TEXT("office"),{{1880,3400},{2300,3400},{2300,6050},{4150,6050},{4150,6650}});
        Path(TEXT("relay"),{{6740,3400},{6740,4100},{6600,4100},{6600,5850},{7850,5850},{7850,6450}});
        Path(TEXT("customs"),{{-1000,0},{-1000,-3800},{1040,-3800}});
        Path(TEXT("desk"),{{1880,-3800},{2100,-3800},{2100,-6850},{4450,-6850},{4450,-7450}});
        Path(TEXT("depot"),{{8700,0},{8700,-6400},{10000,-6400}});
        PC->PrepareStock();
        if (Paid)
        {
            const int64 Before=PC->Balance;
            const bool Stored=bHasCharge;
            if (!Stored) ensureAlways(PC->BuyCharge());
            ensureAlways(!PC->BuyCharge() && bHasCharge && PC->Balance==Before-(Stored?0:ChargePrice));
            PC->ServerBreach(1,true);
            ensureAlways(!BreachPhase);
        }
        else if (PC->Balance<ChargePrice) ensureAlways(!PC->BuyCharge());
        Move({-1000,3400,92},0);
    }
    if (Cross(.9f)) Photo(TEXT("DistrictNorth"));
    if (Cross(1.f))
    {
        Move({3550,-1180,92});
        PC->CheckUse();
        Move({4150,6650,92});
    }
    if (Cross(1.55f)) Photo(TEXT("DistrictAdmin"));
    if (Cross(1.7f))
    {
        if (!Paid) PC->CheckUse();
        ensureAlways(Paid || bHasBadge);
        Move({8840,0,92});
        if (Paid)
        {
            PC->ServerBreach(1,true);
            ensureAlways(BreachPhase==1);
            PC->ServerBreach(1,false);
            ensureAlways(!BreachPhase && bHasCharge);
        }
        else
        {
            PC->ServerBreach(1,true);
            ensureAlways(!BreachPhase && !bHasCharge);
            PC->ServerBreach(2,true);
            PC->ServerBreach(2,false);
            ensureAlways(BreachPhase==4 && !bBreached);
        }
    }
    if (Cross(3.f)) PC->ServerBreach(Paid?1:2,true);
    if (Cross(4.25f)) Photo(Paid?TEXT("DistrictCharge"):TEXT("DistrictScan"));
    if (!Paid && Cross(4.4f)) PC->ServerBreach(2,false);
    if (Paid && Cross(5.35f))
    {
        ensureAlways(BreachPhase==3 && !bHasCharge && !SpendCharge());
        Move({8370,0,92});
    }
    if (Paid && Cross(8.1f)) Photo(TEXT("DistrictBlast"));
    if (Cross(8.6f))
    {
        if (ensureAlways(bBreached && !BreachPhase && !bHasCharge && Gate->GetCollisionEnabled()==ECollisionEnabled::NoCollision))
            UE_LOG(LogTemp,Display,TEXT("District verified host paid=%d balance=%lld"),Paid,PC->Balance);
        Move({8700,-3890,92},-90);
    }
    if (Cross(9.2f)) Photo(TEXT("DistrictDepot"));
    if (Solo && ReviewTime>9.5f) PC->ConsoleCommand(TEXT("quit"));
}
