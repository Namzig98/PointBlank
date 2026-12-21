#include "Dock04.h"
#include "Dock04Layout.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"

// -Dock04Check -Dock04Raid. Skip traversal and accelerate clocks, but use real
// interaction traces, replicated actors, damage, boarding and settlement.
void ADock04State::CheckRaid(float Dt)
{
    auto* PC=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    const bool Solo=GetNetMode()==NM_Standalone;
    if (!PC || !Op || !RaidId.IsValid() || (!Solo && PlayerArray.Num()!=4)) return;
    ReviewTime+=Dt;
    auto Photo=[&](const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Photos")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("UMG_"))+Name,true,false);
    };
    if (!HasAuthority())
    {
        if (ReviewIndex<0 && !Op->Life)
            for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
                if (It->Life==1 && FVector::Dist(Op->GetActorLocation(),It->GetActorLocation())<210)
                {
                    PC->ServerUse(); // Revive takes precedence over the downed player's cargo.
                    ReviewIndex=0;
                    break;
                }
        if (Outcome && PC->ExitResult && ReviewIndex<1 && bBonusLoaded && LoadedCount()==2)
        {
            const int Expected=PC->ExitResult==1?6500:PC->ExitResult==3?3250:0;
            if (PC->Payout!=Expected) return;
            if (ensureAlways(Outcome==1 && Passengers==2 && CargoValue()==26000))
                UE_LOG(LogTemp,Display,TEXT("Raid verified remote result=%d payout=%d"),PC->ExitResult,PC->Payout);
            ReviewIndex=1;
        }
        return;
    }
    TArray<ADock04Controller*> Others;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (auto* Other=Cast<ADock04Controller>(It->Get());Other && Other!=PC && Other->GetPawn()) Others.Add(Other);
    if (!Solo && Others.Num()!=3) return;
    const bool Wipe=FParse::Param(FCommandLine::Get(),TEXT("RaidWipe"));
    const bool Miss=FParse::Param(FCommandLine::Get(),TEXT("RaidMiss"));
    auto Move=[&](FVector Pos)
    {
        ensureAlways(Op->TeleportTo(Pos,FRotator::ZeroRotator));
    };
    auto Use=[&](FVector Pos){ Move(Pos); PC->CheckUse(); };
    auto Down=[](ADock04Controller* Victim){ for (int I=0;I<9;++I) Victim->GuardHit(); };
    if (ReviewTime>=.65f && ReviewTime-Dt<.65f) Photo(TEXT("RaidStart"));
    if (ReviewIndex<0 && ReviewTime>.85f)
    {
        PC->ServerDepart();
        ensureAlways(!bLeaving && Deadline>GetServerWorldTimeSeconds()+1100);
        Use({3550,-1180,91});
        Use({5250.+1300*Bay,-2240,91});
        Use({6860,2160,91});
        Use({12410,0,91});
        ensureAlways(!Carrier && Progress==7);
        Use(Route==1?FVector(4450,-7450,92):FVector(7850,6450,92));
        ensureAlways(Progress==23);
        if (Route==1) Use({10400,1595,92});
        else Use({5397.+1300*((Bay+1)%3),-2280,92});
        ensureAlways(!Carrier && HasBonus(Op));
        if (Route==2)
        {
            // Exercise a separate goods delivery explicitly. The 4x3 pack now
            // fits goods alongside rotated cash, so the cash pickup would succeed.
            Use(Dock04::LoadingPoint());
            ensureAlways(bBonusLoaded && CargoValue()==4000);
        }
        Use({12410,0,91});
        ensureAlways(Carrier==Op);
        Move({720,0,92});
        Photo(TEXT("RaidCarry"));
        ReviewIndex=0;
    }
    if (ReviewIndex==0 && ReviewTime>1.4f)
    {
        if (Solo)
        {
            PC->ServerDropShipment();
            PC->ServerDropShipment();
        }
        else
        {
            Others[0]->GetPawn()->TeleportTo({720,150,92},FRotator::ZeroRotator);
            Down(PC);
            ensureAlways(Op->Life==1);
            Photo(TEXT("RaidDown"));
        }
        ensureAlways(!Carrier && !BonusCarrier && !DropPoint.IsZero());
        ReviewIndex=1;
    }
    if (ReviewIndex==1 && ReviewTime>2.25f)
    {
        if (Op->Life && ReviewTime<6) return;
        ensureAlways(!Op->Life && PC->Health==(Solo?100:48));
        PC->CheckUse();
        PC->CheckUse();
        ensureAlways(Carrier==Op && (HasBonus(Op) || bBonusLoaded));
        if (!Solo)
            for (int I=0; I<3; ++I)
                Others[I]->GetPawn()->TeleportTo({1350.+I*190,0,92},FRotator::ZeroRotator);
        Use(Dock04::LoadingPoint());
        PC->CheckUse();
        PC->CheckUse();
        const int Expected=Route==1?26000:22000;
        ensureAlways(LoadedCount()==2 && CargoValue()==Expected);
        PC->ServerDepart();
        const float Called=Deadline;
        PC->ServerDepart();
        ensureAlways(bLeaving && Deadline==Called && Deadline<=GetServerWorldTimeSeconds()+15.01);
        if (!Solo)
        {
            Others[0]->GetPawn()->TeleportTo(Dock04::VanRear+FVector(320,120,92),FRotator::ZeroRotator);
            Down(Others[1]);
            CastChecked<ACoopOperator>(Others[1]->GetPawn())->BleedEnd=GetServerWorldTimeSeconds()-.01;
        }

        ReviewIndex=2;
    }
    if (ReviewIndex==2 && ReviewTime>=2.85f && ReviewTime-Dt<2.85f) Photo(TEXT("RaidVan"));
    const bool RealClock=Solo && FParse::Param(FCommandLine::Get(),TEXT("RaidClock"));
    if (ReviewIndex==2 && ReviewTime>3.1f && (!RealClock || Outcome))
    {
        if (Wipe || Miss) Move({720,0,92});
        if (Wipe)
        {
            Down(PC);
            PC->CheckUse(); // Attempt rescue before the next authority tick.
            ensureAlways(Op->Life==1 && PC->Health==0 && Deadline>GetServerWorldTimeSeconds());
        }
        else if (!RealClock) Deadline=GetServerWorldTimeSeconds()-.01;
        TickEscape();
        PC->PaymentChanged();
        const int64 Saved=PC->Balance;
        PC->bBankChecked=false;
        PC->PaymentChanged();
        TickEscape();
        if (ensureAlways(Outcome==(Wipe?2:Miss?3:1) && PC->Payout==(Wipe||Miss?0:CargoValue()/(Solo?1:4))
            && PC->Balance==Saved && !PC->bBankError && (Solo || (Passengers==2 &&
            Others[1]->ExitResult==3 && Others[2]->ExitResult==2))))
            UE_LOG(LogTemp,Display,TEXT("Raid verified host route=%d outcome=%d passengers=%d award=%d"),Route,Outcome,Passengers,PC->Payout);
        Photo(TEXT("RaidResult"));
        ReviewIndex=3;
    }
    if (Solo && ReviewTime>(RealClock?19.f:4.2f)) PC->ConsoleCommand(TEXT("quit"));
}
