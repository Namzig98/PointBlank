// Night Shift perception and coordination. The server owns the scene and
// replicates existing alert, pose, motion and shot data to other players.
namespace NightShiftWatch
{
// Work surfaces and sightlines at each end of the Fruit Co. patrols.
// Only the server selects bearings. Sense() and remote players see the
// same actor rotation, so a crew can time the crossing by watching a guard.
struct FStation
{
    FVector AtA, AtB;
    float ExtraSeconds;
};
static const FStation Stations[]={
    {{-2700,850,0},FruitCo::SecurityPanel,.55f},                 // Staff entrance and security panel
    {FruitCo::Shutter_Dock04_4_0x4_2,{-2700,-1250,0},.35f},    // Loading ramp and reefer
    {{-1820,360,0},{480,410,0},.25f},                          // Scale desk and conveyor
    {{1100,-320,0},{1520,-220,0},.45f},                       // Ripening bays
    {{2160,-140,0},{2160,120,0},1.4f},                        // Cash sorting tables
    {{160,880,0},{480,410,0},1.1f},                           // Packing and conveyor
    {{-1560,1290,0},{-920,1900,0},.45f},                      // Counter and stair
    {{-2200,-1340,0},{800,-1920,0},.25f},                     // Rear cross aisle
    {{420,-20,0},{800,-1230,0},1.3f},                         // Control console and landing
    {{-780,200,0},{800,0,0},.5f},                             // Watch the floor from the rail
    {{1240,-440,0},FruitCo::RoofHatch_1_4x1_4,.65f},          // Condenser and hatch
    {{-1200,1320,0},{-700,1440,0},.85f},                      // Files and office door
    {{1940,600,0},{1700,1030,0},.55f}                         // Bonded goods and passage
};

static const FStation* Station(const ADockGuard& Guard)
{
    if (Guard.Post>=UE_ARRAY_COUNT(Stations) || Guard.Alerted()) return nullptr;
    const auto* State=Guard.GetWorld()->GetGameState<ADock04State>();
    return State && State->SecurityLevel==0 ? &Stations[Guard.Post] : nullptr;
}
}

bool ADock04State::Obscured(FVector From,FVector To) const
{
    if (Smoke.IsEmpty()) return false;
    const double Now=GetServerWorldTimeSeconds();
    for (const FDockSmoke& Cloud:Smoke) if (Cloud.Blocks(From,To,Now)) return true;
    return false;
}

// A local sightline check for a crew mark needs the same volumes as perception.
void ADock04State::AddSmoke_Implementation(FVector_NetQuantize10 Center,float Radius,double Expires)
{
    const double Now=GetServerWorldTimeSeconds();
    Smoke.RemoveAllSwap([Now](const FDockSmoke& Cloud){return Cloud.Expires<=Now;});
    if (Expires>Now) Smoke.Add({Center,Radius,Expires});
}

void ADock04State::EmitStimulus(const FDockStimulus& Event)
{
    if (!HasAuthority() || Event.Radius<=0 || Event.Point.ContainsNaN()) return;
    if (Event.Kind==EDockCue::Smoke)
    {
        if (Event.Duration<=0 || !IsNightShift()) return;
        AddSmoke(Event.Point,Event.Radius,GetServerWorldTimeSeconds()+Event.Duration);
        return;
    }
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        if (!It->bDown) It->React(Event);
}

