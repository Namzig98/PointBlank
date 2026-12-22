namespace Safes
{
constexpr float Cycle=2.4f, Detection=4.f;
struct FSite { int Box; FVector SwitchPoint; };
const FSite Warehouse[]={{NightShift::SafeBox,{-1010,-1620,138}}};
const FSite Practice[]={{0,{-1942,-2160,138}}};
const FSite District[]={{2,{2474,-1300,138}},{9,{10962,-7380,138}}};

TConstArrayView<FSite> Sites(const ADock04State& State)
{
    if (!State.IsExpedition()) return {};
    if (State.IsNightShift()) return Warehouse;
    return State.IsTraining()?TConstArrayView<FSite>(Practice):TConstArrayView<FSite>(District);
}
bool AtIntercom(const ADock04State& State,const ACoopOperator& Op)
{
    return State.IsNightShift() && !State.DeliveryUntil && State.SecurityLevel<2 &&
        InReach(Op,{EJob::Power,NightShift::Intercom,{}});
}
bool AtPanel(const ADock04State& State,const ACoopOperator& Op)
{
    if (State.bSecurityOff || (State.IsNightShift() && State.SecurityLevel>=2)) return false;
    for (const auto& Site:Sites(State))
        if (InReach(Op,{EJob::Power,Site.SwitchPoint,{}})) return true;
    return false;
}
int Nearby(const ADock04State& State,const ACoopOperator& Op)
{
    for (const auto& Site:Sites(State))
        if (Site.Box<ActiveBoxes(State) && !BoxUnlocked(State,Site.Box) &&
            InReach(Op,{EJob::Cash,BoxLocation(State,Site.Box),{}})) return Site.Box;
    return INDEX_NONE;
}
float Phase(double Now,float Start)
{
    return FMath::Fmod(float(FMath::Max(0.,Now-Start)),Cycle)/Cycle;
}
constexpr float Window=.18f;

void Build(FDockBuilder& Map)
{
    using namespace Dock04;
    for (const auto& Site:Sites(*Map.Owner))
    {
        const auto P=Site.SwitchPoint;
        Map.Box(P,{22,85,118},Iron,0,false);
        Map.Box(P+FVector(-12,0,15),{4,74,44},Teal,0,false);
        Map.Box(P+FVector(-16,0,-19),{12,46,16},Amber,0,false);
        Map.Sign(P+FVector(-15,0,17),180,TEXT("CUT"),16,Chalk);
        Map.Sign(P+FVector(0,0,89),180,TEXT("SECURITY"),27,Chalk);
        const auto B=BoxLocation(*Map.Owner,Site.Box);
        if (Map.Owner->IsNightShift())
        {
            // A solid steel pedestal and a recessed inspection face. The payroll
            // case appears on the top ledge when the lock releases.
            const FVector Base=B-FVector(0,0,86);
            Map.Box(Base+FVector(0,0,38),{104,121,76},Iron);
            Map.Box(Base+FVector(-53,0,39),{5,107,63},Tin,0,false);
            Map.Box(Base+FVector(-57,0,39),{7,85,46},Rubber,0,false);
            Map.Sign(Base+FVector(-61,0,39),180,TEXT("PAYROLL"),14,Chalk);
            Map.Box(Base+FVector(0,0,76),{106,123,4},Amber,0,false);
            for (double Side:{-1.,1.})
                Map.Box(Base+FVector(-58,Side*50,39),{8,6,58},Amber,0,false);
        }
        const auto C=B+FVector(0,0,195);
        Map.Box(C+FVector(0,0,23),{8,8,44},Iron,0,false);
        Map.Box(C,{44,35,25},Chalk,0,false);
        Map.Box(C-FVector(0,0,17),{32,28,15},Rubber,0,false);
        Map.Box(C-FVector(0,0,26),{13,13,5},Red,0,false);
        Map.Box(B+FVector(0,0,-4),{44,23,12},Amber,0,false);
        // Broken perimeter marks the camera's watched floor around each safe.
        for (int I=0;I<32;++I)
        {
            const double Yaw=I*360./32;
            const FVector At=B+FRotator(0,Yaw,0).Vector()*260.-FVector(0,0,85);
            Map.Box(At,{6,26,1},Amber,Yaw,false);
        }
    }
}

constexpr float DrillSeconds=22.f;
int Slot(const ADock04State& State,int Box)
{
    return Sites(State).IndexOfByPredicate([Box](const FSite& Site){ return Site.Box==Box; });
}
bool Running(const ADock04State& State,int Box)
{
    const int I=Slot(State,Box);
    return State.DrillEnds.IsValidIndex(I) && State.DrillEnds[I]>0;
}
bool Interact(ADock04State& State,ADock04Controller& PC,ACoopOperator& Op,bool Drill)
{
    if (!State.HasAuthority() || !State.IsExpedition() || Op.Life || State.Outcome || State.bLeaving ||
        State.Deadline<=State.GetServerWorldTimeSeconds()) return false;
    if (!Drill && AtIntercom(State,Op))
    {
        State.PageReceiving();
        return true;
    }
    if (!Drill && AtPanel(State,Op))
    {
        State.bSecurityOff=true;
        if (!State.IsNightShift())
        {
            State.SecurityLevel=0;
            State.EscalateAt=0;
        }
        State.ApplyProgress();
        State.ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock security panel disabled"));
        return true;
    }
    const int Index=Nearby(State,Op);
    if (Index<0 || Op.bReloading) return false;
    if (Running(State,Index)) return true;
    const float Now=State.GetServerWorldTimeSeconds();
    const auto Point=BoxLocation(State,Index);
    if (Drill)
    {
        State.DevDrillSeconds=DockDev::For(State).Drill;
        State.DrillEnds[Slot(State,Index)]=Now+State.DevDrillSeconds;
        PC.DialBox=INDEX_NONE;
        State.ApplyProgress();
        State.ForceNetUpdate();
        State.RaiseSecurity(Point,true);
        State.EmitStimulus({EDockCue::Drill,Point,4000,2400});
        UE_LOG(LogTemp,Display,TEXT("Drill started box=%d end=%.2f"),Index,Now+State.DevDrillSeconds);
        return true;
    }
    else if (!(PC.Kit&HQ::PickKit)) return true;
    else if (PC.DialBox!=Index)
    {
        PC.DialBox=Index;
        PC.DialStart=Now;
        PC.ForceNetUpdate();
        return true;
    }
    else if (FMath::Abs(Phase(Now,PC.DialStart)-.5f)>Window)
    {
        PC.DialStart=Now;
        PC.ForceNetUpdate();
        State.RaiseSecurity(Point,false);
        return true;
    }
    // Live deployments already removed issued items from the saved stash.
    // Training borrows the loadout, so persist only the successful opener's pick.
    if (State.IsTraining())
    {
        auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(PC.AccountSlot,0));
        if (!Bank || !(Bank->Stock&Bank->Kit&HQ::PickKit))
        {
            PC.ClientPackNotice(TEXT("Cannot verify pick. Use the drill."));
            return true;
        }
        Bank->Stock&=~HQ::PickKit;
        Bank->Kit&=~HQ::PickKit;
        if (!UGameplayStatics::SaveGameToSlot(Bank,PC.AccountSlot,0))
        {
            PC.ClientPackNotice(TEXT("Save failed. Pick retained. Try again."));
            return true;
        }
    }
    // The case contact is wired separately from the mechanical lock.
    if (State.IsNightShift() && !State.bSecurityOff) State.RaiseSecurity(Point,true);
    PC.Kit&=~HQ::PickKit;
    PC.Stock&=~HQ::PickKit;
    State.OpenSafes|=uint16(1u<<Index);
    if (State.IsNightShift()) State.ApplyProgress();
    State.ForceNetUpdate();
    PC.DialBox=INDEX_NONE;
    PC.ForceNetUpdate();
    PC.ClientInspect();
    UE_LOG(LogTemp,Display,TEXT("Safe opened box=%d drill=%d"),Index,Drill);
    return true;
}
}

