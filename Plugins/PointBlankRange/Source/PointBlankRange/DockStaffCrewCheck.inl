// Optional second-trip role for each remote operator in the crew session test.
// Only feed the owning client's movement controls. The listen server checks
// the positions independently before accepting the normal payroll pickup.
static void MoveStaffCrew(ADock04State& State,ADock04Controller& PC,ACoopOperator& Op)
{
    static const int Slot=[]()
    {
        int Index=0;
        FParse::Value(FCommandLine::Get(),TEXT("StaffCrew="),Index);
        return Index;
    }();
    if (Slot<1 || Slot>3 || State.HasAuthority() || PC.Extractions!=1 ||
        !State.bSecurityOff || State.Outcome || Op.Life) return;
    // This fixture has a single inbound and outbound leg per guest process.
    // The cut panel cues the approach. Wait inside until the case is carried.
    const double Time=State.GetWorld()->TimeSeconds;
    static double Go=Time+3.*(Slot-1),Since=Go;
    static int Point=0;
    static bool Inside=false,Return=false,Done=false;
    if (Done || Time<Go) return;
    if (Inside && !Return)
    {
        if (!State.Carrier) return;
        Point=Slot-1;
        Go=Since=Time+2.5*(3-Slot);
        Return=true;
        return;
    }
    static const FVector2D ToStaff[]={
        {-3720,2340},{-4350,2350},{-4800,2280},{-4840,2030},{-4830,1770},
        {-4760,1660},{-4840,1510},{-4860,1160},{-4590,825},{-3200,850},
        {-2800,850},{-2580,850},{-2430,850},{-2430,1110}
    };
    static const FVector2D FromStaff[]={
        {-2430,850},{-2580,850},{-2800,850},{-3100,850},{-3110,1120},
        {-3540,1120},{-3620,1280},{-4560,1280},{-4860,1160},{-4840,1510},{-4760,1660},
        {-4830,1770},{-4840,2030},{-4800,2280},{-4350,2350},{-3720,2340}
    };
    // Leave the middle of the loading lane open for the case carrier.
    const FVector2D Seats[]={{-3435,2210},{-3320,2530},{-3190,2210}};
    const int End=Return?UE_ARRAY_COUNT(FromStaff):UE_ARRAY_COUNT(ToStaff)-Slot;
    const FVector2D Target=Return?(Point==End?Seats[Slot-1]:FromStaff[Point]):ToStaff[Point];
    const FVector Delta=FVector(Target,0)-Op.GetActorLocation();
    if (Time-Since>14.)
    {
        UE_LOG(LogTemp,Error,TEXT("VS02 staff blocked guest=%d leg=%d point=%d at %s toward %s"),
            Slot,Return,Point,*Op.GetActorLocation().ToString(),*Target.ToString());
        Done=true;
        return;
    }
    if (!Return && Point==9) Op.Crouch();
    if (Return && Point==8) Op.UnCrouch();
    if (Delta.Size2D()>18.)
    {
        PC.SetControlRotation(Delta.GetSafeNormal2D().Rotation());
        Op.AddMovementInput(Delta.GetSafeNormal2D(),FMath::Min(1.,Delta.Size2D()/60.));
        return;
    }
    Since=Time;
    if (Point<End) { ++Point; return; }
    if (!Return)
    {
        ensureAlways(Op.bIsCrouched && Op.GetActorLocation().X> -2700.);
        PC.SetControlRotation({0,180,0});
        UE_LOG(LogTemp,Display,TEXT("VS02 guest=%d secured Staff at %s"),Slot,*Op.GetActorLocation().ToString());
        Inside=true;
    }
    else
    {
        ensureAlways(State.AtVan(Op));
        UE_LOG(LogTemp,Display,TEXT("VS02 guest=%d back aboard at %s"),Slot,*Op.GetActorLocation().ToString());
        Done=true;
    }
}
