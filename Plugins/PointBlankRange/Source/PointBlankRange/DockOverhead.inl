// Included inside ReceivingArt. The original roof, deck, openings and columns own collision.
static bool PrepareOverhead(FDockBuilder& M)
{
    if (!Active(M) || FParse::Param(FCommandLine::Get(),TEXT("StockOverhead"))) return false;
    for (auto* Stem:{TEXT("WebTruss"),TEXT("RoofPan"),TEXT("Batten"),TEXT("Soffit"),
        TEXT("Vent"),TEXT("FireMain"),TEXT("Riser"),TEXT("Feeder")})
    {
        const FString Path=FString::Printf(TEXT("/Game/PointBlank/Environment/NightShift/SM_PB_%s.SM_PB_%s"),Stem,Stem);
        if (!LoadObject<UStaticMesh>(nullptr,*Path)) return false;
    }
    return true;
}

static void Hanger(FDockBuilder& M,double X,double Y,double Bottom,double Top)
{
    if (Top<=Bottom) return;
    M.Box({X,Y,(Top+Bottom)*.5},{2.4,2.4,Top-Bottom},Iron,0,false);
    M.Box({X,Y,Top-1.5},{10,10,3},Tin,0,false);
}

// P is the original strip reference. Hang the high bays from the deck and
// mount the lower battens under the mezzanine or the Security soffit.
static void CeilingLight(FDockBuilder& M,FVector P,uint32 Tint,float Power,float Reach)
{
    const FVector Base=P-FVector(0,0,12);
    Piece(M,TEXT("Batten"),Base);
    const double Ceiling=P.Z>400 ? 918. : (P.X==-2250 ? 362. : 375.);
    for (double X:{P.X-56,P.X+56}) Hanger(M,X,P.Y,Base.Z+19,Ceiling);

    // The downward source follows the twin tubes. Only key work areas
    // need large dynamic shadow maps. Other strips provide diffuse fill.
    auto* Fixture=NewObject<URectLightComponent>(M.Owner);
    Fixture->SetMobility(EComponentMobility::Movable);
    Fixture->SetWorldLocationAndRotation(Base-FVector(0,0,4),FRotator(-90,90,0));
    Fixture->SetIntensityUnits(ELightUnits::Lumens);
    // Broad rect sources light the whole work surface. Limit the close pendant
    // above the sign and the overlapping low fixtures to retain paint contrast.
    const float Gain=P.Z==460 ? .010f : (P.Z<400 ? .024f : .020f);
    Fixture->SetIntensity(Power*Gain);
    Fixture->SetLightColor(FLinearColor::FromSRGBColor(Paint(Tint)));
    Fixture->SetSourceWidth(165.f);
    Fixture->SetSourceHeight(20.f);
    Fixture->SetAttenuationRadius(Reach);
    Fixture->SetSpecularScale(P.Z<=460 ? .28f : .66f);
    const bool Key=SceneFinish::Active() && ((P.X==-2250 && P.Y==720) ||
        (P.X==-1250 && P.Y==-540) || (P.X==2300 && P.Y==-540) || (P.X==700 && P.Y==720));
    Fixture->SetCastShadows(Key);
    if (SceneFinish::Active())
    {
        Fixture->SetVolumetricScatteringIntensity(Key?.52f:.1f);
        if (Key) SceneFinish::Contact(*Fixture,11.f);
    }
    Fixture->RegisterComponent();
}

