// Top center. The alarm is a dock shutter that drops as the lockdown gets closer.
// Other timers hang underneath it in the order they need attention.
{
    const float Mid=Wide*.5f;
    float Y=0;
    const bool Calm=State->SecurityLevel<2;
    if (!Calm && !State->bLeaving)
    {
        const float SW=520,X=Mid-SW*.5f;
        const float AlarmTime=FMath::Max(1.f,DockDev::For(*State).Alarm);
        const float Left=State->EscalateAt>0?FMath::Max(0.f,State->EscalateAt-float(Now)):0.f;
        const bool Dropping=State->SecurityLevel==2 && !State->bSecurityOff && State->EscalateAt>0;
        const float Drop=State->SecurityLevel>=3?104.f:Dropping?FMath::Lerp(104.f,62.f,FMath::Clamp(Left/AlarmTime,0.f,1.f)):62.f;
        const FLinearColor Slat=Tone(43,50,51,.95f),Edge=Tone(74,84,84,.95f),Gap=Tone(20,25,26,.95f);
        Block(X,0,SW,Drop,Slat);
        for (float Line=Drop-13;Line>0;Line-=13)
        {
            Block(X,Line,SW,2,Gap);
            Block(X,Line+2,SW,1,Edge);
        }
        Block(X-8,0,8,Drop+20,Gap);
        Block(X+SW,0,8,Drop+20,Gap);
        Redline->Image(GearIcons[uint8(EArt::Hazard)],X,Drop,SW,18);
        const float Base=Drop-60;
        const TCHAR* Title=State->SecurityLevel>=3?TEXT("LOCKDOWN"):TEXT("ALARM");
        Redline->Headline(X+20,Base-1,Title,Red,46);
        const float TitleW=Redline->HeadlineWidth(Title,46);
        if (Dropping)
        {
            Redline->Label(X+SW-104,Base+15,TEXT("Shutters close in"),White,22,false,true);
            Digits(X+SW-20,Base-4,FString::FromInt(FMath::CeilToInt32(Left)),White,50);
        }
        else
        {
            const FString Line=State->SecurityLevel>=3?FString(Night?TEXT("Loading is shut. Use Staff."):TEXT("Use the teal side exit.")):
                State->bSecurityOff?FString(TEXT("Shutters are dead. Guards are not.")):FString(TEXT("Guards are on their way."));
            Redline->Label(X+36+TitleW,Base+15,Line,White,22);
        }
        Y=Drop+30;
    }
    else Y=Top;

    // One row: a name, a countdown, and a bar when it has a known length.
    const auto Timer=[&](EArt Icon,const FString& Text,const FString& Time,float Amount,FLinearColor Tint)
    {
        const float TextW=Redline->TextWidth(Text,22,true),TimeW=Time.IsEmpty()?0.f:Redline->TextWidth(Time,22,true)+18;
        const float RowW=FMath::Max(300.f,TextW+TimeW+66),X=Mid-RowW*.5f;
        Block(X,Y,RowW,Amount>=0?44:38,Plate);
        Glyph(Icon,X+12,Y+6,26,Tint);
        Redline->Label(X+48,Y+4,Text,White,22,false,false,false,true);
        if (!Time.IsEmpty()) Redline->Label(X+RowW-14,Y+4,Time,Tint,22,false,true,false,true);
        if (Amount>=0) Meter(X,Y+38,RowW,6,Amount,Tint);
        Y+=Amount>=0?50:44;
    };
    if (State->IsExpedition() && !State->bLeaving)
    {
        for (int I=0;I<State->DrillEnds.Num();++I)
        {
            if (State->DrillEnds[I]<=0) continue;
            const float Left=FMath::Max(0.f,State->DrillEnds[I]-float(Now));
            Timer(EArt::IconDrill,TEXT("Safe drill"),FString::Printf(TEXT("%d s"),FMath::CeilToInt32(Left)),
                1-Left/FMath::Max(1.f,State->DevDrillSeconds),Gold);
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
            Timer(EArt::IconPayroll,TEXT("Manager's cut is about to ink"),MinSec(State->DyeAt-Now),-1,Gold);
        if (Night && State->DeliveryUntil>Now && Calm)
            Timer(EArt::IconHidden,TEXT("Fake delivery is holding staff"),MinSec(State->DeliveryUntil-Now),-1,Mint);
    }
    if (State->IsTraining() && State->TrainingDoor<Killhouse::DoorCount && State->LessonUntil>Now)
    {
        const auto& Cue=Killhouse::Lessons[State->TrainingDoor];
        const float LW=700,X=Mid-LW*.5f;
        const float Left=FMath::Clamp(float(State->LessonUntil-Now),0.f,Killhouse::ReadTime);
        Block(X,Y,LW,118,Ink);
        Redline->Label(X+20,Y+10,Cue.Title,Gold,24,false,false,false,true);
        Redline->Label(X+LW-20,Y+12,FString::Printf(TEXT("Door opens in %d s"),FMath::CeilToInt32(Left)),White,21,false,true);
        Redline->Label(X+20,Y+44,Cue.First,White,21);
        Redline->Label(X+20,Y+72,Cue.Second,White,21);
        Meter(X,Y+112,LW,6,Left/Killhouse::ReadTime,Gold);
    }
}
