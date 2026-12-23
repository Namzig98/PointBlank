// The input carries only a unit sight direction.
namespace DockMark
{
constexpr double Cooldown=.75, Lifetime=4.;

static bool Live(const ADock04State& State)
{
    return (State.IsNightShift() || State.IsTraining()) && State.bSceneStarted && State.RaidId.IsValid() &&
        !State.Outcome && !State.bLeaving && State.Deadline>State.GetServerWorldTimeSeconds() &&
        State.GetWorld()->NextURL.IsEmpty() && !CombatLab::Active(State.GetWorld());
}

static bool VisibleFrom(const ADock04State& State,const AActor& Observer,const FVector& Eye,const FVector& Point)
{
    FCollisionObjectQueryParams Walls(ECC_WorldStatic);
    Walls.AddObjectTypesToQuery(ECC_WorldDynamic);
    return !State.Obscured(Eye,Point) && !State.GetWorld()->LineTraceTestByObjectType(Eye,Point,Walls,
        FCollisionQueryParams(SCENE_QUERY_STAT(DockMarkView),false,&Observer));
}

static EDockMark Identify(const ADock04State& State,const FHitResult& Hit)
{
    if (const auto* Guard=Cast<ADockGuard>(Hit.GetActor()))
        return Guard->bDown || Guard->Dead?EDockMark::Here:EDockMark::Guard;
    if (Hit.GetActor()!=&State) return EDockMark::Here;
    auto* Part=Cast<UStaticMeshComponent>(Hit.GetComponent());
    if (Part && (Part==State.ServiceDoor || Part==State.EscapeDoor || State.TrainingDoors.Contains(Part) ||
        State.RouteShutters.Contains(Part))) return EDockMark::Door;

    // The solid case and van parts are instances batched by finish. Only name
    // the surface actually hit. Never disclose a box's contents or lock state.
    for (int I=0;I<ActiveBoxes(State);++I)
    {
        const bool Payroll=State.IsNightShift() && I==NightShift::SafeBox;
        const FVector Center=BoxLocation(State,I)-FVector(0,0,Payroll?48:49);
        const FVector Extent=Payroll?FVector(53,62,39):FVector(50,34,38);
        if (FBox::BuildAABB(Center,Extent).IsInsideOrOn(Hit.ImpactPoint))
            return Payroll || State.IsTraining()?EDockMark::Safe:EDockMark::Case;
    }
    const FVector Rear=State.IsNightShift()?FruitCo::VanLoading:Dock04::VanRear;
    const FVector VanCenter=Rear+FVector(State.IsNightShift()?280:-280,0,125);
    return FBox::BuildAABB(VanCenter,FVector(281,113,124)).IsInsideOrOn(Hit.ImpactPoint)?
        EDockMark::Van:EDockMark::Here;
}
}

void ADock04Controller::RequestMark()
{
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextMarkInput || !IsLocalController() || !Op || Op->Life || GetViewTarget()!=Op ||
        !State || !DockMark::Live(*State) || State->CapturesOperatorInput(*this)) return;
    NextMarkInput=Now+DockMark::Cooldown;
    ServerMark(Op->SightDirection());
}

void ADock04Controller::ServerMark_Implementation(FVector_NetQuantizeNormal Sight)
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextMarkRequest)
    {
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("NightMarkCheck")))
            UE_LOG(LogTemp,Display,TEXT("VS01 mark throttled"));
#endif
        return;
    }
    NextMarkRequest=Now+DockMark::Cooldown;
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!CanPlay() || AccountSlot.IsEmpty() || !State || !DockMark::Live(*State) || !Op || Op->Life ||
        Op->GetController()!=this || !ValidSight(*Op,Sight) || State->OperatorAccess(*Op)!=EOperatorAccess::Active) return;

    const FVector Eye=Op->EyePosition(),End=Eye+Sight*State->ShotDistance();
    FHitResult Hit;
    const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(DockMark),false,Op));
    if (Hit.bStartPenetrating) return;
    FVector Point=Blocked?Hit.ImpactPoint:End;
    EDockMark Kind=Blocked?DockMark::Identify(*State,Hit):EDockMark::Here;
    // Dropped parcels and payroll are deliberately non-blocking. Clip the
    // segment at the first blocker before testing their visible mesh bounds.
    const auto CheckLoot=[&](const UStaticMeshComponent* Mesh)
    {
        FVector At,Normal;
        float Time;
        if (Mesh && Mesh->IsVisible() && FMath::LineExtentBoxIntersection(Mesh->Bounds.GetBox(),
            Eye,Point,FVector::ZeroVector,At,Normal,Time))
        {
            Point=At;
            Kind=EDockMark::Loot;
        }
    };
    if (!(State->Progress&Delivered)) CheckLoot(State->Shipment.Get());
    for (const auto& Parcel:State->LooseFinds) CheckLoot(Parcel.Get());
    if ((!Blocked && Kind!=EDockMark::Loot) || State->Obscured(Eye,Point)) return;
    // Keep the centimetre-quantized point on the visible side of the surface.
    if (Kind!=EDockMark::Loot) Point+=Hit.ImpactNormal;
    State->MarkCue(Op,Point.GridSnap(1.),uint8(Kind),float(State->GetServerWorldTimeSeconds()+DockMark::Lifetime));
}

void ADock04State::MarkCue_Implementation(ACoopOperator* Caller,FVector_NetQuantize Point,uint8 Kind,float Until)
{
    if (GetNetMode()==NM_DedicatedServer || !DockMark::Live(*this) || !IsValid(Caller) || Caller->Life ||
        Until<=GetServerWorldTimeSeconds()) return;
    const int Index=CrewMarks.IndexOfByPredicate([Caller](const FDockMark& M){ return M.Caller.Get()==Caller; });
    if (Index!=INDEX_NONE)
    {
        if (CrewMarks[Index].Until>=Until) return;
        CrewMarks.RemoveAt(Index);
    }
    if (CrewMarks.Num()>=4) CrewMarks.RemoveAt(0);
    CrewMarks.Add(FDockMark{Caller,Point,EDockMark(Kind),Until});
    DockSound::Mark(*GetWorld(),Caller->IsLocallyControlled());
}

void ADock04State::TickMarks()
{
    if (CrewMarks.IsEmpty()) return;
    if (!DockMark::Live(*this)) { CrewMarks.Reset(); return; }
    const double Now=GetServerWorldTimeSeconds();
    CrewMarks.RemoveAll([Now](const FDockMark& Mark)
    {
        const auto* Caller=Mark.Caller.Get();
        return Mark.Until<=Now || !Caller || Caller->Life || !Caller->GetPlayerState();
    });
}
