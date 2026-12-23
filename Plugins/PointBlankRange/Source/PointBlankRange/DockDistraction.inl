// One loose bolt per deployed operator. Both the controller and the flight
// list belong to this expedition. A revive keeps the original controller.
struct FDockBolts
{
    struct FThrow
    {
        static constexpr double HalfGravity=490.; // cm/s², same on every peer
        uint8 Id=0;
        FVector Start,Velocity;
        float Flight=0,Age=0;
        TWeakObjectPtr<ACoopOperator> Thrower;
        TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;

        FVector At(float Seconds) const
        {
            return Start+Velocity*Seconds-FVector(0,0,HalfGravity*Seconds*Seconds);
        }

        // The same curved sweep checks the release and the live route. Recheck
        // during flight so a closing shutter can intercept a throw.
        bool Sweep(UWorld& World,float Until,FHitResult& Hit,float* ContactTime=nullptr) const
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(DockBolt),false,Thrower.Get());
            for (float T=Age;T<Until;)
            {
                const float Next=FMath::Min(T+1.f/40.f,Until);
                if (World.SweepSingleByChannel(Hit,At(T),At(Next),FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeSphere(2.5f),Query))
                {
                    if (ContactTime) *ContactTime=FMath::Lerp(T,Next,Hit.Time);
                    return true;
                }
                T=Next;
            }
            return false;
        }

        bool Aim(ACoopOperator& Op,FVector Forward,float& ContactTime)
        {
            UWorld& World=*Op.GetWorld();
            const FVector Eye=Op.EyePosition();
            if (Forward.ContainsNaN() || Forward.Z>.35 || Eye.ContainsNaN()) return false;
            Thrower=&Op;
            const FVector Right=FVector::UpVector.Cross(Forward).GetSafeNormal();
            Start=Eye+Forward*30.-Right*15.-FVector(0,0,24);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(DockBoltRelease),false,&Op);
            if (World.SweepTestByChannel(Eye,Start,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(2.5f),Query)) return false;

            // Aim at a nearby surface. A level throw into an open lane falls
            // to the floor at the end of a ten-metre toss.
            FHitResult Hit;
            const FVector End=Eye+Forward*1000.;
            if (!World.LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Query) &&
                !World.LineTraceSingleByChannel(Hit,End,End-FVector(0,0,450),ECC_Visibility,Query)) return false;
            if (Hit.bStartPenetrating || FVector::Dist2D(Eye,Hit.ImpactPoint)<140.) return false;

            const FVector Delta=Hit.ImpactPoint-Start;
            Flight=FMath::Clamp(float(Delta.Size()/1050.)+.14f,.34f,1.12f);
            Velocity=Delta/Flight+FVector(0,0,HalfGravity*Flight);
            if (!Sweep(World,Flight,Hit,&ContactTime) || Hit.bStartPenetrating) return false;
            return FVector::Dist2D(Eye,Hit.Location)>=140. && !DockSecurity::InAlley(Hit.Location,true)
                && !Cast<ACoopOperator>(Hit.GetActor()) && !Cast<ADockGuard>(Hit.GetActor());
        }
    };

    TArray<FThrow> Moving;

    static bool Available(const ADock04State& State,const ADock04Controller& PC,const ACoopOperator& Op)
    {
        return !State.bLeaving && !PC.bBoltSpent && !Op.Life && PC.Health>0 && !Op.bReloading &&
            State.Driller!=&Op && PC.HealEnd<=0 && PC.DialBox<0 && !PC.Searching && !PC.PendingSearch &&
            !State.CapturesOperatorInput(PC) && State.OperatorAccess(Op)==EOperatorAccess::Active;
    }

    static void Launch(ADock04State& State,FThrow Bolt)
    {
        if (!State.Bolts) State.Bolts=MakeShared<FDockBolts>();
        auto& Live=State.Bolts->Moving.Add_GetRef(Bolt);
        if (State.GetNetMode()==NM_DedicatedServer) return;

        // Two instances of the existing impact cylinder form the shank and head.
        auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        if (!Cylinder) return;
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(&State,NAME_None,RF_Transient);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetStaticMesh(Cylinder);
        Mesh->SetWorldLocation(Live.Start);
        Mesh->AddInstance(FTransform(FRotator::ZeroRotator,FVector::ZeroVector,FVector(.018,.018,.074)));
        Mesh->AddInstance(FTransform(FRotator::ZeroRotator,FVector(0,0,4),FVector(.04,.04,.016)));
        if (auto* Finish=SceneFinish::Material(TEXT("Hardware"),Cylinder->GetMaterial(0)))
        {
            auto* Mat=UMaterialInstanceDynamic::Create(Finish,Mesh);
            SceneFinish::Coat(*Mat,SceneFinish::Surface::Steel);
            Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.52f,.48f,.39f));
            Mesh->SetMaterial(0,Mat);
        }
        Mesh->RegisterComponent();
        Live.Mesh=Mesh;
    }
};

void ADock04Controller::ServerTossBolt_Implementation(FVector_NetQuantizeNormal Sight)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!HasAuthority() || !State || !State->IsNightShift() || !CanPlay() || !State->RaidId.IsValid() || State->Outcome ||
        !Op || Op->GetController()!=this || AccountSlot.IsEmpty() || !FDockBolts::Available(*State,*this,*Op)) return;
    const double Now=State->GetServerWorldTimeSeconds();
    if (State->Deadline<=Now || Now<NextBoltTry) return;
    NextBoltTry=Now+.2;
    FDockBolts::FThrow Bolt;
    float ContactTime=0;
    if (!ValidSight(*Op,Sight) || !Bolt.Aim(*Op,Sight,ContactTime) || State->Deadline<=Now+ContactTime)
    {
        ClientBoltBlocked();
        return;
    }

    bBoltSpent=true;
    ForceNetUpdate();
    Bolt.Id=++State->LastBoltId;
    FDockBolts::Launch(*State,Bolt);
    State->ShowBolt(Bolt.Id,Bolt.Start,Bolt.Velocity,ContactTime);
    Op->PlayInteraction(Bolt.Start+Bolt.Velocity.GetSafeNormal()*35.,EOperatorGesture::Push);
}

