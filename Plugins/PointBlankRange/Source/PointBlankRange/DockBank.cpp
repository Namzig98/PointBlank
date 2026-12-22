#include "DockBank.h"
#include "Dock04.h"
#include "Engine/World.h"
#include "DockMarket.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

namespace
{
UDockBank* ReadBank(FString& Slot)
{
    FString Profile;
    FParse::Value(FCommandLine::Get(),TEXT("DockProfile="),Profile);
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) && !Profile.StartsWith(TEXT("Test_"))) return nullptr;
    if (Profile.Len()>48) return nullptr;
    for (TCHAR C : Profile)
        if (!FChar::IsAlnum(C) && C!='_') return nullptr;
    Slot=TEXT("PB_Dock04_")+(Profile.IsEmpty()?FString(TEXT("Local")):Profile);
    return UGameplayStatics::DoesSaveGameExist(Slot,0)
        ? Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Slot,0))
        : NewObject<UDockBank>();
}
}

// The host pays from the same local profile that receives their share.
// Clients never supply prices, balances or ownership assertions.
void ADock04Controller::PrepareStock()
{
    if (bStockChecked || !HasAuthority() || !IsLocalController()) return;
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State || State->IsExpedition() || !State->Route) return;
    bStockChecked=true;
    FString Slot;
    auto* Bank=ReadBank(Slot);
    bBankError=!Bank;
    if (!Bank) return;
    Balance=Bank->Cash;
    State->bHasCharge=Bank->bStoredCharge;
    State->ForceNetUpdate();
}

bool ADock04Controller::BuyCharge()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!HasAuthority() || !IsLocalController() || !State || State->IsExpedition() || !State->Route || State->Outcome ||
        State->Deadline<=State->GetServerWorldTimeSeconds() || !Op || Op->Life || !State->AtVan(*Op) ||
        State->bHasCharge || State->bBreached || State->bLeaving || (State->Progress&23)==23) return false;
    FString Slot;
    auto* Bank=ReadBank(Slot);
    if (!Bank || Bank->bStoredCharge || Bank->Cash<State->ChargePrice) return false;
    Bank->Cash-=State->ChargePrice;
    Bank->bStoredCharge=true;
    bBankError=!UGameplayStatics::SaveGameToSlot(Bank,Slot,0);
    if (bBankError) return false;
    Balance=Bank->Cash;
    State->bHasCharge=true;
    State->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("District crew purchase balance=%lld"),Balance);
    return true;
}

bool ADock04State::SpendCharge()
{
    if (!HasAuthority() || !bHasCharge || bBreached || Outcome || GetNetMode()==NM_DedicatedServer) return false;
    FString Slot;
    auto* Bank=ReadBank(Slot);
    if (IsExpedition())
    {
        bHasCharge=false;
        ForceNetUpdate();
        return true;
    }
    if (!Bank || !Bank->bStoredCharge) return false;
    Bank->bStoredCharge=false;
    if (!UGameplayStatics::SaveGameToSlot(Bank,Slot,0)) return false;
    bHasCharge=false;
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("District crew charge spent"));
    return true;
}

void ADock04Controller::PaymentChanged()
{
    if (!IsLocalController() || bBankChecked || !ExitResult) return;
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    // State and owner use different actor channels. PlayerTick retries until both arrive.
    if (!State || State->IsExpedition() || !State->Outcome || !State->RaidId.IsValid()) return;
    if (State->Outcome==1 && (ExitResult==1 || ExitResult==3) && Payout<=0) return;
    bBankChecked=true;
    FString Slot;
    auto* Bank=ReadBank(Slot);
    // Don't overwrite a damaged or incompatible profile.
    bBankError=!Bank;
    if (!Bank) return;
    Balance=Bank->Cash;
    if (Payout>0 && !Bank->Receipts.Contains(State->RaidId))
    {
        Bank->Cash+=Payout;
        Bank->Receipts.Add(State->RaidId);
        bBankError=!UGameplayStatics::SaveGameToSlot(Bank,Slot,0);
        if (!bBankError) Balance=Bank->Cash;
    }
    UE_LOG(LogTemp,Display,TEXT("Dock bank award=%d balance=%lld receipts=%d error=%d"),
        Payout,Balance,Bank->Receipts.Num(),bBankError);
}
#include "DockProgression.inl"