static void Overhead(FDockBuilder& M)
{
    auto Part=[&](FVector P,FVector S,uint32 C){M.Box(P,S,C,0,false);};
    // Four metre modules wrap the stock chords without touching rack steel.
    for (int I=0;I<10;++I)
    {
        const double Y=-1800.+400*I;
        for (int J=0;J<10;++J)
        {
            const double X=-2700.+600*J;
            Piece(M,TEXT("WebTruss"),{X,Y,790},90);
            if (J<9) Piece(M,TEXT("RoofPan"),{X+300,Y,902});
        }
    }
    for (double X:{-2700.,2700.}) Part({X,0,885},{16,4000,70},Deep);
    for (double Y:{-2000.,2000.}) Part({0,Y,885},{5400,16,70},Deep);
    // Columns terminate in haunched crossheads rather than open air.
    for (double X:{-1500.,-900.,-300.,300.})
        Part({X,200,784},{58,58,12},Iron);
    Part({-2250,460,790},{60,60,17},Iron);
    Part({-2250,460,877},{36,36,54},Teal);
    Part({-2250,460,900},{58,58,8},Iron);
    Part({-2375,460,814},{550,28,34},Deep);
    for (double X:{-2655.,-2100.}) Part({X,460,813},{36,44,45},Iron);

    // Lines terminate at walls or closed junctions. Crossings are grade separated.
    auto Run=[&](const TCHAR* Stem,double A,double B,double Y,double Z,int Count,double HalfWidth)
    {
        const double Step=(B-A)/Count;
        for (int I=0;I<Count;++I)
        {
            const double X=A+(I+.5)*Step;
            Piece(M,Stem,{X,Y,Z},0,{Step/400.,1,1});
            const double At=X-Step*.32;
            Part({At,Y,Z-2},{6,HalfWidth*2+9,4},Iron);
            for (double Side:{-1.,1.}) Hanger(M,At,Y+Side*HalfWidth,Z-2,917);
        }
    };
    Run(TEXT("Feeder"),-2685,2685,-390,664,14,28);
    Run(TEXT("Feeder"),-2685,-1700,348,414,3,28);
    Run(TEXT("Vent"),-2685,2685,100,685,14,44);
    Run(TEXT("FireMain"),-2666,-1700,406,447,3,14);
    Piece(M,TEXT("Riser"),{-2666,406,0},90,{1,1,478./400});
    Part({-2666,406,478},{24,24,21},Iron);
    constexpr double BranchPitch=(406.+1985.)/6.;
    for (int I=0;I<6;++I)
    {
        const double Y=-1985.+BranchPitch*(I+.5);
        Piece(M,TEXT("FireMain"),{-2570,Y,593},90,{BranchPitch/400.,1,1});
        Hanger(M,-2570,Y,632,917);
    }
    // Join the longitudinal branch to the cross-main over the receiving bench.
    Part({-2570,406,624},{21,21,21},Iron);
    Part({-2570,406,551},{13,13,146},0x983F29);
    for (double Z:{478.,502.,600.}) Part({-2570,406,Z},{20,21,9},Iron);
    Hanger(M,-2570,406,634,917);
    // Security and Lockers share a dropped ceiling between their enclosing walls.
    for (int I=0;I<5;++I)
        for (int J=0;J<9;++J)
            Piece(M,TEXT("Soffit"),{-2600.+I*200,500.+(J+.5)*1500/9,362},0,{1,1500./1530.,1});
    // Folded caps cover the exposed ends of the dropped ceiling.
    Part({-2200,501,375},{990,8,19},Iron);
    Part({-1700,1250,373},{12,1500,20},Deep);
    for (double Y:{510.,1195.,1980.}) Part({-2200,Y,358},{985,12,10},Iron);
    for (int I=0;I<3;++I)
    {
        const double X=-2685+(I+.5)*325;
        Piece(M,TEXT("Vent"),{X,585,323},0,{.8125,.72,.68});
        Piece(M,TEXT("Feeder"),{X,1112,337},0,{.8125,.64,1});
        for (double Side:{-1.,1.}) Hanger(M,X,1112+Side*16,338,368);
    }
    if (!FParse::Param(FCommandLine::Get(),TEXT("StockTaskLights")))
    {
        CeilingLight(M,{-2080,255,460},0xC3E6FF,4270,745);
        CeilingLight(M,{-2200,1000,346},0xC3E6FF,1820,480);
    }
    UE_LOG(LogTemp,Display,TEXT("NS06 roof: %d trusses, %d fixtures"),
        M.Fittings.FindChecked(TEXT("WebTruss"))->GetInstanceCount(),
        M.Fittings.FindChecked(TEXT("Batten"))->GetInstanceCount());
}