void ADock04Controller::ClientBoltBlocked_Implementation()
{
    BoltBlockedUntil=GetWorld()->GetTimeSeconds()+1.25;
}

void ADock04State::ShowBolt_Implementation(uint8 BoltId,FVector_NetQuantize10 Start,FVector_NetQuantize10 Velocity,float Flight)
{
    if (HasAuthority() || Outcome) return;
    FDockBolts::FThrow Bolt;
    Bolt.Id=BoltId;
    Bolt.Start=Start;
    Bolt.Velocity=Velocity;
    Bolt.Flight=Flight;
    FDockBolts::Launch(*this,Bolt);
}

void ADock04State::BoltClatter_Implementation(uint8 BoltId,FVector_NetQuantize10 Point)
{
    // A moving shutter can intercept the throw before its predicted landing.
    if (!HasAuthority() && Bolts)
    {
        const int Index=Bolts->Moving.IndexOfByPredicate([BoltId](const FDockBolts::FThrow& B){return B.Id==BoltId;});
        if (Index!=INDEX_NONE)
        {
            if (auto* Mesh=Bolts->Moving[Index].Mesh.Get()) Mesh->DestroyComponent();
            Bolts->Moving.RemoveAtSwap(Index);
        }
    }
    if (Outcome || GetNetMode()==NM_DedicatedServer) return;
    // A smaller second ring distinguishes a loose bolt from a bullet strike.
    // Both taps are cosmetic. Only the first contact supplies evidence.
    DockSound::Contact(*GetWorld(),Point,EDockSurface::Metal,2);
    FTimerHandle Ring;
    GetWorldTimerManager().SetTimer(Ring,FTimerDelegate::CreateWeakLambda(this,[this,Point]()
    {
        if (!Outcome) DockSound::Contact(*GetWorld(),Point,EDockSurface::Metal,0);
    }),.105f,false);
}

bool ADockGuard::AvailableForDistraction() const
{
    return !bDown && !Dead && !Alerted() && Duty==EDockDuty::Defend &&
        !bSaw && !Glimpse.IsValid() && !Threat.IsValid() && LastVisual>=5.f &&
        Post<13 && PageGoal.IsZero() && DrillOrderUntil<=0 && !bCoverExit;
}

void ADock04State::TickBolts(float Dt)
{
    for (int I=Bolts->Moving.Num()-1;I>=0;--I)
    {
        auto& Bolt=Bolts->Moving[I];
        const float Next=FMath::Min(Bolt.Age+Dt,Bolt.Flight);
        const bool Live=!Outcome && IsNightShift() && (!HasAuthority() || GetServerWorldTimeSeconds()<Deadline);
        FHitResult Hit;
        const bool Landed=Live && HasAuthority() && Bolt.Sweep(*GetWorld(),Next,Hit);
        if (Live && !Landed && Next<Bolt.Flight)
        {
            Bolt.Age=Next;
            if (auto* Mesh=Bolt.Mesh.Get())
                Mesh->SetWorldLocationAndRotation(Bolt.At(Next),FRotator(Next*1140.,Bolt.Velocity.Rotation().Yaw,35));
            continue;
        }
        if (auto* Mesh=Bolt.Mesh.Get()) Mesh->DestroyComponent();
        const uint8 BoltId=Bolt.Id;
        Bolts->Moving.RemoveAtSwap(I);
        if (!Landed || DockSecurity::InAlley(Hit.Location,true)) continue;

        // Use the centre of the sphere on the exposed face. Noise() shortens
        // its trace near a surface, so require a clear final span as well.
        const FVector Point=Hit.Location;
        BoltClatter(BoltId,Point);
        constexpr float Reach=950.f;
        ADockGuard* Closest=nullptr;
        double BestDistance=FMath::Square(double(Reach));
        for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
        {
            if (!G->AvailableForDistraction()) continue;
            const FVector Ear=G->SightOrigin();
            if (FVector::DistSquared(Ear,Point)>FMath::Square(Reach) ||
                GetWorld()->LineTraceTestByChannel(Ear,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,*G))) continue;
            G->React({EDockCue::Clatter,Point,Reach,0});
            const double Distance=FVector::DistSquared(Ear,Point);
            if (G->Alert==EDockAlert::Investigate && Distance<=BestDistance)
            {
                BestDistance=Distance;
                Closest=*G;
            }
        }
        // One nearby reaction, after the second ring. Do not disclose a guard
        // through a wall, or have them comment after they have spotted a player.
        if (Closest)
        {
            FTimerHandle Reaction;
            GetWorldTimerManager().SetTimer(Reaction,FTimerDelegate::CreateWeakLambda(Closest,[Closest,Point]()
            {
                const auto* Current=Closest->GetWorld()->GetGameState<ADock04State>();
                if (!Current || Current->Outcome || Closest->Alert!=EDockAlert::Investigate || Closest->bDown || Closest->Dead ||
                    Closest->bSaw || Closest->Threat.IsValid() || !Closest->PageGoal.IsZero() ||
                    FVector::Dist2D(Closest->LookPoint(),Point)>180.) return;
                Closest->CallOut(Closest->Temperament.Nerve<.5f?TEXT("What was that?"):TEXT("Hold on. I heard something."),nullptr,true);
            }),.37f,false);
        }
    }
    if (Bolts->Moving.IsEmpty()) Bolts.Reset();
}
