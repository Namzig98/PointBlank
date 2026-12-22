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
bool InAlley(const FVector& P)
{
    return P.X < -2700 && FMath::Abs(P.Y-Dock04::VanRear.Y)<1200;
}

bool CallBackup(UWorld& World,const FVector& Incident,bool Training)
{
    // Fallback entrances use patrol lanes. Never materialize on top of a crew
    // member, a guard, or a body. If occupied, try again on the next poll.
    const FVector District[]={{2570,330,2},{7080,2040,2},{8400,-430,2},
        {3450,-6850,2},{7300,5850,2},{8000,-6400,2}};
    const FVector Practice[]={{-2360,-1640,2},{-2610,-2380,2},{-1360,-2390,2}};
    const FVector* Points=Training?Practice:District;
    const int Count=Training?UE_ARRAY_COUNT(Practice):UE_ARRAY_COUNT(District);
    int Best=INDEX_NONE;
    double Cost=MAX_dbl;
    for (int I=0;I<Count;++I)
    {
        const FVector P=Points[I];
        double Score=FVector::Dist2D(Incident,P);
        for (TActorIterator<ACoopOperator> It(&World);It;++It)
        {
            if (FVector::Dist2D(It->GetActorLocation(),P)<(Training?450.:950.))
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
            UE_LOG(LogTemp,Display,TEXT("Dock lockdown backup post=13 training=%d"),Training);
            return true;
        }
    return false;
}
}

void ADock04State::RaiseSecurity(FVector Point,bool Loud)
{
    if (!DockSecurity::Enabled(*this) || bSecurityOff || DockSecurity::InAlley(Point) || SecurityLevel>=2) return;
    const float Now=GetServerWorldTimeSeconds();
    SecurityPoint=Point;
    // A lone sound gives the crew a chance to go quiet. Confirmed contact
    // or a second report during that window starts a fixed alarm countdown.
    SecurityLevel=(Loud || (SecurityLevel==1 && Now<EscalateAt))?2:1;
    EscalateAt=Now+(SecurityLevel==1?6.f:12.f);
    if (SecurityLevel==2)
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (!It->bDown) It->Noise(Point,5200,3000,true);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock security level=%d until=%.2f"),int(SecurityLevel),EscalateAt);
}

void ADock04State::TickSecurity(float Dt)
{
    if (!DockSecurity::Enabled(*this)) return;
    if (bSecurityOff)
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
    if (SecurityLevel!=3 || bBackupSent || (IsTraining() && TrainingDoor<3)) return;
    bBackupSent=DockSecurity::CallBackup(*GetWorld(),SecurityPoint,IsTraining());
    SecurityPoll=1.f;
}
