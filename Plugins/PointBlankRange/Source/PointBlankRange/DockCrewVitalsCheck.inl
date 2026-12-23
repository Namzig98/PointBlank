// UI-02. The normal Garage driver joins and dispatches two disposable profiles.
// Host is the LOCAL controller on each process. Only the listen server can
// inspect the patient's controller. The guest uses the same pawn as the HUD.
if (CrewVitals && IsGarage() && Host->bReady && ReadyCount==2 && PlayerArray.Num()==2)
{
    static const double ReadyAt=GetWorld()->GetTimeSeconds();
    const double ReadyDuration=GetWorld()->GetTimeSeconds()-ReadyAt;
    if (ReadyDuration>.65 && ReviewIndex==INDEX_NONE)
    {
        FString Profile;
        FParse::Value(FCommandLine::Get(),TEXT("DockProfile="),Profile);
        if (!ensureAlways(Profile.StartsWith(TEXT("Test_Night_")) && Profile.Len()==25 && Contract==6)) return;
        SliceFrame(FString::Printf(TEXT("UI02_Ready_%s.png"),*Profile),true,false);
        ReviewIndex=0;
    }
    if (HasAuthority() && ReadyDuration>2.) Host->ServerStation(4,1);
    return;
}
if (CrewVitals && IsNightShift())
{
    static constexpr struct { const TCHAR* Name; int HP,Life; } VitalFrames[]={
        {TEXT("Healthy"),100,0},{TEXT("Hit"),88,0},{TEXT("Critical"),28,0},
        {TEXT("Down"),0,1},{TEXT("Rescued"),48,0},{TEXT("DownAgain"),0,1},
        {TEXT("Dead"),0,2},{TEXT("Leaving"),0,2},{TEXT("Receipt"),0,2}};
    const bool Server=HasAuthority();
    const TCHAR* Side=Server?TEXT("Host"):TEXT("Guest");
    if (ReviewIndex>=int(UE_ARRAY_COUNT(VitalFrames)) || !Host->CanPlay() || !RaidId.IsValid() ||
        PlayerArray.Num()!=2 || PayoutCrew!=2) return;
    auto* Local=CastChecked<ACoopOperator>(Host->GetPawn());
    ACoopOperator* Peer=nullptr;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
        if (*It!=Local && It->GetPlayerState()) { Peer=*It; break; }
    if (!Peer || !Peer->GearMask()) return;

    auto* Patient=Server?Local:Peer;
    auto* Helper=Server?Peer:Local;
    auto* Guest=Cast<ADock04Controller>(Helper->GetController());
    if (!Guest || !Guest->CanPlay()) return;
    if (Server)
    {
        if (!Host->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_")) ||
            !Guest->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
        // NightCheck omits the survival tick unless the live patrols are deployed.
        TickSurvival(GetWorld()->GetDeltaSeconds());
    }
    const double Time=GetServerWorldTimeSeconds();
    if (ReviewIndex==INDEX_NONE)
    {
        if (!ensureAlways(Server?GetNetMode()==NM_ListenServer && !Guest->IsLocalController():
            GetNetMode()==NM_Client && !Patient->GetController())) return;
        if (Server)
        {
            if (!ensureAlways(Host->Kit==3 && Guest->Kit==3 && Host->Health==100 &&
                Patient->TeleportTo({-4840,1575,-28},FRotator::ZeroRotator) &&
                Helper->TeleportTo({-4840,1710,-28},FRotator::ZeroRotator))) return;
        }
        if (FVector::Dist2D(Helper->GetActorLocation(),FVector(-4840,1710,-28))>40) return;
        Host->SetControlRotation((Peer->GetActorLocation()-Local->GetActorLocation()).Rotation());
        ReviewIndex=0;
    }
    // One run per process. Hold each view so the next gameplay action never
    // overwrites a requested screenshot or collapses the replicated transition.
    static double Since=0,Expiry=0;
    static bool Captured=false;
    const auto& Expected=VitalFrames[ReviewIndex];
    if (!Captured)
    {
        const bool Matches=Patient->Condition==Expected.HP && Patient->Life==Expected.Life &&
            (Expected.Life==1?Patient->RescueEnd>Time:Patient->RescueEnd==0) &&
            (!Server || Host->Health==Expected.HP) && Guest->Health==100 && !Helper->Life;
        if (!Matches || (ReviewIndex>=7 && (!bLeaving || Passengers!=1 || CargoValue()!=9000)) ||
            (ReviewIndex==8 && (Outcome!=1 || Host->ReportAge<.95f || Host->SettledRuns!=1 ||
                Host->ExitResult!=(Server?3:1) || Host->Payout!=(Server?2250:5100) ||
                Host->Balance!=Host->Payout || Host->StyleBonus!=(Server?0:600) || CrewPaid!=7350)))
        {
            Since=0;
            return;
        }
        if (!Since) Since=Time;
        if (Time-Since<.45) return;
        if (!ensureAlways((ReviewIndex==8)==(Outcome!=0))) return;
        SliceFrame(FString::Printf(TEXT("UI02_%s_%s_%s.png"),*RaidId.ToString(EGuidFormats::Digits),Side,Expected.Name),true,false);
        UE_LOG(LogTemp,Display,TEXT("UI02 vitals %s %s hp=%d life=%d"),Side,Expected.Name,int(Patient->Condition),int(Patient->Life));
        Captured=true;
    }
    if (Time-Since<(Server?1.9:1.0)) return;
    if (ReviewIndex==8)
    {
        if (Server)
        {
            // Replay each receipt and check both journals. Cash and extraction
            // credit must be unchanged even when settlement is delivered twice.
            for (ADock04Controller* Member:{Host,Guest})
            {
                Member->SettleRaid(*this);
                const auto* Bank=UDockBank::LoadExisting(Member->AccountSlot);
                const int Award=Member==Host?2250:5100;
                if (!ensureAlways(Bank && Bank->Receipts.Num()==1 && Bank->Receipts.Contains(RaidId) &&
                    Bank->SettledRuns==1 && Bank->Extractions==(Member==Guest?1:0) && Bank->Cash==Award &&
                    Member->Balance==Award && Member->Payout==Award && !Member->bBankError)) return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("UI02 vitals %s verified payout=%d total=%d raid=%s"),
            Side,Host->Payout,CrewPaid,*RaidId.ToString(EGuidFormats::Digits));
    }
    else if (Server)
    {
        if (ReviewIndex==3)
        {
            if (Patient->Life) return; // Only the real guest initiates rescue.
            if (!ensureAlways(Host->Health==48 && !Guest->TryRevive())) return;
        }
        else if (ReviewIndex==5)
        {
            if (!ensureAlways(Patient->RescueEnd==Expiry && Expiry>Time)) return;
            Host->GuardHit(Patient->EyePosition()+FVector(400,0,0));
            if (!ensureAlways(Patient->RescueEnd==Expiry)) return;
        }
        else if (ReviewIndex==6)
        {
            if (!ensureAlways(Time>=Expiry && !Guest->TryRevive())) return;
            // Stage payroll at the van, then use real packing, delivery and
            // the 15-second departure. Do not write payout or outcome fields.
            bSecurityOff=true;
            OpenSafes|=NightShift::Unlocked;
            if (!ensureAlways(Helper->TeleportTo(FruitCo::VanLoading+FVector(-105,0,96),FRotator::ZeroRotator))) return;
            DropPoint=Helper->GetActorLocation();
            Guest->ServerPack(uint8(EJob::Cash),false);
            Guest->ServerUse();
            if (!ensureAlways(LoadedCount()==1 && CargoValue()==9000)) return;
            Patient->DebugCycleView(Host);
            if (!ensureAlways(Host->GetViewTarget()==Helper)) return;
        }
        else if (ReviewIndex<5)
        {
            const int TestHits=ReviewIndex==0?1:ReviewIndex==1?5:ReviewIndex==2?3:4;
            for (int Hit=0;Hit<TestHits;++Hit) Host->GuardHit(Patient->EyePosition()+FVector(400,0,0));
            if (Patient->Life)
            {
                Expiry=Patient->RescueEnd;
                if (!ensureAlways(FMath::Abs(Expiry-Time-25.)<.05)) return;
            }
        }
    }
    else if (ReviewIndex==3)
    {
        if (Patient->RescueEnd-Time>22.) return;
        Guest->ServerUse();
        Guest->ServerUse();
    }
    else if (ReviewIndex==6)
    {
        if (!LoadedCount() || !AtVan(*Helper)) return;
        Guest->ServerDepart();
        Guest->ServerDepart();
    }
    Captured=false;
    Since=0;
    ++ReviewIndex;
    return;
}
