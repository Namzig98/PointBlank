#include "Dock04.h"
#include "DockBank.h"
#include "DockMarket.h"
#include "DockContracts.h"
#include "DockMissionRules.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

void ADock04Controller::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADock04Controller,Balance);
    DOREPLIFETIME(ADock04Controller,Kit);
    DOREPLIFETIME(ADock04Controller,DialBox);
    DOREPLIFETIME(ADock04Controller,DialStart);
    DOREPLIFETIME(ADock04Controller,WatchedSince);
    DOREPLIFETIME(ADock04Controller,Stock);
    DOREPLIFETIME(ADock04Controller,Presets);
    DOREPLIFETIME(ADock04Controller,bReady);
    DOREPLIFETIME(ADock04Controller,bBankError);
    DOREPLIFETIME(ADock04Controller,Health);
    DOREPLIFETIME_CONDITION(ADock04Controller,Exposure,COND_OwnerOnly);
    DOREPLIFETIME(ADock04Controller,PlateHitsLeft);
    DOREPLIFETIME(ADock04Controller,HealEnd);

    DOREPLIFETIME(ADock04Controller,ExitResult);
    DOREPLIFETIME(ADock04Controller,Payout);
    DOREPLIFETIME(ADock04Controller,LostKit);
    DOREPLIFETIME(ADock04Controller,SpentKit);
    DOREPLIFETIME(ADock04Controller,LostLoot);
    DOREPLIFETIME(ADock04Controller,BestRaidCut);
    DOREPLIFETIME(ADock04Controller,LastRaidNet);
    DOREPLIFETIME(ADock04Controller,SettledRuns);
    DOREPLIFETIME_CONDITION(ADock04Controller,Extractions,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ADock04Controller,OrderBonus,COND_OwnerOnly);
    DOREPLIFETIME(ADock04Controller,StyleBonus);
    DOREPLIFETIME(ADock04Controller,bNewBest);
}

