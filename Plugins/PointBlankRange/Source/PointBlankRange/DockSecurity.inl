namespace DockSecurity
{
bool Enabled(const ADock04State& State)
{
    if (!State.HasAuthority() || !State.IsExpedition() || State.Outcome || State.bLeaving ||
        State.Deadline<=State.GetServerWorldTimeSeconds()) return false;
    static const bool TestOptIn=!FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) ||
        FParse::Param(FCommandLine::Get(),TEXT("SecurityCheck"));
    return TestOptIn;
}

// The van alley is never a destination for a security response.
bool InAlley(const FVector& P,bool Night)
{
    if (Night) return P.Y>2030 && P.X< -2200;
    return P.X < -2700 && FMath::Abs(P.Y-Dock04::VanRear.Y)<1200;
}

bool CallTrainingBackup(UWorld& World,const FVector& Incident)
{
    // Fallback entrances use patrol lanes. Never materialize on top of a crew
    // member, a guard, or a body. If occupied, try again on the next poll.
    const FVector Points[]={{-2360,-1640,2},{-2610,-2380,2},{-1360,-2390,2}};
    const int Count=UE_ARRAY_COUNT(Points);
    int Best=INDEX_NONE;
    double Cost=MAX_dbl;
    for (int I=0;I<Count;++I)
    {
        const FVector P=Points[I];
        double Score=FVector::Dist2D(Incident,P);
        for (TActorIterator<ACoopOperator> It(&World);It;++It)
        {
            if (FVector::Dist2D(It->GetActorLocation(),P)<450.)
            {
                Score=MAX_dbl;
                break;
            }
            if (!It->Life && !World.LineTraceTestByChannel(It->GetPawnViewLocation(),
                P+FVector(0,0,130),ECC_Visibility,FCollisionQueryParams(NAME_None,false,*It))) Score+=4000;
        }
        if (Score>=Cost || World.OverlapBlockingTestByChannel(P+FVector(0,0,91),
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(43,88))) continue;
        Best=I;
        Cost=Score;
    }
    if (Best==INDEX_NONE) return false;
    const FVector Start=Points[Best];
    ADockGuard::SpawnPost(World,13,Start,Start+FVector(0,80,0),(Incident-Start).Rotation().Yaw);
    for (TActorIterator<ADockGuard> It(&World);It;++It)
        if (It->Post==13)
        {
            It->Noise(Incident,24000,24000,true);
            UE_LOG(LogTemp,Display,TEXT("Dock lockdown backup post=13 training=1"));
            return true;
        }
    return false;
}
}

// One false truck call per shift. Pull only idle staff. They still see,
// hear and physically move through the building, and can abandon the call.
void ADock04State::PageReceiving()
{
    if (!IsNightShift() || !DockSecurity::Enabled(*this) || DeliveryUntil>0 || SecurityLevel>=2) return;
    DeliveryUntil=GetServerWorldTimeSeconds()+DockDev::For(*this).Delivery;
    int PagedStaff=0;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (It->bDown || It->Alerted() || It->Duty!=EDockDuty::Defend) continue;
        switch (It->Post)
        {
            case 0: It->PageGoal=FruitCo::Guard00_DeliveryCall+FVector(0,0,2); break;
            case 4: It->PageGoal=FruitCo::Guard04_DeliveryCall+FVector(0,0,2); break;
            // Round the corner into Receiving so the delivery post does not watch the locker exit.
            case 6: It->PageGoal=FruitCo::Guard06_DeliveryCall+FVector(380,-440,2); break;
            case 12: It->PageGoal=FruitCo::Guard12_DeliveryCall+FVector(0,0,2); break;
            default: continue;
        }
        It->Route.Reset();
        It->Goal=It->GetActorLocation();
        It->Hold=It->Post==0?1.1f:.15f;
        It->Decision=0;
        ++PagedStaff;
    }
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("NS02 receiving call staff=%d"),PagedStaff);
}

void ADock04State::CallNightBackup()
{
    if (!HasAuthority() || !IsNightShift() || !ServiceDoor || bBackupSent || SecurityLevel!=3) return;
    // Consume the one dispatch even on a veto. A crew checking the door
    // must never cause a delayed spawn when they turn their backs.
    bBackupSent=true;
    const FVector Starts[]={FruitCo::Reinforcement_1+FVector(0,0,2),FruitCo::Reinforcement_2+FVector(0,0,2)};
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
    {
        const FVector At=It->GetActorLocation();
        const FCollisionQueryParams Sight(NAME_None,false,*It);
        for (const FVector& P:Starts)
        {
            if (FVector::Dist2D(At,NightShift::ServiceEntry)<1250 || FVector::Dist2D(P,At)<1550 ||
                !GetWorld()->LineTraceTestByChannel(It->GetPawnViewLocation(),P+FVector(0,0,155),ECC_Visibility,Sight))
            {
                UE_LOG(LogTemp,Display,TEXT("NS01 dispatch skipped occupied or exposed service entrance"));
                return;
            }
        }
    }
    for (const FVector& P:Starts)
        if (GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,91),FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeCapsule(43,88))) return;

    for (int I=0;I<2;++I)
    {
        const FVector Goal=I?FVector(1650,1320,2):FVector(1910,1050,2);
        ADockGuard::SpawnPost(*GetWorld(),13+I,Starts[I],Goal,180);
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (It->Post!=13+I) continue;
            It->A=Goal;
            It->B=Goal+FVector(0,-164,0);
            It->DrillGoal=Goal;
            It->DrillOrderUntil=GetWorld()->GetTimeSeconds()+26.;
            It->Hold=.6f+1.1f*I;
            break;
        }
    }
    bServiceOpen=true;
    ApplyProgress();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("NS01 lockdown service dispatch guards=2"));
}

