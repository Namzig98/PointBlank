#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/EngineBaseTypes.h"
#include "DockTravelScreen.generated.h"

// The movie player's loading thread can paint during a blocking map change.
// A separate viewport card covers streaming and replication while the world ticks.
UCLASS()
class UDockTravelScreen final : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void Show(uint8 Destination);
    void Status(const FString& Phase,int Ready,int Total);
    void Dismiss();
private:
    void Prepare(const FWorldContext& Context,const FString& Map);
    void Loaded(UWorld* World);
    void Travel(const FString& URL,ETravelType Type,bool Seamless);
    void SetDestination(uint8 Job);
    TSharedPtr<class SDockTravelCard> MakeCard() const;
    TSharedPtr<class SDockTravelCard> Overlay;
    TSharedPtr<struct FSlateDynamicImageBrush> Photo,Wordmark;
    TWeakObjectPtr<class UGameViewportClient> Attached;
    uint8 Destination=255;
    bool bEnabled=false,bPreparing=false;
};
