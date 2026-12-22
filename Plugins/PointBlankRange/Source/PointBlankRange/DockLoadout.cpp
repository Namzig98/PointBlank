#include "DockLoadout.h"

bool HQ::FLoadout::Change(EDockGearAction Action,int Index,int NearbyStation,FString& Message)
{
    using ActionType=EDockGearAction;
    auto Reject=[&](const TCHAR* Reason) { Message=Reason; return false; };
    if (Action==ActionType::SavePreset || Action==ActionType::ApplyPreset || Action==ActionType::RestockPreset)
    {
        if (Index<0 || Index>=PresetCount) return Reject(TEXT("Invalid preset"));
        if (Action==ActionType::SavePreset)
        {
            Presets[Index]=Kit;
            Message=FString::Printf(TEXT("Loadout %d saved"),Index+1);
            return true;
        }
        const int Desired=Presets[Index];
        if (!Desired) return Reject(TEXT("Empty preset"));
        if (Desired!=NormalizeKit(Desired,PersonalMask)) return Reject(TEXT("Invalid preset"));
        if (Action==ActionType::RestockPreset)
        {
            if (NearbyStation!=1 && NearbyStation!=2) return Reject(TEXT("Visit either shop"));
            const int Missing=Desired&~Stock;
            if (!Missing && Kit==Desired) return Reject(TEXT("Already equipped"));
            const int Cost=RestockCost(Missing,Extractions);
            if (Cash<Cost) return Reject(TEXT("Insufficient funds"));
            Cash-=Cost;
            Stock|=Missing;
            Kit=Desired;
            Message=FString::Printf(TEXT("Loadout %d equipped   /   $%d spent"),Index+1,Cost);
            return true;
        }
        if (Desired&~Stock)
        {
            Message=FString::Printf(TEXT("Missing gear   /   $%d to replace"),RestockCost(Desired&~Stock,Extractions));
            return false;
        }
        if (Kit==Desired) return Reject(TEXT("Already equipped"));
        Kit=Desired;
        Message=FString::Printf(TEXT("Loadout %d equipped"),Index+1);
        return true;
    }
    if (Action==ActionType::Strip)
    {
        if (Kit==1) return Reject(TEXT("Only the standard pistol is equipped"));
        Kit=1;
        Message=TEXT("Returned gear to stash");
        return true;
    }
    if (Index<=0 || Index>=ItemCount) return Reject(TEXT("Invalid gear"));
    const int Bit=ItemBit(Index);
    const bool Purchase=Action==ActionType::BuyEquip || Action==ActionType::BuyStash;
    if (Purchase)
    {
        if (NearbyStation!=(Index<=2?1:2)) return Reject(TEXT("Visit the correct shop"));
        if (Stock&Bit) return Reject(TEXT("Already owned"));
        const int Cost=Price(Index,Extractions);
        if (Cash<Cost) return Reject(TEXT("Insufficient funds"));
        Cash-=Cost;
        Stock|=Bit;
        if (Action==ActionType::BuyStash)
        {
            Message=TEXT("Purchased and stashed");
            return true;
        }
    }
    else if (!(Stock&Bit)) return Reject(TEXT("Item not owned"));
    else if (Action==ActionType::Stash)
    {
        if (!(Kit&Bit)) return Reject(TEXT("Already stashed"));
        Kit&=~Bit;
        Message=TEXT("Returned to stash");
        return true;
    }
    else if (Action!=ActionType::Equip || (Kit&Bit)) return Reject(TEXT("Cannot equip item"));

    if (Bit&PrimaryMask) Kit&=~PrimaryMask;
    Kit|=Bit;
    Message=Purchase?TEXT("Purchased and equipped"):TEXT("Equipped");
    return true;
}
