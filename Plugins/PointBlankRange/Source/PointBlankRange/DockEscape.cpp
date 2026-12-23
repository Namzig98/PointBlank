#include "Dock04.h"
#include "Dock04Layout.h"
#include "DockBank.h"
#include "DockGuard.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
constexpr uint8 ShipmentLoaded=8;
constexpr float DepartureSeconds=15.f;

// A single premium per passenger. Cargo and the death share stay independent.
constexpr int32 NightPremium(bool NightWin,bool Boarded,bool Alarmed,int32 Extras)
{
    return NightWin && Boarded && (!Alarmed || Extras>=3000) ? 600 : 0;
}
static_assert(NightPremium(true,true,false,3000)==600 && NightPremium(true,true,true,2999)==0);
static_assert(!NightPremium(true,false,false,4200) && !NightPremium(false,true,false,4200));
}

void ADock04Mode::PreLogin(const FString& Options,const FString& Address,
    const FUniqueNetIdRepl& UniqueId,FString& Error)
{
    Super::PreLogin(Options,Address,UniqueId,Error);
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!Error.IsEmpty() || !State) return;
    // A new crew member spawns inside the pickup zone. Close admission before payout.
    if ((State->Progress & ShipmentLoaded) || State->bLeaving || State->Outcome ||
        (State->Deadline>0 && State->GetServerWorldTimeSeconds()>=State->Deadline))
        Error=TEXT("The crew is extracting");
    // Travel creates a fresh connection for each outbound operator. Once all
    // seats have registered, a disconnect must not open the raid to a new pawn.
    else if (!GetWorld()->NextURL.IsEmpty() || (State->IsExpedition() &&
        GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.IsEmpty()))
        Error=TEXT("Join the crew in the garage");
}

bool ADock04State::AtVan(const ACoopOperator& Op) const
{
    // Open rear loading lane, between the two amber stripes. Exclude the roof.
    const FVector P=Op.GetActorLocation()-(IsNightShift()?FruitCo::VanLoading:Dock04::VanRear);
    const double Along=IsNightShift()?-P.X:P.X;
    return Along>=0 && Along<=500 && FMath::Abs(P.Y)<=250 && P.Z>=0 && P.Z<=200;
}

void ADock04Controller::ServerDepart_Implementation()
{
    if (!CanPlay()) return;
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !State->HasAuthority() || State->Outcome || State->bLeaving || AccountSlot.IsEmpty() ||
        !(State->Progress & ShipmentLoaded) || !Op || Op->Life!=0 || !State->AtVan(*Op)) return;
    const float Now=float(State->GetServerWorldTimeSeconds());
    if (State->Deadline<=Now) return;
    State->Deadline=FMath::Min(State->Deadline,Now+(State->IsTraining()?5.f:DepartureSeconds));
    State->bLeaving=true;
    State->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock departure called seconds=%.2f"),State->Deadline-Now);
}

void ADock04Controller::ReturnToGarage(bool AllowUnsaved)
{
    const auto* World=GetWorld();
    auto* State=World->GetGameState<ADock04State>();
    if (!HasAuthority() || !IsLocalController() || !State || !State->Outcome || !World->NextURL.IsEmpty()) return;
    if (State->bSettlementPending)
    {
        State->RetrySettlements();
        if (State->bSettlementPending && !AllowUnsaved) return;
    }
    auto& Returning=GetGameInstance()->GetSubsystem<UDockManifest>()->Returning;
    Returning.Reset();
    for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        if (!It->AccountSlot.IsEmpty()) Returning.Add(It->AccountSlot);
    GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"))+
        (GetNetMode()==NM_ListenServer?TEXT("?listen"):TEXT("")),true);
}

void ADock04State::RetrySettlements()
{
    if (!HasAuthority() || !Outcome || !bSettlementPending || bDevSandbox) return;
    RetryPaymentsAt=0;
    for (auto It=PendingSettlements.CreateIterator();It;++It)
    {
        ADock04Controller* Recipient=nullptr;
        for (TActorIterator<ADock04Controller> PC(GetWorld());PC;++PC)
            if (PC->AccountSlot==It.Key()) { Recipient=*PC; break; }
        if (!It.Value().Write(*this,It.Key(),Recipient)) continue;
        CrewPaid+=It.Value().Payout;
        It.RemoveCurrent();
        if (Recipient) Recipient->ForceNetUpdate();
    }
    bSettlementPending=!PendingSettlements.IsEmpty();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("VS02 retried receipts pending=%d paid=%d"),bSettlementPending,CrewPaid);
}

