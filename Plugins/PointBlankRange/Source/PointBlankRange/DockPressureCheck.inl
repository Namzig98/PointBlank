// The short route checks exit assignments. The long routes leave the
// operator in the room, with damage on, until the motor actually stops.
if (FParse::Param(FCommandLine::Get(),TEXT("NightPressure")))
{
    if (ReviewIndex==2)
    {
        // Keep defending while the external runner drains the final log.
        if (!Outcome) CheckRaidContact(*Host,*Op,Now,true);
        return;
    }
    const bool Locked=FParse::Param(FCommandLine::Get(),TEXT("NightLockdownCheck"));
    const bool Defend=Locked || FParse::Param(FCommandLine::Get(),TEXT("NightDefenseCheck"));
    const bool TestBrace=Defend || FParse::Param(FCommandLine::Get(),TEXT("NightDrillCheck"));
    const FVector Motor=BoxLocation(*this,NightShift::SafeBox)+FVector(0,0,19);
    const auto BraceKey=[&](EInputEvent Input)
    {
        Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::F,Input,Input==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    struct FResponse
    {
        int InitialReports=INDEX_NONE,Returned=0;
        double Nearest=MAX_dbl;
        FVector Goal=FVector::ZeroVector;
    };
    static TMap<int32,FResponse> Responses;
    if (ReviewIndex<0)
    {
        Responses.Reset();
        ReviewTime=0;
        if (!Locked)
        {
            ensureAlways(Op->TeleportTo({-1870,950,96},FRotator::ZeroRotator));
            Host->ServerUse();
            ensureAlways(bSecurityOff && !SecurityLevel && Finds[OffBooks::Index].Type==OffBooks::Clean);
        }
        ensureAlways(Op->TeleportTo({2470,-240,96},FRotator::ZeroRotator));
        Host->ServerDrill();
        ensureAlways(SecurityLevel==2 && DrillEnds[0]>Now+21);
        if (TestBrace)
        {
            Host->SetControlRotation((Motor-Op->EyePosition()).Rotation());
            BraceKey(IE_Pressed);
        }
        Until=DrillEnds[0]+29;
        ReviewIndex=0;
        return;
    }
    if (!OpenSafes)
    {
        if (ReviewIndex && !Defend) return;
        if (Defend) ensureAlways(FVector::Dist2D(Op->GetActorLocation(),Motor)<175);
        if (TestBrace && Driller==Op && Now-BraceSince>.25) ReviewTime=Now-BraceSince;
        for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
        {
            if (!G->bAnsweredDrill) continue;
            auto& Response=Responses.FindOrAdd(G->Post);
            if (Response.InitialReports==INDEX_NONE)
            {
                Response.InitialReports=G->Reports;
                Response.Goal=G->DrillGoal;
            }
            Response.Nearest=FMath::Min(Response.Nearest,FVector::Dist(G->GetActorLocation(),Response.Goal));
            Response.Returned=G->Reports-Response.InitialReports;
            if (ReviewIndex || Response.Returned<=0) continue;
            const double Remaining=Safes::WorkLeft(*this,0,Now);
            UE_LOG(LogTemp,Display,TEXT("NS12 drill fire post=%d remaining=%.2f"),G->Post,Remaining);
            if (TestBrace)
            {
                if (!ensureAlways(ReviewTime>.25 && Remaining>0 && Remaining<22.-(Now-DrillStarted))) return;
                UE_LOG(LogTemp,Display,TEXT("VS01 brace under fire post=%d held=%.2f elapsed=%.2f"),
                    G->Post,ReviewTime,Now-DrillStarted);
            }
            ReviewIndex=1;
            if (!Defend)
            {
                if (TestBrace) BraceKey(IE_Released);
                ensureAlways(Op->TeleportTo(Dock04::NightSpawn(0),FRotator::ZeroRotator));
                return;
            }
        }
        // Defend against shooters using the normal weapon traces. Turning
        // back to the motor lets the ordinary input path re-engage the brace.
        if (!CheckRaidContact(*Host,*Op,Now,true) && TestBrace)
            Host->SetControlRotation((Motor-Op->EyePosition()).Rotation());
        return;
    }
    ensureAlways(ReviewIndex==1 && !EscalateAt && bBackupSent && bServiceOpen && DrillPushes[0]==3 && bExitOrdered);
    if (Locked)
        ensureAlways(!bSecurityOff && SecurityLevel==3 && (ClosedRoutes&2) && RouteShutters[1]->IsCollisionEnabled() && DyeAt>Now);
    else
        ensureAlways(bSecurityOff && SecurityLevel==2 && !ClosedRoutes && !DyeAt && Finds[OffBooks::Index].Type==OffBooks::Clean);
    if (Defend)
    {
        BraceKey(IE_Released);
        int Engaged=0,Arrivals=0;
        for (const auto& Pair:Responses)
        {
            const auto& R=Pair.Value;
            Engaged+=R.Returned>0;
            Arrivals+=R.Nearest<65;
            UE_LOG(LogTemp,Display,TEXT("VS01 responder post=%d goal=%s nearest=%.1f shots=%d"),
                Pair.Key,*R.Goal.ToCompactString(),R.Nearest,R.Returned);
        }
        const double Elapsed=Now-DrillStarted;
        ReviewIndex=2;
        // Two responders must actually shoot. Reaching a wall or getting
        // an order alone cannot satisfy this full-duration check.
        if (!ensureAlways(Responses.Num()==3 && Engaged>=2 && Host->Health>0 && !Op->Life && Op->Shots>0 &&
            Elapsed>=16. && Elapsed<22.25 && FVector::Dist2D(Op->GetActorLocation(),Motor)<175)) return;
        UE_LOG(LogTemp,Display,TEXT("VS01 defense verified locked=%d elapsed=%.2f hp=%d shots=%d sent=%d engaged=%d arrived=%d"),
            Locked,Elapsed,Host->Health,Op->Shots,Responses.Num(),Engaged,Arrivals);
        return;
    }
    if (!Carrier) Carrier=Op;
    TickSecurity(.25f);
    int Posted=0;
    for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
        if (!G->YardPost() && G->bCoverExit && G->bAiming && FVector::Dist(G->GetActorLocation(),G->DrillGoal)<65 &&
            -G->GetActorForwardVector().X>.90)
        {
            ++Posted;
        }
    if (Posted<2 && Now<Until) return;
    ensureAlways(Posted>=2);
    UE_LOG(LogTemp,Display,TEXT("NS12 exit guards in position=%d"),Posted);
    ensureAlways(bWestChecked && bWestOrdered && !TraceParcel::Armed(*this));
    UE_LOG(LogTemp,Display,TEXT("NS02 pressure verified alert without lockdown, three responders and exit cover"));
    ReviewIndex=2;
    return;
}
