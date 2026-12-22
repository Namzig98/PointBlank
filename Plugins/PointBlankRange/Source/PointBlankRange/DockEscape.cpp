#include "Dock04.h"
#include "Dock04Layout.h"
#include "DockGuard.h"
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
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !State->HasAuthority() || State->Outcome || State->bLeaving ||
        !(State->Progress & ShipmentLoaded) || !Op || Op->Life!=0 || !State->AtVan(*Op)) return;
    const float Now=float(State->GetServerWorldTimeSeconds());
    if (State->Deadline<=Now) return;
    State->Deadline=FMath::Min(State->Deadline,Now+(State->IsTraining()?5.f:DepartureSeconds));
    State->bLeaving=true;
    State->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock departure called seconds=%.2f"),State->Deadline-Now);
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
        if (!Op) continue;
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
    if (Passengers!=Aboard)
    {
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
        if (!PC->bBankError && !bDevSandbox) CrewPaid+=PC->Payout;
        PC->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock exit player=%s result=%d payout=%d"),
            *GetNameSafe(PC),PC->ExitResult,PC->Payout);
    }
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock settlement id=%s outcome=%d passengers=%d crew=%d share=%d"),
        *RaidId.ToString(),Outcome,Passengers,Crew.Num(),Share);
}
