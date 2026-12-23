// Try a real Staff door diversion with the normal seven posts, sight and AI.
// The only setup is moving the solo operator to the Staff landing.
if (FParse::Param(FCommandLine::Get(),TEXT("NightLureCheck")))
{
    if (Count!=1 || !RaidId.IsValid() || ReviewIndex==99) return;
    const FVector Target(-1855,505,214);
    ADockGuard* Desk=nullptr;
    int Posts=0;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (It->Post==0) Desk=*It;
        ++Posts;
    }
    if (!ensureAlways(Posts==7 && Desk && !bDevFreeze)) { ReviewIndex=99; return; }
    if (ReviewIndex<0)
    {
        if (!ensureAlways(Op->TeleportTo({-2780,847,96},FRotator::ZeroRotator))) { ReviewIndex=99; return; }
        Host->SetControlRotation((Target-Op->EyePosition()).Rotation());
        ReviewIndex=0;
        ReviewTime=Now;
        return;
    }
    const double Elapsed=Now-ReviewTime;
    if (!ReviewIndex && Elapsed>.45)
    {
        Host->SetControlRotation((Target-Op->EyePosition()).Rotation());
        Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Q,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        SliceFrame(TEXT("VS01_Lure.png"),true,false);
        ReviewIndex=1;
    }
    if (ReviewIndex==1 && Elapsed>.55)
    {
        Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Q,IE_Released,0.f,false,FPlatformTime::Cycles64()));
        if (!ensureAlways(Host->bBoltSpent && Bolts)) { ReviewIndex=99; return; }
        ReviewIndex=2;
    }
    if (ReviewIndex==2 && !Bolts)
    {
        const bool Heard=Desk->Recall.ContainsByPredicate([](const FGuardRecall& R){return R.Label==TEXT("Clatter");});
        UE_LOG(LogTemp,Display,TEXT("VS01 lure impact heard=%d post=%s focus=%s saw=%d alert=%d"),
            Heard,*Desk->GetActorLocation().ToCompactString(),*Desk->LookPoint().ToCompactString(),Desk->bSaw,int(Desk->Alert));
        if (!ensureAlways(Heard && FVector::Dist2D(Desk->LookPoint(),Target)<100 &&
            Desk->Alert==EDockAlert::Investigate && !Desk->Threat.IsValid() && !Desk->bSaw)) { ReviewIndex=99; return; }
        SegmentStart=FVector::Dist2D(Desk->GetActorLocation(),Target);
        ReviewIndex=3;
    }
    if (ReviewIndex==3 && Elapsed>2.15)
    {
        SliceFrame(TEXT("VS01_LureSearch.png"),true,false);
        ReviewIndex=4;
        return;
    }
    if (ReviewIndex==4)
    {
        const double Closer=SegmentStart-FVector::Dist2D(Desk->GetActorLocation(),Target);
        if (Closer>40. && Desk->Travel==EDockMove::Investigate && !Desk->Reports && !Desk->Threat.IsValid() && SecurityLevel<2)
        {
            Op->Crouch();
            Way=0;
            ReviewIndex=5;
            SegmentStart=Now;
            UE_LOG(LogTemp,Display,TEXT("VS01 lure turn posts=%d guard=0 closer=%.0f"),Posts,Closer);
        }
    }
    if (ReviewIndex==5)
    {
        // A reaction is only useful if we can get past the desk. Walk the
        // actual entrance while the guard is free to recognize the operator.
        const FVector Path[]={{-2440,850,0},{-2440,1100,0},{-2040,1100,0},{-1870,1060,0}};
        const FVector Offset=Path[Way]-Op->GetActorLocation();
        if (Offset.Size2D()>12)
        {
            Host->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
            Op->AddMovementInput(Offset.GetSafeNormal2D(),FMath::Min(1.,Offset.Size2D()/38.));
        }
        else if (++Way==UE_ARRAY_COUNT(Path))
        {
            Host->SetControlRotation((FruitCo::SecurityPanel-Op->EyePosition()).Rotation());
            ensureAlways(Op->bIsCrouched && !bSecurityOff && !DeliveryUntil);
            Host->ServerUse();
            ReviewIndex=6;
            Until=Now+.7;
        }
    }
    if (ReviewIndex==6 && Now>Until-.35)
    {
        SliceFrame(TEXT("VS01_Across.png"),true,false);
        ReviewIndex=7;
    }
    if (ReviewIndex==7 && Now>Until)
    {
        int Shots=0;
        for (TActorIterator<ADockGuard> G(GetWorld());G;++G) Shots+=G->Reports;
        if (ensureAlways(bSecurityOff && SecurityLevel<2 && !Shots && !DeliveryUntil && AlarmSeconds<0 && Host->Health==100))
            UE_LOG(LogTemp,Display,TEXT("VS01 lure verified posts=%d crossed=%.2f panel=off shots=0 alarm=0"),Posts,Now-SegmentStart);
        ReviewIndex=99;
    }
    if ((ReviewIndex<5?Elapsed>6.5:Now-SegmentStart>18.) && ReviewIndex!=99)
    {
        ensureAlwaysMsgf(false,TEXT("Staff lure stage=%d guard=%s travel=%d alert=%d shots=%d"),
            ReviewIndex,*Desk->GetActorLocation().ToCompactString(),int(Desk->Travel),int(Desk->Alert),Desk->Reports);
        ReviewIndex=99;
    }
    return;
}