void ADockGuard::React(const FDockStimulus& Event)
{
    if (bDown || !HasAuthority()) return;
    if (Event.Kind==EDockCue::Flash)
    {
        if (!bWarehouse || Event.Duration<=0 || Event.Radius<=0) return;
        const FVector Eye=GetActorLocation()+Eyes;
        const FVector Delta=Event.Point-Eye;
        const float Falloff=1.f-float(Delta.Size())/Event.Radius;
        if (Falloff<=0 || !Clear(Eye,Event.Point)) return;
        const float Facing=FMath::Max(0.f,float((-GetActorForwardVector()).Dot(Delta.GetSafeNormal())));
        Blind=FMath::Max(Blind,Event.Duration*Falloff*(.17f+.83f*Facing));
        Deaf=FMath::Max(Deaf,Event.Duration*Falloff*.8f);
        Hide=FMath::Max(Hide,Blind+.3f);
        Windup=FMath::Max(Windup,Blind+.32f);
        bSaw=bAiming=false;
        Glimpse.Reset();
        Threat.Reset();
        SeenTime=Salvo=0;
        if (Duty!=EDockDuty::Defend) ReleasePair();
        Memory=FMath::Max(Memory,Blind+3.f);
        if (!Alerted()) { Focus=Event.Point; Transition(EDockAlert::Suspicious); }
        return;
    }
    if (Event.Kind==EDockCue::Smoke || Deaf>0) return;
    const bool Urgent=Event.Kind!=EDockCue::Footstep && Event.Kind!=EDockCue::Handling;
    Noise(Event.Point,Event.Radius,Event.ThroughWall,Urgent,Event.Kind);
}

// Watch the opening into the noisy room. These are bearings only. Movement
// still uses the collision-aware pathfinder, and a sound never grants sight.
namespace NightHearing
{
enum Room { Yard, Security, Lockers, Office, Freight, Counting, Packing, West, Records, Control, Dispatch };
Room Locate(FVector P)
{
    if (FMath::Abs(P.X)>2700 || FMath::Abs(P.Y)>2000) return Yard;
    if (P.Z>380) return P.Y<1000?Control:P.X<-700?West:P.X<900?Records:Dispatch;
    if (P.X<-1700) return P.Y>1200?Lockers:P.Y>500?Security:Freight;
    if (P.Y>1200) return Office;
    if (P.X>1700 && P.Y>-500) return Counting;
    return P.Y>200?Packing:Freight;
}

FVector Bearing(const ADock04State& State,FVector Ear,FVector Source)
{
    const Room From=Locate(Ear),To=Locate(Source);
    if (From==To || From==Yard) return Source.GridSnap(100.);
    struct FOpening { Room A,B; int X,Y; };
    static constexpr FOpening Doors[]={
        {Security,Yard,-2700,850},{Security,Lockers,-2470,1200},{Security,Freight,-2080,500},
        {Lockers,Office,-1700,1610},{Office,Counting,1940,1200},{Office,Packing,-30,1200},
        {Freight,Yard,-2700,-200},{Freight,Yard,-2700,-1250},{Freight,Counting,1990,-500},
        {Freight,Packing,-450,200},{Counting,Packing,1700,1030},{West,Records,-700,1440},
        {Control,Freight,800,-1230},{West,Office,-920,1900},{Dispatch,Office,1680,1900},
        {Records,Dispatch,900,1100},{Control,Dispatch,900,1050}};
    FVector Best=Source.GridSnap(250.);
    double Cost=MAX_dbl;
    for (const auto& Door:Doors)
    {
        if (From!=Door.A && From!=Door.B) continue;
        const Room Next=Door.A==From?Door.B:Door.A;
        if (Next==Yard && To!=Yard) continue;
        if (Door.A==Freight && (Door.Y==-200 || Door.Y==-500) && (State.ClosedRoutes&(Door.B==Yard?1:2))) continue;
        const FVector Point(Door.X,Door.Y,Ear.Z-16);
        const double Score=FVector::Dist2D(Ear,Point)+FVector::Dist2D(Source,Point)+(Next==To?0.:5000.);
        if (Score<Cost) { Best=Point; Cost=Score; }
    }
    return Best;
}
}

void ADock04Controller::ClientGuardLine_Implementation(const FString& Line)
{
    GuardLine=Line;
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("NS11 heard %s"),*Line);
    GuardLineUntil=GetWorld()->GetTimeSeconds()+1.9;
}

