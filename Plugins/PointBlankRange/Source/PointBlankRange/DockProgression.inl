// Trusted LAN identity. Only the host's save owns guest cash and equipment.
void ADock04Controller::RegisterOperator()
{
    bRegistered=true;
    SetGaragePanel(0);
    if (HasAuthority()) { ServerRegister(FGuid()); return; }
    FString Local;
    auto* Bank=ReadBank(Local);
    if (!Bank) { ClientNotice(TEXT("Cannot load operator ID")); return; }
    if (!Bank->OperatorId.IsValid())
    {
        Bank->OperatorId=FGuid::NewGuid();
        if (!UGameplayStatics::SaveGameToSlot(Bank,Local,0))
        { ClientNotice(TEXT("Cannot save operator ID")); return; }
    }
    ServerRegister(Bank->OperatorId);
}

void ADock04Controller::ServerRegister_Implementation(FGuid Id)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !Op || !AccountSlot.IsEmpty() || (!State->IsGarage() && !State->IsExpedition())) return;
    FString Slot;
    auto* Bank=ReadBank(Slot);
    if (!Bank) { ClientNotice(TEXT("Cannot read bank")); return; }
    if (!IsLocalController())
    {
        if (!Id.IsValid()) return;
        Slot+=TEXT("_Guest_")+Id.ToString();
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
            if (It->AccountSlot==Slot) { ClientNotice(TEXT("Operator already connected")); return; }
        Bank=UGameplayStatics::DoesSaveGameExist(Slot,0)?
            Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Slot,0)):NewObject<UDockBank>();
        if (!Bank) { ClientNotice(TEXT("Cannot read guest bank")); return; }
    }
#if !UE_BUILD_SHIPPING
    State->bDevSandbox=State->IsNightShift() && IsLocalController() && GetNetMode()==NM_Standalone &&
        Slot.StartsWith(TEXT("PB_Dock04_NS01_Dev_")) && FParse::Param(FCommandLine::Get(),TEXT("NightPreview")) &&
        FParse::Param(FCommandLine::Get(),TEXT("NightDev"));
    if (State->bDevSandbox) Bank=NewObject<UDockBank>();
#endif
    // The legacy C4 flag is shared with direct Compound play.
    Stock=(Bank->Stock&HQ::PersonalMask)|1|(Bank->bStoredCharge?256:0);
    Kit=(Bank->Kit&Stock)|1;
    Balance=Bank->Cash;
    if (State->IsExpedition())
    {
        auto& Manifest=GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound;
        const int32* Expected=Manifest.Find(Slot);
        if (!Expected || *Expected!=Kit || State->Outcome)
        {
            ClientReturnToMainMenuWithTextReason(FText::FromString(TEXT("Join the crew in the garage")));
            return;
        }
        if (State->IsTraining())
        {
            // A first-time operator has no save yet. Training skips the normal
            // equipment debit, so establish the receipt journal before launch.
            if (!UGameplayStatics::DoesSaveGameExist(Slot,0) && !UGameplayStatics::SaveGameToSlot(Bank,Slot,0))
            { bBankError=true; ClientPackNotice(TEXT("Training save failed")); return; }
            Manifest.Remove(Slot);
            Kit=3|(Kit&HQ::PickKit);
            Op->IssueGear(Kit|8);
            AccountSlot=Slot;
            ForceNetUpdate();
            return;
        }
        Bank->Stock=(Stock&~Kit&HQ::PersonalMask)|1;
        Bank->Kit=1;
        if (Kit&256) Bank->bStoredCharge=false;
        if (!State->bDevSandbox && !UGameplayStatics::SaveGameToSlot(Bank,Slot,0))
        { bBankError=true; ClientPackNotice(TEXT("Deployment save failed")); return; }
        Manifest.Remove(Slot);
        if (Kit&256) State->bHasCharge=true;
#if !UE_BUILD_SHIPPING
        // The disposable standalone preview lets a tester choose either tool.
        // Garage deployments still require an issued, purchased pick.
        if (State->IsNightShift() && GetNetMode()==NM_Standalone && Slot.StartsWith(TEXT("PB_Dock04_NS01_")) &&
            FParse::Param(FCommandLine::Get(),TEXT("NightPreview"))) Kit|=HQ::PickKit;
#endif
        Op->IssueGear(Kit);
        Kit&=~8; // Spare ammunition has been issued.
    }
    else Op->IssueGear(Kit);
    AccountSlot=Slot;
    UE_LOG(LogTemp,Display,TEXT("Garage registered raid=%d kit=%d cash=%lld"),State->IsExpedition(),Kit,Balance);
    ForceNetUpdate();
}

