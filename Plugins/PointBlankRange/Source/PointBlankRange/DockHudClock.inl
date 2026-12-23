// Top right. Time left, and what leaving now is worth to you.
// The inventory has its own footer, so it only keeps the clock.
if (Packing)
{
    const float K=Scale/LayoutScale,Right=Far*K,Y=Top*K;
    Redline->Label(Right,Y,State->bLeaving?TEXT("Van is leaving"):TEXT("Van leaves in"),White,22*K,false,true,false,true);
    Digits(Right,Y+34*K,MinSec(Seconds),Seconds<=60?Red:White,62*K);
}
else
{
    Dim(Far-60,Top+60,1000,620,Dusk);
    Redline->Label(Far,Top-6,State->bLeaving?TEXT("Van is leaving"):TEXT("Van leaves in"),White,23,false,true,false,true);
    Digits(Far,Top+32,MinSec(Seconds),Seconds<=60?Red:White,74);
    float Y=Top+128;
    if (State->IsExpedition() && !State->IsTraining())
    {
        // Your number is the big one. The van's total explains it.
        const float CutW=Redline->HeadlineWidth(Money(Cut),44);
        Redline->Headline(Far,Y,Money(Cut),Loaded?Gold:Muted,44,2);
        Redline->Label(Far-CutW-16,Y+12,TEXT("Your cut"),White,23,false,true,false,true);
        const FString Bonus=!Loaded?FString(TEXT("Nobody is paid until the payroll is in")):
            HalfShare?FString(TEXT("Half share if the crew escapes")):
            !Alarmed?FString(TEXT("$600 of that is for no alarm")):
            Premium?FString(TEXT("$600 of that is for a heavy haul")):
            FString::Printf(TEXT("%s more in extras adds $600"),*Money(3000-Extras));
        Redline->Label(Far,Y+56,Bonus,!Loaded?Muted:Premium?Mint:White,21,false,true);
        const FString VanLabel=Money(State->CargoValue())+TEXT(" in the van");
        Redline->Label(Far,Y+84,VanLabel,White,21,false,true);
        Glyph(EArt::IconVan,Far-Redline->TextWidth(VanLabel,21)-46,Y+84,26,White);
        Y+=116;
    }
    // One cut per operator, filled as they climb in.
    if ((Loaded || State->bLeaving) && HudCrewSize>1)
    {
        Slashes(Far-HudCrewSize*15,Y,HudCrewSize,State->Passengers,15,30,State->Passengers<HudCrewSize?Gold:Mint);
        Redline->Label(Far-HudCrewSize*15-12,Y+1,FString::Printf(TEXT("%d of %d aboard"),int(State->Passengers),HudCrewSize),
            State->Passengers<HudCrewSize?Gold:Mint,22,false,true,false,true);
    }
}