// Trusted LAN identity. Only the host's save owns guest cash and equipment.
void ADock04Controller::RegisterOperator()
{
    bRegistered=true;
    SetGaragePanel(0);
    if (HasAuthority()) { ServerRegister(FGuid()); return; }
    FString Local;
    auto* Bank=UDockBank::OpenLocal(Local);
    if (!Bank) { ClientNotice(TEXT("Cannot load operator ID")); return; }
    if (!Bank->OperatorId.IsValid())
    {
        Bank->OperatorId=FGuid::NewGuid();
        if (!Bank->SaveTo(Local))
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
    auto* Bank=UDockBank::OpenLocal(Slot);
    if (!Bank) { ClientNotice(TEXT("Cannot read bank")); return; }
    if (!IsLocalController())
    {
        if (!Id.IsValid()) return;
        Slot+=TEXT("_Guest_")+Id.ToString();
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
            if (It->AccountSlot==Slot) { ClientNotice(TEXT("Operator already connected")); return; }
        Bank=UDockBank::OpenOrCreate(Slot);
        if (!Bank) { ClientNotice(TEXT("Cannot read guest bank")); return; }
    }
#if !UE_BUILD_SHIPPING
    const auto Preview=DockPreviewRules(*State,Slot,IsLocalController());
    State->bDevSandbox=Preview.bDisposable;
    if (State->bDevSandbox) Bank=NewObject<UDockBank>();
#endif
    Stock=(Bank->Stock&HQ::PersonalMask)|1;
    Kit=HQ::NormalizeKit(Bank->Kit,Stock);
    for (int I=0;I<HQ::PresetCount;++I) Presets[I]=Bank->Presets[I];
    Balance=Bank->Cash;
    BestRaidCut=Bank->BestRaidCut;
    LastRaidNet=Bank->LastRaidNet;
    SettledRuns=Bank->SettledRuns;
    Extractions=Bank->Extractions;
    if (State->IsExpedition())
    {
        auto& Manifest=GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound;
        const int32* Expected=Manifest.Find(Slot);
        if (!Expected || *Expected!=Kit || State->Outcome)
        {
            ClientReturnToMainMenuWithTextReason(FText::FromString(TEXT("Join the crew in the garage")));
            return;
        }
        // A recovered vest is serviceable again on the next deployment.
        PlateHitsLeft=4;
        const auto Terms=DockContractTerms(*State);
        if (Terms.LoanerGear)
        {
            // A first-time operator has no save yet. Loaner gear skips the normal
            // equipment debit, so establish the receipt journal before launch.
            if (!Bank->EnsureSaved(Slot))
            { bBankError=true; ClientPackNotice(TEXT("Deployment save failed")); return; }
            Manifest.Remove(Slot);
            IssuedPersonalKit=Kit&Terms.AllowedExtras;
            Kit=Terms.LoanerGear|IssuedPersonalKit;
            Op->IssueGear(Kit);
            Kit&=~8;
            AccountSlot=Slot;
            ForceNetUpdate();
            return;
        }
        Bank->Stock=(Stock&~Kit&HQ::PersonalMask)|1;
        Bank->Kit=1;
        if (!State->bDevSandbox && !Bank->SaveTo(Slot))
        { bBankError=true; ClientPackNotice(TEXT("Deployment save failed")); return; }
        Manifest.Remove(Slot);
        IssuedPersonalKit=Kit&HQ::PersonalMask&~1;
#if !UE_BUILD_SHIPPING
        Kit|=Preview.ExtraGear;
#endif
        Op->IssueGear(Kit);
        Kit&=~8; // Spare ammunition has been issued.
    }
    else Op->IssueGear(Kit);
    AccountSlot=Slot;
    UE_LOG(LogTemp,Display,TEXT("Garage registered raid=%d kit=%d cash=%lld"),State->IsExpedition(),Kit,Balance);
    ForceNetUpdate();
}

void ADock04Controller::ServerGear_Implementation(EDockGearAction Action,int32 Index)
{
    auto* Garage=GetWorld()->GetGameState<ADockGarageState>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!Garage || !Op || !GetWorld()->NextURL.IsEmpty() || AccountSlot.IsEmpty()) return;
    auto* Bank=UDockBank::OpenOrCreate(AccountSlot);
    if (!Bank) { ClientNotice(TEXT("Bank unavailable")); return; }
    HQ::FLoadout Next;
    Next.Cash=Bank->Cash;
    Next.Extractions=Bank->Extractions;
    Next.Stock=(Bank->Stock&HQ::PersonalMask)|1;
    Next.Kit=HQ::NormalizeKit(Bank->Kit,Next.Stock);
    for (int I=0;I<HQ::PresetCount;++I) Next.Presets[I]=Bank->Presets[I];
    FString Message;
    if (!Next.Change(Action,Index,HQStation(),Message)) { ClientNotice(Message); return; }
    Bank->Cash=Next.Cash;
    Bank->Stock=Next.Stock;
    Bank->Kit=Next.Kit;
    for (int I=0;I<HQ::PresetCount;++I) Bank->Presets[I]=Next.Presets[I];
    if (!Bank->SaveTo(AccountSlot)) { ClientNotice(TEXT("Save failed. No changes made.")); return; }

    Balance=Next.Cash;
    Stock=Next.Stock;
    for (int I=0;I<HQ::PresetCount;++I) Presets[I]=Next.Presets[I];
    if (Kit!=Next.Kit)
    {
        Kit=Next.Kit;
        Op->IssueGear(Kit);
        bReady=false;
        Garage->RefreshCrew();
    }
    ForceNetUpdate();
    ClientNotice(Message);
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
        if (!I) return;
        const int Bit=HQ::ItemBit(I);
        ServerGear(!(Stock&Bit)?EDockGearAction::BuyEquip:(Kit&Bit)?EDockGearAction::Stash:EDockGearAction::Equip,I);
        return;
    }
    else if (Station==3)
    {
        if (!IsLocalController()) return;
        State->Contract=HQ::JobId(Row);
        State->BriefRoute=State->Contract==6?FMath::Clamp(PlanRoute,0,2):0;
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It) It->bReady=false;
        ClientNotice(FString(HQ::Job(State->Contract).Name)+TEXT(" selected"));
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
                HQ::Job(State->Contract).Options+(GetNetMode()==NM_ListenServer?TEXT("?listen"):TEXT("")),true);
        }
    }
    State->RefreshCrew();
    ForceNetUpdate();
}

