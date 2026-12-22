#pragma once

#include "CoreMinimal.h"

class ADock04State;

// Contract choices are values. Only progression can debit stock or write a receipt.
struct FDockContractTerms
{
    int32 LoanerGear=0;
    int32 AllowedExtras=0;
    int32 FirstClearAward=0;
    bool bTrackResults=false;
};
FDockContractTerms DockContractTerms(const ADock04State& State);

#if !UE_BUILD_SHIPPING
struct FDockPreviewRules
{
    int32 ExtraGear=0;
    bool bDisposable=false;
};
FDockPreviewRules DockPreviewRules(const ADock04State& State,const FString& Slot,bool Local);
#endif
