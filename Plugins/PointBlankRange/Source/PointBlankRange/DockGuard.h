#pragma once

#include "PointBlankRange.h"
#include "DockGuard.generated.h"

class ACoopOperator;

// Both patrol and combat destinations stay on the assigned beat.
UCLASS()
class ADockGuard : public ARangeDummy
{
    GENERATED_BODY()
public:
    ADockGuard();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    static void Deploy(UWorld& World,int32 BayIndex);
    void Hear(const FHitResult& Hit);
    bool ReceiveShot(const FHitResult& Hit,uint8 Slot);
    UPROPERTY(Replicated) uint8 Post=0;
    UPROPERTY(Replicated) bool bAlert=false;
    UPROPERTY(Replicated) bool bDown=false;
    UPROPERTY(Replicated) int32 Reports=0;
    int32 CoverMoves=0;
    FVector A,B;
private:
    UPROPERTY(Replicated) FVector_NetQuantize Focus;
    UPROPERTY(Replicated) FVector_NetQuantize10 Pace;
    UPROPERTY(Replicated) bool bAiming=false;
    int32 Played=0;
    float Hold=0, Scan=0, Memory=0, Windup=0, Cooldown=0, Hide=0, Decision=0;
    int32 Salvo=0;
    bool bSaw=false;
    FVector Goal, Watch;
    TWeakObjectPtr<ACoopOperator> Threat;
    void Sense();
    void Decide();
    void Advance(float Dt);
    void Engage(float Dt);
    bool Clear(FVector Origin,FVector End,const AActor* Ignore=nullptr) const;
};
