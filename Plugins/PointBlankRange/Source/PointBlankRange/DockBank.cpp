#include "DockBank.h"
#include "Kismet/GameplayStatics.h"

UDockBank* UDockBank::OpenLocal(FString& Slot)
{
    FString Profile;
    FParse::Value(FCommandLine::Get(),TEXT("DockProfile="),Profile);
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) && !Profile.StartsWith(TEXT("Test_"))) return nullptr;
    if (Profile.Len()>48) return nullptr;
    for (TCHAR C : Profile)
        if (!FChar::IsAlnum(C) && C!='_') return nullptr;
    Slot=TEXT("PB_Dock04_")+(Profile.IsEmpty()?FString(TEXT("Local")):Profile);
    return OpenOrCreate(Slot);
}

UDockBank* UDockBank::OpenOrCreate(const FString& Slot)
{
    // Never replace an unreadable existing account with an empty stash.
    return UGameplayStatics::DoesSaveGameExist(Slot,0) ? LoadExisting(Slot) : NewObject<UDockBank>();
}

UDockBank* UDockBank::LoadExisting(const FString& Slot)
{
    return Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Slot,0));
}

bool UDockBank::SaveTo(const FString& Slot)
{
    return UGameplayStatics::SaveGameToSlot(this,Slot,0);
}

bool UDockBank::EnsureSaved(const FString& Slot)
{
    return UGameplayStatics::DoesSaveGameExist(Slot,0) || SaveTo(Slot);
}
