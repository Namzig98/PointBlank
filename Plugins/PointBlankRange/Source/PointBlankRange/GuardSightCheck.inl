// Fixed-step solo fixture in the Loading duel, on a disposable profile.
auto* Controller=CastChecked<ADock04Controller>(GetWorld()->GetFirstPlayerController());
auto* Subject=Cast<ACoopOperator>(Controller->GetPawn());
TActorIterator<ADockGuard> Guard(GetWorld());
if (!Subject || !Guard) return;
static int Phase=0, Before=0;
static double At=GetWorld()->GetTimeSeconds();
static FVector LastSeen;
const double Now=GetWorld()->GetTimeSeconds();
const double PhaseTime=Now-At;
const int Meter=Controller->Exposure;
auto StepSight=[&](const TCHAR* Shot)
{
    UE_LOG(LogTemp,Display,TEXT("NS11B sight phase=%d age=%.2f meter=%d shots=%d alert=%d"),Phase,PhaseTime,Meter,Guard->Reports,int(Guard->Alert));
    if (Shot) FScreenshotRequest::RequestScreenshot(Shot,true,false);
    ++Phase;
    At=Now;
};
if (Phase<12 && PhaseTime>8)
{
    UE_LOG(LogTemp,Error,TEXT("Sight timeout phase=%d meter=%d shots=%d alert=%d"),Phase,Meter,Guard->Reports,int(Guard->Alert));
    return;
}
if (Phase==0)
{
    Subject->Crouch();
    if (Meter>10 && Meter<100) StepSight(TEXT("SightGlimpse.png"));
}
else if (Phase==1 && PhaseTime>.25)
{
    ensureAlways(Meter>0 && Meter<100 && !Guard->bSaw && !Guard->Reports);
    Subject->SetActorLocation({-3590,2270,-25},false,nullptr,ETeleportType::TeleportPhysics);
    StepSight(nullptr);
}
else if (Phase==2 && PhaseTime>.45)
{
    ensureAlways(Meter==101 && Guard->Alert==EDockAlert::Investigate && !Guard->Reports && !Guard->Threat.IsValid());
    StepSight(TEXT("SightSearch.png"));
}
else if (Phase==3 && Meter==0)
{
    ensureAlways(!Guard->Reports);
    StepSight(TEXT("SightHidden.png"));
}
else if (Phase==4 && PhaseTime>.2)
{
    Subject->SetActorLocation({-3750,-150,-25},false,nullptr,ETeleportType::TeleportPhysics);
    StepSight(nullptr);
}
else if (Phase==5 && Meter==100)
{
    ensureAlways(Guard->bSaw && !Guard->Reports && PhaseTime>.85);
    StepSight(TEXT("SightSpotted.png"));
}
else if (Phase==6 && Guard->Reports>0)
{
    Before=Guard->Reports;
    LastSeen=Guard->LastVisualPoint;
    Subject->SetActorLocation({-3590,2270,-25},false,nullptr,ETeleportType::TeleportPhysics);
    StepSight(nullptr);
}
else if (Phase==7 && Meter==102) StepSight(TEXT("SightSuppress.png"));
else if (Phase==8 && PhaseTime>2.2)
{
    ensureAlways(!Guard->bSaw && Guard->LastVisualPoint.Equals(LastSeen,1.) && !Guard->Suppressing() &&
        Guard->Reports>Before && Guard->Reports<=Before+2 && Meter==101);
    StepSight(nullptr);
    // Real Fruit Co stack in the receiving aisle. Lock the guard's feet,
    // not the operator's crouch or camera. Explicitly sample each sight line.
    bDevFreeze=true;
    Guard->SetActorLocationAndRotation({-1930,210,2},FRotator(0,90,0));
    Guard->Transition(EDockAlert::Patrol);
    Guard->LastVisual=Guard->ContactAge=100;
    Guard->Sightings.Reset();
    Guard->Checking.Reset();
    Guard->Glimpse.Reset();
    Guard->FollowShots=0;
    Subject->SetActorLocation({-1930,-596,66},false,nullptr,ETeleportType::TeleportPhysics);
    Controller->SetControlRotation(FRotator(0,90,0));
}
else if (Phase==9 && PhaseTime>.55)
{
    const FVector Eye=Guard->SightOrigin();
    const FVector Camera=Subject->EyePosition();
    UE_LOG(LogTemp,Display,TEXT("NS11B sight crate eye=%s camera=%s open=%d"),*Eye.ToString(),*Camera.ToString(),Guard->SeesEyes(Eye,*Subject));
    for (int I=0;I<24;++I) Guard->Sense();
    ensureAlways(!Guard->Sightings.Contains(Subject) && !Guard->bSaw && !Guard->Threat.IsValid());
    // A second guard looking along this side of the stack has a clear view.
    // Their confirmation must not leak into the screened guard's perception.
    const FVector SidePost(-2170,-596,2);
    ADockGuard::SpawnPost(*GetWorld(),0,SidePost,SidePost,0);
    bool SideSaw=false;
    for (TActorIterator<ADockGuard> Other(GetWorld());Other;++Other)
    {
        if (Other->Post!=0) continue;
        for (int I=0;I<20;++I) Other->Sense();
        SideSaw=Other->bSaw && Other->Threat.Get()==Subject;
        Other->ReportContact(Camera);
        Other->Destroy();
    }
    Guard->Sense();
    ensureAlways(Guard->ContactAge==0);
    ensureAlways(SideSaw && !Guard->bSaw && !Guard->Threat.IsValid() && !Guard->Sightings.Contains(Subject));
    UE_LOG(LogTemp,Display,TEXT("NS11B sight independent side=%d screened=%d"),SideSaw,Guard->bSaw);
    StepSight(TEXT("SightCrate.png"));
}
else if (Phase==10 && PhaseTime>.2)
{
    Subject->UnCrouch();
    StepSight(nullptr);
}
else if (Phase==11 && PhaseTime>.75)
{
    UE_LOG(LogTemp,Display,TEXT("NS11B sight standing eye=%s camera=%s open=%d"),
        *Guard->SightOrigin().ToString(),*Subject->EyePosition().ToString(),Guard->SeesEyes(Guard->SightOrigin(),*Subject));
    for (int I=0;I<20;++I) Guard->Sense();
    ensureAlways(Guard->bSaw && Guard->Threat.Get()==Subject);
    StepSight(TEXT("SightAboveCrate.png"));
}
else if (Phase==12 && PhaseTime>.25)
{
    // Sample the upper rail from below. Count angles where either old ray
    // cleared the rail while the new camera path is screened.
    const FVector Ledge(525,1075,402);
    Guard->SetActorLocationAndRotation(Ledge,FRotator(0,69,0));
    StepSight(nullptr);
}
else if (Phase==13 && PhaseTime>.35)
{
    const FVector Ledge=Guard->GetActorLocation();
    int Disagreements=0,OpenViews=0;
    for (int Y=330;Y<=930;Y+=5)
    {
        Subject->SetActorLocation(FVector(310,Y,92),false,nullptr,ETeleportType::TeleportPhysics);
        const FVector Legacy=Ledge+FVector(0,0,154);
        const bool Old=Guard->Clear(Legacy,Subject->GetActorLocation()+FVector(0,0,22),Subject) ||
            Guard->Clear(Legacy,Subject->GetPawnViewLocation(),Subject);
        if (Guard->SeesEyes(Guard->SightOrigin(),*Subject)) ++OpenViews;
        else if (Old) ++Disagreements;
    }
    UE_LOG(LogTemp,Display,TEXT("NS11B sight rail samples=121 open=%d rejectedLegacy=%d"),OpenViews,Disagreements);
    ensureAlways(OpenViews>0 && Disagreements>0);
    StepSight(nullptr);
    // Same unobstructed lane for each trial. Vary facing, not the geometry.
    const FVector Station(-2170,-596,2);
    Subject->SetActorLocation({-2020,-596,92},false,nullptr,ETeleportType::TeleportPhysics);
    int Completed=0;
    for (int Case=0;Case<5;++Case)
    {
        ADockGuard::SpawnPost(*GetWorld(),0,Station,Station,Case==0?0:Case==1?90:180);
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (It->Post!=0 || *It==*Guard) continue;
            auto& Probe=**It;
            if (Case==3 || Case==4)
            {
                Probe.Vigilance=8;
                Probe.Memory=8;
                Probe.Transition(EDockAlert::Investigate);
                Probe.Focus=Station-FVector(450,0,0);
                Probe.Noise(Subject->GetActorLocation(),780,296,false,EDockCue::Footstep);
            }
            for (int TickIndex=0; TickIndex<6; ++TickIndex)
            {
                Probe.Sense();
                if (Case==4) Probe.Advance(.14f);
            }
            const double Facing=(-Probe.GetActorForwardVector()).X;
            UE_LOG(LogTemp,Display,TEXT("NS11C approach case=%d alert=%d seen=%d facing=%.2f focusX=%.0f recall=%d parts=%d reason=%s"),
                Case,int(Probe.Alert),Probe.bSaw,Facing,Probe.Focus.X,Probe.Recall.Num(),int(Probe.VisibleParts),*Probe.SenseReason);
            ++Completed;
            {
                if (Case==0) ensureAlways(Probe.bSaw && Probe.Recall.Num()>0);
                if (Case==1) ensureAlways(Probe.Alerted());
                if (Case==2) ensureAlways(!Probe.Alerted() && !Probe.bSaw);
                if (Case==3) ensureAlways(!Probe.bSaw && Probe.Focus.X>Station.X && Probe.Recall.Num()>0);
                if (Case==4) ensureAlways(Facing>.6);
            }
            Probe.Destroy();
        }
    }
    ensureAlways(Completed==5);
    UE_LOG(LogTemp,Display,TEXT("NS11B sight verified"));
}
