// The standing planner requires a firing lane. An injured guard needs
// protection first, and a route the grounded body can actually traverse.
bool ADockGuard::ChooseCover()
{
    if (!bWarehouse) return ARangeDummy::ChooseCover();
    const FVector Here=GetActorLocation();
    ARangeDummy::AimPoint=InjuryBearing.IsZero()?FVector(Focus):InjuryBearing;
    Replan=false;
    HasBend=HasEdge=false;
    Think=1.25f;
    Stance.Arrived=false;
    bShelteredGoal=false;
    // Test the low silhouette against solid scenery, excluding other guards.
    FCollisionQueryParams Walls(NAME_None,false,this);
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It) Walls.AddIgnoredActor(*It);
    const FVector Away=(Here-ARangeDummy::AimPoint).GetSafeNormal2D();
    const bool Low=Stance.Grounded;
    auto Protected=[&](FVector Spot)
    {
        const FVector Toward=(ARangeDummy::AimPoint-Spot).GetSafeNormal2D();
        const FVector Side=Toward.Cross(FVector::UpVector)*21.;
        const FVector Head=Spot+Toward*(Low?62.:0.)+FVector(0,0,Low?28:119);
        if (Low && GetWorld()->SweepTestByChannel(Spot+FVector(0,0,25),Head+Toward*32,
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(20),Walls)) return false;
        for (double Sign:{0.,-1.,1.})
        {
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Head+Side*Sign,ARangeDummy::AimPoint,
                    ECC_Visibility,Walls) || Hit.Distance>260 || Hit.Distance<12 ||
                    !Hit.GetComponent() || Hit.GetComponent()->GetCollisionObjectType()==ECC_Pawn) return false;
        }
        return true;
    };
    if (Protected(Here))
    {
        CrawlGoal=Here;
        bShelteredGoal=true;
        return true;
    }
    double Best=1.e9;
    FVector Escape=Here;
    double Gain=0;
    for (double Range:{95.,170.,265.,380.,510.})
    {
        if (Range>=Best) break;
        for (int I=0;I<16;++I)
        {
            const FVector Direction=Away.RotateAngleAxis(I*22.5,FVector::UpVector);
            const FVector Candidate=Here+Direction*Range;
            if (YardPost() && !FDockNavigation::InCourt(Candidate)) continue;
            const double Alignment=Direction.Dot(Away);
            if (Range<=170 && Range*(.4+Alignment)>Gain && PathClear(Here,Candidate))
            {
                Escape=Candidate;
                Gain=Range*(.4+Alignment);
            }
            if (!Protected(Candidate)) continue;
            FVector Turn;
            if (!RouteTo(Candidate,Turn) || (YardPost() && !FDockNavigation::InCourt(Turn))) continue;
            const double Cost=FVector::Dist2D(Here,Turn)+FVector::Dist2D(Turn,Candidate)+50.*(1.-Alignment);
            if (Cost>=Best) continue;
            Best=Cost;
            CrawlGoal=Candidate;
            BendPoint=Turn;
            HasBend=!Turn.Equals(Candidate,1.);
            bShelteredGoal=true;
        }
    }
    // When caught in an open aisle, get some separation then search again.
    if (!bShelteredGoal)
    {
        if (Gain<=0 || RetreatAttempts>=2) return false;
        CrawlGoal=Escape;
        ++RetreatAttempts;
    }
    else ++CoverMoves;
    return true;
}

bool ADockGuard::WithdrawInjured(float Dt)
{
    if (Duty!=EDockDuty::Defend) ReleasePair();
    Route.Reset();
    Goal=GetActorLocation();
    PageGoal=FVector::ZeroVector;
    DrillOrderUntil=0;
    bCoverExit=bAtCover=bAiming=false;
    Pace=FVector::ZeroVector;
    Think-=Dt;
    // Reassess cover when a visible attacker comes around it. Never steer
    // toward a hidden player's current location.
    if (bSaw && !InjuryBearing.IsZero() && Think<=0 &&
        (InjuryBearing-Goal).GetSafeNormal2D().Dot((LastVisualPoint-Goal).GetSafeNormal2D())<.55)
    {
        InjuryBearing=LastVisualPoint;
        Replan=true;
        RetreatAttempts=0;
    }
    if (Stance.Grounded)
    {
        bDragging=false;
        // Trade travel for a brief look back and one poorly supported shot.
        // An impact gives a bearing only. A shot still needs fresh sight.
        GroundRest=FMath::Max(0.f,GroundRest-Dt);
        GroundWindow=FMath::Max(0.f,GroundWindow-Dt);
        const bool CanBrace=Stance.Roll>.97f && SinceImpact>.48f && Blind<=0 &&
            !DroppedGun && Function.Hand && Function.Grip()>=Function.MinimumGrip && Transfer<0;
        if (!CanBrace) GroundWindow=0;
        if (CanBrace && GroundRest<=0 && GroundWindow<=0 && (bSaw || bCheckImpact))
        {
            GroundWindow=bSaw?1.75f:3.25f;
            bCheckImpact=false;
            Salvo=FollowShots=0;
        }
        Stance.Clear=GroundWindow>0;
        if (Stance.Clear)
        {
            GroundRest=Stance.Arrived || Stance.Blocked?1.1f:2.4f;
            const FVector Bearing=bSaw?LastVisualPoint:InjuryBearing;
            const double Desired=(GetActorLocation()-Bearing).Rotation().Yaw;
            SetActorRotation(FRotator(0,FMath::FixedTurn(GetActorRotation().Yaw,Desired,Dt*112.),0));
            return !bSaw;
        }
        // AdvanceGround owns steering and both the one- and two-arm strokes.
        if (Stance.Blocked || (Stance.Arrived && !bShelteredGoal)) Replan=true;
        return true;
    }
    if (SinceImpact<.55f || Stance.Lower<.9f || Stance.Rising())
    {
        bDragging=false;
        return true;
    }
    if (Replan || (!bDragging && !Hiding))
    {
        if (Think>0) return !bSaw;
        Hiding=false;
        bDragging=ChooseCover();
        if (!bDragging) return false;
    }
    if (bDragging)
    {
        Moving=true;
        FollowRoute(Dt);
        bDragging=Moving;
        if (Hiding && !bShelteredGoal) { Hiding=false; Think=.25f; }
        if (bDragging) return true;
    }
    if (Hiding) TurnToward((GetActorLocation()-FVector(Focus)).Rotation().Yaw,Dt);
    return false;
}
