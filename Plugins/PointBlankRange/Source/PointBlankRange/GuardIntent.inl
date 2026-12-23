// Game-thread sample, then pose-only math. No actor or world reads in Evaluate.
// Manny component basis is +Y forward. Let the eyes lead the shoulders toward
// the last perception cue. Never sample a hidden operator or modify AI facing.
struct FGuardIntent
{
    bool Active=false;
    double Look=0, Elevation=0, WeaponPitch=0, Brace=0, Expect=0, Rush=0, Breath=0;
    FVector CarryOffset=FVector::ZeroVector;
#if !UE_BUILD_SHIPPING
    double NextSample=0;
#endif

    void Update(const ADockGuard* G,double Dt,double Time,double Ready)
    {
        Active=G && !G->bDown;
        if (!Active) return;
        const bool Checking=G->Alert==EDockAlert::Investigate || G->Alert==EDockAlert::Search;
        const bool Engaged=G->Alert==EDockAlert::Combat;
        const bool Listening=G->Alert==EDockAlert::Suspicious;
        const bool Tracking=Checking || Engaged || Listening;
        const double Offset=Time+G->Post*1.63;
        const double Speed=G->RunVelocity.Size2D();
        const FVector Bearing=G->Body->GetComponentTransform().InverseTransformVectorNoScale(
            G->LookPoint()-G->GetActorLocation()-FVector(0,0,154));
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(-Bearing.X,Bearing.Y));
        // Short glances with a dwell between them. Stop scanning on contact.
        const double Sweep=FMath::SmoothStep(-.55,.55,FMath::Sin(Offset*1.32+.55*FMath::Sin(Offset*.87)));
        const double Glance=(2.*Sweep-1.)*(Checking?14.:Tracking?0.:8.);
        const double BearingWeight=Tracking?FMath::SmoothStep(5.,60.,Bearing.Size2D()):0.;
        const auto Ease=[Dt](double& V,double Goal,double Rate)
        {
            V+=(Goal-V)*(1.-FMath::Exp(-Rate*Dt));
        };
        Ease(Look,FMath::Clamp(Glance+BearingWeight*FMath::Clamp(Yaw,-42.,42.),-48.,48.),Tracking?14.:6.);
        Ease(Elevation,BearingWeight*FMath::Clamp(Bearing.Rotation().Pitch,-24.,23.),10.);
        Ease(WeaponPitch,Tracking?FMath::Clamp(G->PistolAim.Pitch,-34.,36.):0.,16.);
        Ease(Expect,Engaged?1.:Checking?.78:Listening?.52:0.,Tracking?10.:4.);
        Ease(Brace,G->ShelterPose==2?1.:G->ShelterPose?.38:0.,G->ShelterPose?12.:6.);
        Ease(Rush,FMath::SmoothStep(135.,310.,Speed),9.);
        Breath=FMath::Sin(Offset*2.42+Expect*1.2);
        // Pull the pistol closer to the ribs when taking cover or running.
        CarryOffset=FVector(-2.5*Expect,-11.*Brace-7.*Rush+4.*Expect,11.*Expect+5.*Brace+Rush*3.);
#if !UE_BUILD_SHIPPING
        if (G->Post<=1 && Time>=NextSample)
        {
            NextSample=Time+.4;
            if (FParse::Param(FCommandLine::Get(),TEXT("NightAwareness")) ||
                FParse::Param(FCommandLine::Get(),TEXT("GangmanCheck")))
                UE_LOG(LogTemp,Display,TEXT("NS14 guard=%d alert=%d yaw=%.1f pitch=%.1f ready=%.2f brace=%.2f rush=%.2f"),
                    G->Post,int32(G->Alert),Look,Elevation,Ready,Brace,Rush);
        }
#endif
    }

    void Pose(FBodyPose& Rig,double Rest,double Ready,double TwoHand,double Limp) const
    {
        if (Rest<=.001) return;
        // Upper chest follows the look more slowly than the neck. Share pitch
        // across both shoulders so the authored two-hand contact moves together.
        const double Free=1.-Ready;
        const double LookTurn=Look*Rest;
        const double ChestTurn=LookTurn*.25*Free;
        const double Tension=Rest*(1.-.68*Limp);
        const double Hunch=Tension*(Expect*3.8+Brace*9.+Rush*4.-Breath*.95)*Free;
        // The pistol clip already tucks the chin and leans into the sights.
        // Aim at the upper body rather than bending the neck all the way to
        // the combat focus (often the lower chest at close range).
        const double Aim=Rest*TwoHand*WeaponPitch*.78;
        const double Gaze=Rest*FMath::Lerp(Elevation,13.+WeaponPitch*.48,TwoHand);
        Rig.Bend("spine_01",FVector::ForwardVector,-Hunch*.54+Aim*.14);
        Rig.Bend("spine_03",FVector::ForwardVector,-Hunch*.46+Aim*.24);
        Rig.Bend("spine_03",FVector::UpVector,ChestTurn);
        Rig.Bend("neck_01",FVector::UpVector,(LookTurn-ChestTurn)*.55);
        Rig.Bend("head",FVector::UpVector,(LookTurn-ChestTurn)*.45);
        Rig.Bend("neck_01",FVector::ForwardVector,Hunch*.82+Gaze*.68-Aim*.28);
        Rig.Bend("head",FVector::ForwardVector,Gaze*.32-Aim*.10);
        // Fold the support elbow toward the chest as the weapon is brought up.
        // The ADS clip takes over completely before the firing threshold.
        const double Guarded=Tension*Free*Free*(Expect+Brace*.35);
        Rig.Bend("upperarm_l",FVector::ForwardVector,Guarded*16.);
        Rig.Bend("lowerarm_l",FVector::ForwardVector,Guarded*24.);
        if (FMath::Abs(Aim)>.05)
        {
            Rig.Bend("upperarm_l",FVector::ForwardVector,Aim*.62);
            Rig.Bend("upperarm_r",FVector::ForwardVector,Aim*.62);
        }
    }
};
