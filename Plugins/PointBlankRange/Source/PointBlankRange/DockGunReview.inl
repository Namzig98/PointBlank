// Disposable single-process Night Shift capture. Run at a fixed frame rate.
#if !UE_BUILD_SHIPPING
static void NightGunReview(UWorld& World)
{
    auto* PC=Cast<ADock04Controller>(World.GetFirstPlayerController());
    auto* State=World.GetGameState<ADock04State>();
    if (!PC || !State || !State->IsNightShift() || World.GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(),TEXT("NightGunReview")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("NightPreview")) ||
        !PC->AccountSlot.StartsWith(TEXT("PB_Dock04_NS01_"))) return;
    auto* Op=Cast<ACoopOperator>(PC->GetPawn());
    static int Slot=0,Step=0,Before=0,Loaded=0;
    static double Start=0;
    static FVector Spawn;
    State->bDevFreeze=true;
    if (!Op || Slot>3 || World.GetTimeSeconds()<3.) return;
    const bool Audio=FParse::Param(FCommandLine::Get(),TEXT("Dock04Audio")) && World.AllowAudioPlayback();
    auto Key=[&](FKey Button,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
            Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Capture=[&](const TCHAR* Label)
    {
        UE_LOG(LogTemp,Display,TEXT("NS09 slot=%d %s speed=%.1f sight=%.3f shots=%d ammo=%d pos=%s"),
            Slot,Label,Op->GetVelocity().Size2D(),Op->Sight(),Op->Shots,Op->Ammo(),*Op->GetActorLocation().ToString());
        if (!Audio) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("NS09_%d_%s.png"),Slot,Label),true,false);
    };
    const double T=World.GetTimeSeconds()-Start;
    if (Slot==3)
    {
        // Reposition one real guard for a repeatable arm hit followed by a
        // head hit. Hold autonomous fire so the feedback checks stay isolated.
        static TWeakObjectPtr<ADockGuard> Target;
        const FVector Ear=Op->EyePosition();
        const FVector Right(0,1,0);
        const FVector Along(400,0,0);
        const double Now=World.GetTimeSeconds();
        switch (Step)
        {
        case 0:
            Op->SelectWeapon(0);
            Before=Op->ConfirmedHits;
            for (TActorIterator<ADockGuard> It(&World);It;++It)
                if (!It->bDown) { Target=*It; break; }
            if (!ensureAlways(Target.IsValid())) return;
            Target->SetActorLocationAndRotation({-3990,2270,-120},FRotator(0,180,0),false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator(-5,180,0));
            break;
        case 1:
            if (T<1.) return;
            Capture(TEXT("Guard"));
            break;
        case 2:
            if (T<1.15) return;
            PC->SetControlRotation(((Target->Body->GetSocketLocation("lowerarm_l")+
                Target->Body->GetSocketLocation("hand_l"))*.5-Ear).Rotation());
            Op->DebugFireOnce();
            break;
        case 3:
            if (T<1.25) return;
            Capture(TEXT("Impact"));
            ensureAlways(Op->ConfirmedHits>Before);
            break;
        case 4:
            if (T<1.52) return;
            Capture(TEXT("Catch"));
            break;
        case 5:
            if (T<2.95) return;
            Capture(TEXT("Settle"));
            break;
        case 6:
            if (T<3.05) return;
            PC->SetControlRotation((Target->Body->GetSocketLocation("head")+FVector(0,0,7)-Ear).Rotation());
            Op->DebugFireOnce();
            break;
        case 7:
            if (T<3.2) return;
            Capture(TEXT("Fall"));
            break;
        case 8:
            if (T<3.5) return;
            PC->SetControlRotation(FRotator(-10,180,0));
            break;
        case 9:
            if (T<4.35) return;
            ensureAlways(Target->bDown && Op->ConfirmedHits>=Before+2);
            Capture(TEXT("Floor"));
            break;
        case 10:
            if (T<4.55) return;
            PC->CheckFlyby(Ear-Along,Ear-Along*.5);
            PC->CheckFlyby(Ear-Along+Right*160,Ear+Along+Right*160);
            ensureAlways(PC->LastFlyby<0 && PC->NearMissBlink(Now)==0);
            PC->CheckFlyby(Ear-Along+Right*77,Ear+Along+Right*77);
            ensureAlways(PC->LastFlyby==Now && PC->Health==100);
            break;
        case 11:
            if (T<4.62) return;
            ensureAlways(PC->NearMissBlink(Now)>.72f);
            Capture(TEXT("Pass"));
            break;
        case 12:
            if (!Audio)
            {
                static int Volley=0;
                if (Volley<2)
                {
                    if (Now-PC->LastFlyby<.2) return;
                    const float BeforePass=PC->NearMissBlink(Now);
                    PC->CheckFlyby(Ear-Along+Right*77,Ear+Along+Right*77);
                    ensureAlways(PC->LastFlyby==Now && FMath::IsNearlyEqual(BeforePass,PC->NearMissBlink(Now)));
                    ++Volley;
                    return;
                }
                if (Volley==2)
                {
                    if (Now-PC->LastFlyby<.07) return;
                    ensureAlways(PC->NearMissBlink(Now)>.9f && PC->Health==100);
                    Capture(TEXT("Volley"));
                    ++Volley;
                    return;
                }
                if (Volley==3)
                {
                    if (Now-PC->LastFlyby<.7) return;
                    ensureAlways(PC->NearMissBlink(Now)==0 && PC->Health==100);
                    Capture(TEXT("Clear"));
                    Start+=T-4.78;
                    ++Volley;
                    return;
                }
            }
            if (T<4.93) return;
            ensureAlways(Op->TeleportTo({-4840,1710,-28},FRotator::ZeroRotator));
            PC->SetControlRotation(FRotator(-4,-90,0));
            break;
        case 13:
            if (T<5.15) return;
            PC->Kit|=16;
            PC->GuardHit(Ear+Along);
            ensureAlways(PC->Health==92 && PC->bPlateHit);
            break;
        case 14:
            if (T<5.26) return;
            Capture(TEXT("Plate"));
            break;
        case 15:
            if (T<6.35) return;
            PC->Kit&=~16;
            PC->Health=40;
            PC->GuardHit(Ear-Along);
            ensureAlways(PC->Health==28 && !PC->bPlateHit);
            break;
        case 16:
            if (T<6.48) return;
            ensureAlways(PC->LastPulse>0);
            Capture(TEXT("Hurt"));
            break;
        case 17:
            if (T<8.5) return;
            ensureAlways(PC->LastPulse>PC->LastStrike+1.);
            if (Audio)
            {
                PC->Health=100;
                DockSound::Signal(World,Ear+Along);
                Step=18;
                return;
            }
            Step=21;
            return;
        case 18:
        case 19:
        case 20:
        {
            // Same take through each room selector for a matched mix check.
            if (T<9.6+(Step-18)*1.45) return;
            const FVector Places[]={{-3600,2270,-30},{-500,110,92},{640,0,500}};
            Op->SetActorLocation(Places[Step-18]);
            ensureAlways(State->PlayReport(*Op,1,2,true));
            break;
        }
        case 21:
            if (Audio && T<14.) return;
            if (Audio)
                UAudioMixerBlueprintLibrary::StopRecordingOutput(&World,EAudioRecordingExportType::WavFile,
                    PC->AccountSlot,TEXT(""));
            UE_LOG(LogTemp,Display,TEXT("NS09 gun review complete hits=%d health=%d"),Op->ConfirmedHits,PC->Health);
            ++Slot;
            return;
        }
        ++Step;
        return;
    }
    PC->SetControlRotation(FRotator(-4.,180.,0.));
    switch (Step)
    {
    case 0:
        if (!Slot)
        {
            Op->IssueGear(7);
            Spawn=Op->GetActorLocation();
            if (Audio) UAudioMixerBlueprintLibrary::StartRecordingOutput(&World,30.f);
        }
        else Op->SetActorLocation(Spawn);
        Op->SelectWeapon(Slot);
        ensureAlways(Op->WeaponSlot==Slot);
        Before=Op->Shots;
        Loaded=Op->Ammo();
        Start=World.GetTimeSeconds();
        break;
    case 1:
        if (T<.55) return;
        Capture(TEXT("Rest"));
        break;
    case 2:
        if (T<.65) return;
        Key(EKeys::LeftShift,true);
        Key(EKeys::W,true);
        break;
    case 3:
        if (T<1.13 || (Op->GetVelocity().Size2D()<=285 && T<2.)) return;
        Start=World.GetTimeSeconds()-1.13;
        Capture(TEXT("Sprint"));
        ensureAlways(Op->GetVelocity().Size2D()>285.);
        break;
    case 4:
        if (T<1.20) return;
        Key(EKeys::W,false);
        Key(EKeys::LeftShift,false);
        Key(EKeys::RightMouseButton,true);
        break;
    case 5:
        if (T<1.30) return;
        Capture(TEXT("Raise"));
        break;
    case 6:
        if (T<1.72) return;
        Capture(TEXT("ADS"));
        ensureAlways(Op->Sight()>.98f);
        break;
    case 7:
        if (T<1.85) return;
        Op->DebugFireOnce();
        ensureAlways(Op->Shots==Before+1 && Op->Ammo()==Loaded-1);
        Start=World.GetTimeSeconds();
        break;
    case 8:
        if (T<.032) return;
        Capture(TEXT("Recoil"));
        break;
    case 9:
        if (T<.098) return;
        Capture(TEXT("Return"));
        break;
    case 10:
        if (T<.85) return;
        Capture(TEXT("Recovery"));
        ensureAlways(Op->Shots==Before+1 && Op->Ammo()==Loaded-1 && Op->Sight()>.98f);
        break;
    case 11:
        if (T<1.) return;
        Key(EKeys::RightMouseButton,false);
        Step=0;
        ++Slot;
        Start=World.GetTimeSeconds();
        return;
    }
    ++Step;
}
#endif
