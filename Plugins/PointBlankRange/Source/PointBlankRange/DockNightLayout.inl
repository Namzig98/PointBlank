#include "DockFruitCo.inl"

namespace NightShift
{
constexpr int SafeBox=6;
constexpr uint16 Unlocked=1u<<SafeBox;
const FVector Intercom=FruitCo::Intercom;
const FVector ServiceEntry=FruitCo::ServiceDoor_2_8x3_0+FVector(0,0,150);
const FVector Loading=FruitCo::Shutter_Dock04_4_0x4_2+FVector(0,0,210);
const FVector Counting=FruitCo::Shutter_Ripening3_2_6x2_8+FVector(0,0,140);
const FVector Payroll=FruitCo::Objective_Payroll+FVector(0,0,99);
const FVector Lid(0,0,86);
const FVector Boxes[]={FruitCo::Loot_1_Reefertrailer+Lid,FruitCo::Loot_2_Lockers+Lid,
    FruitCo::Loot_3_Coldstore+Lid,FruitCo::Loot_4_Dispatch+Lid,FruitCo::Loot_5_Managersoffice+Lid,
    FruitCo::Loot_6_Rooftop+Lid,FruitCo::Objective_Payroll+Lid};

// Dressing rests on the exported table tops. Keep these details out of
// collision, navigation and sight traces. Units are centimetres.
static void DressShift(FDockBuilder& Map)
{
    using namespace Dock04;
    auto Part=[&](FVector P,FVector Size,uint32 Color){ Map.Box(P,Size,Color,0,false); };

    // Follow the delivery lane around the blind bend. On the west wall
    // the driver's right is north (-Y). The return route sees the same dock number.
    Part({-5182,2340,116},{5,458,142},Deep);
    Part({-5179,2340,184},{2,458,6},Amber);
    Part({-5179,2426,115},{2,3,99},Teal);
    Map.Sign({-5177,2496,115},0,TEXT("04"),85,Chalk);
    Map.Sign({-5177,2314,137},0,TEXT("FRUIT CO."),37,Chalk);
    Map.Sign({-5177,2314,92},0,TEXT("DELIVERIES"),26,Amber);
    for (double Half:{-1.,1.})
        Map.Box({-5178,2166,115+Half*16},{54,3,14},Amber,-90,false,-Half*45);

    // The container gap branches before the two dock doors. These signs
    // name lanes, leaving entry choice, guards and the objective to the crew.
    Part({-4500,152,60},{228,4,106},Deep);
    Part({-4500,155,60},{212,2,2},Teal);
    Map.Sign({-4500,157,85},90,TEXT("04  LOADING  >"),25,Chalk);
    Map.Sign({-4500,157,35},90,TEXT("02  REEFER    >"),25,Chalk);
    Part({-4466,1040,60},{4,196,55},Deep);
    Map.Sign({-4470,1040,60},180,TEXT("<   STAFF"),30,Chalk);
    // Under the eaves this side is in deep shade. A small work light over
    // the plate keeps both entries legible from the same viewpoint.
    Part({-4481,1040,103},{36,113,8},Iron);
    Part({-4490,1040,98},{15,99,3},Lamp);
    Map.Light({-4527,1040,91},59,169,0xFFDBA4);

    // The same taped parcels on the line and in the counting room.
    auto Parcel=[&](FVector Base)
    {
        Part(Base+FVector(0,0,5),{30,18,10},Chalk);
        for (double X:{-9.,9.})
            Part(Base+FVector(X,0,5),{4,18.5,10.5},Band);
    };
    for (double Y:{345.,440.,535.,835.})
    {
        // Open produce carton with a false bottom.
        Part({160,Y,97},{70,56,4},Paper);
        for (double X:{126.,194.}) Part({X,Y,107},{2,56,16},Wood);
        for (double Edge:{Y-27,Y+27})
        {
            Part({160,Edge,107},{66,2,16},Wood);
            Part({160,Edge,109},{18,2.5,4},Band);
        }
        if (Y==835)
        {
            Parcel({144,Y,99});
            Parcel({176,Y,99});
        }
        else
        {
            for (double X:{138.,160.,182.})
                for (double Row:{Y-12,Y+12}) Part({X,Row,106},{19,20,14},Amber);
        }
    }
    Parcel({157,922,95});
    Parcel({2140,112,80});
    Parcel({2176,112,80});
    Parcel({2158,112,90});

    // Sorting mat, bundled notes and the counter's intake and output trays.
    Part({2160,-140,81},{270,84,2},Deep);
    for (int I=0;I<5;++I)
        for (int J=0;J<3;++J)
        {
            const FVector P(2050+I*20,-158+J*17,82);
            const double Height=5+3*((I+J)%3);
            Part(P+FVector(0,0,Height*.5),{17,10,Height},Paper);
            Part(P+FVector(0,0,Height+.3),{17,10,.6},Teal);
            Part(P+FVector(0,0,Height*.5+.5),{4,10.5,Height+1},Chalk);
        }
    Part({2210,-140,85},{44,60,6},Iron);
    Part({2210,-148,97},{40,32,18},Tin);
    Part({2210,-131,98},{30,3,8},Rubber);
    Part({2210,-129,99},{16,2,4},Amber);
    Part({2210,-120,90},{24,16,4},Paper);
    Part({2210,-151,108},{28,14,4},Rubber);
    Part({2210,-151,113},{21,9,6},Paper);
    Part({2268,-138,83},{34,46,2},Chalk);
    for (int I=0;I<5;++I) Part({2268,-152.+I*6,84.2},{26,1,.4},Tin);

    // Intercom housing backs onto the neighbouring building at X=-4600.
    Part(Intercom+FVector(10,0,24),{20,124,134},Deep);
    Part(Intercom+FVector(-3,0,89),{6,124,4},Amber);
    Map.Sign(Intercom+FVector(-1,0,70),180,TEXT("AFTER HOURS"),12,Chalk);
    Map.Sign(Intercom+FVector(-1,0,49),180,TEXT("RING RECEIVING"),10,Chalk);
    for (int I=-2;I<=2;++I) Part(Intercom+FVector(-12,0,22+I*3),{2,26,1},Tin);

    // Shift board on the dispatch corridor wall. Face the crew walking to payroll.
    Part({110,1437,155},{197,6,96},Iron);
    Part({110,1433,155},{182,2,82},Paper);
    Part({110,1431,180},{182,2,30},Clay);
    Map.Sign({110,1429,180},-90,TEXT("MANAGER CUT  /  2F"),13,Chalk);
    Map.Sign({110,1431,149},-90,TEXT("CUT SENSORS FIRST"),12,Rubber);
    Map.Sign({110,1431,128},-90,TEXT("INK 90s AFTER ALARM"),11,Rubber);
}

#include "DockFruitWalls.inl"

void Build(FDockBuilder& Map)
{
    using namespace Dock04;
    if (auto Nav=Map.Owner->Navigation)
    {
        // Yard slab is 120 cm below the sill. Rasterize the same solid
        // partitions as the warehouse, without connecting through its wall.
        Nav->Yard=MakeShared<FDockNavigation>();
        auto& Court=*Nav->Yard;
        Court.Origin=FVector(-5125,-2125,-118);
        Court.Width=48;
        Court.Height=56;
        Court.Walls.Init(0,Court.Width*Court.Height);
        Nav->Upper=MakeShared<FDockNavigation>();
        Nav->Upper->AddBox({0,0,387.5},{5400,4000,25});
        // Mask atriums, stair cutouts and the open hatch from the actual slab pieces.
        auto& Grid=*Nav->Upper;
        for (int I=0;I<Grid.Walls.Num();++I)
        {
            const FVector P=Grid.Origin+FVector((I%Grid.Width)*Grid.Cell,(I/Grid.Width)*Grid.Cell,0);
            Grid.Walls[I]=1;
            for (const auto& B:FruitCo::Blocks)
                if (B.Z==387.5f && B.H==25 && FMath::Abs(P.X-B.X)<=B.W*.5 && FMath::Abs(P.Y-B.Y)<=B.D*.5)
                { Grid.Walls[I]=0; break; }
        }
    }
    BuildPartitions(Map);
    // Ramp surface runs from the yard (-120) to the loading sill (0).
    Map.Box({-3110,-200,-70},{829,400,20},Tin,0,true,FMath::RadiansToDegrees(FMath::Atan2(120.,820.)));
    BuildVan(Map,FruitCo::VanLoading-VanRear,-1);
    // A low returns counter screens the crouched route behind the security desk.
    Map.Box({-2070,800,64},{290,62,128},Deep);
    Map.Box({-2070,800,128},{296,66,6},Wood,0,false);
    Map.Sign({-2070,833,91},90,TEXT("RECEIVING"),18,Chalk);
    // Outbound fruit waiting at Dispatch. Keep the cross aisle behind it open.
    for (double X:{-130.,0.,130.})
    {
        Map.Box({X,1030,7},{128,74,14},Wood);
        Map.Box({X,1030,76},{124,70,124},0xBD854A);
        Map.Box({X,1030,108},{126,72,12},Chalk,0,false);
        Map.Box({X,1030,70},{9,72,140},Teal,0,false);
    }
    if (SceneFinish::Active())
    {
        // Mask the gap below the raised loading floor without changing collision.
        Map.Box({-2450,2011,-62},{540,46,126},Iron,0,false);
        Map.Light({-3760,2115,219},78,480,0xFFCF91);
    }
    for (double X:{-3760.,-4320.})
    {
        Map.Box({X,2040,102},{32,14,444},Deep,0,false);
        Map.Box({X,2050,240},{108,40,12},Iron,0,false);
        Map.Box({X,2052,233},{102,36,4},Lamp,0,false);
    }
    Map.Sign({-4020,2033,80},90,TEXT("<    DOCK  04"),40,Chalk);
    Map.Box(Intercom,{22,50,62},Iron,0,false);
    Map.Box(Intercom-FVector(12,0,0),{4,36,31},Amber,0,false);
    DressShift(Map);
    Map.Sign({2510,-484,199},90,TEXT("PAYROLL"),24,Chalk);
    Map.Box(FruitCo::OddDevice+FVector(0,0,16),{52,52,32},0x684BA3);
    Map.Box(FruitCo::OddDevice+FVector(0,0,34),{35,35,4},0xB79BFF,0,false);

    auto Sign=[&](FVector P,double Yaw,const TCHAR* Text,float Size,uint32 Color)
    {
        Map.Box(P,FVector(5,Size*FCString::Strlen(Text)*.66+34,Size*1.7),Color,Yaw,false);
        Map.Sign(P+FRotator(0,Yaw,0).Vector()*4,Yaw,Text,Size,Chalk);
    };
    Sign({-2721,-200,530},180,TEXT("04   /   FRUIT CO."),68,Deep);
    Sign({-2721,850,305},180,TEXT("STAFF"),31,Teal);
    Sign({-2721,-1250,365},180,TEXT("02  /  REEFER"),33,Deep);
    Sign({-2680,-200,480},0,TEXT("04   /   RECEIVING"),40,Deep);
    Sign({1990,-516,330},-90,TEXT("03   /   ETHYLENE"),25,Clay);
    Sign({1100,-516,330},-90,TEXT("01"),36,Deep);
    Sign({1520,-516,330},-90,TEXT("02"),36,Deep);
    Sign({2410,-779,325},90,TEXT("COLD STORE"),25,Teal);
    Sign({-2470,1184,284},-90,TEXT("LOCKERS"),24,Deep);
    Sign({460,1434,285},-90,TEXT("DISPATCH"),20,Deep);
    Sign({1940,1216,287},90,TEXT("BONDED"),22,Clay);
    Sign({-799,1184,695},-90,TEXT("OFFICES"),26,Teal);
    Sign({2010,134,475},90,TEXT("DROP"),15,Clay);
    Sign({-712.5,1530,672},180,TEXT("MANAGER"),19,Deep);
    Sign({212.5,1810,672},0,TEXT("MANAGER"),19,Deep);
    Sign({-120,1187.5,697},-90,TEXT("MANAGER"),20,Deep);
    Sign({-260,1212.5,446},90,TEXT("DYE LINK  /  SECURITY"),10,Clay);
    // Continuous staff egress through Bonded and Lockers after both shutters fall.
    Sign({2535,487.5,265},-90,TEXT("EXIT"),20,Teal);
    Sign({1940,1187.5,265},-90,TEXT("EXIT"),20,Teal);
    Sign({-687.5,1330,265},0,TEXT("EXIT"),20,Teal);
    Sign({-1687.5,1610,265},0,TEXT("EXIT"),20,Teal);
    Sign({-2470,1212.5,265},90,TEXT("EXIT"),20,Teal);
    Sign({-2682.5,850,282},0,TEXT("EXIT"),20,Teal);
    Map.bOverhead=ReceivingArt::PrepareOverhead(Map);
    auto Strip=[&](FVector P,uint32 Tint,float Power,float Reach)
    {
        if (Map.bOverhead && P.X>-2700 && P.Z!=624)
        {
            ReceivingArt::CeilingLight(Map,P,Tint,Power,Reach);
            return;
        }
        Map.Box(P,{185,24,9},Iron,0,false);
        Map.Box(P-FVector(0,0,6),{173,17,4},Tint,0,false);
        Map.Light(P-FVector(0,0,35),Power*.24f,Reach,Tint);
    };
    for (int X:{-2250,-1250,-250,700,1460,2300})
        for (int Y:{-1480,-540,720,1630})
        {
            const bool Loft=X>=900 || (X>=-1700 && Y>1200) || (X==-2250 && Y>0);
            Strip(FVector(X,Y,Loft?346:735),Y<0?0xC7E9FF:0xFFD490,Loft?3500:8300,Loft?730:1190);
        }
    for (int X:{-1210,-330,530,1410,2290})
        Strip(FVector(X,1540,730),0xFFE4BD,3700,785);
    for (int X:{1260,2280})
        for (int Y:{-1410,-370,630}) Strip(FVector(X,Y,748),0xB4DEFF,3550,795);
    Strip({620,0,624},0xC9F6FF,1600,515);
    Strip({-3940,-1250,245},0xC9F6FF,850,561);
    Map.Light({-4740,1660,170},380,600,0xFFC386);
    for (int Y:{-1220,-200,850})
        Strip(FVector(-3040,Y,610),0xFFD08A,6200,1140);
    Map.Light({-4440,380,540},2000,1540,0xA7D9FF);
    Map.Light({-4480,2320,310},710,930,0xFFBB6C);
}

void Deploy(UWorld& World,int Crew)
{
    using namespace FruitCo;
    auto Post=[&](int Id,FVector A,FVector B,int Minimum)
    {
        if (Crew>=Minimum) ADockGuard::SpawnPost(World,Id,A+FVector(0,0,2),B+FVector(0,0,2),(B-A).Rotation().Yaw);
    };
    Post(0,Guard00_Crew1_PatrolA,Guard00_Crew1_PatrolB,1);
    Post(1,Guard01_Crew1_PatrolA,Guard01_Crew1_PatrolB,1);
    Post(2,Guard02_Crew1_PatrolA,Guard02_Crew1_PatrolB,1);
    Post(3,Guard03_Crew1_PatrolA,Guard03_Crew1_PatrolB,1);
    Post(4,Guard04_Crew1_PatrolA,Guard04_Crew1_PatrolB,1);
    Post(8,Guard08_Crew1_PatrolA,Guard08_Crew1_PatrolB,1);
    Post(9,Guard09_Crew1_PatrolA,Guard09_Crew1_PatrolB,1);
    Post(5,Guard05_Crew2_PatrolA,Guard05_Crew2_PatrolB,2);
    Post(10,Guard10_Crew2_PatrolA,Guard10_Crew2_PatrolB,2);
    Post(6,Guard06_Crew3_PatrolA,Guard06_Crew3_PatrolB,3);
    Post(11,Guard11_Crew3_PatrolA,Guard11_Crew3_PatrolB,3);
    Post(7,Guard07_Crew4_PatrolA,Guard07_Crew4_PatrolB,4);
    Post(12,Guard12_Crew4_PatrolA,Guard12_Crew4_PatrolB,4);
    UE_LOG(LogTemp,Display,TEXT("NS01 deployed crew=%d patrols=%d"),Crew,7+2*(Crew-1));
}
}
