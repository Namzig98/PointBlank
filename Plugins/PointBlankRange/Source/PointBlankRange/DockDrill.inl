namespace Safes
{
// Each contract has one drill. Its replicated deadline counts down at normal
// speed. While braced, extrapolate the extra work from the server start time.
constexpr double BraceRate=DrillSeconds/16.;
constexpr double BraceLease=.45;

double WorkLeft(const ADock04State& State,int SlotIndex,double Now)
{
    const double Extra=SlotIndex==0 && State.Driller?
        (BraceRate-1.)*FMath::Max(0.,Now-State.BraceSince):0.;
    return State.DrillEnds[SlotIndex]-Now-Extra;
}

bool CanDrill(const ADock04State& State,const ADock04Controller& PC,const ACoopOperator& Op)
{
    return State.IsExpedition() && !State.Outcome && !State.bLeaving && State.Deadline>State.GetServerWorldTimeSeconds() &&
        !State.CapturesOperatorInput(PC) && State.OperatorAccess(Op)==EOperatorAccess::Active &&
        PC.GetViewTarget()==&Op && !Op.Life && PC.Health>0 && !Op.bReloading && !PC.HealEnd && !PC.PendingSearch;
}

bool FacingDrill(const ADock04State& State,const ADock04Controller& PC,const ACoopOperator& Op)
{
    const auto Targets=Sites(State);
    if (Targets.Num()!=1 || !Running(State,Targets[0].Box) || !CanDrill(State,PC,Op)) return false;
    const FVector Motor=BoxLocation(State,Targets[0].Box)+FVector(0,0,19);
    return !Op.IsAiming() && FVector::DistSquared2D(Op.GetActorLocation(),Motor)<=FMath::Square(175.) &&
        FVector::DotProduct(PC.GetControlRotation().Vector(),(Motor-Op.EyePosition()).GetSafeNormal())>=.94 &&
        Nearby(State,Op)==Targets[0].Box;
}

void BraceInput(ADock04State& State,ADock04Controller& PC,bool Packing)
{
    auto* Op=Cast<ACoopOperator>(PC.GetPawn());
    const bool Free=Op && !Packing && !PC.IsInputKeyDown(EKeys::LeftMouseButton);
    if (Free && PC.WasInputKeyJustPressed(EKeys::F) && CanDrill(State,PC,*Op))
    {
        const int Box=Nearby(State,*Op);
        if (Box>=0 && !Running(State,Box)) PC.ServerDrill();
    }
    // A tap mounts the drill without flashing a faster estimate for one frame.
    if (Free && PC.GetInputKeyTimeDown(EKeys::F)>=.15f && (!State.Driller || State.Driller==Op) &&
        FacingDrill(State,PC,*Op))
    {
        const double Now=PC.GetWorld()->GetTimeSeconds();
        if (Now<PC.NextBraceInput) return;
        PC.NextBraceInput=Now+.18;
        PC.ServerBrace(true);
    }
    else if (PC.NextBraceInput>0)
    {
        PC.NextBraceInput=0;
        PC.ServerBrace(false);
    }
}

void StopBrace(ADock04State& State)
{
    if (!State.BraceUntil) return;
    // Bank only the interval already checked by authority. No packet can
    // advance progress by itself or claim time spent disconnected.
    if (State.DrillEnds.IsValidIndex(0) && State.DrillEnds[0]>0)
        State.DrillEnds[0]-=float((BraceRate-1.)*(State.BraceVerified-State.BraceSince));
    State.Driller=nullptr;
    State.BraceSince=State.BraceUntil=State.BraceVerified=0;
    State.ForceNetUpdate();
}

void TickBrace(ADock04State& State)
{
    if (!State.BraceUntil) return;
    const double Now=State.GetServerWorldTimeSeconds();
    auto* Op=State.Driller.Get();
    auto* PC=IsValid(Op)?Cast<ADock04Controller>(Op->GetController()):nullptr;
    if (PC && Op->Shots!=State.BraceShots) PC->NextBraceRequest=Now+.45;
    if (!PC || PC->GetPawn()!=Op || Now>State.BraceUntil || Op->Shots!=State.BraceShots ||
        Now<PC->LastDamage+.6 || !FacingDrill(State,*PC,*Op))
        StopBrace(State);
    else State.BraceVerified=Now;
}
}

void ADock04Controller::ServerBrace_Implementation(bool Held)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !Op || AccountSlot.IsEmpty()) return;
    if (!Held)
    {
        if (State->Driller==Op) Safes::StopBrace(*State);
        return;
    }
    const double Now=State->GetServerWorldTimeSeconds();
    if (Now<NextBraceRequest) return;
    NextBraceRequest=Now+.1;
    if (State->BraceUntil && (Now>State->BraceUntil || !IsValid(State->Driller.Get()))) Safes::StopBrace(*State);
    if ((State->Driller && State->Driller!=Op) || Now<LastDamage+.6 || !Safes::FacingDrill(*State,*this,*Op)) return;
    if (!State->Driller)
    {
        State->Driller=Op;
        State->BraceSince=State->BraceVerified=Now;
        State->BraceShots=Op->Shots;
        State->ForceNetUpdate();
    }
    State->BraceUntil=Now+Safes::BraceLease;
}
