#pragma once
namespace HQ
{
struct FContract { const TCHAR* Name; const TCHAR* Brief; const TCHAR* Access; const TCHAR* Options; };
inline constexpr FContract Jobs[]={
    {TEXT("DAYLIGHT"),TEXT("Rob the counting house.   $18,000"),TEXT("Receiving open. Watch the courier."),TEXT("")},
    {TEXT("LOCKDOWN"),TEXT("Steal the vault shipment.   $18,000"),TEXT("Main shutter closed. Use service or streets."),TEXT("?Lockdown")},
    {TEXT("PAYROLL"),TEXT("Clear Customs. Rob the motor pool.   $18,000"),TEXT("West Customs gate and depot front closed."),TEXT("?Payroll")},
    {TEXT("WIRETAP"),TEXT("Tap Relay. Hold the gantry for 18s.   $24,000"),TEXT("Main shutter and west Relay gate closed."),TEXT("?Wiretap")},
    {TEXT("TUTORIAL"),TEXT("Tutorial   /   Clear rooms and steal marked bills."),TEXT("Loaner gear. First clear pays $1,500 each."),TEXT("?Killhouse")},
    {TEXT("NIGHT SHIFT"),TEXT("Steal the warehouse payroll.   $18,000"),TEXT("Loading trips the alarm. Staff favours slim picks."),TEXT("?NightShift")}
};
// Preserve stable travel IDs while the public board focuses on the slice.
inline constexpr int Board[]={5,6};
inline bool RegressionBoard()
{
#if !UE_BUILD_SHIPPING
    return FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) &&
        (FParse::Param(FCommandLine::Get(),TEXT("SliceCheck")) || FParse::Param(FCommandLine::Get(),TEXT("GarageCheck"))) &&
        !FParse::Param(FCommandLine::Get(),TEXT("TutorialCheck"));
#else
    return false;
#endif
}
inline int JobCount() { return RegressionBoard()?4:int(UE_ARRAY_COUNT(Board)); }
inline int JobId(int Row) { return RegressionBoard()?Row+1:Board[Row]; }
struct FItem { const TCHAR* Name; const TCHAR* Detail; int32 Price; };
inline constexpr FItem Items[]={
    {TEXT("9 mm pistol"),TEXT("Always available. 15 rounds per mag."),0},
    {TEXT("5.56 carbine"),TEXT("Automatic. 30 rounds per mag."),4500},
    {TEXT("7.62 rifle"),TEXT("Heavy automatic. 30 rounds per mag."),7200},
    {TEXT("Spare ammunition"),TEXT("+3 mags per weapon for one raid."),900},
    {TEXT("Body armor"),TEXT("Reduces guard damage by a third."),3800},
    {TEXT("Trauma kit"),TEXT("[ H ]  Restore up to 50 HP once."),1250},
    {TEXT("Emergency injector"),TEXT("Survive one lethal hit at 35 HP."),5000},
    {TEXT("Field pack"),TEXT("Adds four backpack cells."),2600},
    {TEXT("Breaching charge"),TEXT("One crew charge for the vault."),ADock04State::ChargePrice},
    {TEXT("Slim lockpick"),TEXT("Single use. Open one safe quietly."),600}
};
inline constexpr int PickKit=1<<9;
// C4 ownership lives in bStoredCharge for compatibility with older banks.
inline constexpr int PersonalMask=255|PickKit;
inline constexpr int SupplyRows=int(UE_ARRAY_COUNT(Items))-3;
static_assert(SupplyRows==7);
}
