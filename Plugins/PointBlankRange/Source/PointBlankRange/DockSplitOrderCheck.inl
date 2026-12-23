// Included in CheckNightShift before the client/authority split. The existing
// garage driver handles dispatch. Only disposable four-process runs reach here.
if (Stairs && Count==4 && FParse::Param(FCommandLine::Get(),TEXT("NightSplitOrder")))
{
    static bool Returned=false;
    static double ShowTransferAt=0;
    static FString FirstOwner,Missed;
    static int PaidCut=0;
    static const bool Disconnect=FParse::Param(FCommandLine::Get(),TEXT("NightLeaveOnRetry"));
    static const bool LateLoad=FParse::Param(FCommandLine::Get(),TEXT("NightLateLoad"));
    // A disconnected passenger rejoins only on the clean process restart.
    const int AtHome=Disconnect && Returned?3:4;
    if (IsGarage() && HasAuthority() && (Returned || FParse::Param(FCommandLine::Get(),TEXT("SliceReload"))))
    {
        if (ReviewIndex>=0 || PlayerArray.Num()!=AtHome || !Host->SettledRuns) return;
        int Registered=0,Credited=0;
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        {
            if (!It->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
            ++Registered;
            const bool Won=It->Extractions==1;
            Credited+=Won;
            const auto* Bank=UDockBank::LoadExisting(It->AccountSlot);
            if (!ensureAlways(Bank && Bank->Receipts.Num()==1 && Bank->Receipts[0].IsValid() &&
                It->SettledRuns==1 && It->Kit==(Won?3:1) && It->Stock==It->Kit &&
                It->Balance==(Won?Host->Balance:0) && It->LastRaidNet==(Won?It->Balance:-HQ::Value(2)) &&
                (!Returned || (Won==(It->AccountSlot!=Missed) && Host->Balance==PaidCut)))) return;
        }
        if (Registered!=AtHome || !ensureAlways(Credited==AtHome-1 && Host->Balance>5850)) return;
        ReviewIndex=0;
        UE_LOG(LogTemp,Display,TEXT("NS17 garage verified players=%d cut=%lld"),AtHome,Host->Balance);
        return;
    }
    if (IsNightShift())
    {
        if (OrderTypes.Num()!=2 || OrderTypes[0]==OrderTypes[1]) return;
        const int A=Finds.IndexOfByPredicate([&](const FDockFind& F){return F.Type==OrderTypes[0];});
        const int B=Finds.IndexOfByPredicate([&](const FDockFind& F){return F.Type==OrderTypes[1];});
        if (A<0 || B<0) return;
        auto& First=Finds[A];
        auto& Second=Finds[B];
        const uint8 ItemA=FirstFind+A,ItemB=FirstFind+B;
        const int Goods=LootValue(*this,EJob(ItemA))+LootValue(*this,EJob(ItemB));
        const int Cut=4500+Goods/4+600+750;
        auto* LocalPawn=CastChecked<ACoopOperator>(Host->GetPawn());
        if (!HasAuthority())
        {
            // Observe the real host from a remote operator's normal eye view.
            // The other guests continue playing their half of the claim race.
            if (FParse::Param(FCommandLine::Get(),TEXT("NightWitness")))
            {
                static int Shot=0;
                static double LoadedAt=0;
                static TWeakObjectPtr<ACoopOperator> Courier;
                if (Carrier) Courier=Carrier;
                if (Second.Stowed && Courier.IsValid())
                {
                    Host->SetControlRotation((Courier->GetActorLocation()+FVector(0,0,26)-LocalPawn->EyePosition()).Rotation());
                    const double Time=GetWorld()->TimeSeconds;
                    if (!LoadedCount()) LoadedAt=Time;
                    if ((!Shot && !LoadedCount() && Time>ShowTransferAt+.87 && ShowTransferAt>0) ||
                        (Shot==1 && LoadedCount() && Time-LoadedAt>.22) ||
                        (Shot==2 && Time-LoadedAt>.90))
                    {
                        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("NS17_Guest%d.png"),Shot),true,false);
                        UE_LOG(LogTemp,Display,TEXT("NS17 witness view frame=%d loaded=%d age=%.2f"),Shot,LoadedCount(),Time-LoadedAt);
                        ++Shot;
                    }
                    // Sample the displayed gun's bore against the moving case,
                    // independently of the server's inventory and use traces.
                    if (LoadedCount() && Shipment && Shipment->IsVisible() && Time-LoadedAt<.72)
                    {
                        const FBox Bounds=Shipment->Bounds.GetBox();
                        for (TActorIterator<ACoopRangeRig> Body(GetWorld());Body;++Body)
                        {
                            if (Body->GetParentActor()!=Courier.Get() || !Body->Weapon || !Body->PlayerBody) continue;
                            FVector Min,Max;
                            Body->Weapon->GetLocalBounds(Min,Max);
                            const auto& Frame=Body->Weapon->GetComponentTransform();
                            double Near=DBL_MAX;
                            for (int I=0;I<=20;++I)
                                Near=FMath::Min(Near,Bounds.ComputeSquaredDistanceToPoint(
                                    Frame.TransformPosition(FVector(Max.X*I/20.,0,0))));
                            const FVector Wrist=Body->PlayerBody->GetSocketLocation(TEXT("hand_l"));
                            UE_LOG(LogTemp,Display,TEXT("NS17 witness case t=%.2f bore=%.1f wrist=%.1f offset=%s"),
                                Time-LoadedAt,FMath::Sqrt(Near),FMath::Sqrt(Bounds.ComputeSquaredDistanceToPoint(Wrist)),
                                *(Wrist-Bounds.GetCenter()).ToCompactString());
                        }
                    }
                    if (!ShowTransferAt) ShowTransferAt=Time;
                }
            }
            // All three owners search the same item. Revealing the next item
            // releases their competing RPCs after every search has completed.
            if (ReviewIndex<0 && !First.Drop.IsZero())
            {
                Host->StartRummage(ItemA);
                ReviewIndex=0;
            }
            if (ReviewIndex==0 && !Second.Drop.IsZero() && Host->Identified.Contains(ItemA))
            {
                Host->ServerPack(ItemA,false);
                Host->ServerPack(ItemA,false);
                UE_LOG(LogTemp,Display,TEXT("NS17 guest claim sent item=%d"),int(ItemA));
                ReviewIndex=1;
            }
            if (ReviewIndex==1 && First.Holder && First.Holder!=LocalPawn)
            {
                Host->StartRummage(ItemB);
                ReviewIndex=2;
            }
            if (ReviewIndex==2 && First.Stowed && Host->Identified.Contains(ItemB))
            {
                Host->ServerPack(ItemB,false);
                Host->ServerPack(ItemB,false);
                ReviewIndex=3;
            }
            // Wait for the host to observe each holder before stowing. Each
            // barrier is mission state replicated to all three guests.
            static bool FirstCourier=false;
            if ((ReviewIndex==1 && First.Holder==LocalPawn && (OpenSafes&NightShift::Unlocked)) ||
                (ReviewIndex==3 && Second.Holder==LocalPawn && (LateLoad?bLeaving:Carrier!=nullptr)))
            {
                FirstCourier=ReviewIndex==1;
                if (!FirstCourier && LateLoad)
                {
                    if (!LoadedCount() || !AtVan(*LocalPawn)) return;
                    if (!ensureAlways(!OrderFilled() && !Outcome && Deadline>GetServerWorldTimeSeconds())) return;
                    if (!ShowTransferAt)
                    {
                        SliceFrame(TEXT("UI02_LateLoad.png"),true,false);
                        ShowTransferAt=GetWorld()->TimeSeconds+.65;
                        return;
                    }
                    if (GetWorld()->TimeSeconds<ShowTransferAt) return;
                    Host->ServerUse(); // Deliberate duplicate during departure.
                    UE_LOG(LogTemp,Display,TEXT("UI02 guest stowing during departure"));
                }
                Host->ServerUse();
                UE_LOG(LogTemp,Display,TEXT("NS17 guest stow sent item=%d"),ReviewIndex==1?int(ItemA):int(ItemB));
                ReviewIndex=4;
            }
            const bool Won=ReviewIndex==4;
            if (Disconnect && FirstCourier && Won && Outcome==1 && Host->bBankError && Host->ExitResult==1)
            {
                UE_LOG(LogTemp,Display,TEXT("NS17 guest leaving with pending receipt"));
                ReviewIndex=6;
                Host->ConsoleCommand(TEXT("quit"));
                return;
            }
            if ((Won || ReviewIndex==3) && Outcome==1 && OrderFilled() && CrewPaid==3*Cut && Passengers==3 &&
                Host->ExitResult==(Won?1:2) && Host->SettledRuns==1 && Host->Extractions==int(Won) &&
                Host->StyleBonus==(Won?600:0) && Host->OrderBonus==(Won?750:0) && Host->Payout==(Won?Cut:0) &&
                Host->Balance==Host->Payout && Host->LostKit==(Won?0:2) && Host->LastRaidNet==(Won?Cut:-HQ::Value(2)))
            {
                UE_LOG(LogTemp,Display,TEXT("NS17 guest verified result=%d cut=%d bonus=%d credits=%d"),
                    int(Host->ExitResult),Host->Payout,Host->OrderBonus,Host->Extractions);
                ReviewIndex=5;
            }
            return;
        }

        const double Clock=GetServerWorldTimeSeconds();
        const bool Dropping=Disconnect && Outcome && ReviewIndex>=4;
        if (Dropping && ReviewIndex==4)
        {
            // Hold the automatic retry across logout, then use the host retry.
            RetryPaymentsAt=0;
            if (!ensureAlways(Clock<ReviewTime)) return;
        }
        const int Required=Dropping?3:4;
        if (Clock<1.3 || !RaidId.IsValid() || PlayerArray.Num()!=Required) return;
        TArray<ADock04Controller*> Members;
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        {
            if (!It->GetPawn() || !It->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
            Members.Add(*It);
        }
        if (Members.Num()!=Required) return;
        const FVector Staging=FruitCo::VanLoading+FVector(-235,0,96);
        if (ReviewIndex<0)
        {
            if (!ensureAlways(DeployedCrew==4 && !Host->Balance && !Host->SettledRuns)) return;
            bDevFreeze=true;
            First.Drop=Staging;
            ReviewIndex=0;
            ReviewTime=Clock+35;
            ForceNetUpdate();
        }
        if (ReviewIndex<5 && !ensureAlwaysMsgf(Clock<ReviewTime,TEXT("NS17 timed out at stage %d"),ReviewIndex)) return;
        if (ReviewIndex==0)
        {
            for (auto* PC:Members) if (PC!=Host && !PC->Identified.Contains(ItemA)) return;
            Second.Drop=Staging;
            ReviewIndex=1;
            ForceNetUpdate();
        }
        else if (ReviewIndex==1 && First.Holder)
        {
            auto* Winner=CastChecked<ADock04Controller>(First.Holder->GetController());
            for (auto* PC:Members) if (PC!=Host && PC!=Winner && !PC->Identified.Contains(ItemB)) return;
            if (!ensureAlways(Winner!=Host && !OrderFilled() && !First.Stowed && !Second.Holder)) return;
            FirstOwner=Winner->AccountSlot;
            // Unload away from the other loose case so E does not also open the inventory.
            if (!ensureAlways(First.Holder->TeleportTo(FruitCo::VanLoading+FVector(-450,155,96),FRotator::ZeroRotator))) return;
            OpenSafes|=NightShift::Unlocked;
            ReviewIndex=2;
            ForceNetUpdate();
        }
        else if (ReviewIndex==2 && First.Stowed && Second.Holder)
        {
            auto* Winner=CastChecked<ADock04Controller>(Second.Holder->GetController());
            if (!ensureAlways(!First.Holder && !OrderFilled() && Winner!=Host && Winner->AccountSlot!=FirstOwner &&
                StowedValue(*this)==LootValue(*this,EJob(ItemA)))) return;
            for (auto* PC:Members)
                if (PC!=Host && PC!=Winner && PC->AccountSlot!=FirstOwner)
                {
                    Missed=PC->AccountSlot;
                    if (!ensureAlways(PC->GetPawn()->TeleportTo(Dock04::NightSpawn(0)+FVector(-510,0,0),FRotator::ZeroRotator))) return;
                }
            if (!ensureAlways(LocalPawn->TeleportTo(FruitCo::VanLoading+FVector(-120,0,96),FRotator::ZeroRotator))) return;
            DropPoint=LocalPawn->GetActorLocation();
            Host->ServerPack(uint8(EJob::Cash),false);
            if (!ensureAlways(Carrier==LocalPawn)) return;
            if (LateLoad)
            {
                Host->ServerUse();
                Host->ServerDepart();
                if (!ensureAlways(bLeaving && !OrderFilled() && LoadedCount()==1 && Second.Holder)) return;
            }
            ReviewIndex=3;
        }
        else if (ReviewIndex==3 && Second.Stowed)
        {
            if (!ensureAlways(OrderFilled() && !First.Holder && !Second.Holder && StowedValue(*this)==Goods)) return;
            if (FParse::Param(FCommandLine::Get(),TEXT("NightPeerView")))
            {
                if (!ShowTransferAt)
                {
                    int Rider=0;
                    for (auto* PC:Members)
                    {
                        if (PC==Host) continue;
                        const FVector Offset=PC->AccountSlot==Missed?FVector(-147,281,96):
                            Rider++?FVector(-297,205,96):FVector(-305,-210,96);
                        if (!ensureAlways(PC->GetPawn()->TeleportTo(FruitCo::VanLoading+Offset,FRotator::ZeroRotator))) return;
                    }
                    Host->SetControlRotation(FRotator(-24,0,0));
                    ShowTransferAt=Clock+1.65;
                }
                if (Clock<ShowTransferAt) return;
            }
            if (!LateLoad)
            {
                Host->ServerUse();
                Host->ServerDepart();
            }
            const float Called=Deadline;
            Host->ServerDepart();
            if (!ensureAlways(bLeaving && Deadline==Called && LoadedCount()==1 && CargoValue()==18000+Goods)) return;
            if (!LateLoad) Deadline=Clock+2.;
            ReviewIndex=4;
            ForceNetUpdate();
        }
        else if (ReviewIndex==4 && Outcome)
        {
            TickEscape();
            if (Disconnect)
            {
                if (!ensureAlways(bSettlementPending && Members.Num()==3)) return;
                RetrySettlements();
                const auto* Left=UDockBank::LoadExisting(FirstOwner);
                if (!ensureAlwaysMsgf(Left && Left->Cash==Cut && Left->Extractions==1 &&
                    Left->Receipts.Num()==1 && Left->Receipts[0]==RaidId && Left->Kit==3,
                    TEXT("Departed guest did not receive the pending award"))) return;
                UE_LOG(LogTemp,Display,TEXT("NS17 offline receipt verified cut=%d"),Cut);
            }
            if (bSettlementPending) return;
            for (auto* PC:Members)
            {
                const bool Won=PC->AccountSlot!=Missed;
                PC->SettleRaid(*this);
                const auto* Bank=UDockBank::LoadExisting(PC->AccountSlot);
                if (!ensureAlways(Bank && !PC->bBankError && Bank->Receipts.Num()==1 && Bank->Receipts[0]==RaidId &&
                    PC->ExitResult==(Won?1:2) && PC->Payout==(Won?Cut:0) && PC->Balance==PC->Payout && Bank->Cash==PC->Balance &&
                    PC->OrderBonus==(Won?750:0) && PC->StyleBonus==(Won?600:0) && Bank->SettledRuns==1 &&
                    Bank->Extractions==int(Won) && PC->Extractions==Bank->Extractions && PC->LostKit==(Won?0:2))) return;
            }
            if (!ensureAlways(Outcome==1 && Survived==4 && Passengers==3 && CrewPaid==3*Cut)) return;
            PaidCut=Cut;
            UE_LOG(LogTemp,Display,TEXT("NS17 split verified passengers=3 receipts=4 cut=%d crew=%d"),Cut,CrewPaid);
            ReviewIndex=5;
            ReviewTime=Clock+2.5;
        }
        else if (ReviewIndex==5 && Clock>=ReviewTime)
        {
            Returned=true;
            Host->ReturnToGarage();
        }
        return;
    }
}
