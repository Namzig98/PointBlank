#pragma once

#include "CoreMinimal.h"
#include "DockMarket.h"
#include "DockLoadout.generated.h"

UENUM()
enum class EDockGearAction : uint8
{
    Equip, Stash, BuyEquip, BuyStash, SavePreset, ApplyPreset, Strip, RestockPreset
};

namespace HQ
{
inline constexpr int ItemCount=UE_ARRAY_COUNT(Items);
inline constexpr int LoadoutPanel=5;
inline constexpr int PresetCount=2;
inline constexpr int PrimaryMask=2|4;

inline int Value(int Mask)
{
    int Total=0;
    for (int I=1;I<ItemCount;++I)
        if (Mask&ItemBit(I)) Total+=Items[I].Price;
    return Total;
}

inline int NormalizeKit(int Kit,int Stock)
{
    Kit=(Kit&Stock&PersonalMask)|1;
    if ((Kit&PrimaryMask)==PrimaryMask) Kit&=~2; // Old saves selected the heavier rifle first.
    return Kit;
}

// A proposal is evaluated on a copy. Callers publish it only after durable save.
struct FLoadout
{
    int64 Cash=0;
    int Stock=1;
    int Kit=1;
    int Presets[PresetCount]={};

    bool Change(EDockGearAction Action,int Index,int NearbyStation,FString& Message);
};
}
