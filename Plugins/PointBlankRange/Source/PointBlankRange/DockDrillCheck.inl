// After real Garage dispatch and the NightCheck disposable-profile checks.
if (FParse::Param(FCommandLine::Get(),TEXT("NightDrillCheck")) &&
    !FParse::Param(FCommandLine::Get(),TEXT("NightPressure")))
{
    if (Now<1 || !RaidId.IsValid() || Now<Until || ReviewIndex==7) return;
    const FVector AtSafe(2470,-240,96);
    const FVector Motor=BoxLocation(*this,NightShift::SafeBox)+FVector(0,0,19);
    const auto Face=[&](ADock04Controller& PC)
    {
        PC.SetControlRotation((Motor-CastChecked<ACoopOperator>(PC.GetPawn())->EyePosition()).Rotation());
    };
    Until=Now+.2;
    if (ReviewIndex<0)
    {
        ensureAlways(Op->TeleportTo(AtSafe,FRotator::ZeroRotator));
        Host->ServerDrill();
        ensureAlways(SecurityLevel>=2 && FMath::Abs(DrillEnds[0]-Now-22.)<.01);
        Host->SetControlRotation(FRotator::ZeroRotator);
        Host->ServerBrace(true);
        ensureAlways(!Driller);
    }
    else if (ReviewIndex==0)
    {
        ensureAlways(Op->TeleportTo({-1870,950,96},FRotator::ZeroRotator));
        Face(*Host);
        Host->ServerBrace(true);
        ensureAlways(!Driller);
        ensureAlways(Op->TeleportTo(AtSafe,FRotator::ZeroRotator));
    }
    else if (ReviewIndex==1)
    {
        Face(*Host);
        { TGuardValue<bool> InPack(Host->bPacking,true); ensureAlways(!Safes::FacingDrill(*this,*Host,*Op)); }
        Host->ServerBrace(true);
        Host->ServerBrace(true);
        Host->ServerDrill();
        if (Count>1)
        {
            auto* Other=Crew[1];
            ensureAlways(Other->GetPawn()->TeleportTo({2580,-240,96},FRotator::ZeroRotator));
            Face(*Other);
            ensureAlways(Safes::FacingDrill(*this,*Other,*CastChecked<ACoopOperator>(Other->GetPawn())));
            Other->ServerBrace(true);
            Other->ServerBrace(false);
        }
        Host->ServerTossBolt(Op->SightDirection());
        ensureAlways(Driller==Op && BraceSince==Now && !Host->bBoltSpent && !Bolts && Host->NextBoltTry<=Now);
    }
    else if (ReviewIndex==2)
    {
        const double Left=Safes::WorkLeft(*this,0,Now);
        ensureAlways(FMath::Abs(Left-(DrillStarted+22.-Now-.375*(Now-BraceSince)))<.01);
        Host->ServerBrace(false);
        ensureAlways(!Driller && FMath::Abs(DrillEnds[0]-Now-Left)<.01);
        Host->ServerBrace(true);
        ensureAlways(Driller==Op);
        Op->DebugFireOnce();
        Until=Now+.65;
    }
    else if (ReviewIndex==3)
    {
        ensureAlways(!Driller && Op->Shots>0);
        Face(*Host);
        Host->ServerBrace(true);
        ensureAlways(Driller==Op);
        Host->SetControlRotation(FRotator::ZeroRotator);
    }
    else if (ReviewIndex==4)
    {
        ensureAlways(!Driller);
        Face(*Host);
        Host->ServerBrace(true);
        ensureAlways(Driller==Op);
        Until=Now+.7; // Lose both the release and all renewals.
    }
    else if (ReviewIndex==5)
    {
        ensureAlways(!Driller && DrillEnds[0]>DrillStarted+21.65 && DrillEnds[0]<DrillStarted+22.);
        Face(*Host);
        // The uninterrupted phase must be driven by actual held input.
        Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::F,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        Until=Now+.65;
        SegmentStart=Now;
    }
    else if (!OpenSafes)
    {
        if (!ensureAlways(Now-DrillStarted<18.)) return;
        if (Count>1 && Way>=2)
        {
            if (Way==2)
            {
                if (!ensureAlways(Now-SegmentStart<1.6)) return;
                if (!Driller || Driller==Op) return;
                if (!ensureAlways(BraceSince>=SegmentStart && Driller==Crew[1]->GetPawn())) return;
                Way=3;
                UE_LOG(LogTemp,Display,TEXT("VS01 drill transferred to guest"));
            }
            ensureAlways(Driller==Crew[1]->GetPawn());
            return;
        }
        if (!ensureAlways(Driller==Op && BraceSince>=SegmentStart && BraceSince<SegmentStart+.5 &&
            Host->NextBraceInput>0)) return;
        if (Count>1 && Now-SegmentStart>=3.)
        {
            Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                EKeys::F,IE_Released,0.f,false,FPlatformTime::Cycles64()));
            SegmentStart=Now;
            Way=2;
            return;
        }
        if (Count==1 && Now-SegmentStart>=2. && !Way)
        {
            SliceFrame(TEXT("VS01_Bracing.png"),true,false);
            Way=1;
        }
        return;
    }
    else
    {
        Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::F,IE_Released,0.f,false,FPlatformTime::Cycles64()));
        Host->ServerBrace(true); // A late renewal must not reopen a completed drill.
        const double Elapsed=Now-DrillStarted;
        if (!ensureAlways(!Driller && !DrillEnds[0] && OpenSafes==NightShift::Unlocked &&
            Shipment->IsVisible() && (Count==1 || Way==3) && Elapsed>=16. && Elapsed<17.5)) return;
        UE_LOG(LogTemp,Display,TEXT("VS01 drill verified crew=%d elapsed=%.2f"),Count,Elapsed);
    }
    ++ReviewIndex;
    return;
}