// Placeholder subtitles for nearby speech. Delivery and AI perception are
// independent. A dropped caption cannot change a guard's information.
bool ADockGuard::CallOut(const TCHAR* Line,const ACoopOperator* ContactTarget,bool Murmur)
{
    if (!bWarehouse || CallRest>0 || bDown) return false;
    bool DeliveredAny=false;
    const double Now=GetWorld()->GetTimeSeconds();
    const FVector Mouth=GetActorLocation()+Eyes;
    for (auto It=GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        auto* PC=Cast<ADock04Controller>(It->Get());
        if (!PC || PC->NextGuardLine>Now || (Murmur && PC->NextMurmur>Now)) continue;
        auto* Listener=Cast<ACoopOperator>(PC->GetPawn());
        if (!Listener || Listener->Life) continue;
        const FVector Ear=Listener->EyePosition();
        const double D=FVector::Distance(Mouth,Ear);
        if (Murmur && D>950.) continue;
        const bool Targeted=Listener==ContactTarget && bSaw && Threat.Get()==Listener;
        // Only the operator still in sight can hear their contact shout across
        // the warehouse. A switch, cover or smoke during the delay cancels it.
        if (D>1950 && (!Targeted || D>GuardFireRangeCm || Safe(Listener->GetActorLocation(),bWarehouse) ||
            (YardPost() && Listener->GetActorLocation().Y>=1350) || !SeesEyes(SightOrigin(),*Listener))) continue;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(GuardVoice),false,this);
        Q.AddIgnoredActor(Listener);
        if ((Murmur || D>620) && GetWorld()->LineTraceTestByChannel(Mouth,Ear,ECC_Visibility,Q)) continue;
        // A real warning takes priority even if the bolt just landed.
        if (Murmur) PC->NextMurmur=Now+1.6;
        else PC->NextGuardLine=Now+3.6;
        PC->ClientGuardLine(Line);
        DeliveredAny=true;
        if (ContactTarget && FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
            UE_LOG(LogTemp,Display,TEXT("NS11 contact sent post=%d targeted=%d distance=%.0f"),Post,Targeted,D);
    }
    if (!Murmur && DeliveredAny) CallRest=6.f;
    return DeliveredAny;
}

void ADockGuard::BreakNerve()
{
    // Lose the rhythm of the burst, but don't strand a guard on a stair.
    Salvo=0;
    Windup=FMath::Max(Windup,.46f);
    if (bSaw && Duty==EDockDuty::Defend && !UsingGantry() && DrillOrderUntil<=0 && Route.IsEmpty())
    {
        // Flinch back from the angle, then let Decide find real shelter.
        Hide=FMath::Max(Hide,1.2f);
        Decision=0;
    }
    if (Duty!=EDockDuty::Defend && !UsingGantry()) ReleasePair();
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("NS11 shaken post=%d attitude=%s burst=%d"),Post,Temperament.Name(),Temperament.Burst());
}

void ADockGuard::AskForHelp()
{
    if (!bWarehouse) return;
    CallOut(Temperament.Nerve<.5f?TEXT("Somebody help me!"):TEXT("Get them off me!"));
    // One protective coworker can answer. They get the direction of the
    // shout, never a target handle, and still need their own sighting.
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (*It==this || !It->Temperament.Protective() || It->bDown || It->bSaw ||
            It->LastVisual<2 || It->Deaf>0 || It->Blind>0 || It->Duty!=EDockDuty::Defend ||
            It->Hide>0 || It->DrillOrderUntil>0 || It->UsingGantry() || It->ContactAge<1.1f ||
            FVector::DistSquared(GetActorLocation(),It->GetActorLocation())>FMath::Square(1450.) ||
            !Clear(GetActorLocation()+Eyes,It->GetActorLocation()+Eyes,*It)) continue;
        It->Noise(GetActorLocation()+Eyes,1500,0,true,EDockCue::Help);
        It->RadioDelay=.18f;
        It->Decision=.2f;
        return;
    }
}

void ADockGuard::CheckPanel()
{
    // A guard returning to security can notice the dark panel. Do not
    // punish a quiet entry by raising an alarm or exposing its operator.
    if (bNoticedPanel || !GetWorld()->GetGameState<ADock04State>()->bSecurityOff) return;
    const FVector Eye=SightOrigin();
    const FVector ToPanel=FruitCo::SecurityPanel-Eye;
    if (ToPanel.SizeSquared()>FMath::Square(590.) ||
        (-GetActorForwardVector()).Dot(ToPanel.GetSafeNormal2D())<.5 ||
        !Clear(Eye,FruitCo::SecurityPanel-ToPanel.GetSafeNormal()*22)) return;
    bNoticedPanel=true;
    Focus=FruitCo::SecurityPanel;
    RememberCue(Focus,TEXT("Panel offline"),.65f);
    Memory=6.f;
    Transition(EDockAlert::Suspicious);
    CallOut(TEXT("Who shut this off?"));
}

