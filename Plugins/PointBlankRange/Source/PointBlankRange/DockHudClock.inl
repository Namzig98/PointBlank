// Top right. Time left, what is in the van, and what leaving now is worth to you.
// The inventory has its own footer, so it only keeps the clock.
if (Packing)
{
    const float K=Scale/LayoutScale,Right=Far*K,Y=Top*K;
    const FString Label=State->bLeaving?TEXT("Van is leaving"):TEXT("Van leaves in");
    Block(Right-196*K,Y,196*K,104*K,Ink);
    Redline->Label(Right-14*K,Y+8*K,Label,White,20*K,false,true);
    Digits(Right-14*K,Y+24*K,MinSec(Seconds),Seconds<=60?Red:Gold,64*K);
}
else
{
    const float PW=316,X=Far-PW,Left=X+16,Right=Far-16;
    const bool Rows=State->IsExpedition() && !State->IsTraining();
    const bool Count=(Loaded || State->bLeaving) && CrewSize>1;
    const float PH=(Rows?216:92)+(Count?28:0);
    Block(X,Top,PW,PH,Plate);
    if (Seconds<=60) Block(X,Top,PW,4,Red);
    Redline->Label(Left,Top+31,State->bLeaving?TEXT("Van is leaving"):TEXT("Van leaves in"),White,22);
    Digits(Right,Top+3,MinSec(Seconds),Seconds<=60?Red:White,68);
    float Y=Top+88;
    if (Rows)
    {
        Block(Left,Y-4,PW-32,1,Muted.CopyWithNewOpacity(.35f));
        Glyph(EArt::IconVan,Left,Y+4,26,Muted);
        Redline->Label(Left+34,Y+3,TEXT("In the van"),White,22);
        Redline->Label(Right,Y+3,Money(State->CargoValue()),White,22,false,true,false,true);
        Redline->Label(Left,Y+42,TEXT("Your cut"),White,22);
        Redline->Headline(Right,Y+27,Money(Cut),Loaded?Gold:Muted,42,2);
        // The bonus the crew can still earn, and how far off it is.
        const FString Bonus=!Loaded?FString(TEXT("Nobody is paid until the payroll is in")):
            !Alarmed?FString(TEXT("Includes $600 for no alarm so far")):
            Premium?FString(TEXT("Includes $600 for a heavy haul")):
            FString::Printf(TEXT("%s more in extras adds $600"),*Money(3000-Extras));
        Redline->Label(Right,Y+84,Bonus,!Loaded?Muted:Premium?Mint:White,19,false,true);
        Y+=124;
    }
    if (Count)
        Redline->Label(Right,Y,FString::Printf(TEXT("%d of %d in the van"),int(State->Passengers),CrewSize),
            State->Passengers<CrewSize?Gold:Mint,21,false,true,false,true);
}
