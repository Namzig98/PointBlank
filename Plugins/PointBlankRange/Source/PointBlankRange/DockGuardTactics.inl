// Shared by Night Shift and Guard Lab. No target object or live target location
// enters the observation. Navigation still validates the chosen action.
bool ADockGuard::ApplySearchPolicy(int Scripted,bool Stale)
{
#if !UE_BUILD_SHIPPING
    if (!bRaidSearch && !GuardLab::Active(GetWorld())) return false;
#else
    if (!bRaidSearch) return false;
#endif
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State || !State->Navigation) return false;
    const FVector Here=GetActorLocation();
    const FVector Contact=LastVisualPoint;
    const bool Covered=SeekingCover() || bAtCover;
    const bool RecentHit=SinceImpact<4.f;
    ADockGuard* Helper=nullptr;
    bool Investigating=false;
    double Nearest=1450.;
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
    {
        if (*It==this || It->bDown || It->Duty!=EDockDuty::Defend || It->Blind>0 || It->Deaf>0 ||
            It->DroppedGun || It->Stance.Knee || It->Stance.Grounded || It->DrillOrderUntil>0 ||
            It->IncomingLook>0 || It->Hide>0 || It->bSaw || It->PostSeconds>0 ||
            It->SeekingCover() || It->bAtCover || It->LastVisual<2.f || It->Glimpse.IsValid()) continue;
        const FVector There=It->GetActorLocation();
        const double Distance=FVector::Distance(Here,There);
        if (Distance>1450. || FMath::Abs(There.Z-Here.Z)>50 || !Clear(Here+Eyes,There+Eyes,*It)) continue;
        if (It->Alert==EDockAlert::Investigate && FVector::Dist2D(It->Focus,Contact)<600)
        {
            Investigating=true;
            continue;
        }
        if (Distance<Nearest && It->ContactAge>=1.1f && It->Vigilance<=0 &&
            (It->Alert==EDockAlert::Patrol || It->Alert==EDockAlert::Return || It->Alert==EDockAlert::Suspicious))
        {
            Helper=*It;
            Nearest=Distance;
        }
    }
    const float Age=FMath::Clamp(LastVisual*.1f,0.f,1.f);
    const float X[]={Age,ShotPressure,Temperament.StressLevel(),Temperament.Nerve,float(RecentHit),
        float(Covered),float(Helper!=nullptr),float(Investigating),RecentSight,RecentPressure,
        float(FMath::Min(1.,FVector::Dist2D(Contact,Here)/3000.)),FMath::Min(1.f,Checks*.5f)};

    TArray<FVector> Possible;
    const bool Shelter=Covered || State->Navigation->Find(*this,EDockMove::Shelter,Contact,
        FVector::ZeroVector,A,B,Obstacle,Possible);
    uint8 Mask=1;
    if (Shelter) Mask|=1<<1;
    if (!Covered) Mask|=1<<2;
    if (Shelter && (ShotPressure>.15f || RecentHit)) Mask|=1<<3;
    if (Helper) Mask|=1<<4;
    if (Age>=.45f && ShotPressure<.25f) Mask|=1<<5;
    int Choice=INDEX_NONE;
    if (bRaidSearch)
    {
        float Q[6];
        Choice=RaidSearchPolicy()->Select(X,Mask,Q);
    }
#if !UE_BUILD_SHIPPING
    else
    {
        Choice=GuardLab::Choose(*this,X,Mask,Scripted);
        if (!GuardLab::Trial.Learned)
        {
            GuardLab::Executed(Scripted && Shelter?1:0);
            return false;
        }
    }
#endif
    if (Choice<0) return false;
    int Done=0;
    if (Choice==1 || Choice==3)
    {
        const FVector Previous=Focus;
        Focus=Contact;
        if (Covered || TakeCover())
        {
            Done=Choice;
            if (Choice==1)
            {
                PostPoint=Contact;
                PostSeconds=Temper.FRandRange(2.8f,4.8f)+.8f*(1.f-Temperament.Nerve);
            }
            else
            {
                // Keep the head down instead of stepping back out to watch.
                if (bAtCover) CoverWait=Hide=2.6f;
                else SearchRetreatRest=2.6f;
            }
        }
        else Focus=Previous;
    }
    else if (Choice==2 && !Covered && Navigate(EDockMove::Fire,Contact))
    {
        // The normal fire planner finds another open angle on this floor.
        Focus=Contact;
        Hide=0;
        Done=Choice;
    }
    else if (Choice==4 && Helper)
    {
        // Delegate a coarse opening while the reporting guard watches.
        const FVector ReportedAngle=Contact.GridSnap(100.);
        Helper->Transition(EDockAlert::Investigate);
        Helper->Focus=NightHearing::Bearing(*State,Helper->GetActorLocation()+Eyes,ReportedAngle);
        Helper->ContactPoint=ReportedAngle;
        Helper->ContactAge=0;
        Helper->Memory=FMath::Max(Helper->Memory,6.f);
        Helper->RadioDelay=.3f;
        Helper->RememberCue(Helper->Focus,TEXT("Called angle"),.55f);
        CallOut(TEXT("Check over there!"));
        Focus=PostPoint=Contact;
        PostSeconds=3.1f;
        Done=Choice;
    }
    else if (Choice==5 && Stale)
    {
        Memory=0;
        Transition(EDockAlert::Return);
        Done=Choice;
    }
    if (!Done && Stale) Checks=0;
#if !UE_BUILD_SHIPPING
    if (!bRaidSearch) GuardLab::Executed(Done);
    else if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("NS11D raid choice post=%d stale=%d mask=%d script=%d selected=%d applied=%d"),
            Post,Stale,Mask,Scripted,Choice,Done);
#endif
    // At first loss consume even a zero choice so the scripted post roll
    // cannot override it. At stale search, zero continues CheckAngle.
    return !Stale || Done!=0;
}
