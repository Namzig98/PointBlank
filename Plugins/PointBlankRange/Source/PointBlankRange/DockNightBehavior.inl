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
    const double Now=GetWorld()->GetTimeSeconds();
    for (const FDockSmoke& Cloud:Smoke) if (Cloud.Blocks(From,To,Now)) return true;
    return false;
}

void ADock04State::EmitStimulus(const FDockStimulus& Event)
{
    if (!HasAuthority() || Event.Radius<=0 || Event.Point.ContainsNaN()) return;
    if (Event.Kind==EDockCue::Smoke)
    {
        if (Event.Duration<=0 || !IsNightShift()) return;
        const double Now=GetWorld()->GetTimeSeconds();
        Smoke.RemoveAllSwap([Now](const FDockSmoke& Cloud){return Cloud.Expires<=Now;});
        Smoke.Add({Event.Point,Event.Radius,Now+Event.Duration});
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

void ADockGuard::InspectFallen()
{
    BodyScan=Temper.FRandRange(.35f,.55f);
    const FVector Eye=GetActorLocation()+Eyes;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (!It->bDown || KnownBodies.Contains(*It)) continue;
        // The ragdoll can slide away from its original actor transform.
        const FVector Pelvis=It->Body->GetSocketLocation(TEXT("pelvis"));
        const FVector Delta=Pelvis-Eye;
        if (Delta.SizeSquared()>1800.*1800. || (Delta.Size2D()>180 &&
            (-GetActorForwardVector()).Dot(Delta.GetSafeNormal2D())<.18)) continue;
        if (!Clear(Eye,Pelvis,*It) && !Clear(Eye,It->Body->GetSocketLocation(TEXT("spine_03")),*It)) continue;
        // A witness can call out the casualty to nearby colleagues once.
        for (TActorIterator<ADockGuard> Mate(GetWorld());Mate;++Mate)
        {
            if (Mate->bDown || Mate->bSaw || Mate->Vigilance>0 || Mate->LastVisual<2 || Mate->ContactAge<1.1f ||
                Mate->Duty!=EDockDuty::Defend || (*Mate!=this && Mate->KnownBodies.Contains(*It))) continue;
            if (*Mate!=this && (Mate->Deaf>0 || FVector::Dist(Eye,Mate->GetActorLocation())>1200 ||
                !Clear(Eye,Mate->GetActorLocation()+Eyes,*Mate))) continue;
            Mate->KnownBodies.Add(*It);
            Mate->Noise(Pelvis,3100,3100,true,EDockCue::Fallen);
        }
        break;
    }
}

// A partial silhouette or a peripheral glance earns attention first.
// A broken line of sight discards accumulated recognition immediately.
bool ADockGuard::Recognize(ACoopOperator* Candidate,FVector Point,bool Partial)
{
    if (!Candidate || Blind>0)
    {
        Glimpse.Reset();
        SeenTime=0;
        return false;
    }
    if (bSaw && Threat.Get()==Candidate)
    {
        SeenTime=FMath::Min(2.2f,SeenTime+.14f);
        return true;
    }
    if (Glimpse.Get()!=Candidate) { Glimpse=Candidate; SeenTime=0; }
    const FVector Delta=Point-GetActorLocation();
    const float Facing=float((-GetActorForwardVector()).Dot(Delta.GetSafeNormal2D()));
    const bool Recent=LastOpponent.Get()==Candidate && LastVisual<1.25f;
    const float RecognitionDelay=Recent?.10f:.14f+.24f*float(FMath::Clamp(Delta.Size2D()/3200.,0.,1.))+
        (Facing<.62f?.15f:0.f)+(Partial?.18f:0.f)+(Candidate->bIsCrouched?.08f:0.f);
    const bool Confirmed=SeenTime>=RecognitionDelay*GuardTune(*this).Reaction;
    SeenTime+=.14f;
    if (!Confirmed && !Alerted())
    {
        Focus=Point.GridSnap(165.);
        Memory=2.8f;
        Transition(EDockAlert::Suspicious);
    }
    return Confirmed;
}

void ADockGuard::CheckAngle()
{
    if (Blind>0 || RadioDelay>0) return;
    const FVector Here=GetActorLocation();
    if (Hide>0)
    {
        if (Navigate(EDockMove::Shelter,Focus)) ++CoverMoves;
        return;
    }
    if (Checks>=2 || Memory<.75f) return;
    // One local investigator. Others watch the angle from their post.
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        if (*It!=this && !It->bDown && It->Travel==EDockMove::Investigate &&
            (!It->Route.IsEmpty() || (It->Vigilance>0 && It->Checks>0 && !It->bSaw &&
                FVector::Dist2D(It->GetActorLocation(),Focus)<600)) &&
            FVector::Dist2D(It->Destination,Focus)<750) return;
    ++Checks;
    const FVector Bearing=(FVector(Focus)-Here).GetSafeNormal2D();
    const FVector Offset=Bearing.Cross(FVector::UpVector)*((Post%2?1.:-1.)*(Checks==1?125.:-230.));
    if (FVector::Dist2D(Here,Focus)>355 && (Checks==1 || Boldness>.54f))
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
