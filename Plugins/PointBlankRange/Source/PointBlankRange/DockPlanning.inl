// Contract intel only. Route selection changes the diagram, never deployment.
{
    const int Route=FMath::Clamp<int>(PC->PlanRoute,0,2);
    const TCHAR* Entries[]={TEXT("01    STAFF    /    QUIET"),TEXT("02    LOADING    /    LOUD"),TEXT("03    REEFER    /    HIGH")};
    const TCHAR* Advice[]={TEXT("Use the intercom. Cut power before picking the safe."),
        TEXT("Cross live beams and backup comes. Cover the drill."),
        TEXT("Take the north stairs. Plan a way back before dropping.")};
    Redline->Label(InfoX,GM-116,TEXT("NIGHT SHIFT   /   10 MIN"),Paper,21,false,false,false,true);
    Redline->Label(GC+550,GM-112,TEXT("[ Q / R ]    STUDY ENTRY"),Gold,16,false,true);
    for (int N=0;N<3;++N)
    {
        const float RowY=GM-79+40*N;
        Redline->Image(nullptr,GC+290,RowY,260,39,N==Route?Amber:Coal);
        Redline->Label(GC+300,RowY+8,Entries[N],N==Route?Coal:Paper,16);
    }

    // West yard feeds the three approaches into the warehouse.
    const auto PlanRoom=[&](float X,float Y,float Span,float Tall,const TCHAR* Name,int Entry)
    {
        Redline->Image(nullptr,InfoX+X,GM+Y,Span,Tall,Route==Entry?Amber:Rule);
        Redline->Image(nullptr,InfoX+X+2,GM+Y+2,Span-4,Tall-4,Coal);
        Redline->Label(InfoX+X+Span*.5f,GM+Y+Tall*.5f-10,Name,Route==Entry?Gold:Paper,14,false,false,true);
    };
    PlanRoom(48,-79,152,32,TEXT("03   REEFER"),2);
    PlanRoom(48,-44,99,47,TEXT("02   LOAD"),1);
    PlanRoom(48,6,99,34,TEXT("01   STAFF"),0);
    PlanRoom(150,-44,50,84,TEXT("PAY"),-1);
    const float EntryY=Route==0?22:Route==1?-21:-64;
    Redline->Image(nullptr,InfoX+19,GM+EntryY,3,23-EntryY,Amber);
    Redline->Image(nullptr,InfoX+19,GM+EntryY,29,3,Amber);
    Redline->Label(InfoX,GM+24,TEXT("VAN"),Paper,14);
    Redline->Label(InfoX,GM+49,Advice[Route],Paper,17);
    Redline->Label(InfoX,GM+75,TEXT("Pack payroll, load the van and board. Extras optional."),Gold,17);
    Redline->Label(InfoX,GM+101,TEXT("+$600 aboard   /   No alarm or $3,000 in extras"),Paper,16);
}
