// Focused end-of-raid checks. Keep the actual countdown, settlement, travel
// and save path, staging only the payroll, positions, shot events and wipe.
if (FParse::Param(FCommandLine::Get(),TEXT("NightDeparture")))
{
    constexpr int Payouts[]={4500,4500,5100,0,0};
    constexpr int Balances[]={0,4500,9000,14100,14100,14100};
    if (IsGarage())
    {
        if (Now<.8 || Step) return;
        Step=1;
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceReload"))) Trip=5;
        for (auto* Member:Crew)
        {
            if (!ensureAlways(Member->Balance==Balances[Trip] && Member->Kit==(Trip>=4?1:3) &&
                Member->SettledRuns==Trip && Member->Extractions==FMath::Min(Trip,3))) return;
            if (!Trip) continue;
            const auto* Saved=UDockBank::LoadExisting(Member->AccountSlot);
            if (!ensureAlways(Saved && Saved->Receipts.Num()==Trip && Saved->Cash==Balances[Trip] &&
                Saved->Stock==Member->Kit && Saved->Kit==Member->Kit)) return;
        }
        if (Trip==5)
        {
            UE_LOG(LogTemp,Display,TEXT("VS02 departure bank verified crew=%d cash=14100 receipts=5 extracts=3"),Count);
            return;
        }
        if (!ensureAlways(Op->TeleportTo({-380,225,92},FRotator::ZeroRotator))) return;
        Host->ServerStation(3,1);
        for (int I=0;I<Count;++I)
        {
            APawn* Pawn=Crew[I]->GetPawn();
            if (!ensureAlways(Pawn->TeleportTo({16,-210,92},FRotator::ZeroRotator))) return;
            Crew[I]->ServerReady(PlanRevision,Crew[I]->Kit,true);
            Pawn->TeleportTo({-620.,-225.+150*I,92},FRotator::ZeroRotator);
        }
        Op->TeleportTo({16,-210,92},FRotator::ZeroRotator);
        Host->ServerStation(4,1);
        return;
    }
    if (!IsNightShift() || Now<1.4 || !RaidId.IsValid()) return;
    if (Step==1)
    {
        if (!ensureAlways(!Outcome && AlarmSeconds<0 && Deadline-Now>590 && !LoadedCount())) return;
        bDevFreeze=true;
        if (Trip==3)
        {
            for (auto* Member:Crew)
            {
                auto* Pawn=CastChecked<ACoopOperator>(Member->GetPawn());
                Pawn->Life=1;
                Pawn->ApplyLife();
            }
        }
        else
        {
            bSecurityOff=true;
            OpenSafes|=NightShift::Unlocked;
            if (!ensureAlways(Op->TeleportTo(FruitCo::VanLoading+FVector(Count>1?-197.:-105.,0,96),FRotator::ZeroRotator))) return;
            if (Count>1 && Trip==0)
            {
                // Match a common co-op queue. The waiting guest blocks combat
                // visibility on the host, but the crew can still use the van.
                APawn* Guest=Crew[1]->GetPawn();
                if (!ensureAlways(Guest->TeleportTo(FruitCo::VanLoading+FVector(-89,0,96),FRotator::ZeroRotator))) return;
                const FVector At=FruitCo::VanLoading+FVector(-12,0,108);
                FHitResult Check;
                GetWorld()->LineTraceSingleByChannel(Check,Op->GetPawnViewLocation(),At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Op));
                if (!ensureAlways(Check.GetActor()==Guest && InReach(*Op,{EJob::Load,At,{}}))) return;
                UE_LOG(LogTemp,Display,TEXT("VS02 crew queue blocks combat but permits loading"));
            }
            DropPoint=Op->GetActorLocation();
            Host->ServerPack(uint8(EJob::Cash),false);
            Host->ServerUse();
            if (!ensureAlways(LoadedCount()==1 && CargoValue()==4500*Count)) return;
            auto ShotAtStaff=[&]()
            {
                FHitResult Event;
                Event.TraceStart=FVector(-2300,1020,165);
                Event.TraceEnd=Event.TraceStart+FVector(400,0,0);
                ResolveShot(Event,1,false);
                if (!ensureAlways(SecurityLevel==2 && AlarmSeconds>=0 && ClosedRoutes==0)) return;
            };
            if (!Trip) ShotAtStaff();
            Host->ServerDepart();
            if (!ensureAlways(bLeaving && FMath::Abs(Deadline-Now-15)<.01)) return;
            if (Trip==1) ShotAtStaff();
            if (Trip==4)
                for (int I=0;I<Count;++I)
                    Crew[I]->GetPawn()->TeleportTo(Dock04::NightSpawn(I)+FVector(-510,0,0),FRotator::ZeroRotator);
            Until=Now+15;
        }
        Step=2;
        return;
    }
    if (Step==2 && Outcome && !bSettlementPending)
    {
        if (!ensureAlways(Outcome==(Trip<3?1:Trip==3?2:3) && (Trip==3 || Now>=Until-.01) &&
            CrewPaid==Payouts[Trip]*Count && (Trip<2)==(AlarmSeconds>=0))) return;
        for (auto* Member:Crew)
        {
            Member->SettleRaid(*this);
            if (!ensureAlways(Member->Payout==Payouts[Trip] && Member->Balance==Balances[Trip+1] &&
                Member->LostKit==(Trip==3?2:0) && Member->StyleBonus==(Trip==2?600:0) && !Member->bBankError)) return;
        }
        UE_LOG(LogTemp,Display,TEXT("VS02 departure round=%d alarm=%d outcome=%d cut=%d bank=%lld"),
            Trip,AlarmSeconds,Outcome,Host->Payout,Host->Balance);
        Until=Now+1.4;
        Step=3;
    }
    else if (Step==3 && Now>=Until)
    {
        ++Trip;
        Step=0;
        Host->ReturnToGarage();
    }
    return;
}