// -NightBoltCheck, after the disposable profile and crew gates.
// Keep the camera on the partition while testing the real throw and hearing.
if (FParse::Param(FCommandLine::Get(),TEXT("NightBoltCheck")))
{
    if (!RaidId.IsValid() || ReviewIndex==99 || Now<Until) return;
    auto* ThrowPC=Crew[Count>1?1:0];
    auto* ThrowPawn=CastChecked<ACoopOperator>(ThrowPC->GetPawn());
    ADockGuard *Listener=nullptr,*Behind=nullptr,*Paged=nullptr,*Busy=nullptr;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (It->Post==2) Listener=*It;
        if (It->Post==4) Behind=*It;
        if (It->Post==0) Paged=*It;
        if (It->Post==3) Busy=*It;
    }
    if (!ensureAlways(Listener && Behind && Paged && Busy)) { ReviewIndex=99; return; }
    const FVector From(-1270,-120,2),Target(-800,190,170),Page=FruitCo::Guard00_DeliveryCall+FVector(0,0,2);
    if (ReviewIndex<0)
    {
        // Isolate sound from sight, footsteps and patrol decisions. Only this
        // setup positions actors. No reassignment after the bolt leaves.
        bDevFreeze=true;
        Listener->SetActorLocationAndRotation(From,FRotator(0,180,0));
        Behind->SetActorLocation({-840,260,2});
        Paged->SetActorLocation({-1475,-170,2});
        Paged->PageGoal=Page;
        Busy->SetActorLocation({-1545,-65,2});
        // Combat itself triggers the siren on the next security poll.
        // Check its eligibility now, then keep the guard on a lost contact.
        Busy->Transition(EDockAlert::Combat);
        ensureAlways(!Busy->AvailableForDistraction());
        Busy->Transition(EDockAlert::Search);
        Busy->LastVisual=.3f;
        Busy->Focus=FVector(-1900,0,100);
        ensureAlways(Listener->AvailableForDistraction() && !Paged->AvailableForDistraction());
        ThrowPC->SetControlRotation(FRotator(0,180,0));
        ThrowPC->ServerTossBolt(ThrowPawn->SightDirection());
        if (!ensureAlways(!ThrowPC->bBoltSpent && !Bolts && ThrowPC->NextBoltTry>Now)) { ReviewIndex=99; return; }
        ReviewIndex=0;
        Until=Now+.3;
        return;
    }
    if (!ReviewIndex)
    {
        if (!ensureAlways(ThrowPawn->TeleportTo({-1625,90,92},FRotator::ZeroRotator))) { ReviewIndex=99; return; }
        ThrowPC->SetControlRotation(FRotator(0,90,0)); // A wall one metre ahead.
        ThrowPC->ServerTossBolt(ThrowPawn->SightDirection());
        if (!ensureAlways(!ThrowPC->bBoltSpent && !Bolts && ThrowPC->NextBoltTry>Now)) { ReviewIndex=99; return; }
        if (Count>1)
        {
            ReviewIndex=10;
            Until=Now;
            ReviewTime=float(Now);
            return;
        }
        ThrowPC->SetControlRotation((Target-ThrowPawn->EyePosition()).Rotation());
        ReviewIndex=1;
        Until=Now+1.4;
        return;
    }
    if (ReviewIndex==1)
    {
        ThrowPC->SetControlRotation((Target-ThrowPawn->EyePosition()).Rotation());
        ThrowPawn->Life=1;
        ThrowPC->ServerTossBolt(ThrowPawn->SightDirection());
        ThrowPawn->Life=0;
        if (!ensureAlways(!ThrowPC->bBoltSpent && !Bolts && ThrowPC->NextBoltTry<=Now)) { ReviewIndex=99; return; }
        ThrowPC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Q,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        ReviewIndex=10;
        Until=Now+.08;
        return;
    }
    if (ReviewIndex==10)
    {
        if (Count>1 && !ThrowPC->bBoltSpent) { ensureAlways(Now-ReviewTime<6); return; }
        if (Count==1) ThrowPC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Q,IE_Released,0.f,false,FPlatformTime::Cycles64()));
        if (!ensureAlways(ThrowPC->bBoltSpent)) { ReviewIndex=99; return; }
        ThrowPC->ServerTossBolt(ThrowPawn->SightDirection());
        if (!ensureAlways(ThrowPC->bBoltSpent && Bolts && Bolts->Moving.Num()==1 && !Listener->Alerted()))
        { ReviewIndex=99; return; }
        ReviewIndex=2;
        Until=Now+.1;
        return;
    }
    if (ReviewIndex==2)
    {
        if (Count==1) SliceFrame(TEXT("VS01_Bolt.png"),true,false);
        ReviewIndex=3;
        Until=Now+1.65; // Allow the arc, then the delayed response.
        return;
    }
    if (ReviewIndex==3)
    {
        // Repeat well outside the input throttle. No second projectile or cue.
        ThrowPC->ServerTossBolt(ThrowPawn->SightDirection());
        const bool Single=ThrowPC->bBoltSpent && !Bolts && ThrowPC->NextBoltTry<=Now &&
            Listener->Recall.Num()==1 && Listener->Recall[0].Label==TEXT("Clatter");
        const bool Investigating=Listener->Alert==EDockAlert::Investigate &&
            Listener->GetActorLocation().Equals(From,1.) && FVector::Dist(Listener->LookPoint(),Target)<80 &&
            !Listener->bSaw && !Listener->Threat.IsValid() && !Listener->Reports;
        const bool Occluded=!Behind->Alerted() && Behind->Recall.IsEmpty() && !Behind->Threat.IsValid() &&
            !Behind->Reports && !Behind->Clear(Behind->SightOrigin(),Target-FVector(0,3,0));
        const bool Orders=Paged->PageGoal==Page && !Paged->Alerted() && Busy->Alert==EDockAlert::Search &&
            Busy->LookPoint()==FVector(-1900,0,100) && SecurityLevel==1 && EscalateAt>Now && !ClosedRoutes;
        UE_LOG(LogTemp,Display,TEXT("VS01 bolt single=%d investigate=%d occluded=%d orders=%d focus=%s"),
            Single,Investigating,Occluded,Orders,*Listener->LookPoint().ToCompactString());
        const bool HeardReply=Count>1?!Host->bBoltSpent:ThrowPC->GuardLineUntil>GetWorld()->GetTimeSeconds() &&
            (ThrowPC->GuardLine==TEXT("What was that?") || ThrowPC->GuardLine==TEXT("Hold on. I heard something."));
        if (!ensureAlways(Single && Investigating && Occluded && Orders && HeardReply &&
            ThrowPC->NextMurmur>0 && ThrowPC->NextGuardLine<=Now)) { ReviewIndex=99; return; }
        if (Count==1) SliceFrame(TEXT("VS01_BoltReply.png"),true,false);

        // Resume the investigator's normal pathfinding. Delay its next visual
        // scan so a visible test operator cannot influence this movement.
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (*It!=Listener) It->SetActorTickEnabled(false);
        Listener->Scan=5;
        bDevFreeze=false;
        ReviewIndex=4;
        ReviewTime=Now;
        return;
    }
    const double Travelled=FVector::Dist2D(From,Listener->GetActorLocation());
    if (Travelled<20 && Now-ReviewTime<4) return;
    if (Count==1)
    {
        // Tag the moving investigator from the operator's own eye. Compare
        // with the protected side of the solid partition using the HUD query.
        static FVector InitialMark;
        if (ReviewIndex==4)
        {
            const FVector Head=Listener->Body->GetSocketLocation(TEXT("head"))+FVector(0,0,3);
            ThrowPC->SetControlRotation((Head-ThrowPawn->EyePosition()).Rotation());
            ThrowPC->RequestMark();
            if (!ensureAlways(CrewMarks.Num()==1 && CrewMarks[0].Kind==EDockMark::Guard))
            { ReviewIndex=99; return; }
            InitialMark=CrewMarks[0].Point;
            if (!ensureAlways(DockMark::VisibleFrom(*this,*ThrowPawn,ThrowPawn->EyePosition(),InitialMark) &&
                !DockMark::VisibleFrom(*this,*Behind,Behind->SightOrigin(),InitialMark)))
            { ReviewIndex=99; return; }
            ReviewIndex=5;
            SegmentStart=Now;
            return;
        }
        if (Now-SegmentStart<.72) return;
        const double Moved=FVector::Dist2D(InitialMark,Listener->GetActorLocation());
        if (!ensureAlways(CrewMarks.Num()==1 && CrewMarks[0].Point==InitialMark && Moved>=65.))
        { ReviewIndex=99; return; }
        SliceFrame(TEXT("VS01_LastSeen.png"),true,false);
        UE_LOG(LogTemp,Display,TEXT("VS01 mark fixed cm=%.1f partition=blocked"),Moved);
    }
    ReviewIndex=99;
    bDevFreeze=true;
    if (ensureAlways(Listener->Travel==EDockMove::Investigate && Travelled>=20 &&
        FVector::Dist2D(Listener->GetActorLocation(),Target)<FVector::Dist2D(From,Target) &&
        !Listener->bSaw && !Listener->Threat.IsValid() && !Listener->Reports && SecurityLevel==1 && !ClosedRoutes))
        UE_LOG(LogTemp,Display,TEXT("VS01 bolt verified moved=%.1f shots=0"),Travelled);
    return;
}
