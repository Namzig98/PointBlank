#include "DockMissionRules.h"
#include "Dock04.h"
#include "DockMarket.h"

EOperatorAccess ADock04State::OperatorAccess(const ACoopOperator& Op) const
{
    const auto* PC=Cast<ADock04Controller>(Op.GetController());
    if (!bSceneStarted || (PC && !PC->bSceneReady)) return EOperatorAccess::Inactive;
    if (IsGarage()) return EOperatorAccess::WalkOnly;
    if (Outcome || (IsExpedition() && !Op.GearMask())) return EOperatorAccess::Inactive;
    return EOperatorAccess::Active;
}

bool ADock04State::CapturesOperatorInput(const APlayerController& Controller) const
{
    const auto* PC=Cast<ADock04Controller>(&Controller);
    return PC && (!PC->CanPlay() || PC->HQPanel || PC->bPacking || PC->bSuppressShot);
}

FDockContractTerms DockContractTerms(const ADock04State& State)
{
    FDockContractTerms Terms;
    if (State.IsTraining())
    {
        Terms.LoanerGear=3|8;
        Terms.AllowedExtras=HQ::PickKit;
        Terms.FirstClearAward=ADock04State::TrainingAward;
    }
    Terms.bTrackResults=State.IsNightShift();
    return Terms;
}

#if !UE_BUILD_SHIPPING
FDockPreviewRules DockPreviewRules(const ADock04State& State,const FString& Slot,bool Local)
{
    FDockPreviewRules Rules;
    if (!State.IsNightShift() || State.GetNetMode()!=NM_Standalone ||
        !Slot.StartsWith(TEXT("PB_Dock04_NS01_")) || !FParse::Param(FCommandLine::Get(),TEXT("NightPreview")))
        return Rules;
    Rules.ExtraGear=HQ::PickKit;
    // Optional solo gunplay review. Leave the regular starter kit and economy alone.
    if (Local && FParse::Param(FCommandLine::Get(),TEXT("NightAllWeapons")))
        Rules.ExtraGear|=7;
    if (Local && FParse::Param(FCommandLine::Get(),TEXT("NightSurvivalReview")))
        Rules.ExtraGear|=16|32; // Vest and one trauma kit, no injector.
    Rules.bDisposable=Local && Slot.StartsWith(TEXT("PB_Dock04_NS01_Dev_")) &&
        FParse::Param(FCommandLine::Get(),TEXT("NightDev"));
    return Rules;
}
#endif