void ADockGuard::InspectFallen()
{
    BodyScan=Temper.FRandRange(.35f,.55f);
    const FVector Eye=SightOrigin();
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (!It->bDown || KnownBodies.Contains(*It)) continue;
        // The ragdoll can slide away from its original actor transform.
        const FVector Pelvis=It->Body->GetSocketLocation(TEXT("pelvis"));
        const FVector Delta=Pelvis-Eye;
        if (Delta.SizeSquared()>1800.*1800. || (Delta.Size2D()>180 &&
            (-GetActorForwardVector()).Dot(Delta.GetSafeNormal2D())<.18)) continue;
        if (!Clear(Eye,Pelvis,*It) && !Clear(Eye,It->Body->GetSocketLocation(TEXT("spine_03")),*It)) continue;
        KnownBodies.Add(*It);
        RememberCue(Pelvis,TEXT("Body found"),.95f);
        const bool WasShaken=Temperament.Shaken();
        Temperament.WitnessLoss();
        WitnessedAt=GetWorld()->GetTimeSeconds();
        if (!WasShaken) BreakNerve();
        CallOut(TEXT("He's down! Get back!"));
        // Don't turn away from an active threat. Other guards can hear the
        // warning but only an actual witness takes the morale hit.
        if (!bSaw && LastVisual>2 && ContactAge>1.1f && Duty==EDockDuty::Defend)
            Noise(Pelvis,3100,3100,true,EDockCue::Fallen);
        for (TActorIterator<ADockGuard> Mate(GetWorld());Mate;++Mate)
        {
            if (*Mate==this || Mate->bDown || Mate->bSaw || Mate->Vigilance>0 || Mate->LastVisual<2 || Mate->ContactAge<1.1f ||
                Mate->Duty!=EDockDuty::Defend || Mate->KnownBodies.Contains(*It)) continue;
            if (Mate->Deaf>0 || FVector::Dist(Eye,Mate->GetActorLocation())>1200 ||
                !Clear(Eye,Mate->GetActorLocation()+Eyes,*Mate)) continue;
            Mate->Noise(Pelvis,3100,3100,true,EDockCue::Fallen);
        }
        break;
    }
}

// The 0.14 s perception scan owns the meter. Each pair accumulates its
// own evidence. Leaving view decays it without updating the last location.
float ADockGuard::Observe(ACoopOperator* Candidate,FVector Point,bool Partial)
{
    auto& Sight=Sightings.FindOrAdd(Candidate);
    Sight.InView=true;
    Sight.Missing=0;
    const FVector Delta=Point-GetActorLocation();
    const bool Peripheral=(-GetActorForwardVector()).Dot(Delta.GetSafeNormal2D())<.62;
    const bool Recent=LastOpponent.Get()==Candidate && LastVisual<2.f;
    const float Range=float(FMath::Clamp((Delta.Size2D()-250.)/2000.,0.,1.));
    // Crouching buys time across an aisle but cannot disguise an armed
    // person at arm's length. Recognition and firing remain separate.
    const float Near=1.f-FMath::SmoothStep(120.f,530.f,float(Delta.Size2D()));
    const float Base=FMath::Lerp(.46f+.46f*Range+(Partial?.36f:0.f)+(Peripheral?.34f:0.f)
        +(Candidate->bIsCrouched?.85f+.6f*Range:0.f),
        .20f+(Peripheral?.13f:0.f)+(Partial?.15f:0.f)+(Candidate->bIsCrouched?.10f:0.f),Near);
    const float SightDelay=Recent?.18f:IncomingLook>0?.24f:
        (Vigilance>0 || Alert==EDockAlert::Combat)?Base*.52f:Base;
    Sight.Progress=FMath::Min(1.f,Sight.Progress+.14f/FMath::Max(.14f,SightDelay*GuardTune(*this).Reaction));
    return Sight.Progress;
}