void ADock04Controller::ServerDrill_Implementation()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (State && Op) Safes::Interact(*State,*this,*Op,true);
}

void ADock04State::UpdateShutters()
{
    // The two leaves of the training exit exchange together. Wait for
    // anyone in the opening, including a downed crew member, to clear it.
    uint8 Next=ClosedRoutes;
    const bool Lock=SecurityLevel==3 && (IsNightShift() || !bSecurityOff) && (!IsTraining() || TrainingDoor==3);
    for (int I=0;I<RouteShutters.Num();++I)
    {
        if (bool(Next&(1<<I))==Lock) continue;
        auto* Closing=Lock?RouteShutters[I].Get():EscapeDoor.Get();
        if (Closing)
        {
            const FBox Zone=Closing->Bounds.GetBox().ExpandBy(70.);
            bool Occupied=false;
            for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
                Occupied|=Zone.IsInsideOrOn(It->GetActorLocation());
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
                Occupied|=!It->bDown && Zone.IsInsideOrOn(It->GetActorLocation());
            if (Occupied) continue;
        }
        Next^=1<<I;
    }
    if (Next==ClosedRoutes) return;
    ClosedRoutes=Next;
    ApplyProgress();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Lockdown route mask=%d"),ClosedRoutes);
}

void ADock04State::SendDrillGuard(int Slot)
{
    constexpr float Wave[]={1.f,6.f,12.5f};
    auto& PushCount=DrillPushes[Slot];
    const float Now=GetServerWorldTimeSeconds();
    if (PushCount>=UE_ARRAY_COUNT(Wave) || Now<PushRetry[Slot] ||
        DrillEnds[Slot]-Now>DevDrillSeconds-Wave[PushCount]*(DevDrillSeconds/Safes::DrillSeconds) || bLeaving || Deadline<=Now) return;
    PushRetry[Slot]=Now+.5f;
    const FVector Training[]={{-1510,-1460,2},{-1700,-2370,2},{-2220,-1630,2},{-2400,-2110,2}};
    const FVector Office[]={{3090,-2060,2},{2230,-430,2},{3650,-1910,2},{1950,-1880,2}};
    const FVector Depot[]={{8930,-6450,2},{9910,-8330,2},{11290,-6270,2},{9270,-7580,2}};
    const FVector* Points=IsTraining()?Training:Slot?Depot:Office;
    const int Box=Safes::Sites(*this)[Slot].Box;
    const FVector Site=BoxLocation(*this,Box);
    if (IsNightShift())
    {
        // The drill redirects up to two available defenders. A dead post
        // stays empty. Avoid pulling a guard away from an active firefight.
        if (PushCount>=2) return;
        ADockGuard* Closest=nullptr;
        double Best=MAX_dbl;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (It->Post>=13 || It->bDown || It->Dead || It->bSaw || It->Alert==EDockAlert::Combat ||
                It->Duty!=EDockDuty::Defend || It->UsingGantry() || It->DrillOrderUntil>0 ||
                It->bAnsweredDrill || It->DroppedGun || It->Stance.Grounded) continue;
            const double Range=FVector::Dist2D(It->GetActorLocation(),Site);
            if (Range<Best) { Best=Range; Closest=*It; }
        }
        if (Closest)
        {
            Closest->bAnsweredDrill=true;
            Closest->Route.Reset();
            Closest->DrillGoal=PushCount?FVector(1560,-205,2):FVector(1460,185,2);
            Closest->DrillOrderUntil=GetWorld()->GetTimeSeconds()+DrillEnds[Slot]-Now;
            ++PushCount;
            UE_LOG(LogTemp,Display,TEXT("NS01 drill redirected post=%d"),Closest->Post);
        }
        return;
    }
    const FVector Goal=IsTraining()?FVector(-500,ClosedRoutes?-1390:-2190,2):
        Slot?FVector(10450,-7670,2):FVector(2970,-1060,2);
    for (int I=0;I<4;++I)
    {
        const FVector P=Points[(PushCount+I)%4];
        bool Clear=true;
        for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
        {
            if (FVector::Dist2D(P,It->GetActorLocation())<(IsTraining()?600.:800.) ||
                (!It->Life && !GetWorld()->LineTraceTestByChannel(It->GetPawnViewLocation(),
                    P+FVector(0,0,145),ECC_Visibility,FCollisionQueryParams(NAME_None,false,*It))))
                { Clear=false; break; }
        }
        if (!Clear || GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,91),
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(43,88))) continue;
        const int Post=14+Slot*3+PushCount;
        ADockGuard::SpawnPost(*GetWorld(),Post,P,P+FVector(0,80,0),(Site-P).Rotation().Yaw);
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (It->Post==Post)
            {
                It->Noise(Site,6000,6000,true);
                It->DrillGoal=Goal;
                It->DrillOrderUntil=DrillEnds[Slot];
                ++PushCount;
                UE_LOG(LogTemp,Display,TEXT("Drill push box=%d post=%d start=%s"),Box,Post,*P.ToCompactString());
                return;
            }
    }
}

