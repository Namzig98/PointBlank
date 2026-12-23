#include "Dock04.h"
#include "DockBank.h"
#include "DockGuard.h"
#include "DockRedlineWidget.h"
#include "DockTravelScreen.h"
#include "ContentStreaming.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "RenderCommandFence.h"
#include "ShaderPipelineCache.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
const TCHAR* ArrivalName(const ADock04State& State)
{
    return State.IsGarage()?TEXT("garage"):State.IsTraining()?TEXT("tutorial"):TEXT("night");
}

int CountPosts(UWorld* World)
{
    int Count=0;
    for (TActorIterator<ADockGuard> It(World);It;++It) ++Count;
    return Count;
}
}

struct FDockArrival
{
    double Started=FPlatformTime::Seconds(),WarmSince=0,ReadySince=0;
    TSet<FString> Pending;
#if !UE_BUILD_SHIPPING
    TMap<TWeakObjectPtr<ADockGuard>,FVector> GuardStarts;
#endif
    FRenderCommandFence Fence;
    int ClearFrames=0,Frames=0,LastAssets=0,LastPSOs=0,LastWanted=0;
    bool bSent=false,bCaptured=false,bProbed=false;

    // Poll while drawing real views. A blocking flush here would prevent the
    // next view's texture requests or the last player's replication arriving.
    bool Warm(ADock04State& State,double Now,FString& Phase)
    {
        if (!FApp::CanEverRender()) return true;
        const auto* Training=Cast<ADockTrainingState>(&State);
        if (!WarmSince)
        {
            if (!State.GetGameInstance()->GetSubsystem<UDockRedlineAssets>()->Warm())
            {
                Phase=TEXT("PREPARING INTERFACE");
                return false;
            }
            WarmSince=Now;
            Fence.BeginFence();
        }
        ++Frames;
        LastPSOs=FShaderPipelineCache::NumPrecompilesRemaining();
        LastAssets=Training && !Training->LessonAssetsReady()?1:0;
#if WITH_EDITOR
        LastAssets+=FAssetCompilingManager::Get().GetNumRemainingAssets();
#endif
        LastWanted=IStreamingManager::Get().GetNumWantingResources();
        const double Time=Now-WarmSince;
        // A texture pool can remain oversubscribed indefinitely. Let streaming
        // continue at the selected quality after the initial camera has settled.
        const bool Busy=LastPSOs || LastAssets || (LastWanted>0 && Time<3.);
        ClearFrames=Busy?0:ClearFrames+1;
        Phase=LastAssets?TEXT("PREPARING ASSETS"):LastPSOs?TEXT("PREPARING SHADERS"):TEXT("PREPARING SCENE");
        if (Frames<8 || !Fence.IsFenceComplete() || Time<.45) return false;
        if (ClearFrames>=4) return true;
        if (Time<60.) return false;
        UE_LOG(LogTemp,Warning,TEXT("DockLoad warmup limit stage=%s pso=%d assets=%d textures=%d"),
            ArrivalName(State),LastPSOs,LastAssets,LastWanted);
        return true;
    }
};

bool ADock04Controller::CanPlay() const
{
    const auto* State=GetWorld()?GetWorld()->GetGameState<ADock04State>():nullptr;
    return State && State->bSceneStarted && bSceneReady && bAccountReady;
}

void ADock04Controller::ServerSceneReady_Implementation()
{
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    if (bSceneReady || !bAccountReady || AccountSlot.IsEmpty() || !Op || !Op->GearMask()) return;
    bSceneReady=true;
    ForceNetUpdate();
}

