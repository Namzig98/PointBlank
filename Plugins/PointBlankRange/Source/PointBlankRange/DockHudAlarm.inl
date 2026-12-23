// Top center. The alarm tears the screen open, and the tear widens as the lockdown gets closer.
// Other timers hang underneath it in the order they need attention.
{
    const float Mid=Wide*.5f;
    float Y=Top;
    const bool Calm=State->SecurityLevel<2;
    // One soft shade under the whole stack, so a row never dims the one above it.
    int Rows=0;
    if (State->IsExpedition() && !State->bLeaving)
    {
        for (int I=0;I<State->DrillEnds.Num();++I) Rows+=State->DrillEnds[I]>0?1:0;
        Rows+=(PC->WatchedSince>=0 && !State->bSecurityOff && Calm?1:0)+(State->SecurityLevel==1?1:0);
        Rows+=(Night && State->DyeAt>Now?1:0)+(Night && State->DeliveryUntil>Now && Calm?1:0);
    }
    if (Rows) Dim(Mid,Y+(Calm?0.f:150.f)+Rows*24.f,900,150+Rows*90.f,.66f*Dusk);
    if (!Calm && !State->bLeaving)
    {
        const float AlarmTime=FMath::Max(1.f,DockDev::For(*State).Alarm);
        const float Left=State->EscalateAt>0?FMath::Max(0.f,State->EscalateAt-float(Now)):0.f;
        const bool Dropping=State->SecurityLevel==2 && !State->bSecurityOff && State->EscalateAt>0;
        const bool Locked=State->SecurityLevel>=3;
        const float Open=Locked?1.f:Dropping?1-FMath::Clamp(Left/AlarmTime,0.f,1.f):0.f;
        const float RW=FMath::Lerp(620.f,1060.f,Open),RH=FMath::Lerp(112.f,150.f,Open),RY=8;
        Dim(Mid,RY+RH*.75f,RW*1.6f,RH*4.f,.7f*Dusk);
        Art(EArt::Halo,Mid-RW*.75f,RY-RH,RW*1.5f,RH*3,Red.CopyWithNewOpacity(.3f));
        Art(EArt::RiftOpen,Mid-RW*.5f+7,RY+10,RW,RH,Coal);
        Art(EArt::RiftOpen,Mid-RW*.5f,RY,RW,RH,Red);
        Art(EArt::RiftInside,Mid-RW*.455f,RY+RH*.115f,RW*.91f,RH*.77f,Deep);
        const float Size=RH*.36f,TY=RY+RH*.5f-Size*.5f-1;
        if (Dropping) Lockup(Mid,TY,TEXT("ALARM"),FString::FromInt(FMath::CeilToInt32(Left)),Size,White,1);
        else if (Locked) Lockup(Mid,TY,TEXT("LOCK"),TEXT("DOWN"),Size,White,1);
        else Lockup(Mid,TY,TEXT("ALARM"),FString(),Size,White,1);
        const FString Line=Locked?FString(Night?TEXT("Loading is shut. Leave through Staff."):TEXT("Use the teal side exit.")):
            Dropping?FString(TEXT("Seconds until the shutters close")):
            State->bSecurityOff?FString(TEXT("The shutters are dead. The guards aren't.")):FString(TEXT("Guards are on their way."));
        Redline->Label(Mid,RY+RH+2,Line,White,24,false,false,true,true);
        Y=RY+RH+44;
    }

    // One line: what it is, how long, and a row of cuts when it has a known length.
    const auto Timer=[&](EArt Icon,const FString& Text,const FString& Time,float Amount,FLinearColor Tint)
    {
        const float TextW=Redline->TextWidth(Text,24,true),TimeW=Time.IsEmpty()?0.f:Redline->TextWidth(Time,24,true)+14;
        const float RowW=TextW+TimeW+42,X=Mid-RowW*.5f;
        Glyph(Icon,X,Y+3,30,Tint);
        Redline->Label(X+42,Y,Text,White,24,false,false,false,true);
        if (!Time.IsEmpty()) Redline->Label(X+RowW,Y,Time,Tint,24,false,true,false,true);
        if (Amount>=0) Slashes(Mid-150,Y+35,25,Amount*25,12,20,Tint);
        Y+=Amount>=0?64:40;
    };
    if (State->IsExpedition() && !State->bLeaving)
    {
        for (int I=0;I<State->DrillEnds.Num();++I)
        {
            if (State->DrillEnds[I]<=0) continue;
            const bool Braced=I==0 && State->Driller;
            // The replicated end time is a float and the clock is a double.
            // A round-up on the mount frame used to show 23 s and hide the bar.
            const float Left=FMath::Clamp(float(Safes::WorkLeft(*State,I,Now)),0.f,State->DevDrillSeconds);
            const float SecondsLeft=Braced?float(Left/Safes::BraceRate):Left;
            Timer(EArt::IconDrill,Braced?TEXT("Drill braced"):TEXT("Drilling the safe"),
                FString::Printf(TEXT("%d s"),FMath::CeilToInt32(SecondsLeft)),
                1-Left/FMath::Max(1.f,State->DevDrillSeconds),Braced?Mint:Gold);
        }
        if (PC->WatchedSince>=0 && !State->bSecurityOff && Calm)
        {
            const float Allowed=DockDev::For(*State).Camera;
            const float Left=FMath::Max(0.f,Allowed+PC->WatchedSince-float(Now));
            Timer(EArt::IconSeen,TEXT("Camera sees you. Move."),FString::Printf(TEXT("%.1f s"),Left),1-Left/Allowed,Red);
        }
        if (State->SecurityLevel==1)
            Timer(EArt::IconSeen,TEXT("Guards are suspicious. Stay out of sight."),FString(),-1,Gold);
        // Only once the crew has read about it or found it. The bundle inks 90 seconds after an alarm.
        const bool KnowsDye=(State->Progress&Freight::Clearance)!=0 || PC->Identified.Contains(uint8(FirstFind+OffBooks::Index));
        if (Night && State->DyeAt>Now && KnowsDye)
            Timer(EArt::IconPayroll,TEXT("Manager's cut inks in"),MinSec(State->DyeAt-Now),-1,Gold);
        if (Night && State->DeliveryUntil>Now && Calm)
            Timer(EArt::IconHidden,TEXT("Fake delivery is holding staff"),MinSec(State->DeliveryUntil-Now),-1,Mint);
    }
    if (State->IsTraining() && State->TrainingDoor<Killhouse::DoorCount && State->LessonUntil>Now)
    {
        const auto& Cue=Killhouse::Lessons[State->TrainingDoor];
        const float Left=FMath::Clamp(float(State->LessonUntil-Now),0.f,Killhouse::ReadTime);
        Dim(Mid,Y+70,1300,420,Dusk);
        Redline->Headline(Mid,Y,FString(Cue.Title).ToUpper(),White,34,1);
        Redline->Label(Mid,Y+48,Cue.First,White,24,false,false,true);
        Redline->Label(Mid,Y+79,State->TrainingDoor==1 && State->bSecurityOff?
            TEXT("Security is off. Watch the next doorway."):Cue.Second,White,24,false,false,true);
        Slashes(Mid-150,Y+120,25,Left/Killhouse::ReadTime*25,12,22,Gold);
    }
}
