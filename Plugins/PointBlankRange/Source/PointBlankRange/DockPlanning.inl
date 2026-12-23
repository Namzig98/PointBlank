// The real floor plan, printed, folded and taped up. ArtSource/HUD/plan.py bakes the sheet, the
// room names and each route's marker notes. Route choice is advice, never deployment.
{
    const int Route=FMath::Clamp<int>(PC->PlanRoute,0,2);
    const TCHAR* Styles[]={TEXT("Quiet"),TEXT("Loud"),TEXT("Over the roof")};
    const TCHAR* Pitches[]={TEXT("Bring a lockpick. No alarm pays $600 more."),TEXT("Bring armor and ammo. Speed over silence."),TEXT("Fewest doors. No way back once you drop.")};
    for (int N=0;N<3;++N)
    {
        const float RX=GC+UI::RouteX,RY=GM+UI::RouteY+N*UI::RoutePitch;
        const bool On=N==Route,Set=State->Contract==6 && State->BriefRoute==N;
        if (On)
        {
            Art(EArt::Slash,RX-9,RY-3,32,60,Red);
            Art(EArt::Halo,RX-160,RY-70,760,196,White.CopyWithNewOpacity(.07f));
        }
        const float TX=RX+(On?34:20);
        Redline->Label(TX,RY-2,RouteNames[N],On?White:Muted,25,false,false,false,true);
        Redline->Label(TX+Redline->TextWidth(RouteNames[N],25,true)+14,RY+1,Set?FString(TEXT("crew plan")):FString(Styles[N]).ToLower(),Set?Mint:On?Gold:Muted,22,false,false,false,true);
        Redline->Label(TX,RY+27,Pitches[N],On?White:Muted,21);
    }
    float KeyX=GX;
    KeyX+=Keycap(KeyX,GM+224,TEXT("Q"),20)+4;
    KeyX+=Keycap(KeyX,GM+224,TEXT("R"),20)+12;
    Redline->Label(KeyX,GM+224,TEXT("Another way in. All three pay the same."),White,21);
    Redline->Headline(GX,GM+276,Money(ADock04State::PayrollPerOperator),Gold,28);
    Redline->Label(GX+Redline->HeadlineWidth(Money(ADock04State::PayrollPerOperator),28)+12,GM+272,TEXT("each, plus an even split of the extras"),White,22,false,false,false,true);

    const float MapW=690,MapH=MapW*1040/1520,MX=GC-68,MY=GM-338;
    Redline->Tilt(FVector2D(MX+MapW*.5f,MY+MapH*.5f),-1.4f);
    Art(EArt::Plan,MX,MY,MapW,MapH);
    Art(EArt(uint8(EArt::RouteStaff)+Route),MX,MY,MapW,MapH);
    Redline->Tilt();
}
