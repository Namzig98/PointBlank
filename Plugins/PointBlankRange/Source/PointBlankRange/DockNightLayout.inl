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

void Build(FDockBuilder& Map)
{
    using namespace Dock04;
    if (auto Nav=Map.Owner->Navigation)
    {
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
    for (const auto& B:FruitCo::Blocks)
        Map.Box({B.X,B.Y,B.Z},{B.W,B.D,B.H},B.Color);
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
    for (double X:{-3760.,-4320.})
    {
        Map.Box({X,2040,102},{32,14,444},Deep,0,false);
        Map.Box({X,2050,240},{108,40,12},Iron,0,false);
        Map.Box({X,2052,233},{102,36,4},Lamp,0,false);
    }
    Map.Sign({-4020,2033,80},90,TEXT("DOCK  04    >"),40,Chalk);
    Map.Box(Intercom,{22,50,62},Iron,0,false);
    Map.Box(Intercom-FVector(12,0,0),{4,36,31},Amber,0,false);
    Map.Sign(Intercom+FVector(-12,0,56),180,TEXT("DELIVERIES"),19,Chalk);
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
    auto Strip=[&](FVector P,uint32 Tint,float Power,float Reach)
    {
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