// A small, private trail of observations. No pawn handles or live positions.
// Fold repeated scans of one event so a held sight line cannot erase a sound.
void ADockGuard::RememberCue(FVector Point,const TCHAR* Label,float Confidence)
{
    if (!bWarehouse || !HasAuthority()) return;
    const float Now=GetWorld()->GetTimeSeconds();
    if (!Recall.IsEmpty() && Recall[0].Label==Label && Now-Recall[0].Time<1.f &&
        FVector::Dist2D(Recall[0].Point,Point)<175)
    {
        Recall[0].Point=Point;
        Recall[0].Time=Now;
        Recall[0].Confidence=Confidence;
        return;
    }
    if (Recall.Num()>=6) Recall.Pop(EAllowShrinking::No);
    Recall.Insert(FGuardRecall{Point,FString(Label),Now,Confidence},0);
}

bool ADockGuard::Recognize(ACoopOperator* Candidate,FVector Point,bool Partial)
{
    if (!Candidate || Blind>0)
    {
        if (Glimpse.IsValid() && !bSaw && Checking.IsValid() && CheckUntil>0 &&
            Alert==EDockAlert::Suspicious) Transition(EDockAlert::Investigate);
        Glimpse.Reset();
        SeenTime=0;
        return false;
    }
    if (Glimpse.Get()!=Candidate)
    {
        // Two passes through the same opening reinforce one another, but
        // the second still needs fresh visibility and time to confirm.
        if (Checking.Get()==Candidate && CheckUntil>2.f && FVector::Dist2D(Focus,Point)<350)
        {
            if (auto* Trace=Sightings.Find(Candidate))
                Trace->Progress=FMath::Max(Trace->Progress,.28f*(CheckUntil/5.f));
        }
        Glimpse=Candidate;
        SeenTime=0;
    }
    SeenTime=FMath::Min(2.2f,SeenTime+.14f);
    const auto* Existing=Sightings.Find(Candidate);
    const float Progress=Existing && Existing->InView ? Existing->Progress : Observe(Candidate,Point,Partial);
    if ((bSaw && Threat.Get()==Candidate) || Progress>=1.f)
    {
        // Estimate travel from consecutive direct sightings only.
        LastStride=bSaw && Threat.Get()==Candidate ? Point-LastVisualPoint : FVector::ZeroVector;
        LastStride.Z=0;
        RememberCue(Point,TEXT("Visual contact"),1.f);
        return true;
    }
    if (IncomingLook<=0 && Alert!=EDockAlert::Combat && !SeekingCover() && !bAtCover)
    {
        RecentGlimpse=1.f;
        Checking=Candidate;
        CheckUntil=5.f;
        const FVector Approx=Point.GridSnap(75.);
        // Interrupt a stale investigation, never a stair link or cover run.
        if (Travel==EDockMove::Investigate && FMath::Abs(Goal.Z-GetActorLocation().Z)<.01 && !Route.IsEmpty() &&
            FVector::Dist2D(Focus,Approx)>230 && Duty==EDockDuty::Defend)
        {
            Route.Reset();
            Goal=GetActorLocation();
            Decision=Checks=0;
        }
        Focus=Approx;
        RememberCue(Approx,TEXT("Glimpse"),.35f+.5f*Progress);
        Memory=FMath::Max(Memory,CheckUntil);
        if (Alert==EDockAlert::Patrol || Alert==EDockAlert::Return) Transition(EDockAlert::Suspicious);
    }
    return false;
}

bool ADockGuard::Suppressing() const
{
    return bWarehouse && !bSaw && FollowShots>0 && LastVisual<1.65f && LastOpponent.IsValid() &&
        Alert==EDockAlert::Combat && IncomingLook<=0 && Blind<=0 && ShotPressure<.6f &&
        !Temperament.Shaken() && !SeekingCover() && !bAtCover && Hide<=0;
}

