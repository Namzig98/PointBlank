// NS-01. Centimetres, walkable slab first for the guard grid. The two
// loading apertures belong to the replicated shutters in ADock04State.
namespace NightShift
{
const FVector Intercom(-3250,-1590,130);
void Build(FDockBuilder& Map)
{
    using namespace Dock04;
    constexpr uint32 Ice=0xC9EBFF, Sodium=0xFFC886, Enamel=0x86DCC8;
    auto B=[&](double X,double Y,double Z,double W,double D,double H,uint32 C)
    { Map.Box({X,Y,Z},{W,D,H},C); };
    auto T=[&](double X,double Y,double Z,double W,double D,double H,uint32 C)
    { Map.Box({X,Y,Z},{W,D,H},C,0,false); };
    auto Fixture=[&](double X,double Y,double Z,uint32 C,float Power=4900,float Reach=910)
    {
        T(X,Y,Z,43,192,12,Iron);
        for(double S:{-1.,1.}) T(X+S*11,Y,Z-7,9,172,4,C);
        Map.Light({X,Y,Z-25},Power*.24f,Reach*.88f,C);
    };
    auto Pallet=[&](double X,double Y,double H,uint32 C)
    {
        B(X,Y,H*.5,152,128,H,C);
        for(double S:{-1.,1.})
        {
            T(X,Y+S*45,H*.5,155,9,H+3,Iron);
            T(X,Y+S*58,8,154,17,16,Wood);
        }
        for(double Z=65;Z<H;Z+=65) T(X,Y,Z,154,130,4,Wood);
        T(X-77,Y,H-25,3,43,22,Paper);
        T(X-79,Y-10,H-25,3,9,18,Red);
    };
    auto Portal=[&](double X,double Y,double Width,double Height,uint32 C,const TCHAR* In,const TCHAR* Out)
    {
        for(double S:{-1.,1.})
        {
            T(X,Y+S*(Width*.5+9),Height*.5,43,20,Height,C);
            T(X,Y+S*(Width*.5+9),51,46,23,102,Iron);
            for(double Z:{37.,78.}) T(X,Y+S*(Width*.5+9),Z,47,24,16,Amber);
        }
        T(X,Y,Height+39,40,Width+40,78,C);
        Map.Sign({X-22,Y,Height+39},180,In,31,Chalk);
        Map.Sign({X+22,Y,Height+39},0,Out,29,Chalk);
    };

    B(-2900,-275,-18,10600,6850,36,0x52585C);
    BuildVan(Map,NightOffset);
    // Cold service lane, boiler passage, then the lit loading court.
    // Each turn overlaps the next. Keep the van invisible from both doors.
    B(-8140,-2900,625,50,1450,1250,Iron);
    B(-6610,-3600,670,3060,50,1340,Deep);
    B(-7120,-2220,570,2040,45,1140,Tin);
    B(-6100,-1460,570,52,1560,1140,Deep);
    B(-5100,-2610,610,50,1980,1220,Iron);
    B(-3650,-2470,415,2900,60,830,Iron);
    B(-4650,-700,460,2900,40,920,Tin);
    B(-4390,-1030,380,230,660,760,Deep);
    B(-4930,-2120,182,325,650,364,Tin);
    // Recessed freight doors, fire escapes, overhead utility runs.
    for (double Y:{-3570.,-2250.})
    {
        const double S=Y<-3000?1.:-1.;
        for (int I=0;I<5;++I)
        {
            const double X=-7860+I*365;
            T(X,Y,234,28,24,468,Iron);
            for (double Z:{580.,908.})
            {
                T(X+140,Y,Z,204,22,160,Iron);
                for(double Side:{-1.,1.}) T(X+140+Side*47,Y+S*14,Z,84,8,132,(I==2 && Z<600)?Wood:Glass);
            }
        }
        T(-6580,Y,183,465,20,364,Rubber);
        for(int J=0;J<14;++J) T(-6580,Y+S*13,14+J*25,442,10,22,Tin);
        T(-6640,Y+S*64,399,700,140,22,Iron);
        for (double Z:{280.,317.,355.}) T(-7500,Y+S*32,Z,1210,26,22,Iron);
    }
    for(double X:{-6045.,-5148.})
    {
        const double S=X<-5500?1.:-1.;
        for(int I=0;I<4;++I)
        {
            if ((S>0 && I==0) || (S<0 && I>1)) continue;
            T(X,-2570+I*486,530,30,36,990,Iron);
            T(X+S*12,-2390+I*486,696,26,235,165,Glass);
        }
    }
    for(double Y:{-2630.,-2575.,-2510.}) T(-5600,Y,518,1050,38,34,Iron);
    T(-5580,-2570,482,1080,222,29,Tin);
    for (double X:{-7340.,-5700.,-4750.})
        T(X,-2900,805,12,1430,10,Iron);
    auto Skip=[&](double X,double Y)
    {
        B(X,Y,68,260,140,136,Deep);
        T(X,Y,141,276,152,12,Rubber);
        for (double Dx:{-103.,103.}) T(X+Dx,Y,82,12,146,100,Amber);
    };
    Skip(-6220,-3450);
    Skip(-5390,-3450);
    Skip(-5800,-837);
    Skip(-4000,-2280);
    Pallet(-5880,-2010,175,Wood);
    Pallet(-5250,-1850,108,Tin);
    T(-5133,-2950,226,14,509,178,Deep);
    Map.Sign({-5146,-2950,226},180,TEXT("04    >"),69,Amber);
    T(-5540,-734,192,559,16,167,Iron);
    Map.Sign({-5540,-745,192},-90,TEXT("FREIGHT    >"),42,Chalk);
    Map.Sign({-4240,-1030,215},0,TEXT("VAN    >"),44,Chalk);
    Map.Sign({-6080,-1780,198},0,TEXT("<    VAN"),41,Chalk);
    Fixture(-6530,-3210,451,Ice,2400);
    Fixture(-5480,-3000,402,Sodium,2950);
    Fixture(-5650,-1330,390,Ice,2400);
    Fixture(-4610,-1790,390,Sodium,2200);
    B(-3200,-1930,340,50,1080,680,Deep);
    B(-3200,76,390,44,1552,780,Tin);
    B(-2700,835,390,1000,40,780,Deep);
    B(-2200,-2135,390,40,670,780,Tin);
    B(-2440,-424,268,480,54,536,Deep);
    // Keep the loading approach on the west side of the return.
    T(-3227,-1920,185,8,930,145,Teal);
    Map.Sign({-3234,-1920,185},180,TEXT("DOCK   04      >"),64,Chalk);
    Map.Sign({-3174,-1910,159},0,TEXT("04"),86,Chalk);
    Map.Sign({-3900,-724,175},-90,TEXT("VAN   /   04"),48,Chalk);
    for(double X:{-4900.,-4480.,-4060.,-3640.,-3250.})
    {
        T(X,-729,380,53,35,760,Iron);
        T(X,-724,456,280,25,142,Glass);
        T(X,-739,456,8,4,142,Tin);
    }
    for(double Y:{-2350.,-1460.})
        T(-3228,Y,227,12,24,454,Amber);
    // Alley services and painted turning lines frame the first choice.
    for (double Z:{310.,331.,352.})
    {
        T(-3233,-1930,Z,18,1050,16,Iron);
        T(-2740,-735,Z,920,20,16,Tin);
    }
    for (int J=0;J<9;++J)
    {
        T(-3335,-2300+J*169,1,8,108,2,Amber);
        T(-2760,-779+J*170,1,6,106,2,Chalk);
    }
    for (double X:{-3960.,-3710.,-3460.})
    {
        T(X,-807,2,228,35,3,Iron);
        for (int J=-7;J<=7;++J) T(X+J*14,-807,4,6,32,1,Rubber);
    }
    for (double Y:{-1650.,-1480.,-1250.,-1040.,-860.})
        T(-3180,Y,503,28,27,260,Iron);
    T(-3200,-1045,520,57,695,54,Iron);
    T(-3200,-1045,455,27,680,17,Amber);
    T(-3234,-1050,494,35,374,112,Deep);
    Map.Sign({-3254,-1050,492},180,TEXT("04   /   NIGHTS"),41,Chalk);
    Fixture(-3330,-1900,395,Sodium,1900);
    Fixture(-2720,-1100,410,Ice);
    Fixture(-2710,210,480,Sodium);
    T(-2440,-455,187,405,10,105,Iron);
    Map.Sign({-2440,-463,187},-90,TEXT("LOADING    >"),39,Amber);
    // A driver can reach dispatch before stepping into the watched court.
    Map.Box(Intercom,{35,83,112},Iron,0,false);
    Map.Box(Intercom-FVector(19,0,0),{5,72,98},Teal,0,false);
    for (int I=0;I<5;++I) T(-3274,-1590,152+6*I,4,54,3,Rubber);
    T(-3276,-1590,111,10,19,19,Amber);
    T(-3240,-1590,221,14,275,59,Deep);
    Map.Sign({-3250,-1590,223},180,TEXT("CALL  /  RECEIVING"),19,Enamel);
    Map.Sign({-3234,-1690,89},180,TEXT("STAFF   >"),22,Chalk);
    T(-2235,100,398,12,530,60,Deep);
    Map.Sign({-2245,100,398},180,TEXT("ALARM   /   LIVE BEAMS"),26,Amber);
    for (double Y:{-184.,384.}) T(-2234,Y,105,22,20,210,Rubber);
    // Split the front elevation into a personnel entrance and a truck bay.
    for (double Y:{-1565.,-742.,-260.,509.})
    {
        T(-2223,Y,275,22,32,550,Iron);
        T(-2236,Y,94,24,37,188,Amber);
        for (double Z:{42.,106.,170.}) T(-2238,Y,Z,27,39,24,Rubber);
    }
    for (int J=0;J<7;++J) T(-2330-J*51,100,1,22,535,2,0x706C5D);
    for (double Y:{-219.,420.}) T(-2550,Y,1,693,11,2,Amber);
    // Keep actors on the staffed frontage. All exits to the +X side are sealed.
    B(0,-1800,320,4420,32,640,Deep);
    // Sealed service corridor. Responders appear around the corner while
    // the shutter is still closed. It never reseals or produces a second wave.
    B(-1390,1800,320,1640,32,640,Tin);
    B(990,1800,320,2440,32,640,Tin);
    B(-400,1800,470,340,32,340,Deep);
    B(-740,2390,195,32,1180,390,Iron);
    B(1150,2390,195,32,1180,390,Iron);
    B(205,2980,195,1922,32,390,Deep);
    B(205,2390,399,1922,1180,18,Iron);
    B(490,2100,170,1310,42,340,Tin);
    for (double X:{-592.,-208.})
    {
        T(X,1778,170,35,32,340,Iron);
        for (int I=0;I<5;++I) T(X,1758,32+60*I,37,7,24,Amber);
    }
    T(-400,1777,350,515,15,86,Iron);
    Map.Sign({-400,1765,350},-90,TEXT("RESPONSE   /   04"),35,Amber);
    Fixture(-350,2410,351,Sodium,1700,715);
    Fixture(670,2600,346,Ice,1400,615);
    B(2200,0,320,32,3600,640,Iron);
    B(0,600,649,4440,2400,18,Iron);
    B(-2200,-1560,320,32,480,640,Wall);
    B(-2200,-580,320,32,800,640,Deep);
    B(-2200,1090,320,32,1420,640,Deep);
    B(-2200,-1150,455,32,340,370,Tin);
    B(-2200,100,500,32,560,280,Tin);
    Portal(-2200,-1150,340,270,Teal,TEXT("STAFF"),TEXT("EXIT / VAN"));
    Portal(-2200,100,560,360,Iron,TEXT("04   /   LOADING"),TEXT("04   /   EXIT"));
    for(double Y:{-1150.,100.})
    {
        const double Z=Y<0?369:458;
        T(-2310,Y,Z,224,Y<0?530:765,22,Iron);
        T(-2420,Y,Z,12,Y<0?534:769,22,Y<0?Enamel:Amber);
    }
    // Staff route. Security, lockers, supervisor. A low ceiling, teal stripe
    // and narrow reveals contrast with the exposed loading hall.
    if (Map.Owner->Navigation) Map.Owner->Navigation->Upper=MakeShared<FDockNavigation>();
    B(0,-1200,365,4400,1200,22,Tin);
    B(-1440,-600,180,1520,24,360,Deep);
    B(470,-600,180,1660,24,360,Wall);
    B(1975,-600,180,450,24,360,Deep);
    B(-520,-600,318,320,24,84,Teal);
    B(1525,-600,318,450,24,84,Teal);
    Map.Sign({-520,-584,318},90,TEXT("LOCKERS"),28,Chalk);
    Map.Sign({-520,-616,318},-90,TEXT("FLOOR"),28,Chalk);
    Map.Sign({1525,-584,318},90,TEXT("STAFF EXIT"),25,Chalk);
    Map.Sign({1525,-616,318},-90,TEXT("CASH"),28,Chalk);
    for(double X:{-975.,300.})
    {
        const double Y=X<0?-1330:-950;
        B(X,(-1800+Y-148)*.5,180,24,Y-148+1800,360,Wall);
        B(X,(-600+Y+148)*.5,180,24,-600-Y-148,360,Wall);
        B(X,Y,318,24,296,84,Teal);
        Portal(X,Y,296,276,Teal,X<0?TEXT("LOCKERS"):TEXT("OFFICE"),TEXT("EXIT   04"));
    }
    Fixture(-1590,-1260,334,Ice,3000,740);
    Fixture(-360,-1170,334,Ice,3000,795);
    Fixture(945,-1160,334,Sodium,3400,945);
    Fixture(1840,-1210,334,Lamp,2300,770);
    B(-1680,-761,53,322,122,106,Wood);
    T(-1680,-761,109,340,136,8,Band);
    for(double X:{-1780.,-1660.}) T(X,-740,145,88,15,57,Iron);
    for(double X:{-500.,-405.,-310.,-215.,-120.,-25.,70.,165.})
    {
        B(X,-1735,104,90,87,208,Teal);
        T(X,-1689,89,9,9,17,Chalk);
        for(double Z:{167.,177.,187.}) T(X,-1689,Z,51,6,5,Deep);
    }
    B(1290,-1450,46,314,110,92,Wood);
    T(1290,-1450,97,328,124,10,Band);
    T(1250,-1460,134,108,18,67,Iron);
    T(1250,-1449,134,97,6,56,Glass);
    B(2060,-1010,102,198,418,204,Deep);
    T(2060,-1010,180,203,417,18,Amber);
    Map.Sign({970,-1780,226},90,TEXT("SHIFT   /   03"),38,Chalk);

    // The floor. High stock cuts the central angle. Leave two full cross
    // aisles through the racks for passing teammates and a low outer route.
    for(double X:{-2130.,-1280.,-430.,420.,1040.,2100.})
    {
        T(X,800,582,38,2000,79,Deep);
        T(X,800,541,68,2000,10,Tin);
    }
    for(double Y:{820.,1600.}) T(-540,Y,506,3270,27,24,Clay);
    for(double X:{-1700.,-600.,520.})
    {
        Fixture(X,40,465,Ice,7700,1120);
        Fixture(X,1260,448,Sodium,7300,1050);
        for(double Y:{-430.,812.}) T(X,Y,.8,1050,10,1,Amber);
    }
    for(double X:{-985.,-785.,-585.})
    {
        Pallet(X,20,215,Wood);
        Pallet(X,160,265,Tin);
        Pallet(X,300,105,Wood);
    }
    for(double X:{-914.,-390.})
    {
        for(double Y:{-94.,420.}) B(X,Y,182,22,22,364,Teal);
        T(X,163,352,26,539,30,Clay);
    }
    T(-920,160,360,19,232,67,Deep);
    Map.Sign({-932,160,360},180,TEXT("B   07"),39,Chalk);

    Pallet(-1750,906,188,Tin);
    Pallet(-1550,1460,130,Wood);
    Pallet(-685,1120,260,Wood);
    Pallet(-686,1250,180,Wood);
    // A blind corner at the counting approach and offset cover in sorting.
    B(385,93,128,134,355,256,Deep);
    T(315,93,188,10,330,31,Amber);
    Pallet(-1190,1030,219,Tin);
    Pallet(-1190,1160,156,Wood);
    B(316,1550,106,480,118,212,Tin);
    Pallet(905,1510,122,Wood);
    B(-815,-955,104,140,298,208,Teal);
    // Locker bench and cage backs shield a crouched crossing from freight.
    // Keep the east end open so paged staff still use the floor doorway.
    B(-440,-793,71,600,48,142,Teal);
    T(-440,-793,144,603,53,5,Iron);
    for (double X:{-685.,-565.,-445.,-325.,-205.})
    {
        T(X,-819,73,110,4,129,Tin);
        T(X,-822,109,46,3,8,Iron);
    }
    B(1000,-847,110,190,465,220,Iron);
    T(1000,-847,227,196,474,14,Tin);
    B(1850,-1360,54,212,105,108,Wood);
    Pallet(495,761,193,Tin);
    Pallet(695,761,112,Wood);
    Pallet(695,910,179,Wood);
    Pallet(100,1150,99,Clay);
    for(double X:{-2000.,-1710.,-1420.,-1130.,-840.,-550.,-260.,30.,320.,610.,900.})
        T(X,820,1,119,17,1,Chalk);
    Map.Sign({-2190,1250,242},0,TEXT("04   /   FREIGHT"),58,Chalk);
    Map.Sign({-1210,1780,280},-90,TEXT("SORTING   02"),68,Chalk);

    // Level 2 spans the staff wing. Two mirrored flights, separate
    // landings and offset doorways make a playable loop above the floor.
    for (double S:{-1.,1.})
    {
        const double Foot=S<0?-1100.:0.;
        const double End=Foot+S*800;
        const double Landing=End+S*135;
        for(int I=0;I<20;++I)
        {
            const double X=Foot+S*(20+40*I), H=376.*(I+1)/20.;
            B(X,-390,H*.5,40,340,H,Iron);
            T(X-S*17,-390,H+1,6,308,2,I%4?Tin:Amber);
            B(X,-225,H+44,40,14,88,Deep);
            T(X,-225,H+91,42,18,6,Amber);
        }
        B(Landing,-410,364,270,380,24,Tin);
        B(Landing,-225,428,270,16,104,Deep);
        T(Landing,-225,483,270,21,7,Amber);
        B(End+S*265,-410,235,14,380,470,Deep);
        T(End+S*265,-410,475,21,380,10,Amber);
        // Keep ankles inside the flight along the rear wall.
        B(Foot+S*400,-581,226,800,38,452,Deep);
        T(Foot+S*402,-214,120,380,9,89,Iron);
        Map.Sign({Foot+S*402,-206,120},90,TEXT("02   /   UP"),32,Amber);
        T(Landing,-601,601,270,23,51,Iron);
        Map.Sign({Landing,-617,595},-90,TEXT("FLOOR"),30,Chalk);
        Fixture(Landing,-430,607,Sodium,1650,620);
    }
    B(0,-1200,741,4440,1240,22,Iron);
    B(0,-1800,685,4420,32,90,Deep);
    for (double Side:{-1.,1.}) B(2200*Side,-1200,685,32,1200,90,Tin);
    // Limited firing windows face the central stacks, with a solid pier
    // between them. The two stair doors are the only open edges.
    auto Front=[&](double L,double R,double Height)
    {
        B((L+R)/2,-600,376+Height/2,R-L,28,Height,Deep);
        if (Height<200) T((L+R)/2,-600,376+Height,R-L,38,6,Amber);
    };
    Front(-1900,-985,354);
    Front(-985,-535,94);
    Front(-535,130,354);
    Front(130,565,94);
    Front(565,800,354);
    Front(1070,2200,354);
    B(0,-600,675,4400,32,110,Iron);
    T(-210,-582,508,590,16,134,Iron);
    Map.Sign({-210,-570,508},90,TEXT("02   /   CONTROL"),44,Chalk);
    auto Divide=[&](double X,double Y,const TCHAR* East,const TCHAR* West)
    {
        for(double S:{-1.,1.})
        {
            const double Far=S<0?-1784.:-614., Edge=Y+S*113;
            B(X,(Far+Edge)/2,553,26,FMath::Abs(Far-Edge),354,Tin);
            T(X,Edge,498,38,14,244,Amber);
        }
        B(X,Y,675,26,226,110,Deep);
        Map.Sign({X-15,Y,673},180,East,28,Chalk);
        Map.Sign({X+15,Y,673},0,West,28,Chalk);
    };
    Divide(-1240,-1400,TEXT("RECORDS"),TEXT("WEST"));
    Divide(-320,-930,TEXT("CONTROL"),TEXT("RECORDS"));
    Divide(620,-1420,TEXT("DISPATCH"),TEXT("CONTROL"));
    // North wall cabinets, file banks, operator consoles and dispatch cage.
    auto Cabinet=[&](double X,double Y,double W,double D,double H)
    {
        B(X,Y,376+H/2,W,D,H,Iron);
        T(X,Y,378+H,W+5,D+5,5,Wood);
        for(double Z=410;Z<376+H;Z+=44)
            T(X,Y+D/2+1,Z,W-9,4,31,Tin);
    };
    Cabinet(-1750,-1690,560,134,173);
    Cabinet(-1520,-683,411,109,102);
    Cabinet(-979,-920,114,419,211);
    Cabinet(-495,-1440,135,438,196);
    Cabinet(128,-1630,612,153,125);
    Cabinet(161,-960,215,100,94);
    Cabinet(1480,-876,146,472,216);
    Cabinet(2094,-1380,145,600,180);
    Cabinet(1030,-1660,410,105,102);
    for(double X:{106.,215.})
    {
        T(X,-953,504,87,18,63,Rubber);
        T(X,-964,505,79,4,51,Teal);
    }
    for(double Y:{-1640.,-1110.,-810.})
        T(1840,Y,377,247,9,2,Amber);
    T(1570,-1778,552,703,10,144,Deep);
    Map.Sign({1570,-1769,552},90,TEXT("DISPATCH    /    02"),39,Chalk);
    T(-1750,-1780,610,623,9,90,Iron);
    Map.Sign({-1750,-1770,610},90,TEXT("WEST   /   02"),39,Amber);
    Fixture(-1710,-1220,703,Ice,2900,697);
    Fixture(-750,-1200,699,Sodium,2300,660);
    Fixture(150,-1200,695,Ice,2600,650);
    Fixture(1150,-1200,708,Sodium,2750,690);
    Fixture(1820,-1180,698,Ice,1920,565);

    // Counting room and bonded packing annex. Cover faces the two
    // secondary doors. Cross to the other side of the safe under pressure.
    B(1100,-335,320,30,530,640,Deep);
    B(1100,716,320,30,892,640,Deep);
    B(1100,1659,320,30,282,640,Deep);
    B(1100,100,470,30,340,340,Deep);
    B(1100,1340,470,30,356,340,Deep);
    Portal(1100,100,340,300,Clay,TEXT("PAYROLL"),TEXT("FLOOR"));
    Portal(1100,1340,356,300,Iron,TEXT("PACKING"),TEXT("FLOOR"));
    T(1081,100,474,10,1170,111,Clay);
    Map.Sign({1072,100,474},180,TEXT("COUNTING   /   03"),64,Chalk);
    B(1325,800,205,450,26,410,Tin);
    B(1960,800,205,480,26,410,Tin);
    B(1635,800,345,170,26,130,Iron);
    Map.Sign({1635,783,340},-90,TEXT("02"),36,Chalk);
    Map.Sign({1635,817,340},90,TEXT("03"),36,Chalk);
    B(1650,100,418,1100,1400,16,Deep);
    Fixture(1530,40,369,0xFFE1B0,1530,660);
    // Cage uprights, count benches and a steel back plate make the safe
    // readable from the aisle without a floating objective marker.
    for (double Y:{-548.,-277.,310.,746.})
        T(2163,Y,200,28,24,400,Tin);
    T(2171,50,211,16,506,127,Deep);
    for (double Z:{145.,275.}) T(2159,50,Z,16,520,7,Amber);
    for (double Y:{-315.,414.})
    {
        T(2129,Y,89,91,68,178,Tin);
        for (double Z:{37.,90.,143.})
        {
            T(2082,Y,Z,5,59,43,Iron);
            T(2078,Y,Z,4,25,5,Chalk);
        }
    }
    for (double Y:{-580.,780.})
    {
        T(1331,Y,105,441,13,19,Teal);
        T(1331,Y,77,441,13,6,Chalk);
    }
    Fixture(1540,1300,436,Ice,6300,1030);
    Map.Sign({2158,50,212},180,TEXT("PAYROLL   /   03"),48,Chalk);
    for(double Y:{-417.,515.})
    {
        B(1930,Y,53,302,103,106,Teal);
        T(1930,Y,111,318,112,10,Wood);
        for(int I=0;I<4;++I)
            T(1880+I*43,Y,125,35,52,18,Paper);
    }
    // Steel cash screen breaks the direct line from freight to the dial.
    // Walk around the amber end, or enter on the dial side via Staff.
    B(1360,0,110,32,510,220,Iron);
    T(1340,105,147,6,300,34,Teal);
    T(1360,-258,110,34,8,220,Amber);
    Map.Sign({1335,105,148},180,TEXT("PAYROLL   >"),20,Chalk);
    // A low sorting bench protects the approach from the office. Exposing
    // yourself above it leaves an open firing lane from the packing annex.
    B(1685,360,69,350,62,138,Tin);
    T(1685,360,141,360,66,6,Wood);
    T(1685,326,110,310,4,15,Amber);
    Pallet(1280,528,98,Wood);
    Pallet(1220,-465,142,Tin);
    Pallet(1930,1600,168,Wood);
    Pallet(1300,980,165,Tin);
    T(2178,1300,234,8,890,101,Teal);
    Map.Sign({2172,1300,234},180,TEXT("BONDED   /   02"),46,Chalk);
}

void Deploy(UWorld& World,int Crew)
{
    ADockGuard::SpawnPost(World,0,{-1290,-1170,2},{-1430,-1450,2},205);
    ADockGuard::SpawnPost(World,1,{-330,-1440,2},{90,-1130,2},30);
    ADockGuard::SpawnPost(World,2,{-920,670,2},{-1580,544,2},180);
    ADockGuard::SpawnPost(World,3,{630,200,2},{90,435,2},160);
    ADockGuard::SpawnPost(World,8,{-1660,-1380,378},{-1510,-880,378},94);
    ADockGuard::SpawnPost(World,9,{398,-735,378},{400,-1350,378},93);
    ADockGuard::SpawnPost(World,4,{1700,1320,2},{1240,1380,2},180);
    // Pairs reinforce distinct rooms, never the spawn or a stair landing.
    // IDs 13 and 14+ are reserved for alarm and drill responders.
    if (Crew>=2)
    {
        ADockGuard::SpawnPost(World,5,{-370,1450,2},{-250,880,2},200);
        ADockGuard::SpawnPost(World,10,{1790,-1190,378},{1150,-1300,378},180);
    }
    if (Crew>=3)
    {
        ADockGuard::SpawnPost(World,6,{1400,-1260,2},{710,-1220,2},180);
        ADockGuard::SpawnPost(World,11,{-765,-1150,378},{-675,-740,378},90);
    }
    if (Crew>=4)
    {
        ADockGuard::SpawnPost(World,7,{-2000,1260,2},{-1380,818,2},270);
        ADockGuard::SpawnPost(World,12,{1640,215,2},{1550,-245,2},180);
    }
    UE_LOG(LogTemp,Display,TEXT("NS01 deployed crew=%d patrols=%d"),Crew,7+2*(Crew-1));
}
}