void ADock04Controller::ServerStation_Implementation(int32 Station,int32 Row)
{
    auto* State=GetWorld()->GetGameState<ADockGarageState>();
    if (!State || Station<1 || Station>4 || Station!=HQStation() || Row<0 ||
        Row>=(Station==1?3:Station==2?HQ::SupplyRows:Station==3?HQ::JobCount():2) || !GetWorld()->NextURL.IsEmpty()) return;
    if (AccountSlot.IsEmpty()) { ClientNotice(TEXT("Operator profile unavailable")); return; }
    if (Station<=2)
    {
        const int I=Station==1?Row:Row+3;
        if (!I || (I==8 && !IsLocalController())) return;
        const int Bit=1<<I;
        auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(AccountSlot,0));
        if (!Bank && !UGameplayStatics::DoesSaveGameExist(AccountSlot,0)) Bank=NewObject<UDockBank>();
        if (!Bank) { ClientNotice(TEXT("Bank unavailable")); return; }
        const int Cost=(Stock&Bit)?0:HQ::Items[I].Price;
        if (Cost>Bank->Cash) { ClientNotice(TEXT("Insufficient funds")); return; }
        Bank->Cash-=Cost;
        Bank->Stock=(Stock|Bit)&HQ::PersonalMask;
        Bank->bStoredCharge=((Stock|Bit)&256)!=0;
        Bank->Kit=Kit^Bit;
        if (I<=2 && (Bank->Kit&Bit)) Bank->Kit&=~(6^Bit);
        if (!UGameplayStatics::SaveGameToSlot(Bank,AccountSlot,0))
        { ClientNotice(TEXT("Save failed. Purchase cancelled.")); return; }
        Stock|=Bit;
        Balance=Bank->Cash;
        Kit=Bank->Kit;
        CastChecked<ACoopOperator>(GetPawn())->IssueGear(Kit);
        bReady=false;
        ClientNotice(Cost?TEXT("Purchased and equipped"):(Kit&Bit)?TEXT("Equipped"):TEXT("Returned to stash"));
    }
    else if (Station==3)
    {
        if (!IsLocalController()) return;
        State->Contract=HQ::JobId(Row);
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It) It->bReady=false;
        ClientNotice(FString(HQ::Jobs[State->Contract-1].Name)+TEXT(" selected"));
    }
    else
    {
        if (!State->Contract) { ClientNotice(TEXT("Select a contract first")); return; }
        if (!Row)
        {
            bReady=!bReady;
            ClientNotice(bReady?TEXT("Ready for departure"):TEXT("Ready status cancelled"));
        }
        else if (IsLocalController())
        {
            TMap<FString,int32> Crew;
            for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
            {
                if (!It->bReady || It->AccountSlot.IsEmpty())
                { ClientNotice(TEXT("Waiting for the crew")); return; }
                Crew.Add(It->AccountSlot,It->Kit);
            }
            if (Crew.Num()!=State->PlayerArray.Num()) return;
            GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound=MoveTemp(Crew);
            GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Expedition"))+
                HQ::Jobs[State->Contract-1].Options+(GetNetMode()==NM_ListenServer?TEXT("?listen"):TEXT("")),true);
        }
    }
    State->RefreshCrew();
    ForceNetUpdate();
}

void ADock04Controller::ServerHeal_Implementation()
{
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !State->IsExpedition() || State->Outcome || !Op || Op->Life || !(Kit&32) || Health>=100) return;
    Kit&=~32;
    Health=FMath::Min(100,Health+50);
    ClientPackNotice(TEXT("Trauma kit used"));
    ForceNetUpdate();
}

void ADock04Controller::SettleRaid(ADock04State& State)
{
    if (State.bDevSandbox) return;
    if (AccountSlot.IsEmpty() || !State.RaidId.IsValid()) return;
    auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(AccountSlot,0));
    if (!Bank) { bBankError=true; return; }
    if (Bank->Receipts.Contains(State.RaidId)) return;
    if (State.IsTraining())
    {
        Payout=ExitResult==1 && !Bank->bTrained?ADock04State::TrainingAward:0;
        if (Payout) Bank->bTrained=true;
    }
    else if (ExitResult==1)
    {
        Bank->Kit=Kit&(HQ::PersonalMask|(State.bHasCharge?256:0));
        Bank->Stock|=Bank->Kit&HQ::PersonalMask;
        if (Bank->Kit&256) Bank->bStoredCharge=true;
    }
    Bank->Cash+=Payout;
    Bank->Receipts.Add(State.RaidId);
    bBankError=!UGameplayStatics::SaveGameToSlot(Bank,AccountSlot,0);
    if (!bBankError) Balance=Bank->Cash;
}
