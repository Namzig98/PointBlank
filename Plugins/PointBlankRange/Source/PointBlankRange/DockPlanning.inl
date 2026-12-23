// The job drawn on the real floor plan. ArtSource/HUD/plan.py builds the print and the
// three marker routes from the level blocks. Route choice is advice, never deployment.
{
    const int Route=FMath::Clamp<int>(PC->PlanRoute,0,2);
    struct FStop { float X,Y; const TCHAR* Text; };
    struct FRoute { const TCHAR* Style; const TCHAR* Pitch; FStop Stops[3]; };
    static constexpr FRoute Routes[]={
        {TEXT("Quiet"),TEXT("Bring a lockpick. No alarm pays $600 more."),{
            {-4620,1660,TEXT("Ring the intercom. Some of the staff leave for three minutes.")},
            {-1730,960,TEXT("Cut the security panel. Beams, camera and shutters go dead.")},
            {2510,-390,TEXT("Pick the safe, pack the payroll, walk out.")}}},
        {TEXT("Loud"),TEXT("Bring armor and ammo. Speed over silence."),{
            {-2740,-200,TEXT("The beams set off the alarm. Lockdown is 12 seconds later.")},
            {1990,-500,TEXT("Get through here before this shutter drops too.")},
            {2510,-390,TEXT("Drill for 22 seconds and hold the room.")}}},
        {TEXT("Roof"),TEXT("Fewest doors. No way back up once you drop."),{
            {-3775,-1040,TEXT("Side steps into the trailer, then through the racks.")},
            {750,-1800,TEXT("North stair to the roof deck.")},
            {2010,210,TEXT("Drop through the hatch into counting. One way.")}}}};
    for (int N=0;N<3;++N)
    {
        const float RX=GC+UI::RouteX,RY=GM+UI::RouteY+N*UI::RoutePitch;
        const bool On=N==Route;
        Block(RX,RY,UI::RouteW,UI::RouteH,On?Tone(44,84,85):Tone(27,60,62));
        if (On) Block(RX,RY,6,UI::RouteH,Gold);
        Redline->Label(RX+18,RY+2,RouteNames[N],White,22,false,false,false,true);
        Redline->Label(RX+18,RY+28,Routes[N].Pitch,On?White:Muted,18);
        const bool Set=State->Contract==6 && State->BriefRoute==N;
        Redline->Label(RX+UI::RouteW-16,RY+3,Set?FString(TEXT("Crew plan")):FString(Routes[N].Style),Set?Mint:On?Gold:Muted,20,false,true,false,Set);
    }
    float KeyX=GX;
    KeyX+=Keycap(KeyX,GM+216,TEXT("Q"),18)+5;
    KeyX+=Keycap(KeyX,GM+216,TEXT("R"),18)+10;
    Redline->Label(KeyX,GM+217,TEXT("Look at another way in. All three pay the same."),Muted,19);
    Redline->Label(GX,GM+256,FString::Printf(TEXT("Payroll pays %s each. Whatever else you load is split evenly."),*Money(ADock04State::PayrollPerOperator)),White,20);
    Redline->Label(GX,GM+283,TEXT("$600 more each for no alarm, or for $3,000 in extras."),White,20);

    // Print, then red marker over it. Room labels use the same transform as plan.py.
    const FLinearColor Pen=Tone(24,42,46),Marker=Tone(205,38,26),Paper=Tone(231,230,220);
    const float MapH=PanelW*857.f/1380.f;
    Redline->Image(GArt(EArt::Plan),PX,PY,PanelW,MapH);
    Redline->Image(GArt(EArt(uint8(EArt::RouteStaff)+Route)),PX,PY,PanelW,MapH);
    const auto At=[&](float WX,float WY){ return FVector2D(PX+(WX+5250)*PanelW/8050,PY+(WY+2250)*MapH/5000); };
    struct FRoom { float X,Y; const TCHAR* Name; };
    static constexpr FRoom Rooms[]={{-2795,2262,TEXT("Van")},{-3300,850,TEXT("Staff")},{-3220,-430,TEXT("Loading")},{-3390,-1480,TEXT("Reefer")},
        {-2230,1270,TEXT("Lockers")},{-1210,1290,TEXT("Canteen")},{780,1560,TEXT("Dispatch")},{-60,300,TEXT("Packing")},{-900,-1040,TEXT("Rack hall")},{1800,-1390,TEXT("Cold store")},{2280,850,TEXT("Bonded")},{2160,-60,TEXT("Payroll")}};
    for (const auto& Room:Rooms)
    {
        const auto P=At(Room.X,Room.Y);
        const float NameW=Redline->TextWidth(Room.Name,16,true)+10;
        Block(P.X-NameW*.5f,P.Y,NameW,20,Paper.CopyWithNewOpacity(.88f));
        Redline->Label(P.X,P.Y-1,Room.Name,Pen,16,false,false,true,true);
    }
    for (int N=0;N<3;++N)
    {
        const auto& Stop=Routes[Route].Stops[N];
        const auto P=At(Stop.X,Stop.Y);
        Block(P.X-11,P.Y-11,22,22,Marker);
        Redline->Label(P.X,P.Y-12,FString::FromInt(N+1),Paper,18,false,false,true,true);
        const float NY=PY+MapH-60+N*19;
        Redline->Label(PX+262,NY,FString::FromInt(N+1),Marker,17,false,false,false,true);
        Redline->Label(PX+278,NY,Stop.Text,Pen,17);
    }
}