bool ADockGuard::MuzzleBlocked() const
{
    if (!bSaw || !bWarehouse) return false;
#if !UE_BUILD_SHIPPING
    if (!bRaidPolicy && !GuardLab::Active(GetWorld())) return false;
#endif
    const FVector Barrel=Muzzle->GetComponentLocation();
    return !Clear(SightOrigin(),Barrel) || !Clear(Barrel,Focus,Threat.Get());
}

bool ADockGuard::ChooseCoverAction(bool Covered,bool Original)
{
    const float X[]={float(Covered),float(bSaw),ShotPressure,Temperament.StressLevel(),
        Temperament.Nerve,FMath::Clamp(1.f-LastVisual*.2f,0.f,1.f),
        float(GetWorld()->GetTimeSeconds()-WitnessedAt<4.),
        LastOpponent.IsValid()?float(FMath::Min(1.,FVector::Dist2D(LastVisualPoint,GetActorLocation())/3000.)):1.f,
        RecentSight,RecentPressure,RecentGlimpse};
    float Q[2]={};
    if (bRaidPolicy)
    {
        RaidGuardPolicy()->Predict(X,Q);
        const bool Change=Q[1]>Q[0];
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
            UE_LOG(LogTemp,Display,TEXT("NS11B raid choice post=%d covered=%d original=%d switch=%d q=%.5f,%.5f"),
                Post,Covered,Original,Change,Q[0],Q[1]);
#endif
        return Change;
    }
#if !UE_BUILD_SHIPPING
    if (!GuardLab::Active(GetWorld())) return Original;
    auto& T=GuardLab::Trial;
    if (T.Loaded) T.Predict(X,Q);
    const bool Switch=T.Learned && T.Loaded ? Q[1]>Q[0] : Original;
    ++T.Decisions;
    T.Switches+=int(Switch);
    T.Last=FString::Printf(TEXT("%s   /   %s"),Temperament.Name(),
        Covered?(Switch?TEXT("Check angle"):TEXT("Wait")):(Switch?TEXT("Seek cover"):TEXT("Hold lane")));
    UE_LOG(LogTemp,Display,TEXT("NS11B choice post=%d learned=%d obs=%.0f,%.0f,%.4f,%.4f,%.4f,%.4f,%.0f,%.4f,%.4f,%.4f,%.4f original=%d switch=%d q=%.6f,%.6f"),
        Post,T.Learned,X[0],X[1],X[2],X[3],X[4],X[5],X[6],X[7],X[8],X[9],X[10],Original,Switch,Q[0],Q[1]);
    return Switch;
#else
    return Original;
#endif
}

bool ADockGuard::SeekingCover() const
{
    return bWarehouse && Travel==EDockMove::Shelter && !Route.IsEmpty();
}

bool ADockGuard::TakeCover()
{
    if (Navigate(EDockMove::Shelter,Focus))
    {
        ++CoverMoves;
        return true;
    }
#if !UE_BUILD_SHIPPING
    if (GuardLab::Active(GetWorld())) ++GuardLab::Trial.Blocked;
#endif
    // No reachable protection. Keep the weapon up through the burst pause
    // instead of lowering it in the middle of an open aisle.
    if (bWarehouse && Blind<=0) Hide=0;
    return false;
}

#include "DockGuardTactics.inl"

// Roll once at the end of confirmed contact, after any follow-up shots.
// Routine noises and unconfirmed silhouettes still use the investigation path.
void ADockGuard::ChooseSearchPost(float Roll)
{
    if (!LastOpponent.IsValid() || LastVisual>2.5f || Duty!=EDockDuty::Defend ||
        Blind>0 || IncomingLook>0 || DrillOrderUntil>0 || DroppedGun || Stance.Knee || Stance.Grounded ||
        (!Route.IsEmpty() && !SeekingCover()) || FVector::Dist(Focus,LastVisualPoint)>150) return;

    float Chance=.22f+.46f*(1.f-Temperament.Nerve)+.17f*ShotPressure;
    if (SinceImpact<4.f) Chance+=.18f;
    if (SeekingCover() || bAtCover) Chance+=.08f;
    const bool PostUp=Roll<FMath::Min(.86f,Chance);
    bool UseSearch=bRaidSearch;
#if !UE_BUILD_SHIPPING
    UseSearch |= GuardLab::Active(GetWorld());
#endif
    if (UseSearch)
    {
        bReconsiderSearch=true;
        if (ApplySearchPolicy(PostUp?1:0,false)) return;
    }
    if (!PostUp) return;
    if (!SeekingCover() && !bAtCover && !TakeCover()) return;
    PostPoint=LastVisualPoint;
    Focus=PostPoint;
    PostSeconds=Temper.FRandRange(2.8f,4.8f)+.8f*(1.f-Temperament.Nerve);
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("NS11C post up guard=%d seconds=%.2f point=%s"),Post,PostSeconds,*PostPoint.ToCompactString());
}

