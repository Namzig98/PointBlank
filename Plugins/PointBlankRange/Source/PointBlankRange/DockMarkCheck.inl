// Optional prelude to the disposable two-process vitals run. Each process
// owns only its local input. The listen server observes the guest's request.
if (CrewVitals && IsNightShift() && ReviewTime>=0 && FParse::Param(FCommandLine::Get(),TEXT("NightMarkCheck")))
{
    const bool Server=HasAuthority();
    const TCHAR* Side=Server?TEXT("Host"):TEXT("Guest");
    if (!Host->CanPlay() || !RaidId.IsValid() || PlayerArray.Num()!=2 || PayoutCrew!=2) return;
    auto* Local=CastChecked<ACoopOperator>(Host->GetPawn());
    ACoopOperator* Caller=Local;
    if (Server)
    {
        for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
            if (*It!=Local && It->GetPlayerState()) { Caller=*It; break; }
        const auto* Guest=Cast<ADock04Controller>(Caller->GetController());
        if (Caller==Local || !Guest || !Guest->CanPlay()) return;
        if (!ensureAlways(GetNetMode()==NM_ListenServer && !Guest->IsLocalController() &&
            Guest->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_")) &&
            Host->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_")))) return;
    }
    else if (!ensureAlways(GetNetMode()==NM_Client && Local->IsLocallyControlled())) return;

    const double Time=GetServerWorldTimeSeconds();
    const FVector Rear=FruitCo::VanLoading+FVector(20,0,150);
    const FRotator Aim=(Rear-Local->EyePosition()).Rotation();
    static bool WayfindingCaptured=false;
    const bool LookingAway=Server && ReviewIndex==4 && ReviewTime-Time>2.45;
    Host->SetControlRotation(Aim+FRotator(0,Server?(LookingAway?-92:-12):ReviewIndex>=3?12:0,0));
    if (ReviewIndex==INDEX_NONE)
    {
        if (!ensureAlways(CrewMarks.IsEmpty())) return;
        ReviewTime=float(Time);
        ReviewIndex=0;
    }
    if (!ReviewIndex)
    {
        if (Time-ReviewTime<1.) return; // Allow normal movement to send the new aim.
        if (!Server) Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::MiddleMouseButton,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        ReviewIndex=Server?2:1;
        return;
    }
    if (ReviewIndex==1)
    {
        if (!Host->NextMarkInput) { ensureAlways(Time-ReviewTime<3.); return; }
        Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::MiddleMouseButton,IE_Released,0.f,false,FPlatformTime::Cycles64()));
        Host->RequestMark(); // Locally suppressed.
        Host->ServerMark(Local->SightDirection());  // Bypass the local gate. Expect one host throttle.
        ReviewIndex=2;
    }
    if (ReviewIndex==2)
    {
        if (CrewMarks.IsEmpty()) { ensureAlways(Time-ReviewTime<6.); return; }
        ReviewTime=CrewMarks[0].Until;
        if (!ensureAlways(ReviewTime-Time>2. && (!Server || ReviewTime-Time<=4.01))) return;
        ReviewIndex=3;
    }
    if (Time<ReviewTime)
    {
        if (!ensureAlways(CrewMarks.Num()==1 && CrewMarks[0].Caller.Get()==Caller &&
            CrewMarks[0].Kind==EDockMark::Van && CrewMarks[0].Until==ReviewTime &&
            FVector::Dist(CrewMarks[0].Point,Rear)<10.)) return;
        if (ReviewIndex==3 && ReviewTime-Time<3.)
        {
            SliceFrame(FString::Printf(TEXT("VS01_Mark_%s_%s.png"),*RaidId.ToString(EGuidFormats::Digits),Side),true,false);
            ReviewIndex=4;
        }
        if (LookingAway && ReviewTime-Time<2.75 && !WayfindingCaptured)
        {
            SliceFrame(TEXT("VS01_Offscreen.png"),true,false);
            WayfindingCaptured=true;
        }
        if (ReviewIndex==4 && ReviewTime-Time<2.25)
        {
            if (Server) EmitStimulus({EDockCue::Smoke,Rear,75,0,.9f});
            ReviewIndex=5;
        }
        if (ReviewIndex==5 && Obscured(Local->EyePosition(),CrewMarks[0].Point))
        {
            SliceFrame(FString::Printf(TEXT("VS01_Hidden_%s_%s.png"),*RaidId.ToString(EGuidFormats::Digits),Side),true,false);
            ReviewIndex=6;
        }
        if (ReviewIndex==6 && !Obscured(Local->EyePosition(),CrewMarks[0].Point)) ReviewIndex=7;
        return;
    }
    if (!ensureAlways(ReviewIndex==7 && CrewMarks.IsEmpty())) return;
    UE_LOG(LogTemp,Display,TEXT("VS01 mark %s verified guest van expired raid=%s"),Side,*RaidId.ToString(EGuidFormats::Digits));
    WayfindingCaptured=false;
    ReviewTime=-1;
    ReviewIndex=INDEX_NONE;
    return;
}
