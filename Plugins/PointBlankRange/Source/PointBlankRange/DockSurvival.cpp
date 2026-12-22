#include "Dock04.h"
#include "CoopMovement.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

bool ACoopOperator::CanOperate() const
{
    const auto* Dock=GetWorld()->GetGameState<ADock04State>();
    return !Life && (!Dock || (!Dock->IsGarage() && !Dock->Outcome && (!Dock->IsExpedition() || Issued)));
}

void ACoopOperator::ApplyLife()
{
    auto* Move=CastChecked<UCoopMovement>(GetCharacterMovement());
    if (Life)
    {
        bTriggerHeld=bLocalHeld=bAimView=bReloading=false;
        Move->bAim=Move->bJog=false;
        PredictedShot=0;
        GetWorldTimerManager().ClearTimer(ReloadTimer);
        Move->StopMovementImmediately();
        // Finish falling after a hit on a ledge. Tick locks movement on landing.
        if (!Move->IsFalling() || Life==2) Move->DisableMovement();
        if (Life==2)
        {
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if (Rig) Rig->SetActorHiddenInGame(true);
        }
    }
    else
    {
        Move->SetMovementMode(MOVE_Walking);
        if (auto* PC=Cast<APlayerController>(GetController()); PC && PC->IsLocalController())
            PC->SetViewTarget(this);
    }
}

bool ADock04Controller::TryRevive()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Helper=Cast<ACoopOperator>(GetPawn());
    if (!HasAuthority() || !State || State->Outcome || !Helper || Helper->Life!=0) return false;

    ACoopOperator* Patient=nullptr;
    double Best=FMath::Square(220.);
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (It->Life!=1 || It->BleedEnd<=State->GetServerWorldTimeSeconds() ||
            !Cast<ADock04Controller>(It->GetController())) continue;
        const double Distance=FVector::DistSquared(Helper->GetActorLocation(),It->GetActorLocation());
        if (Distance>Best) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(DockRevive),false,Helper);
        Query.AddIgnoredActor(*It);
        if (GetWorld()->LineTraceTestByChannel(Helper->GetPawnViewLocation(),
            It->GetActorLocation(),ECC_Visibility,Query)) continue;
        Patient=*It;
        Best=Distance;
    }
    if (!Patient) return false;
    auto* OwnerPC=CastChecked<ADock04Controller>(Patient->GetController());
    Patient->Life=0;
    Patient->BleedEnd=0;
    Patient->ApplyLife();
    Patient->ForceNetUpdate();
    OwnerPC->Health=48;
    OwnerPC->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock revived %s by %s"),*GetNameSafe(Patient),*GetNameSafe(Helper));
    return true;
}

void ADock04State::TickSurvival(float Dt)
{
    if (!HasAuthority() || Outcome) return;
    const double Now=GetServerWorldTimeSeconds();
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (It->Life!=1 || It->BleedEnd>Now) continue;
        It->Life=2;
        It->BleedEnd=0;
        It->ApplyLife();
        It->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock bled out %s"),*GetNameSafe(*It));
    }
}