bool ADockGuard::WatchSearchPost(float Dt)
{
    // Let another sighting, a changed bearing, injury or urgent order interrupt.
    if (Alert!=EDockAlert::Search || bSaw || IncomingLook>0 || Blind>0 || Duty!=EDockDuty::Defend ||
        Stance.Knee || Stance.Grounded || DroppedGun || DrillOrderUntil>0 ||
        FVector::Dist(Focus,PostPoint)>100)
    {
        PostSeconds=0;
        Decision=0;
        return false;
    }
    // The normal route follower handles both the retreat and the short step
    // to the edge. Start counting only once settled with a usable angle.
    if (!Route.IsEmpty() || bAtCover) return false;
    PostSeconds=FMath::Max(0.f,PostSeconds-Dt);
    Decision=0;
    Goal=GetActorLocation();
    bAiming=true;
    Advance(Dt);
    return true;
}

bool ADockGuard::ResumeFromCover()
{
    if (CoverWait>0 || Blind>0)
    {
        Decision=FMath::Max(.1f,CoverWait);
        return true;
    }
    if (PostSeconds>0)
    {
        // Low protection can already have an open view. Otherwise use the
        // existing single-step peek constraint and stay within reach of cover.
        const FVector End=PostPoint+(GetActorLocation()-PostPoint).GetSafeNormal()*65.;
        if (Clear(SightOrigin(),End) && Clear(GetActorLocation()+FVector(0,0,125),End))
        {
            bAtCover=false;
            return true;
        }
        if (Navigate(EDockMove::Fire,PostPoint)) return true;
        PostSeconds=0;
        bAtCover=false;
        return false;
    }
    // Recheck only the remembered angle. Never query a hidden operator.
    // A frightened guard waits for a sighting or another sound.
    bool Peek=!bSaw && !Temperament.Shaken() && ShotPressure<.42f && LastVisual<5.f &&
        FVector::Dist2D(Destination,Focus)<275;
    // Seeing over a crate does not guarantee that the muzzle clears it.
    if (MuzzleBlocked() && !Temperament.Shaken() && ShotPressure<.42f) Peek=true;
    if (Peek && !ChooseCoverAction(true,true))
    {
        bAtCover=false;
        Decision=1.25f;
        return true;
    }
    const bool Planned=Peek && Navigate(EDockMove::Fire,Focus);
#if !UE_BUILD_SHIPPING
    if (Peek && GuardLab::Active(GetWorld()))
    {
        if (Planned) ++GuardLab::Trial.Peeks;
        else ++GuardLab::Trial.Blocked;
    }
#endif
    if (Planned)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
            UE_LOG(LogTemp,Display,TEXT("NS11 peek post=%d distance=%.1f"),Post,FVector::Dist2D(GetActorLocation(),Goal));
        return true;
    }
    bAtCover=false;
    if (!bSaw && Temperament.Shaken())
    {
        Decision=1.25f;
        return true;
    }
    return false;
}