void ADock04State::RaiseSecurity(FVector Point,bool Loud)
{
    if (!DockSecurity::Enabled(*this) || (bSecurityOff && !IsNightShift()) || DockSecurity::InAlley(Point,IsNightShift()) || SecurityLevel>=2) return;
    const float Now=GetServerWorldTimeSeconds();
    SecurityPoint=Point;
    // A lone sound gives the crew a chance to go quiet. Confirmed contact
    // or a second report during that window starts a fixed alarm countdown.
    SecurityLevel=(Loud || (SecurityLevel==1 && Now<EscalateAt))?2:1;
    if (IsNightShift() && SecurityLevel==2 && AlarmSeconds<0)
        AlarmSeconds=FMath::Max(0,FMath::FloorToInt(Now-RaidStartedAt));
    EscalateAt=Now+(SecurityLevel==1?6.f:DockDev::For(*this).Alarm);
    if (SecurityLevel==2 && IsNightShift() && !bSecurityOff &&
        Finds.IsValidIndex(OffBooks::Index) && Finds[OffBooks::Index].Type==OffBooks::Live) DyeAt=Now+90.f;
    if (SecurityLevel==2)
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (It->bDown) continue;
            // The siren alerts distant posts without broadcasting a target.
            if (IsNightShift())
            {
                if (!It->Alerted()) It->Noise(Point,2200,1050,false);
            }
            else It->Noise(Point,5200,3000,true);
        }
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock security level=%d until=%.2f"),int(SecurityLevel),EscalateAt);
}

void ADock04State::TickSecurity(float Dt)
{
    if (!DockSecurity::Enabled(*this)) return;
    if (bSecurityOff && !IsNightShift())
    {
        if (SecurityLevel || EscalateAt)
        {
            SecurityLevel=0;
            EscalateAt=0;
            ForceNetUpdate();
        }
        return;
    }
    SecurityPoll-=Dt;
    if (SecurityPoll>0) return;
    SecurityPoll=.2f;
    const float Now=GetServerWorldTimeSeconds();
    if (SecurityLevel==1 && Now>=EscalateAt)
    {
        SecurityLevel=0;
        EscalateAt=0;
        ForceNetUpdate();
    }
    if (SecurityLevel<2)
    {
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (It->bDown) continue;
            if (It->Alert==EDockAlert::Combat)
            {
                RaiseSecurity(It->GetActorLocation(),true);
                break;
            }
            if (!SecurityLevel && (It->Alert==EDockAlert::Suspicious || It->Alert==EDockAlert::Investigate))
                RaiseSecurity(It->GetActorLocation(),false);
        }
        return;
    }
    if (SecurityLevel==2 && Now>=EscalateAt)
    {
        SecurityLevel=3;
        EscalateAt=0;
        ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock security lockdown"));
    }
    if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("NightPressure"))) return;
    if (SecurityLevel!=3 || bBackupSent || (IsTraining() && TrainingDoor<3)) return;
    if (IsNightShift()) { CallNightBackup(); return; }
    bBackupSent=DockSecurity::CallTrainingBackup(*GetWorld(),SecurityPoint);
    SecurityPoll=1.f;
}

// A single radio order when the safe opens under lockdown. Surviving staff
// have to reach the corridor on foot. Clearing it first can buy a clean exit.
void ADock04State::CoverDispatch()
{
    bExitOrdered=true;
    const FVector PostPoint(-350,1290,2);
    TArray<ADockGuard*> Available;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (It->Post>=13 || It->bDown || It->Dead || It->bSaw || It->Duty!=EDockDuty::Defend ||
            It->Alert==EDockAlert::Combat || It->UsingGantry() || It->DrillOrderUntil>0 ||
            It->DroppedGun || It->Stance.Grounded || It->Stance.Knee || It->bAnsweredDrill) continue;
        Available.Add(*It);
    }
    Available.Sort([PostPoint](const ADockGuard& L,const ADockGuard& R)
    {
        return FVector::DistSquared(L.GetActorLocation(),PostPoint)<FVector::DistSquared(R.GetActorLocation(),PostPoint);
    });
    for (auto* G:Available)
    {
        if (!G->Navigate(EDockMove::Patrol,PostPoint)) continue;
        G->DrillGoal=PostPoint;
        G->DrillOrderUntil=GetWorld()->GetTimeSeconds()+32.f;
        G->bCoverExit=true;
        UE_LOG(LogTemp,Display,TEXT("NS04 dispatch cover post=%d"),G->Post);
        return;
    }
}
