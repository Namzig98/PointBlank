// Development fixture for the route host. Guests remain at the van. Exercise
// player fire and real guard damage through the normal operator and shot traces.
// The tester scans in every direction and has precise aim. It is a reachability
// check under fire, not an estimate of human difficulty.
static bool CheckRaidContact(ADock04Controller& PC,ACoopOperator& Op,double Now,bool ReturnFire)
{
    if (Op.Life || PC.bPacking || Op.bReloading) return false;
    struct FReview
    {
        TWeakObjectPtr<ADockGuard> Watching;
        double Next=0;
    };
    static FReview Aim;
    const FVector Eye=Op.EyePosition();
    const FCollisionQueryParams Query(NAME_None,false,&Op);
    ADockGuard* Seen=nullptr;
    FVector At=FVector::ZeroVector;
    double Best=FMath::Square(2000.);
    for (TActorIterator<ADockGuard> It(Op.GetWorld());It;++It)
    {
        if (It->bDown || It->Dead || (ReturnFire && !It->Reports)) continue;
        const FVector Head=It->Body->GetSocketLocation(TEXT("head"))+FVector(0,0,5);
        const double D=FVector::DistSquared(Head,Eye);
        if (D>=Best) continue;
        FHitResult Trace;
        Op.GetWorld()->LineTraceSingleByChannel(Trace,Eye,Head,ECC_Visibility,Query);
        if (Trace.GetActor()!=*It) continue;
        Seen=*It;
        At=Head;
        Best=D;
    }
    if (!Seen) { Aim.Watching.Reset(); return false; }
    if (Seen!=Aim.Watching.Get())
    {
        Aim.Watching=Seen;
        Aim.Next=Now+.36;
    }
    PC.SetControlRotation((At-Eye).Rotation());
    if (Now>=Aim.Next)
    {
        if (!Op.Ammo() && Op.WeaponSlot) Op.SelectWeapon(0);
        else Op.DebugFireOnce();
        Aim.Next=Now+.22;
    }
    return true;
}
