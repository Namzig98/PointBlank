// Compare the same receiving stack with both policies. Only the operator's
// actions are scripted. Perception and decisions run normally on the server.
auto* TrialPC=CastChecked<ADock04Controller>(GetWorld()->GetFirstPlayerController());
auto* TrialOp=Cast<ACoopOperator>(TrialPC->GetPawn());
TActorIterator<ADockGuard> Sentry(GetWorld());
if (!TrialOp || !Sentry) return;
const auto& Tactics=GuardLab::Trial;
static int TacticPhase=0, PassIndex=0, InitialSeed=Tactics.Seed, BeforeHide=0;
static const bool FirstLearned=Tactics.Learned;
static double Began=GetWorld()->GetTimeSeconds();
static FVector LastContact, FirstContact;
const double Elapsed=GetWorld()->GetTimeSeconds()-Began;
if (PassIndex==2) return;
if (Elapsed>8)
{
    UE_LOG(LogTemp,Error,TEXT("NS11D replay stalled phase=%d pass=%d seen=%d crouch=%d calls=%d executed=%d"),
        TacticPhase,PassIndex,Sentry->bSaw,TrialOp->bIsCrouched,Tactics.TacticalCalls,Tactics.LastExecuted);
    PassIndex=2;
    return;
}
if (TacticPhase==0 && Elapsed>.6)
{
    ensureAlways(Tactics.Loaded && Tactics.Seed==InitialSeed && Tactics.Learned==(PassIndex==0?FirstLearned:!FirstLearned));
    ensureAlways(Tactics.TacticalCalls==0 && Tactics.LastChoice==-1 && Tactics.LastExecuted==-1);
    ensureAlways(TrialOp->bIsCrouched && !Sentry->bSaw && !Sentry->SeesEyes(Sentry->SightOrigin(),*TrialOp));
    TrialOp->UnCrouch();
    TacticPhase=1;
}
else if (TacticPhase==1 && Sentry->bSaw)
{
    ensureAlways(!TrialOp->bIsCrouched && Sentry->Threat.Get()==TrialOp);
    TrialOp->Crouch();
    TacticPhase=2;
}
else if (TacticPhase==2 && TrialOp->bIsCrouched && !Sentry->bSaw)
{
    LastContact=Sentry->LastVisualPoint;
    if (!PassIndex) FirstContact=LastContact;
    else ensureAlways(LastContact.Equals(FirstContact,5.));
    ensureAlways(!Sentry->SeesEyes(Sentry->SightOrigin(),*TrialOp));
    // Shift sideways under cover after losing contact. Suppression may
    // finish against the saved point, never the new hidden position.
    TrialOp->SetActorLocation(TrialOp->GetActorLocation()+FVector(20,0,0),false,nullptr,ETeleportType::TeleportPhysics);
    BeforeHide=Sentry->Reports;
    Began=GetWorld()->GetTimeSeconds();
    TacticPhase=3;
}
else if (TacticPhase==3)
{
    ensureAlways(!Sentry->bSaw && !Sentry->Threat.IsValid() && Sentry->LastVisualPoint.Equals(LastContact,1.));
    ensureAlways(Sentry->Reports<=BeforeHide+2);
    if (Tactics.TacticalCalls<1 || Tactics.LastExecuted<0) return;
    ensureAlways(!Sentry->Suppressing() && !Sentry->SeesEyes(Sentry->SightOrigin(),*TrialOp));
    ensureAlways(Tactics.LastChoice>=0 && Tactics.LastChoice<6 && Tactics.LastExecuted<6);
    if (!Tactics.Learned) ensureAlways(Tactics.LastChoice==Tactics.LastScript);
    UE_LOG(LogTemp,Display,TEXT("NS11D replay seed=%d learned=%d choice=%d executed=%d script=%d hidden=%.2f calls=%d"),
        Tactics.Seed,Tactics.Learned,Tactics.LastChoice,Tactics.LastExecuted,Tactics.LastScript,Elapsed,Tactics.TacticalCalls);
    FScreenshotRequest::RequestScreenshot(Tactics.Learned?TEXT("TacticsLearned.png"):TEXT("TacticsScript.png"),true,false);
    BeforeHide=Sentry->Reports;
    Began=GetWorld()->GetTimeSeconds();
    TacticPhase=4;
}
else if (TacticPhase==4)
{
    ensureAlways(Sentry->Reports==BeforeHide);
    if (Elapsed<.35) return;
    ++PassIndex;
    if (PassIndex==2)
    {
        // Controlled observations after the live replay. Exercise legal
        // action selection with real navigation, independent of the F6 run.
        auto& TestGuard=**Sentry;
        int Used=0;
        for (int Case=0;Case<6;++Case)
        {
            TestGuard.Transition(EDockAlert::Patrol);
            TestGuard.Transition(EDockAlert::Search);
            const FVector From=Case==2?FVector(-1540,-150,2):FVector(-1775,-1075,2);
            TestGuard.SetActorLocation(From);
            TestGuard.A=TestGuard.B=From;
            TestGuard.Route.Reset();
            TestGuard.Memory=8;
            TestGuard.Focus=TestGuard.LastVisualPoint=Case==2?FVector(-3750,-150,30):FVector(-2049,599,112);
            TestGuard.LastVisual=Case==5?7.5f:1.f;
            TestGuard.Checks=Case==5?2:0;
            TestGuard.SinceImpact=Case==3?1:10;
            TestGuard.RecentSight=Case==5?.01f:.35f;
            TestGuard.ShotPressure=Case==3?.68f:0.f;
            TestGuard.RecentPressure=Case==3?1.f:0.f;
            TestGuard.Temperament.Init(2694,13);
            if (Case==3) TestGuard.Temperament.WitnessLoss();
            TestGuard.Temperament.Nerve=Case==0 || Case==2?.88f:Case==4?.54f:.22f;
            if (Case==4)
            {
                const FVector Ally=From+FVector(0,160,0);
                ADockGuard::SpawnPost(*GetWorld(),14,Ally,Ally,90);
            }
            TestGuard.ApplySearchPolicy(0,Case==5);
            const int Applied=Tactics.LastExecuted;
            ensureAlways(Applied>=0 && Applied<6 && !TestGuard.Threat.IsValid());
            Used|=1<<Applied;
            if (Applied==1) ensureAlways(TestGuard.SeekingCover() && TestGuard.PostSeconds>0);
            if (Applied==2) ensureAlways(TestGuard.Travel==EDockMove::Fire && !TestGuard.Route.IsEmpty());
            if (Applied==3) ensureAlways(TestGuard.SeekingCover() && TestGuard.SearchRetreatRest>0);
            if (Applied==5) ensureAlways(TestGuard.Alert==EDockAlert::Return);
            if (Case==4)
            {
                for (TActorIterator<ADockGuard> Mate(GetWorld());Mate;++Mate)
                    if (Mate->Post==14)
                    {
                        if (Applied==4) ensureAlways(Mate->Alert==EDockAlert::Investigate && !Mate->Threat.IsValid());
                        Mate->Destroy();
                    }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("NS11D tactics verified probeMask=%d"),Used);
        return;
    }
    FInputKeyEventArgs SwapMode;
    SwapMode.Event=IE_Pressed;
    SwapMode.Key=EKeys::F6;
    TrialPC->InputKey(SwapMode);
    TacticPhase=0;
    Began=GetWorld()->GetTimeSeconds();
}