void ADock04State::TickHeist(float Dt)
{
    TickSecurity(Dt);
    CameraPoll-=Dt;
    if (CameraPoll>0) return;
    CameraPoll=.1f;
    UpdateShutters();
    for (int I=0;I<DrillEnds.Num();++I)
    {
        if (DrillEnds[I]<=0) continue;
        if (GetServerWorldTimeSeconds()<DrillEnds[I])
        {
            if (DockSecurity::Enabled(*this)) SendDrillGuard(I);
            continue;
        }
        const int Box=Safes::Sites(*this)[I].Box;
        DrillEnds[I]=0;
        OpenSafes|=uint16(1u<<Box);
        ApplyProgress();
        ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Drill finished box=%d now=%.2f"),Box,GetServerWorldTimeSeconds());
    }
    for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
    {
        auto* Op=Cast<ACoopOperator>(It->GetPawn());
        if (It->DialBox>=0 && (!Op || Op->Life || Safes::Running(*this,It->DialBox) || Safes::Nearby(*this,*Op)!=It->DialBox)) It->DialBox=INDEX_NONE;
        bool Watching=false;
        if (Op && !Op->Life && !bSecurityOff && !bLeaving && SecurityLevel<2 && DockSecurity::Enabled(*this))
        {
            const FVector At=Op->GetActorLocation();
            if (IsNightShift() && FMath::Abs(At.X+2234)<98 && FMath::Abs(At.Y-100)<280 && At.Z<360)
            {
                RaiseSecurity(At,true);
                UE_LOG(LogTemp,Display,TEXT("NS02 loading beam crossed"));
            }
            for (const auto& Site:Safes::Sites(*this))
            {
                if (Site.Box>=ActiveBoxes(*this)) continue;
                const auto B=BoxLocation(*this,Site.Box);
                if (FVector::DistSquared2D(B,Op->GetActorLocation())>260.*260.) continue;
                if (!GetWorld()->LineTraceTestByChannel(B+FVector(0,0,165),Op->GetPawnViewLocation(),
                    ECC_Visibility,FCollisionQueryParams(NAME_None,false,Op))) Watching=true;
            }
        }
        if (!Watching) It->WatchedSince=-1;
        else if (It->WatchedSince<0) It->WatchedSince=GetServerWorldTimeSeconds();
        else if (GetServerWorldTimeSeconds()-It->WatchedSince>=DockDev::For(*this).Camera)
            RaiseSecurity(Op->GetActorLocation(),true);
    }
}
