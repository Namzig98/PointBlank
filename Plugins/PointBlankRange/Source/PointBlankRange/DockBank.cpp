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

#include "DockProgression.inl"