void ADock04Controller::ServerHeal_Implementation()
{
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !State->IsExpedition() || State->Outcome || !Op || Op->Life ||
        !(Kit&32) || Health<=0 || Health>=100 || HealEnd>0 ||
        (State->Deadline>0 && State->GetServerWorldTimeSeconds()>=State->Deadline)) return;
    HealStartShots=Op->Shots;
    HealEnd=State->GetServerWorldTimeSeconds()+2.;
    ForceNetUpdate();
}

void ADock04Controller::CancelHeal()
{
    if (!HasAuthority() || HealEnd<=0) return;
    HealEnd=0;
    ForceNetUpdate();
}

void ADock04Controller::TickHeal(const ADock04State& State)
{
    if (!HasAuthority() || HealEnd<=0) return;
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    // A real shot interrupts treatment. Dry clicks and near misses do not.
    if (State.Outcome || (State.Deadline>0 && State.GetServerWorldTimeSeconds()>=State.Deadline) ||
        !Op || Op->Life || Op->Shots!=HealStartShots ||
        !(Kit&32) || Health<=0 || Health>=100)
    {
        CancelHeal();
        return;
    }
    if (State.GetServerWorldTimeSeconds()<HealEnd) return;
    HealEnd=0;
    Kit&=~32;
    Health=FMath::Min(100,Health+50);
    ClientPackNotice(TEXT("Trauma kit used"));
    ForceNetUpdate();
}

bool ADock04Controller::ConsumePick()
{
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!HasAuthority() || !State || !(Kit&HQ::PickKit)) return false;
    // Only personally owned extras on loaner runs still need a stash debit.
    if (DockContractTerms(*State).AllowedExtras&HQ::PickKit)
    {
        auto* Bank=UDockBank::LoadExisting(AccountSlot);
        if (!Bank || !(Bank->Stock&Bank->Kit&HQ::PickKit))
        {
            ClientPackNotice(TEXT("Cannot verify pick. Use the drill."));
            return false;
        }
        Bank->Stock&=~HQ::PickKit;
        Bank->Kit&=~HQ::PickKit;
        if (!Bank->SaveTo(AccountSlot))
        {
            ClientPackNotice(TEXT("Save failed. Pick retained. Try again."));
            return false;
        }
    }
    Kit&=~HQ::PickKit;
    Stock&=~HQ::PickKit;
    return true;
}

void ADock04Controller::SettleRaid(ADock04State& State)
{
    if (State.bDevSandbox) return;
    if (AccountSlot.IsEmpty() || !State.RaidId.IsValid()) return;
    auto* Bank=UDockBank::LoadExisting(AccountSlot);
    if (!Bank) { bBankError=true; return; }
    if (Bank->Receipts.Contains(State.RaidId)) return;
    const auto Terms=DockContractTerms(State);
    if (Terms.FirstClearAward)
    {
        Payout=ExitResult==1 && !Bank->bTrained?Terms.FirstClearAward:0;
        if (Payout) Bank->bTrained=true;
    }
    if (!Terms.LoanerGear && ExitResult==1)
    {
        Bank->Kit=Kit&HQ::PersonalMask;
        Bank->Stock|=Bank->Kit&HQ::PersonalMask;
    }
    const bool bRecord=Terms.bTrackResults && Payout>Bank->BestRaidCut;
    if (Terms.bTrackResults)
    {
        if (bRecord) Bank->BestRaidCut=Payout;
        Bank->LastRaidNet=Payout-HQ::Value(SpentKit|LostKit);
        ++Bank->SettledRuns;
        if (ExitResult==1) ++Bank->Extractions;
    }
    Bank->Cash+=Payout;
    Bank->Receipts.Add(State.RaidId);
    bBankError=!Bank->SaveTo(AccountSlot);
    if (bBankError) return;
    Balance=Bank->Cash;
    BestRaidCut=Bank->BestRaidCut;
    LastRaidNet=Bank->LastRaidNet;
    SettledRuns=Bank->SettledRuns;
    Extractions=Bank->Extractions;
    bNewBest=bRecord;
}