void ADockGuard::RevisitEvidence()
{
    if (Recall.IsEmpty() || bSaw || Suppressing() || Alert!=EDockAlert::Search ||
        Duty!=EDockDuty::Defend || SeekingCover() || bAtCover || DrillOrderUntil>0) return;
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State) return;
    const FVector Eye=SightOrigin();
    if (Checks==0)
    {
        // After suppression ends, check the direction they were moving.
        // Only anticipate a short run. A room change points at its entrance.
        if (LastVisual<3.f && LastStride.Size2D()>9 && FVector::Dist2D(Focus,LastVisualPoint)<80 &&
            Recall[0].Label==TEXT("Visual contact"))
        {
            const FVector Estimate=LastVisualPoint+LastStride.GetClampedToMaxSize(55.)*5.;
            Focus=NightHearing::Bearing(*State,Eye,Estimate);
        }
        return;
    }
    // If the initial check came up empty, revisit a distinct, credible cue.
    const float Now=GetWorld()->GetTimeSeconds();
    if (Now-Recall[0].Time<1.4f) return;
    float Best=.24f;
    FVector Next=Focus;
    for (const auto& Cue:Recall)
    {
        const float Weight=Cue.Confidence*(1.f-(Now-Cue.Time)/12.f);
        if (Weight<=Best || FVector::Dist2D(Cue.Point,Focus)<260) continue;
        const FVector Angle=NightHearing::Bearing(*State,Eye,Cue.Point);
        if (FVector::Dist2D(Angle,Eye)<90 || FVector::Dist2D(Angle,Focus)<200) continue;
        Next=Angle;
        Best=Weight;
    }
    Focus=Next;
}

bool ADockGuard::InspectClatter() const
{
    return !Recall.IsEmpty() && Recall[0].Label==TEXT("Clatter") && LastVisual>=5.f &&
        !bSaw && !Threat.IsValid() && !Glimpse.IsValid() && Vigilance<=0 &&
        FVector::Dist2D(Recall[0].Point,Focus)<80. && GetWorld()->GetTimeSeconds()-Recall[0].Time<12.;
}

void ADockGuard::CheckAngle()
{
    if (PostSeconds>0) return;
    if (IncomingLook>0 || Blind>0 || RadioDelay>0) return;
    const FVector Here=GetActorLocation();
    if (Hide>0)
    {
        TakeCover();
        return;
    }
    if (bReconsiderSearch && LastVisual>=4.5f && Alert==EDockAlert::Search &&
        Duty==EDockDuty::Defend && !bSaw && !Stance.Grounded &&
        !Stance.Knee && !DroppedGun && DrillOrderUntil<=0 && !Glimpse.IsValid() && ContactAge>=4.5f &&
        Memory>.75f && Recall.Num()>0 && Recall[0].Time<=GetWorld()->GetTimeSeconds()-4.f)
    {
        bReconsiderSearch=false;
        if (ApplySearchPolicy(0,true)) return;
    }
    if (Checks>=2 || Memory<.75f) return;
    // Hold a doorway rather than chasing a noise when badly rattled.
    if (Temperament.Shaken() || (Temperament.Nerve<.4f && StateAge<1.15f)) return;
    RevisitEvidence();
    // One local investigator. Others watch the angle from their post.
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        if (*It!=this && !It->bDown && It->Travel==EDockMove::Investigate &&
            (!It->Route.IsEmpty() || (It->Vigilance>0 && It->Checks>0 && !It->bSaw &&
                FVector::Dist2D(It->GetActorLocation(),Focus)<600)) &&
            FVector::Dist2D(It->Destination,Focus)<750) return;
    ++Checks;
    if (InspectClatter())
    {
        if (Checks==1 && FVector::Dist2D(Here,Focus)>185.)
            Navigate(EDockMove::Investigate,Focus);
        return;
    }
    const FVector Bearing=(FVector(Focus)-Here).GetSafeNormal2D();
    const FVector Offset=Bearing.Cross(FVector::UpVector)*((Post%2?1.:-1.)*(Checks==1?125.:-230.));
    if (FVector::Dist2D(Here,Focus)>355 && (Checks==1 || Temperament.Nerve>.54f))
        Navigate(EDockMove::Investigate,FVector(Focus)+Offset);
}

// Leave gaps in the fire when several guards see the same operator.
// No extra knowledge of a target is shared by this check.
bool ADockGuard::Crowded(const ACoopOperator* Victim) const
{
    if (!Victim) return false;
    int Others=0;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (*It==this || It->bDown || It->LastShotTarget.Get()!=Victim || It->LastShot>.82f) continue;
        if (It->LastShot<.18f || ++Others>=2) return true;
    }
    return false;
}
