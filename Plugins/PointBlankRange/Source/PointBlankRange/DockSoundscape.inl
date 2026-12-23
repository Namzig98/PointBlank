// Local presentation sampled after movement. Owned by the game state, never
// replicated or carried across travel. Nothing here emits an AI stimulus.
struct FDockSoundscape
{
    struct FStride
    {
        FVector Last=FVector::ZeroVector;
        float Travel=0;
        double Ready=0;
        bool bTracked=false;
    };
    TMap<TWeakObjectPtr<AActor>,FStride> Strides;
    TWeakObjectPtr<ACoopOperator> Hands;
    FRandomStream Variation{4157};
    int32 Reloads=0;
    bool bReloading=false;
    double NextSample=0, NextBed=0, NextOtherStep=0;
    uint8 Cases=0, Calls=0;
    uint16 Safes=0;
    bool bStarted=false;
};

void ADock04State::TickSoundscape()
{
    using namespace DockSound;
    UWorld& World=*GetWorld();
    if (!World.AllowAudioPlayback()) return;
    auto* PC=World.GetFirstPlayerController();
    if (!PC || !PC->IsLocalController()) return;
    if (!Soundscape) Soundscape=MakeShared<FDockSoundscape>();
    FDockSoundscape& Mix=*Soundscape;
    const double Now=World.GetTimeSeconds();
    if (Now<Mix.NextSample) return;
    Mix.NextSample=Now+.045;
    FVector Ear;
    FRotator View;
    PC->GetPlayerViewPoint(Ear,View);
    const bool Night=IsNightShift();
    const bool Garage=IsGarage();
    const bool Trace=TraceMix();
    const float ServerNow=GetServerWorldTimeSeconds();
    const float Left=Deadline-ServerNow;
    const float End=DrillEnds.IsEmpty()?0.f:DrillEnds[0];
    const bool Urgent=bLeaving || (Left>0 && Left<=15);
    const bool Busy=Urgent || End>ServerNow || SecurityLevel>=2;

    // A crossfade lasts less than half a second. The final layer expires on
    // its own even when ticking stops at settlement or the world is unloaded.
    if (Now>=Mix.NextBed)
    {
        const bool Yard=Night && Outside(Ear);
        const EVoice Air=Garage?EVoice::Shop:Yard?EVoice::Yard:EVoice::Vent;
        const float Gain=Busy?.048f:Garage?.084f:Yard?.102f:.095f;
        const float Pitch=Mix.Variation.FRandRange(.97f,1.03f)*(IsTraining()?1.16f:1.f);
        Play(World,Ear,Air,Gain,false,Pitch);
        Mix.NextBed=Now+1.91/Pitch;
        if (Trace)
            UE_LOG(LogTemp,Display,TEXT("PB Soundscape zone=%s busy=%d gain=%.3f listener=%s"),
                Garage?TEXT("garage"):Yard?TEXT("yard"):Night?TEXT("shed"):TEXT("tutorial"),Busy,Gain,*Ear.ToCompactString());
        for (auto It=Mix.Strides.CreateIterator();It;++It)
            if (!It.Key().IsValid()) It.RemoveCurrent();
    }

    // Label accepted reloads only. A cancelled reload never gets a seating
    // sound, and changing the view target never replays an old confirmation.
    auto* Local=Cast<ACoopOperator>(PC->GetPawn());
    const auto Handling=[&](const TCHAR* Action,FVector Point,EVoice Voice,float Gain,bool Spatial=true,float Pitch=1.f)
    {
        Play(World,Point,Voice,Gain,Spatial,Pitch);
        if (Trace) UE_LOG(LogTemp,Display,TEXT("PB Handling action=%s time=%.2f"),Action,ServerNow);
    };
    if (Local && !Local->Life && Mix.Hands.Get()==Local)
    {
        const float Pitch=Local->WeaponSlot==0?1.16f:Local->WeaponSlot==1?1.f:.89f;
        if (Local->Reloads>Mix.Reloads) Handling(TEXT("seat"),Ear,EVoice::Seat,.26f,false,Pitch);
        else if (Local->bReloading && !Mix.bReloading) Handling(TEXT("release"),Ear,EVoice::Release,.21f,false,Pitch);
    }
    Mix.Hands=Local;
    Mix.bReloading=Local && Local->bReloading;
    Mix.Reloads=Local?Local->Reloads:0;

    // Sum actual travel so stationary turns, paused patrols, network jumps
    // and downed bodies cannot generate a looping cadence. At most one other
    // step competes with our own per window. Trace just the winning source.
    AActor* Nearest=nullptr;
    FVector Source=FVector::ZeroVector;
    float Best=0, BestGain=0;
    EVoice Tread=EVoice::Sole;
    const auto Track=[&](AActor& Actor,bool Guard,bool Self,bool Grounded,bool Crouch,double Speed)
    {
        const FVector Here=Actor.GetActorLocation();
        auto& S=Mix.Strides.FindOrAdd(TWeakObjectPtr<AActor>(&Actor));
        const double Distance=FVector::Dist2D(S.Last,Here);
        S.Last=Here;
        const bool Valid=Grounded && (Self || FVector::DistSquared(Here,Ear)<FMath::Square(1270.));
        if (!S.bTracked || !Valid || Distance>105)
        {
            S.bTracked=Valid;
            S.Travel=0;
            return;
        }
        if (Distance<.35) return;
        const bool Fast=!Crouch && Speed>(Guard?170.:315.);
        const float Length=Crouch?45.f:Fast?94.f:Guard?58.f:73.f;
        S.Travel+=float(Distance);
        if (S.Travel<Length || Now<S.Ready) return;
        S.Travel=FMath::Fmod(S.Travel,Length);
        S.Ready=Now+(Fast?.185:.25);
        const bool Metal=Night && Here.Z>(Guard?300:385) && !Outside(Here);
        const EVoice Voice=Metal?EVoice::Grate:Guard?EVoice::Boot:EVoice::Sole;
        if (Self)
        {
            Play(World,Ear,Voice,Crouch?.047f:Fast?.18f:.109f,false,Mix.Variation.FRandRange(.9f,1.11f));
            if (Trace)
                UE_LOG(LogTemp,Display,TEXT("PB Footstep self=1 crouched=%d fast=%d grate=%d"),Crouch,Fast,Metal);
            return;
        }
        const float Strength=(Guard?.31f:.19f)*(Fast?1.18f:Crouch?.35f:1.f);
        const float Score=Strength*(1.f-float(FVector::Dist(Here,Ear))/1270.f);
        if (Now<Mix.NextOtherStep || Score<=Best) return;
        Best=Score;
        BestGain=Strength;
        Nearest=&Actor;
        Source=Here+FVector(0,0,Guard?14.:-51.);
        Tread=Voice;
    };
    for (TActorIterator<ACoopOperator> It(&World);It;++It)
        Track(**It,false,*It==Local,!It->Life && It->GetCharacterMovement()->IsMovingOnGround(),
            It->bIsCrouched,It->GetVelocity().Size2D());
    if (!Garage)
        for (TActorIterator<ADockGuard> It(&World);It;++It)
            Track(**It,true,false,!It->bDown && !It->Stance.Grounded,false,It->RunVelocity.Size2D());
    if (Nearest)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(DockStep),false,Nearest);
        Query.AddIgnoredActor(PC->GetViewTarget());
        const bool Wall=World.LineTraceTestByChannel(Ear,Source+FVector(0,0,46),ECC_Visibility,Query);
        const bool Guard=Nearest->IsA<ADockGuard>();
        const float Gain=(Wall?.29f:1.f)*BestGain;
        Play(World,Source,Tread,Gain,true,Mix.Variation.FRandRange(.9f,1.11f),Wall);
        Mix.NextOtherStep=Now+.09;
        if (Trace)
            UE_LOG(LogTemp,Display,TEXT("PB Footstep guard=%d wall=%d grate=%d cm=%.0f"),
                Guard,Wall,Tread==EVoice::Grate,FVector::Dist(Ear,Source));
    }
    if (Garage) return;

    // Read the same replicated edges as the physical props. A late join
    // gets ongoing drill and engine layers but no backlog of latch sounds.
    const FVector VanAudioOrigin=Night?FruitCo::VanLoading:Dock04::VanRear;
    if (Mix.bStarted)
    {
        if (bSecurityOff && !bHeardCut && DisconnectHandle)
            Handling(TEXT("cut"),DisconnectHandle->GetComponentLocation(),EVoice::Latch,.47f);
        if (LoadedCount() && !bHeardLoad)
            Handling(TEXT("load"),VanAudioOrigin+FVector(0,0,108),EVoice::Bolt,.56f);
        for (int I=0;I<CaseHatches.Num() && I<8;++I)
            if ((InspectedCases & ~Mix.Cases) & (1u<<I))
                Handling(TEXT("inspect"),CaseHatches[I]->GetComponentLocation(),EVoice::Latch,.37f);
    }
    Mix.Cases=InspectedCases;
    bHeardCut=bSecurityOff;
    bHeardLoad=LoadedCount()!=0;
    if (!MountedDrills.IsEmpty())
    {
        const FVector Safe=MountedDrills[0]->GetComponentLocation();
        if (End>ServerNow && Now>=NextMotor)
        {
            // Let the covering player hear when someone is putting pressure on the drill.
            const float Pitch=Mix.Variation.FRandRange(.965f,1.035f)*(Driller?1.14f:1.f);
            Play(World,Safe,EVoice::Motor,.31f,true,Pitch);
            NextMotor=Now+.67/Pitch;
#if !UE_BUILD_SHIPPING
            if (Trace && FParse::Param(FCommandLine::Get(),TEXT("NightDrillCheck")))
                UE_LOG(LogTemp,Display,TEXT("VS01 motor braced=%d pitch=%.3f"),Driller?1:0,Pitch);
#endif
            if (Trace && !LastDrillEnd) UE_LOG(LogTemp,Display,TEXT("PB Handling action=drill time=%.2f"),ServerNow);
        }
        if (Mix.bStarted && (OpenSafes & ~Mix.Safes))
            Handling(TEXT("unlocked"),Safe,EVoice::Bolt,.64f);
    }
    Mix.Safes=OpenSafes;
    LastDrillEnd=End;
    Mix.bStarted=true;

    if (Left<=0) return;
    if ((bHeardLoad || bLeaving || Left<=60) && Now>=NextEngineBeat)
    {
        const float Pitch=bLeaving?1.14f:.93f;
        Play(World,VanAudioOrigin,EVoice::Idle,bLeaving?.225f:.138f,true,Pitch);
        NextEngineBeat=Now+1.06/Pitch;
    }
    // One local radio reminder per deadline threshold, independent of how
    // far the operator is from the van. No catch-up burst after a hitch.
    const uint8 Calls=Left<=1?3:Left<=3?2:Left<=5?1:0;
    if (Calls>Mix.Calls)
    {
        Mix.Calls=Calls;
        Handling(TEXT("departure"),Ear,EVoice::Departure,.245f,false,.9f+.12f*Calls);
    }
}
