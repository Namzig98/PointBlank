#pragma once
#include "CoreMinimal.h"

namespace HQ
{
struct FContract { const TCHAR* Name; const TCHAR* Brief; const TCHAR* Access; const TCHAR* Options; };
inline constexpr FContract Jobs[]={
    {TEXT("TUTORIAL"),TEXT("Tutorial   /   Clear rooms and steal marked bills."),TEXT("Loaner gear. First clear pays $1,500 each."),TEXT("?Killhouse")},
    {TEXT("NIGHT SHIFT"),TEXT("Payroll   $4,500 each + shared valuables"),TEXT("Loading trips the alarm. Staff favours slim picks."),TEXT("?NightShift")}
};
// Contract IDs are stable across travel. The public and test board are identical.
inline constexpr int JobCount() { return UE_ARRAY_COUNT(Jobs); }
inline constexpr int JobId(int Row) { return Row+5; }
inline const FContract& Job(int Id) { return Jobs[Id-5]; }
}
