#include "Dock04.h"
#include "DockBank.h"
#include "DockMarket.h"
#include "DockMissionRules.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"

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
        const auto Terms=DockContractTerms(*State);
        if (Terms.LoanerGear)
        {
            // A first-time operator has no save yet. Loaner gear skips the normal
            // equipment debit, so establish the receipt journal before launch.
            if (!Bank->EnsureSaved(Slot))
            { bBankError=true; ClientPackNotice(TEXT("Deployment save failed")); return; }
            Manifest.Remove(Slot);
            Kit=Terms.LoanerGear|(Kit&Terms.AllowedExtras);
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
        auto* Bank=UDockBank::OpenOrCreate(AccountSlot);
        if (!Bank) { ClientNotice(TEXT("Bank unavailable")); return; }
        const int Cost=(Stock&Bit)?0:HQ::Items[I].Price;
        if (Cost>Bank->Cash) { ClientNotice(TEXT("Insufficient funds")); return; }
        Bank->Cash-=Cost;
        Bank->Stock=(Stock|Bit)&HQ::PersonalMask;
        Bank->Kit=Kit^Bit;
        if (I<=2 && (Bank->Kit&Bit)) Bank->Kit&=~(6^Bit);
        if (!Bank->SaveTo(AccountSlot))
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
    if (!State || !State->IsExpedition() || State->Outcome || !Op || Op->Life || !(Kit&32) || Health>=100) return;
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
    Bank->Cash+=Payout;
    Bank->Receipts.Add(State.RaidId);
    bBankError=!Bank->SaveTo(AccountSlot);
    if (!bBankError) Balance=Bank->Cash;
}
