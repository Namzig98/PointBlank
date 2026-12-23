#include "CoreMinimal.h"
#if !WITH_EDITOR
#include "GameMapsSettings.h"
#endif

class FPointBlankModule final : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
#if !WITH_EDITOR
        // A packaged build starts at home. Explicit range diagnostics keep the
        // same default as the editor, and travel URLs can still select a mode.
        int32 Bay;
        if (!FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")) &&
            !FParse::Value(FCommandLine::Get(),TEXT("RangeBay="),Bay))
            UGameMapsSettings::SetGlobalDefaultGameMode(TEXT("/Script/PointBlankRange.Dock04Mode"));
#endif
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FPointBlankModule, PointBlank, "PointBlank");