void ADock04State::TickEscape()
{
    if (!HasAuthority() || Outcome) return;
    const float Now=float(GetServerWorldTimeSeconds());
    TArray<ADock04Controller*,TInlineAllocator<4>> Crew;
    int32 Aboard=0;
    int32 Alive=0;
    for (auto It=GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        auto* PC=Cast<ADock04Controller>(It->Get());
        auto* Op=PC ? Cast<ACoopOperator>(PC->GetPawn()) : nullptr;
        // Possession can precede profile validation after travel. An unregistered
        // pawn at the spawn must never count as a passenger or dilute a payout.
        if (!Op || PC->AccountSlot.IsEmpty()) continue;
        Crew.Add(PC);
        if (Op->Life==0)
        {
            ++Alive;
            if (AtVan(*Op)) ++Aboard;
        }
    }
    if (Crew.IsEmpty()) return;
    if (!RaidId.IsValid())
    {
        RaidId=FGuid::NewGuid();
        RaidStartedAt=Now;
        Deadline=Now+(IsTraining()?300.f:NightSeconds);
        UE_LOG(LogTemp,Display,TEXT("NS12 raid clock seconds=%.0f training=%d"),Deadline-Now,IsTraining());
        ForceNetUpdate();
    }
    if (Passengers!=Aboard || PayoutCrew!=Crew.Num())
    {
        PayoutCrew=uint8(Crew.Num());
        Passengers=uint8(Aboard);
        ForceNetUpdate();
    }
    if (Alive && Now<Deadline) return;
    Survived=Alive;
    ElapsedSeconds=FMath::Max(0,FMath::FloorToInt(Now-RaidStartedAt));

    // Freeze the result before publishing any operator's share. The penalties
    // are forfeited, never redistributed to players who did make the van.
    Outcome=!Alive ? 2 : Aboard>0 && (Progress & ShipmentLoaded) ? 1 : 3;
    // Departed operators forfeit their payroll. Optional loot keeps the
    // original even split across the crew present at settlement.
    const int32 Extras=Outcome==1 && IsNightShift()?CargoValue()-PayrollValue():0;
    const int32 Share=Outcome!=1?0:IsTraining()?TrainingAward:
        PayrollPerOperator+Extras/Crew.Num();
    if (IsNightShift())
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (It->bDown || It->Dead) ++GuardsDown;
    for (ADock04Controller* PC : Crew)
    {
        const auto* Op=CastChecked<ACoopOperator>(PC->GetPawn());
        const bool Boarded=Op->Life==0 && AtVan(*Op);
        PC->ExitResult=Outcome!=1 ? 4 : Op->Life==2 ? 3 : Boarded ? 1 : 2;
        PC->StyleBonus=NightPremium(IsNightShift() && Outcome==1,Boarded,AlarmSeconds>=0,Extras);
        PC->OrderBonus=PC->ExitResult==1 && OrderFilled()?OrderReward:0;
        PC->Payout=PC->ExitResult==1 ? Share+PC->StyleBonus+PC->OrderBonus : PC->ExitResult==3 ? Share/2 : 0;
        PC->SpentKit=PC->IssuedPersonalKit&~PC->Kit;
        PC->LostKit=(!IsTraining() && PC->ExitResult!=1)?(PC->IssuedPersonalKit&PC->Kit):0;
        PC->LostLoot=AbandonedValue(*Op);
        if (IsExpedition()) PC->SettleRaid(*this);
        if (PC->bBankError) bSettlementPending=true;
        else if (!bDevSandbox) CrewPaid+=PC->Payout;
        PC->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock exit player=%s result=%d payout=%d"),
            *GetNameSafe(PC),PC->ExitResult,PC->Payout);
    }
    if (bSettlementPending) RetryPaymentsAt=GetWorld()->TimeSeconds+1.;
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock settlement id=%s outcome=%d passengers=%d crew=%d share=%d"),
        *RaidId.ToString(),Outcome,Passengers,Crew.Num(),Share);
}
