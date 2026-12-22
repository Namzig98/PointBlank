#pragma once
#include "CoreMinimal.h"

namespace HQ
{
struct FItem { const TCHAR* Name; const TCHAR* Detail; int32 Price; };
inline constexpr FItem Items[]={
    {TEXT("9 mm pistol"),TEXT("Always available. 15 rounds per mag."),0},
    {TEXT("5.56 carbine"),TEXT("Automatic. 30 rounds per mag."),4500},
    {TEXT("7.62 rifle"),TEXT("Heavy semi-auto. 30 rounds per mag."),7200},
    {TEXT("Spare ammunition"),TEXT("+3 mags per weapon for one raid."),900},
    {TEXT("Body armor"),TEXT("First 4 hits deal a third less damage."),3800},
    {TEXT("Trauma kit"),TEXT("[ H ]  +50 HP once. Stay safe for 2s."),1250},
    {TEXT("Emergency injector"),TEXT("Survive one lethal hit at 35 HP."),5000},
    {TEXT("Field pack"),TEXT("Adds four backpack cells."),2600},
    {TEXT("Slim lockpick"),TEXT("Single use. Open one safe quietly."),600}
};
inline constexpr int PickKit=1<<9;
// Skip the retired charge bit in existing operator saves.
inline constexpr int ItemBit(int Index) { return Index==8?PickKit:1<<Index; }
inline constexpr int PersonalMask=255|PickKit;
inline constexpr int SupplyRows=int(UE_ARRAY_COUNT(Items))-3;
static_assert(SupplyRows==6);
}
