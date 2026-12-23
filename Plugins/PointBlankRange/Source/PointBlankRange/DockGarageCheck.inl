void ADock04Controller::CheckGarage(ADock04State& State)
{
    if (GetNetMode()==NM_Client && State.IsGarage() && Kit==3)
    {
        FString Profile;
        FParse::Value(FCommandLine::Get(),TEXT("DockProfile="),Profile);
        if (!Profile.StartsWith(TEXT("Test_Garage_"))) return;
        static bool Requested=false;
        if (!Requested) { Requested=true; ServerGear(EDockGearAction::SavePreset,0); }
        // Confirm receipt of the owner-only preset replication over a real client RPC.
        static bool Ack=false;
        if (!Ack && Presets[0]==3) { Ack=true; ServerGear(EDockGearAction::SavePreset,1); }
        // Only the guest moved to the van can send these requests. Wait for
        // replication of the real new plan and of the guest's own ready flag.
        static int Vote=0;
        if (State.PlanRevision==3 && HQStation()==4 && !Vote && !bReady && !State.ReadyCount)
        {
            Vote=1;
            SetGaragePanel(4);
            ConfirmGarageSelection(false);
            ConfirmGarageSelection(false);
        }
        if (Vote==1 && bReady && State.ReadyCount==1)
        {
            Vote=2;
            ConfirmGarageSelection(false);
            ServerReady(State.PlanRevision-1,Kit,true);
            UE_LOG(LogTemp,Display,TEXT("Garage guest confirmed current plan and sent delayed old vote"));
        }
        return;
    }
    if (!State.IsGarage() || !AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
    if (!HasAuthority() || !GetPawn()) return;
    if (GetNetMode()==NM_ListenServer)
    {
        static bool Done=false;
        static TWeakObjectPtr<ADock04Controller> Voter;
        static bool Acknowledged=false;
        static double CancelledAt=0;
        if (Done || State.PlayerArray.Num()!=4) return;
        if (Voter.IsValid())
        {
            if (State.ReadyCount==1 && Voter->bReady) Acknowledged=true;
            if (!Acknowledged || Voter->bReady || State.ReadyCount) return;
            if (!CancelledAt) CancelledAt=GetWorld()->TimeSeconds;
            if (GetWorld()->TimeSeconds-CancelledAt<.6) return;
            ensureAlways(!Voter->bReady && GetWorld()->NextURL.IsEmpty());
            Done=true;
            UE_LOG(LogTemp,Display,TEXT("Garage crew verified players=4 remoteReady=1 cancelled=1"));
            return;
        }
        TArray<ADock04Controller*> Crew;
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        {
            if (!It->CanPlay() || !It->GetPawn() || !It->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
            if (*It!=this && It->Presets[1]!=3) return;
            Crew.Add(*It);
        }
        if (Crew.Num()!=4) return;
        auto Station=[&](ADock04Controller* Member,FVector Point,int Id,int Row)
        {
            Member->GetPawn()->SetActorLocation(Point);
            if (Id==4 && !Row) Member->ServerReady(State.PlanRevision,Member->Kit,true);
            else Member->ServerStation(Id,Row);
        };
        const FVector Planning(-380,225,92),VanDesk(16,-210,92);
        Station(this,Planning,3,0);
        ensureAlways(State.Contract==5);
        for (int I=0;I<4;++I)
        {
            Station(Crew[I],VanDesk,4,0);
            Crew[I]->GetPawn()->SetActorLocation(FVector(-620,-225+I*150,92));
        }
        ensureAlways(State.ReadyCount==4 && !Presets[0] && !Presets[1]);
        auto* Guest=Crew[0]==this?Crew[1]:Crew[0];
        Guest->ServerGear(EDockGearAction::Strip,0);
        ensureAlways(!Guest->bReady && Guest->Kit==1 && State.ReadyCount==3 && bReady && Kit==3);
        Guest->ServerGear(EDockGearAction::ApplyPreset,0);
        ensureAlways(Guest->Kit==3 && !Guest->bReady && State.ReadyCount==3);
        Station(Guest,VanDesk,4,0);
        ensureAlways(State.ReadyCount==4);
        for (auto* Member:Crew)
            if (Member!=this) Station(Member,Planning,3,1);
        ensureAlways(State.Contract==5);
        const uint32 TutorialPlan=State.PlanRevision;
        Station(this,Planning,3,1);
        ensureAlways(State.Contract==6 && State.ReadyCount==0);
        Guest->GetPawn()->SetActorLocation(VanDesk);
        Guest->ServerReady(TutorialPlan,Guest->Kit,false);
        ensureAlways(!Guest->bReady);
        Guest->ServerReady(TutorialPlan,Guest->Kit,true);
        ensureAlways(!Guest->bReady);
        const uint32 InitialRoute=State.PlanRevision;
        PlanRoute=2;
        Station(this,Planning,3,1);
        Guest->ServerReady(InitialRoute,Guest->Kit,true);
        ensureAlways(!Guest->bReady && State.BriefRoute==2);
        Guest->ServerReady(State.PlanRevision,1,true);
        ensureAlways(!Guest->bReady);
        Guest->ServerReady(State.PlanRevision,Guest->Kit,true);
        Guest->ServerReady(State.PlanRevision,Guest->Kit,true);
        ensureAlways(Guest->bReady && State.ReadyCount==1);
        Guest->ServerReady(InitialRoute,Guest->Kit,false);
        ensureAlways(Guest->bReady);
        Guest->ServerReady(State.PlanRevision,Guest->Kit,false);
        ensureAlways(!Guest->bReady && !State.ReadyCount);
        UE_LOG(LogTemp,Display,TEXT("Garage vote verified old plan, changed route, changed kit and duplicate input"));
        Station(this,VanDesk,4,1);
        ensureAlways(GetWorld()->NextURL.IsEmpty());
        GetPawn()->SetActorLocation(FVector(-620,-225,92));
        Voter=Guest;
        Guest->GetPawn()->SetActorLocation(VanDesk);
        Guest->ClientSetLocation(VanDesk,FRotator::ZeroRotator);
        return;
    }
    if (GetNetMode()!=NM_Standalone) return;
    static int Step=0;
    auto* Op=CastChecked<ACoopOperator>(GetPawn());
    auto Modifier=[&](FKey Key,bool Held)
    {
        FInputKeyEventArgs Event;
        Event.Key=Key;
        Event.Event=Held?IE_Pressed:IE_Released;
        InputKey(Event);
    };
    auto Press=[&](FKey Key)
    {
        FInputKeyEventArgs Event;
        Event.Key=Key;
        Event.Event=IE_Pressed;
        ensureAlways(InputKey(Event));
        Event.Event=IE_Released;
        InputKey(Event);
    };
    auto Shot=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Name,true,false); };
    if (!GetWorld()->NextURL.IsEmpty()) return;
    ++Step;
    if (State.IsGarage())
    {
        if (Step==26)
            Shot(TEXT("GarageRoom.png"));
        if (Step==29)
        {
            FInputKeyEventArgs Key;
            Key.Event=IE_Pressed;
            Key.Key=EKeys::L;
            bLocalProfileError=true;
            ensureAlways(!GarageInput(Key) && !HQPanel && !bShowMouseCursor);
            bLocalProfileError=false;
            SetGaragePanel(HQ::LoadoutPanel);
            bBankError=true;
            Key.Key=EKeys::F6;
            ensureAlways(!GarageInput(Key) && !HQPanel && !bShowMouseCursor);
            bBankError=false;
            UE_LOG(LogTemp,Display,TEXT("Garage profile retry input verified"));
        }
        if (Step==38)
        {
            Op->SetActorLocation(FVector(250,407,92));
            SetControlRotation(FRotator(0,90,0));
            Press(EKeys::E);
            ensureAlways(HQPanel==1 && (Kit&2));
            ensureAlways(bShowMouseCursor);
            GarageHit({220,420},1280,800,true);
            ensureAlways(HQSelection==2 && Kit==3);
            GarageHit({754,567},1280,800,true);
            ensureAlways(Kit==3 && !Balance);
        }
        if (Step==47) Shot(TEXT("GarageWall.png"));
        if (Step==55)
        {
            GarageHit({1140,754},1280,800,true);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            Op->SetActorLocation(FVector(-106,-365,92));
            ensureAlways(HQStation()==0);
            Op->SetActorLocation(FVector(DockGarage::Supplies.X,-390,92));
            SetControlRotation(FRotator(0,-90,0));
            Press(EKeys::E);
            ensureAlways(HQPanel==2 && HQSelection==0);
        }
        if (Step==65) Shot(TEXT("GarageSupply.png"));
        if (Step==72)
        {
            Op->SetActorLocation(FVector(-380,225,92));
            Press(EKeys::RightMouseButton);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            Press(EKeys::E);
            Press(EKeys::Enter);
            ensureAlways(State.Contract==5 && HQ::JobCount()==2);
            Press(EKeys::Down);
            Press(EKeys::R);
            ensureAlways(PlanRoute==1 && State.Contract==5);
            GarageHit({640+DockStationUI::RouteX+20,360+DockStationUI::RouteY+2*DockStationUI::RoutePitch+20},1280,720,true);
            Press(EKeys::Enter);
            ensureAlways(State.Contract==6 && State.BriefRoute==2);
            ServerStation(3,2);
            ensureAlways(State.Contract==6);
        }
        if (Step==75) Shot(TEXT("GaragePlan.png"));
        if (Step==77)
        {
            Press(EKeys::Escape);
            Op->SetActorLocation(FVector(16,-210,92));
            Press(EKeys::E);
            Press(EKeys::Down);
            Press(EKeys::Enter);
            ensureAlways(GetWorld()->NextURL.IsEmpty());
            Press(EKeys::Up);
            Press(EKeys::Enter);
            Press(EKeys::Down);
            ensureAlways(State.ReadyCount==1);
        }
        if (Step==81) Shot(TEXT("GarageVan.png"));
        if (Step==82)
        {
            Press(EKeys::L);
            ensureAlways(HQPanel==HQ::LoadoutPanel && HQSelection==0 && bReady);
            Modifier(EKeys::LeftControl,true);
        }
        if (Step==83)
        {
            Press(EKeys::One);
            Modifier(EKeys::LeftControl,false); // Recall again in the same frame.
            ensureAlways(Presets[0]==3 && bReady);
            Press(EKeys::Enter);
            ensureAlways(Kit==1 && Stock==3 && !bReady && State.ReadyCount==0 && Op->GearMask()==1);
            ServerGear(EDockGearAction::SavePreset,1);
            Press(EKeys::One);
            ensureAlways(Kit==3 && Presets[1]==1);
            Press(EKeys::BackSpace);
            ensureAlways(Kit==1);
            GarageHit({754,567},1280,800,true);
            ensureAlways(Kit==3);
            Press(EKeys::Two);
            ensureAlways(Kit==1);
            Press(EKeys::One);
            ServerGear(EDockGearAction::Equip,2);
            ServerGear(EDockGearAction::SavePreset,2);
            ServerGear(EDockGearAction::Stash,0);
            ensureAlways(Kit==3 && !Balance && Stock==3);

            // Disposable profile. Buy into the stash, then try a duplicate order.
            auto* Account=UDockBank::LoadExisting(AccountSlot);
            if (!ensureAlways(Account)) return;
            Account->Cash=1200;
            if (!ensureAlways(Account->SaveTo(AccountSlot))) return;
            ServerGear(EDockGearAction::BuyEquip,8);
            ensureAlways(Stock==3); // Not at supplies.
            Op->SetActorLocation(FVector(DockGarage::Supplies.X,-390,92));
            SetGaragePanel(2);
            HQSelection=5;
            Modifier(EKeys::RightShift,true);
        }
        if (Step==84)
        {
            Press(EKeys::Enter);
            Modifier(EKeys::RightShift,false);
            ServerGear(EDockGearAction::BuyStash,8);
            ensureAlways(Kit==3 && Balance==600 && Stock==(3|HQ::PickKit));
            SetGaragePanel(HQ::LoadoutPanel);
            Press(EKeys::Up);
            Press(EKeys::Enter);
            ensureAlways(Kit==(3|HQ::PickKit));
            ServerGear(EDockGearAction::SavePreset,1);
            const auto* Saved=UDockBank::LoadExisting(AccountSlot);
            ensureAlways(Saved && Saved->Kit==Kit && Saved->Stock==Stock && Saved->Cash==600 &&
                Saved->Presets[0]==3 && Saved->Presets[1]==Kit);
            HQNote.Reset();
        }
        if (Step==85)
        {
            // Use the same row and drop coordinates as the loadout view.
            using namespace DockStationUI;
            const FVector2D RowPoint(640+ListX+20,360+ListY+7*RowPitch(HQ::LoadoutPanel)+12);
            const FVector2D Bring(DropX+DropW*.5f,DropY+DropH*.5f);
            const FVector2D Leave=Bring+FVector2D(DropPitch,0);
            ensureAlways(DropTarget({DropX+DropW+1,Bring.Y})==INDEX_NONE);
            GarageHit(RowPoint,1280,720,true);
            if (!ensureAlways(GearDrag==8)) return;
            ReleaseGear(*this,Leave);
            if (!ensureAlways(Kit==3 && GearDrag==INDEX_NONE)) return;
            GarageHit(RowPoint,1280,720,true);
            ReleaseGear(*this,Bring);
            if (!ensureAlways(Kit==(3|HQ::PickKit) && GearDrag==INDEX_NONE && Balance==600)) return;
            HQNote.Reset();
            UE_LOG(LogTemp,Display,TEXT("Garage loadout drop targets verified"));
        }
        if (Step==86) Shot(TEXT("GarageLoadout.png"));
        if (Step==87)
        {
            HQ::FLoadout Test;
            FString Feedback;
            Test.Cash=7200;
            Test.Kit=Test.Stock=3;
            ensureAlways(Test.Change(EDockGearAction::BuyEquip,2,1,Feedback) && Test.Kit==5 && Test.Stock==7);
            ensureAlways(Test.Change(EDockGearAction::SavePreset,0,0,Feedback));
            Test.Stock=Test.Kit=3; // Simulate loss of the 7.62 on deployment.
            ensureAlways(!Test.Change(EDockGearAction::ApplyPreset,0,0,Feedback) && Test.Kit==3 && !Test.Cash);
            ensureAlways(!Test.Change(EDockGearAction::RestockPreset,0,1,Feedback) && Test.Stock==3);
            Test.Cash=7200;
            ensureAlways(!Test.Change(EDockGearAction::RestockPreset,0,0,Feedback) && Test.Cash==7200);
            ensureAlways(Test.Change(EDockGearAction::RestockPreset,0,2,Feedback) && Test.Kit==5 && Test.Stock==7 && !Test.Cash);
            // NS-13. Exercise thresholds, cap and matched transactions at each tier.
            constexpr int Rates[]={0,10,10,20,20,30,30};
            constexpr int Goals[]={1,3,3,5,5,0,0};
            constexpr int Prices[]={0,4500,7200,900,3800,1250,5000,2600,600};
            static_assert(UE_ARRAY_COUNT(Prices)==HQ::ItemCount);
            for (int Wins=0;Wins<=6;++Wins)
            {
                ensureAlways(HQ::Discount(Wins)==Rates[Wins] && HQ::NextTier(Wins)==Goals[Wins]);
                for (int I=0;I<HQ::ItemCount;++I)
                {
                    const int Cost=(I==1 || I==2 || I==4)?Prices[I]*(100-Rates[Wins])/100:Prices[I];
                    ensureAlways(HQ::Price(I,Wins)==Cost && HQ::Value(HQ::ItemBit(I))==Prices[I]);
                    if (!I) continue;
                    HQ::FLoadout Buyer;
                    Buyer.Extractions=Wins;
                    Buyer.Cash=Cost-1;
                    const int Shop=I<=2?1:2;
                    ensureAlways(!Buyer.Change(EDockGearAction::BuyEquip,I,Shop,Feedback) &&
                        Buyer.Stock==1 && Buyer.Kit==1 && Buyer.Cash==Cost-1);
                    Buyer.Cash=Cost;
                    ensureAlways(Buyer.Change(EDockGearAction::BuyEquip,I,Shop,Feedback) &&
                        Buyer.Stock==(1|HQ::ItemBit(I)) && Buyer.Kit==Buyer.Stock && !Buyer.Cash);
                    Buyer.Cash=Cost;
                    ensureAlways(!Buyer.Change(EDockGearAction::BuyStash,I,Shop,Feedback) && Buyer.Cash==Cost);
                }
                // Own the carbine already. Acquire only missing armor and a full-price pick.
                HQ::FLoadout Refill;
                Refill.Extractions=Wins;
                Refill.Stock=3;
                const int Desired=3|16|HQ::PickKit;
                Refill.Presets[0]=Desired;
                const int Due=3800*(100-Rates[Wins])/100+600;
                ensureAlways(HQ::RestockCost(Desired&~Refill.Stock,Wins)==Due);
                Refill.Cash=Due-1;
                ensureAlways(!Refill.Change(EDockGearAction::RestockPreset,0,2,Feedback) &&
                    Refill.Cash==Due-1 && Refill.Stock==3 && Refill.Kit==1 && Refill.Presets[0]==Desired);
                Refill.Cash=Due;
                ensureAlways(Refill.Change(EDockGearAction::RestockPreset,0,2,Feedback) &&
                    Refill.Stock==Desired && Refill.Kit==Desired && !Refill.Cash);
            }

            // The disposable account owns the discount. A stash purchase must
            // survive a disk reload without changing either saved loadout.
            auto* SupplierBank=UDockBank::LoadExisting(AccountSlot);
            if (!ensureAlways(SupplierBank && !SupplierBank->Extractions && !Extractions)) return;
            SupplierBank->Extractions=3;
            SupplierBank->Cash=3640;
            if (!ensureAlways(SupplierBank->SaveTo(AccountSlot))) return;
            Extractions=3;
            Balance=3640;
            const int PriorKit=Kit;
            const int PriorStock=Stock;
            ServerGear(EDockGearAction::BuyStash,4);
            ensureAlways(Balance==600 && Stock==(PriorStock|16) && Kit==PriorKit);
            const auto* Reloaded=UDockBank::LoadExisting(AccountSlot);
            ensureAlways(Reloaded && Reloaded->Extractions==3 && Reloaded->Cash==600 &&
                Reloaded->Stock==Stock && Reloaded->Kit==PriorKit && Reloaded->Presets[0]==3 &&
                Reloaded->Presets[1]==PriorKit);
            UE_LOG(LogTemp,Display,TEXT("Garage supplier verified armor=3040 tiers=3 cash=600"));
            auto* Garage=CastChecked<ADockGarageState>(&State);
            ensureAlways(!Garage->NearbyStation(DockGarage::Armory+FVector(0,0,350)));
            // Stand in for a designer-placed marker without editing either map.
            Op->Tags.Add(TEXT("Garage.Planning"));
            Garage->ResolveStations();
            ensureAlways(HQStation()==3 && !Garage->NearbyStation(DockGarage::Armory));
            Op->Tags.Remove(TEXT("Garage.Planning"));
            Garage->ResolveStations();
            ensureAlways(HQStation()==2);
            Press(EKeys::L);
            Op->SetActorLocation(FVector(16,-210,92));
            Press(EKeys::E);
            Press(EKeys::Enter);
            ensureAlways(bReady && State.ReadyCount==1);
            UE_LOG(LogTemp,Display,TEXT("Garage loadout verified presets=2 cash=600"));
        }
        if (Step==90)
        {
            Press(EKeys::Escape);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            UE_LOG(LogTemp,Display,TEXT("Garage dispatch verified tutorial=5 night=6 ready=1"));
        }
    }
}
