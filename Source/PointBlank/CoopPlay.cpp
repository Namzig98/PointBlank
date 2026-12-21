#include "CoreMinimal.h"

#if WITH_EDITOR
#include "Editor.h"
#include "GameFramework/GameModeBase.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"

// A per-session override keeps the user's usual Play button and solo map intact.
static void StartCoopPIE(const TArray<FString>& Args)
{
    if (!GEditor || GEditor->IsPlaySessionInProgress() || GEditor->IsPlaySessionRequestQueued())
    {
        UE_LOG(LogTemp, Warning, TEXT("PB.Coop requires an idle editor"));
        return;
    }
    FRequestPlaySessionParams Request;
    Request.GameModeOverride = LoadClass<AGameModeBase>(nullptr, TEXT("/Script/PointBlankRange.CoopRangeMode"));
    if (!Request.GameModeOverride) return;
    Request.GlobalMapOverride = TEXT("/Engine/Maps/Entry.Entry");
    Request.bAllowOnlineSubsystem = false;
    Request.AdditionalUrlOptions = Args.Contains(TEXT("manual")) ? TEXT("") : TEXT("?CoopDemo");
    auto* Play = DuplicateObject<ULevelEditorPlaySettings>(
        GetMutableDefault<ULevelEditorPlaySettings>(), GetTransientPackage());
    Play->SetPlayNetMode(PIE_ListenServer);
    Play->SetRunUnderOneProcess(true);
    Play->SetPlayNumberOfClients(4);
    Play->bLaunchSeparateServer = false;
    Play->GameGetsMouseControl = false;
    Play->NewWindowWidth = 800;
    Play->NewWindowHeight = 450;
    Play->SetClientWindowSize(FIntPoint(800, 450));
    Play->ClientFixedFPS.Reset();
    auto& Net = Play->NetworkEmulationSettings;
    Net.bIsNetworkEmulationEnabled = Args.Contains(TEXT("lag"));
    Net.EmulationTarget = NetworkEmulationTarget::Any;
    Net.InPackets = {};
    Net.OutPackets.MinLatency = Net.OutPackets.MaxLatency = 50;
    Net.OutPackets.PacketLossPercentage = 2;
    Request.EditorPlaySettings = Play;
    UE_LOG(LogTemp, Display, TEXT("PB07 requesting four-player PIE"));
    GEditor->RequestPlaySession(Request);
}

static FAutoConsoleCommand PlayCoopCommand(
    TEXT("PB.Coop"), TEXT("Range 07: PB.Coop [manual] [lag]"),
    FConsoleCommandWithArgsDelegate::CreateStatic(&StartCoopPIE));
#endif