void ADock04State::BeginArrival()
{
    Arrival=MakeShared<FDockArrival>();
    if (HasAuthority())
    {
        auto* Manifest=GetGameInstance()->GetSubsystem<UDockManifest>();
        if (IsExpedition())
        {
            for (const auto& Seat:Manifest->Outbound) Arrival->Pending.Add(Seat.Key);
            InitialGuards=CountPosts(GetWorld());
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
                for (TActorIterator<ADockGuard> It(GetWorld());It;++It) Arrival->GuardStarts.Add(*It,It->GetActorLocation());
#endif
        }
        else Arrival->Pending=MoveTemp(Manifest->Returning);
        SceneSeats=FMath::Max(1,Arrival->Pending.Num());
        ForceNetUpdate();
    }
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
        GetGameInstance()->GetSubsystem<UDockTravelScreen>()->Show(IsGarage()?0:Contract);
    UE_LOG(LogTemp,Display,TEXT("DockLoad begin stage=%s host=%d seats=%d guards=%d rendered=%d"),
        ArrivalName(*this),HasAuthority(),SceneSeats,InitialGuards,FApp::CanEverRender());
}

bool ADock04State::TickArrival()
{
    if (!Arrival) return bSceneStarted;
    auto& A=*Arrival;
    auto* World=GetWorld();
    const double Now=FPlatformTime::Seconds(),LoadAge=Now-A.Started;
    const bool Dedicated=GetNetMode()==NM_DedicatedServer;
    auto* PC=Dedicated?nullptr:Cast<ADock04Controller>(World->GetFirstPlayerController());
    auto* Screen=Dedicated?nullptr:GetGameInstance()->GetSubsystem<UDockTravelScreen>();

    // The manifest covers the interval in which travel has destroyed the old
    // connections and the new controllers have yet to exist. Remove each slot
    // once it registers. An actual logout then leaves immediately.
    if (HasAuthority() && !SceneStartAt)
    {
        int Members=0,Ready=0;
        TArray<ADock04Controller*,TInlineAllocator<4>> Stalled;
        for (TActorIterator<ADock04Controller> It(World);It;++It)
        {
            if (!It->bAccountReady || It->AccountSlot.IsEmpty())
            {
                if (!It->IsLocalController() && LoadAge>=120.) Stalled.Add(*It);
                continue;
            }
            A.Pending.Remove(It->AccountSlot);
            ++Members;
            if (It->bSceneReady && It->GetPawn()) ++Ready;
            else if (!It->IsLocalController() && LoadAge>=120.) Stalled.Add(*It);
        }
        if (!Stalled.IsEmpty())
        {
            if (auto* Mode=World->GetAuthGameMode<ADock04Mode>())
                for (auto* Guest:Stalled) Mode->GameSession->KickPlayer(Guest,FText::FromString(TEXT("Loading timed out. Rejoin in the Garage.")));
            return false;
        }
        // Expire only absent seats. A connected operator still registering a
        // profile gets the full retry period. Never release a bank-failed host.
        if (LoadAge>=45. && !A.Pending.IsEmpty() && World->GetNumPlayerControllers()==Members)
        {
            UE_LOG(LogTemp,Warning,TEXT("DockLoad absent stage=%s count=%d"),ArrivalName(*this),A.Pending.Num());
            if (IsExpedition()) GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.Reset();
            A.Pending.Reset();
        }
        const int Seats=FMath::Max(1,Members+A.Pending.Num());
        if (SceneSeats!=Seats || ScenesReady!=Ready)
        {
            SceneSeats=Seats;
            ScenesReady=Ready;
            ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("DockLoad waiting stage=%s ready=%d seats=%d deadline=%.2f"),
                ArrivalName(*this),Ready,Seats,Deadline);
        }
        // Keep sampling membership during the short ready indication. Publish
        // the actual start once, after the hold. Client time estimates include
        // samples from map construction and can be stale by several frames.
        const bool AllReady=Ready==Seats && (Dedicated || (PC && PC->bSceneReady)) &&
            World->GetNumPlayerControllers()==Members;
        if (!AllReady) A.ReadySince=0;
        else if (!A.ReadySince) A.ReadySince=Now;
        if (AllReady && (Seats==1 || Now-A.ReadySince>=.5))
        {
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
            {
                ensureAlways(!Deadline && !LessonUntil && !RaidId.IsValid() && !SecurityLevel);
                for (const auto& Item:A.GuardStarts)
                    ensureAlways(Item.Key.IsValid() && !Item.Key->Reports &&
                        FVector::Dist2D(Item.Value,Item.Key->GetActorLocation())<2.);
                UE_LOG(LogTemp,Display,TEXT("DockLoad frozen stage=%s posts=%d"),ArrivalName(*this),A.GuardStarts.Num());
            }
#endif
            SceneStartAt=FMath::Max(.000001,GetServerWorldTimeSeconds());
            ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("DockLoad synchronized stage=%s ready=%d seats=%d deadline=%.2f at=%.3f"),
                ArrivalName(*this),Ready,Seats,Deadline,SceneStartAt);
        }
    }

    FString Phase=TEXT("JOINING CREW");
    if (!Dedicated && PC && PC->IsLocalController())
    {
        const auto* Op=Cast<ACoopOperator>(PC->GetPawn());
        if (PC->bLocalProfileError || PC->bBankError)
            Phase=TEXT("PROFILE UNAVAILABLE     /     F6  RETRY");
        else if (!A.bSent && SceneSeats && PC->bAccountReady && Op && Op->GearMask())
        {
            int Equipped=0;
            for (TActorIterator<ACoopOperator> It(World);It;++It)
                if (It->GearMask()) ++Equipped;
            // A late Garage join warms only that client. Do not pause an
            // already interactive shop, or require departed avatars again.
            const int Needed=IsGarage() && SceneStartAt?1:SceneSeats;
            bool Ready=Equipped>=Needed && CountPosts(World)>=InitialGuards;
            if (Ready) Ready=A.Warm(*this,Now,Phase);
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
            {
                float Hold=0;
                if (IsExpedition() && FParse::Value(FCommandLine::Get(),TEXT("DockHoldSeat="),Hold) && LoadAge<Hold)
                {
                    if (!A.bProbed)
                    {
                        UE_LOG(LogTemp,Display,TEXT("DockLoad delayed stage=%s hold=%.1f"),ArrivalName(*this),Hold);
                        A.bProbed=true;
                    }
                    Ready=false;
                }
                if (!A.bCaptured && A.Frames>=3 && FParse::Param(FCommandLine::Get(),TEXT("DockLoadImages")))
                {
                    A.bCaptured=true;
                    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DockLoad_%s.png"),ArrivalName(*this)),true,false);
                }
            }
#endif
            if (Ready)
            {
                A.bSent=true;
                PC->ServerSceneReady();
                UE_LOG(LogTemp,Display,TEXT("DockLoad equipped stage=%s age=%.3f pawns=%d guards=%d frames=%d pso=%d assets=%d textures=%d"),
                    ArrivalName(*this),LoadAge,Equipped,InitialGuards,A.Frames,A.LastPSOs,A.LastAssets,A.LastWanted);
            }
        }
        if (A.bSent) Phase=ScenesReady==SceneSeats?TEXT("CREW READY"):TEXT("WAITING FOR CREW");
    }
    if (Screen) Screen->Status(Phase,ScenesReady,SceneSeats);
    if (!SceneStartAt || (!Dedicated && (!PC || !PC->bSceneReady))) return false;
    bSceneStarted=true;
    if (Screen) Screen->Dismiss();
    // UTC log prefixes are formatted by the writer and can lag behind gameplay.
    // On Windows all local processes share the same performance counter.
    const double ReleaseTime=FPlatformTime::ToSeconds64(FPlatformTime::Cycles64());
    UE_LOG(LogTemp,Display,TEXT("DockLoad release stage=%s host=%d age=%.3f ready=%d seats=%d now=%.3f counter=%.6f at=%.3f"),
        ArrivalName(*this),HasAuthority(),LoadAge,ScenesReady,SceneSeats,GetServerWorldTimeSeconds(),ReleaseTime,SceneStartAt);
    Arrival.Reset();
    return true;
}
