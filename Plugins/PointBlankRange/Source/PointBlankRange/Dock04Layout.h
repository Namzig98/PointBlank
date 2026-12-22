#pragma once

#include "CoreMinimal.h"

// PB-06. Authored in centimetres. +X leads into the depot, +Y to service.
// Keep every landmark in the same world coordinates in both route studies.
namespace Dock04
{
// Inspection deck and the two straight stair runs.
namespace Gantry
{
inline constexpr double X=6460, Y=570, Half=770, Rise=250, Tread=40;
inline constexpr int Steps=13;
inline constexpr double Run=Tread*Steps;
}
inline constexpr double SpawnYaw = 0.;
inline const FVector VanRear(-4140,-1900,0);
inline const FVector NightOffset(-2900,-1000,0);
inline FVector LoadingPoint() { return VanRear+FVector(140,0,92); }
inline FVector Spawn(int32 Slot)
{
    return VanRear+FVector(400-240*(Slot/2), Slot%2 ? 120 : -120, 96);
}

inline constexpr uint32 Iron=0x253639, Rubber=0x172225, Tin=0x697A79, Wall=0xB4AD92;
inline constexpr uint32 Chalk=0xF5F1DC, Teal=0x237675, Deep=0x174B50, Glass=0x365764;
inline constexpr uint32 Amber=0xF2A52E, Clay=0xAD5636, Tile=0x8B8B7F, Red=0xEB3E29;
inline constexpr uint32 Wood=0xB98854, Paper=0xD4B280, Band=0x795336, Lamp=0xFFEDBF;

template<class T>
void BuildVan(T& Map,FVector Offset=FVector::ZeroVector)
{
    auto Body=[&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Color)
    { Map.Box(VanRear+Offset+FVector(X+1500,Y,Z),{DX,DY,DZ},Color); };
    auto Detail=[&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Color)
    { Map.Box(VanRear+Offset+FVector(X+1500,Y,Z),{DX,DY,DZ},Color,0,false); };
    auto VanStripe=[&](double X,double Y,double DX,double DY,uint32 Color)
    { Detail(X,Y,.5,DX,DY,.6,Color); };
    // White van, facing out to -X. Open rear cargo slot and twin tail lamps.
    Body(-1780,0,80,560,214,62,Chalk);
    Body(-1710,0,171,380,214,126,Chalk);
    Body(-1950,0,151,100,208,96,Glass);
    Body(-1760,0,241,490,216,16,Chalk);
    Body(-1950,0,215,110,210,36,Chalk);
    Detail(-1518,0,152,6,178,149,Rubber);
    Detail(-1514,0,96,6,174,26,Wood);
    Detail(-1508,0,53,24,222,16,Iron);
    for(double S : {-1.,1.})
    {
        Detail(-1514,S*99,131,14,13,67,Red);
        Detail(-1510,S*99,100,10,13,14,Chalk);
        Detail(-1780,S*108,87,560,4,17,Deep);
        Detail(-1890,S*110,170,9,8,122,Chalk);
        for(double X : {-1950.,-1620.})
        {
            Body(X,S*97,34,71,30,68,Rubber);
            Detail(X,S*113,34,38,5,38,Tin);
        }
        VanStripe(-1710,S*194,830,8,Chalk);
        VanStripe(-1250,S*250,500,8,Amber);
    }
    VanStripe(-1500,0,8,380,Amber);
    Map.Light(VanRear+Offset+FVector(290,0,335),720,560,0xE7F6FF);
    Detail(-1510,0,225,9,104,15,Iron);
    for (double S : {-1.,1.})
    {
        Detail(-1509,86*S,153,8,7,128,Tin);
        Detail(-1700,S*109,161,4,3,123,Tin);
        Detail(-1875,S*109,161,4,3,123,Tin);
        Detail(-1790,S*109,144,30,4,8,Iron);
        Detail(-1509,S*59,224,9,18,8,Red);
    }
    VanStripe(-1000,0,8,500,Amber);
}

template<class T>
void Build(T& Map, bool Lockdown)
{
    auto B = [&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Hue)
    {
        Map.Box(FVector(X,Y,Z),FVector(DX,DY,DZ),Hue,0.,true);
    };
    auto Trim = [&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Hue,double Yaw=0.)
    {
        Map.Box(FVector(X,Y,Z),FVector(DX,DY,DZ),Hue,Yaw,false);
    };
    auto Paint = [&](double X,double Y,double DX,double DY,uint32 Hue)
    {
        Trim(X,Y,.5,DX,DY,.6,Hue);
    };
    auto Pallet = [&](double X,double Y,double H,uint32 Hue)
    {
        B(X,Y,6,126,106,12,Wood);
        B(X,Y,H*.5+6,120,100,H-12,Hue);
        for (double D : {-36.,36.}) Trim(X+D,Y,H*.5+7,5,102,H-12,Band);
        Trim(X-61,Y,H-25,3,28,16,Chalk);
    };

    // One continuous floor defines the navigation raster, including both routes
    // around the transfer shed. Keep the counting house east wall solid.
    B(5150,-400,-16,15700,17400,32,Tile);
    for (double Y : {-9090.,8290.}) B(5150,Y,240,15700,20,480,Clay);
    B(12990,-400,300,20,17400,600,Tin);
    // Extend the protected alley beyond the guard navigation raster. Two
    // offset exits around the loading wall lead to the yard and side street.
    B(-3900,-1900,-16,2400,2400,32,Tile);
    B(-5090,-1900,320,20,2400,640,Clay);
    B(-2690,-6100,300,20,6000,600,Tin);
    B(-2690,3800,300,20,9000,600,Tin);
    B(-2690,-1900,300,30,1400,600,Deep);
    for (double D : {-1.,1.})
    {
        const double Y=-1900+D*1190;
        B(-3900,Y,320,2400,20,640,Clay);
        B(-3200,-1900+D*805,216,42,770,432,Tin);
        Trim(-3200,-1900+D*420,216,58,36,432,Iron);
        for (int I=0;I<5;++I) Trim(-3200,-1900+D*420,36+I*72,60,38,30,Amber);
        Trim(-3200,-1900+D*805,435,72,795,12,Iron);
        Trim(-2680,-1900+D*630,170,52,30,340,Amber);
        Trim(-2660,-1900+D*610,290,26,210,86,Iron);
        Map.Sign({-2644,-1900+D*610,290},0,TEXT("VAN"),42,Chalk);
        for (int I=0;I<5;++I)
        {
            Trim(-4900+I*460,Y-D*16,317,32,28,634,Iron);
            Trim(-4670+I*460,Y-D*16,412,354,22,155,Glass);
            Trim(-4670+I*460,Y-D*30,412,12,12,155,Iron);
        }
        Pallet(-4800,-1900+D*983,134,Wood);
        Pallet(-4630,-1900+D*983,188,Teal);
        Paint(-2950,-1900+D*805,10,650,Amber);
        Map.Light({-2980,-1900+D*590,313},1500,780,Lamp);
    }
    Trim(-2710,-1900,255,14,730,138,Iron);
    Map.Sign({-2720,-1900,260},180,TEXT("<   CUSTOMS      /      YARD   >"),41,Chalk);
    for (int I=0;I<9;++I) Trim(-2710,-2220+I*80,107,19,42,27,Amber);
    Map.Sign({-5070,-1900,512},0,TEXT("PICKUP  A"),70,Chalk);
    for (double Y : {-3290.,2490.})
    {
        const bool South=Y<0;
        const double H=South?550:380;
        auto Party=[&](double Left,double Right)
        {
            const double C=(Right+Left)*.5;
            B(C,Y,H*.5,Right-Left,20,H,South?Clay:Tin);
            Trim(C,Y,H-5,Right-Left,42,14,Iron);
            for(double X=Left+240; X<Right-180; X+=480)
                Trim(X,Y,H-78,397,30,92,Glass);
        };
        Party(-2700,-1210);
        Party(-790,4110);
        Party(4490,8560);
        Party(8840,13000);
    }
    for (double Y : {-2300.,-1150.,0.,1150.,2300.})
    {
        if (Y>=0) Trim(-2870,Y,405,320,1130,810,Clay);
        else Trim(-2870,Y,632,320,1130,356,Clay);
        Trim(-2710,Y,560,30,940,175,Glass);
        Trim(-2700,Y,800,48,1150,30,Iron);
        Trim(-2610,Y,900,130,130,180,Tin);
    }
    BuildVan(Map);
    Map.Sign({530,-1523,140},-90,TEXT("WORKSHOP  >"),50,Chalk);
    // A broken center line ties the alley exit to dispatch and the workshop.
    for (int I=0; I<9; ++I) Paint(-450+I*540,-1910,210,9,Chalk);
    for (double X : {220.,970.,1720.,2470.,3700.})
    {
        Trim(X,-1522,319,21,23,638,Iron);
        Trim(X,-1536,85,23,8,170,Amber);
        Trim(X,-1522,510,525,24,138,Glass);
        for(double U : {-173.,0.,173.}) Trim(X+U,-1537,510,9,12,138,Tin);
    }
    Trim(1880,-1526,253,1240,16,68,Deep);
    Map.Sign(FVector(1880,-1537,253),-90,TEXT("DOCK  04    /    DESPACHO  >"),44,Chalk);

    // A 40 by 30 m transfer shed with two open skylight strips.
    B(4000,-310,420,30,2400,840,Wall);
    B(4000,1410,420,30,200,840,Wall);
    B(4000,1100,570,30,420,540,Wall);
    B(2000,1500,420,4000,30,840,Wall);
    B(1460,-1500,420,2920,30,840,Wall);
    B(3640,-1500,420,720,30,840,Wall);
    B(3100,-1500,555,360,30,570,Wall);
    B(0,-925,420,30,1150,840,Clay);
    B(0,685,420,30,670,840,Clay);
    B(0,1440,420,30,120,840,Clay);
    B(0,1200,555,30,360,570,Clay);
    B(0,0,650,30,700,380,Clay);
    for(double Y : {-1125.,1125.}) B(2000,Y,840,4040,750,26,Iron);
    B(2000,0,840,4040,920,26,Iron);
    for(double X : {20.,800.,1600.,2400.,3200.,3980.})
    {
        B(X,0,773,32,3000,92,Deep);
        Trim(X,0,723,60,3000,11,Teal);
        for(double S : {-1.,1.})
        {
            if (X==3200 && S<0) continue;
            B(X,S*1450,370,48,62,740,Deep);
            Trim(X,S*1448,68,55,71,136,Amber);
        }
    }
    for(double S : {-1.,1.})
    {
        auto Stripe = [&](double X,double Width)
        {
            Trim(X,S*1482,102,Width,4,204,Deep);
            Trim(X,S*1482,212,Width,4,10,Amber);
            Trim(X,S*1517,90,Width,3,180,Deep);
        };
        if(S<0) { Stripe(1460,2920); Stripe(3640,720); }
        else Stripe(2000,3980);
        for(double X : {390.,1190.,1990.,2790.,3590.})
        {
            Trim(X,S*1481,530,690,9,196,Glass);
            Trim(X,S*1473,530,14,10,196,Iron);
            Trim(X,S*1473,508,690,10,12,Iron);
        }
    }


    // Dock portal, side passage, canopy and painted threshold.
    for(double S : {-1.,1.})
    {
        B(0,S*380,240,70,60,480,Iron);
        B(-155,S*410,57,30,30,114,Amber);
        Trim(-155,S*410,79,32,32,18,Rubber);
        Trim(0,S*380,230,73,63,28,Amber);
        Trim(S*18,0,612,9,864,206,Deep);
        Trim(S*25,0,511,10,864,11,Amber);
        Map.Sign(FVector(S*31,0,615),S>0?0:180,TEXT("DOCK   04"),116,Chalk);
        Map.Sign(FVector(S*23,1200,325),S>0?0:180,TEXT("SERVICE"),43,Chalk);
        Trim(0,S*379,481,89,44,34,Lockdown?Red:Amber);
        if(Lockdown) Map.Light(FVector(S*112,285,435),3800,560,Red);
    }
    for (double S : {-1.,1.})
    {
        Trim(S*19,699,210,11,490,90,Deep);
        Map.Sign(FVector(S*27,699,210),S>0?0:180,S>0?TEXT("<  SERVICE"):TEXT("SERVICE  >"),53,Chalk);
        Trim(S*19,-802,304,11,620,107,Deep);
        Map.Sign(FVector(S*27,-802,304),S>0?0:180,TEXT("ALMACEN    04"),66,Chalk);
        for (int I=0;I<7;++I) Trim(S*22,-530-95*I,142,10,6,209,Band);
    }
    B(-210,0,475,460,1100,25,Iron);
    Trim(-443,0,474,18,1100,38,Amber);
    for(double Y : {-426.,426.}) Trim(-204,Y,449,430,16,30,Tin);
    for(int I=-7;I<=7;++I) Trim(-70,I*42,.8,94,20,1,Amber,-26);
    if (Lockdown)
    {
        B(0,0,231,22,700,462,Tin);
        for(int I=1;I<=14;++I) Trim(0,0,I*30,25,698,4,Iron);
        for (double S : {-1.,1.})
        {
            Trim(S*14,0,165,5,700,93,Red);
            Map.Sign(FVector(S*18,0,165),S>0?0:180,TEXT("LOCKDOWN"),54,Chalk);
        }
    }
    // Twin rack runs. A 4.5 m break allows crossfire and lateral movement.
    for(double S : {-1.,1.})
    {
        Paint(1520,S*385,2950,8,Amber);
        Paint(1490,S*1080,2900,7,Chalk);
        for(double X : {900.,2000.})
        {
            const double Y=S*500;
            for(double U : {-318.,0.,318.})
                for(double V : {-76.,76.}) B(X+U,Y+V,253,14,14,506,Teal);
            for(double Z : {9.,194.,358.,490.})
            {
                B(X,Y,Z,650,156,14,Deep);
                for(double V : {-81.,81.}) Trim(X,Y+V,Z,650,9,14,Amber);
            }
            for(double U : {-157.,157.})
            {
                const bool First = U<0;
                const double H = (First==(S>0)) ? 122. : 161.;
                B(X+U,Y,16+H/2,274,136,H,First?Paper:Wood);
                B(X+U,Y,258,276,135,114,First?Clay:Paper);
                B(X+U,Y,417,270,127,104,First?Tin:Wood);
                for(double V : {-1.,1.})
                {
                    for(double A : {-86.,86.}) Trim(X+U+A,Y+V*69,16+H*.5,5,4,H,Band);
                    Trim(X+U,Y+V*69,16+H*.54,274,4,3,Band);
                    Trim(X+U,Y+V*65,417,7,4,104,Iron);
                    Trim(X+U,Y+V*69,96,52,4,28,Chalk);
                    Trim(X+U,Y+V*69,260,6,4,110,Band);
                }
            }
            Trim(X-328,Y,427,9,162,93,Deep);
            Map.Sign(FVector(X-335,Y,427),180,S<0?TEXT("A"):TEXT("B"),68,Chalk);
        }
    }
    // Screen both ends of the crossing while leaving the center open.
    Pallet(1270,-365,194,Teal);
    Pallet(1270,365,194,Wood);
    Pallet(1080,235,128,Wood);
    Pallet(1940,-225,190,Teal);
    Pallet(2075,-225,99,Paper);
    Pallet(2290,866,175,Clay);
    Pallet(940,-1170,171,Teal);
    Pallet(1840,-810,110,Paper);
    Pallet(-560,628,142,Wood);
    Pallet(-560,741,104,Paper);
    Pallet(-360,-620,212,Teal);
    Pallet(-870,-1430,108,Wood);
    Pallet(1420,-1630,183,Clay);
    Pallet(2370,-2190,118,Wood);
    Pallet(3810,560,192,Wood);
    Pallet(3640,592,107,Clay);

    // Forklift parked outside the marked aisle, mast toward the dock.
    B(338,-625,72,225,137,92,Amber);
    B(391,-625,120,90,122,48,Iron);
    B(335,-625,225,190,150,14,Amber);
    for(double S : {-1.,1.})
    {
        for(double X : {255.,417.})
        {
            B(X,-625+S*62,33,68,28,66,Rubber);
            Trim(X,-625+S*77,33,36,5,36,Tin);
            B(X,-625+S*62,168,11,11,102,Iron);
        }
        B(212,-625+S*46,151,17,17,302,Iron);
        B(153,-625+S*46,15,126,16,15,Tin);
        Trim(451,-625+S*47,97,13,20,15,Red);
    }
    B(209,-625,127,20,120,28,Iron);
    B(209,-625,296,22,120,14,Iron);
    Trim(386,-625,246,22,22,28,Amber);
    Map.Sign(FVector(452,-625,81),0,TEXT("04"),39,Iron);

    // Dispatch office, independent street access and an eye-level firing port.
    B(2500,-1100,163,20,795,326,Deep);
    B(2590,-700,163,180,20,326,Wall);
    B(3460,-700,53,1080,20,106,Deep);
    B(3460,-700,276,1080,20,100,Wall);
    B(2800,-700,296,240,20,60,Wall);
    for(double X : {2930.,3460.,3970.}) B(X,-700,166,16,20,120,Deep);
    B(3250,-1100,335,1500,790,20,Tin);
    Trim(3250,-687,271,1480,8,16,Amber);
    Map.Sign(FVector(3130,-1522,324),-90,TEXT("DISPATCH"),59,Iron);
    Map.Sign(FVector(2486,-1090,205),180,TEXT("DISPATCH"),60,Chalk);
    B(3770,-1060,44,125,420,88,Wood);
    B(3770,-1060,91,135,430,6,Band);
    B(3780,-1180,126,14,98,64,Iron);
    Trim(3772,-1180,126,4,86,54,Glass);
    for(int I=0;I<3;++I) B(3750,-971+I*39,104,50,33,20,Paper);
    B(2620,-1370,100,110,184,200,Tin);
    Map.Light(FVector(3210,-1070,265),3000,750,Lamp);
    Trim(3250,-1100,319,220,40,14,Chalk);

    // Intake desk. The shipment has already moved to the counting house.
    B(3320,0,50,124,552,100,Deep);
    B(3320,0,105,140,570,10,Wood);
    Trim(3256,0,24,8,552,10,Amber);
    Map.Sign({3252,0,66},180,TEXT("RECEIVING"),42,Chalk);
    for(int I=-2; I<=2; ++I) B(3310,I*68,125,62,52,30,Paper);
    B(3900,0,200,150,1040,400,Deep);
    Trim(3821,0,258,12,1010,112,Amber);
    Map.Sign(FVector(3811,0,258),180,TEXT("<  DISPATCH    |    YARD  >"),47,Iron);
    B(3560,-510,50,145,116,100,Tin);
    B(3560,-510,126,92,68,52,Iron);
    Trim(3560,-510,126,94,69,8,Amber);
    Map.Light(FVector(3110,0,337),5800,870,0xFFD087);

    // Optional workshop across the side street.
    B(1170,-2790,213,30,1000,426,Clay);
    B(2680,-2790,213,30,1000,426,Clay);
    B(1450,-2290,213,560,30,426,Deep);
    B(2470,-2290,213,420,30,426,Deep);
    B(1995,-2290,370,530,30,112,Deep);
    B(1925,-2790,430,1550,1000,16,Iron);
    Map.Sign(FVector(1995,-2271,371),90,TEXT("TALLER"),74,Chalk);
    B(2490,-2750,48,150,531,96,Wood);
    for(double Y : {-2630.,-2740.,-2850.})
    {
        B(2475,Y,121,89,77,50,Red);
        Trim(2475,Y,121,90,78,6,Tin);
    }
    Pallet(1340,-2840,176,Teal);
    Map.Light(FVector(1980,-2800,315),3900,855,Lamp);

    // Yard decision. The longer lockdown loop passes the specimen stand.
    B(-360,2020,57,121,160,114,Deep);
    B(-360,2020,135,90,121,42,Lockdown?Red:Wood);
    Trim(-360,2020,135,92,122,6,Chalk);
    Pallet(580,1855,169,Teal);
    Pallet(1840,2090,198,Clay);
    Pallet(-1750,1620,160,Paper);
    if (Lockdown)
    {
        Map.Sign(FVector(-424,2020,74),180,TEXT("S-01"),34,Chalk);
        Map.Light(FVector(-360,2020,235),2700,515,0x84EAFF);
    }
    // Beyond the transfer shed, two entrances feed an open freight court.
    // The courtyard extends the existing slab without a seam underfoot.
    B(4000,-1800,244,30,570,488,Clay);
    B(4000,2000,244,30,1000,488,Clay);
    // Dispatch terminal and route markings.
    Map.Sign({3690,-1180,194},180,TEXT("01   MANIFEST"),27,Chalk);
    Map.Sign({3290,-680,268},90,TEXT("01   DISPATCH"),34,Iron);
    Map.Sign({3980,1130,348},180,TEXT("FREIGHT   /   POWER"),46,Iron);
    Map.Sign({4020,1130,348},0,TEXT("DOCK 04   /   VAN"),45,Iron);
    Map.Sign({4019,-1090,218},0,TEXT("DISPATCH   >"),46,Iron);
    for(double X : {4400.,8300.})
    {
        Paint(X,-420,12,4800,Chalk);
        for(int I=0; I<9; ++I) Paint(X+100,-410+I*90,156,32,Chalk);
    }

    // Bonded freight depot. Three separately accessible bays with a shared
    // rear passage so teams can clear the row from either direction.
    B(6550,-1380,469,3900,30,242,Deep);
    B(6550,-2330,600,3940,1930,22,Iron);
    for(double X : {4600.,5900.,7200.,8500.})
    {
        B(X,-1960,285,30,1180,570,Clay);
        B(X,-1380,178,290,44,356,Deep);
        Trim(X,-1356,70,294,8,140,Amber);
    }
    for(double X : {4600.,8500.}) B(X,-2910,300,30,740,600,Clay);
    for(int I=0; I<3; ++I)
    {
        const double X=5250+1300*I;
        Trim(X,-1359,453,965,14,139,Amber);
        Map.Sign({X,-1348,453},90,*FString::Printf(TEXT("FREIGHT   0%d"),I+1),78,Iron);
        B(X,-2470,67,440,186,134,Wood);
        for(double D : {-159.,0.,159.}) Trim(X+D,-2470,68,16,191,136,Band);
        B(X,-2460,154,122,90,40,Red);
        Trim(X,-2413,154,43,6,29,Chalk);
        for(double D : {-460.,460.})
        {
            Pallet(X+D,-1770,D>0?192:105,Paper);
            Pallet(X+D,-2240,265,Teal);
            Trim(X+D,-2130,371,64,1390,13,Tin);
        }
        Trim(X,-1960,565,360,60,12,Lamp);
        Map.Light({X,-2180,398},2600,1210,Lamp);
        Map.Sign({X,-3270,240},90,*FString::Printf(TEXT("0%d"),I+1),164,Iron);
    }
    // Container stacks screen the approaches. Elevated inspection platform
    // and steps give a view across all three freight doors.
    auto Container = [&](double X,double Y,double Z,uint32 Hue)
    {
        B(X,Y,Z+133,1040,250,266,Hue);
        for(double S : {-1.,1.})
        {
            for(int I=-9; I<=9; ++I) Trim(X+I*52,Y+S*126,Z+129,14,8,238,Hue);
            for(double H : {10.,256.}) Trim(X,Y+S*126,Z+H,1044,10,18,Iron);
            for(double D : {-66.,66.}) Trim(X+S*521,Y+D,Z+133,10,8,250,Tin);
        }
    };
    Container(5480,-540,0,Clay);
    Container(5480,-540,266,Deep);
    Container(7460,-675,0,Teal);
    Pallet(6450,-785,110,Paper);
    Pallet(8080,285,162,Wood);
    Pallet(4880,790,120,Teal);
    B(Gantry::X,Gantry::Y,Gantry::Rise-11,2*Gantry::Half,520,22,Deep);
    for(double X : {5710.,7210.})
        for(double Y : {330.,810.}) B(X,Y,118,32,32,236,Iron);
    for(int I=0; I<Gantry::Steps; ++I)
        for(double S : {-1.,1.})
        {
            const double H=Gantry::Rise*(I+1)/Gantry::Steps;
            const double StepX=Gantry::X+S*(Gantry::Half+Gantry::Run-Gantry::Tread*(I+.5));
            B(StepX,Gantry::Y,H/2,Gantry::Tread,276,H,Iron);
            Trim(StepX+S*17,Gantry::Y,H,6,276,2,Amber);
        }
    for(double Y : {320.,820.})
    {
        B(6460,Y,306,1540,12,112,Teal);
        Trim(6460,Y,364,1540,17,6,Amber);
    }
    Map.Sign({3560,-1525,211},-90,TEXT("<   YARD"),38,Chalk);

    Map.Sign({3980,-1770,218},180,TEXT("YARD   >"),39,Chalk);
    Map.Sign({4020,-1770,218},0,TEXT("VAN   >"),39,Chalk);
    // Power station with offset entries and a switchboard behind transformers.
    B(6860,1180,430,3040,30,160,Clay);
    B(6800,1180,175,1900,30,350,Deep);
    B(6860,1840,520,3090,1340,30,Iron);
    for(double X : {5340.,8380.}) B(X,1830,258,30,1320,516,Clay);
    Map.Sign({6800,1159,285},-90,TEXT("POWER    /    02"),94,Chalk);
    for(double X : {6270.,7450.})
    {
        B(X,1610,142,446,322,284,Tin);
        for(int I=-4;I<=4;++I) Trim(X+44*I,1610,142,16,355,260,Iron);
        Trim(X,1610,288,446,323,10,Amber);
        Trim(X,1750,492,350,60,14,Lamp);
        Map.Light({X,1950,380},6300,1030,0xCEECFF);
    }
    B(6860,2395,134,600,170,268,Deep);
    Trim(6860,2306,149,127,10,108,Amber);
    Trim(6860,2292,149,45,24,80,Iron);
    Map.Sign({6860,2301,233},-90,TEXT("OVERRIDE"),38,Chalk);

    // Full-width secure perimeter. The moving door is owned by the game state.
    B(9000,-1730,345,50,3100,690,Deep);
    B(9000,1330,345,50,2300,690,Deep);
    B(9000,0,505,50,360,370,Deep);
    Trim(8968,0,451,18,1820,165,Amber);
    Map.Sign({8955,0,451},180,TEXT("03    /    COUNTING HOUSE"),88,Iron);
    Map.Sign({9030,0,420},0,TEXT("EXIT    /    DOCK 04"),70,Chalk);
    for(double S : {-1.,1.})
    {
        Trim(8970,S*199,158,18,34,316,Amber);
        for(int I=0;I<4;++I) Trim(8970,S*(600+I*530),222,18,416,152,Glass);
        B(11000,S*1900,340,4000,32,680,Wall);
        Trim(11000,S*1880,100,4000,6,200,Deep);
    }
    B(11000,0,690,4000,3820,30,Iron);
    // Counting floor. The central cage has two side entrances, offset from
    // the teller screens. Its rear holds the primary consignment.
    B(10000,0,198,42,1520,396,Clay);
    Map.Sign({9975,0,310},180,TEXT("<    CASH    >"),88,Chalk);
    B(11100,0,340,40,2650,680,Deep);
    for(double S : {-1.,1.})
    {
        B(10550,S*1595,59,134,550,118,Wood);
        Trim(10550,S*1595,121,148,560,6,Amber);
        B(11950,S*860,199,840,40,398,Tin);
        for(int I=0; I<8; ++I) Trim(11590+I*104,S*836,199,12,14,392,Iron);
        Map.Sign({11125,S*495,214},0,TEXT("EXIT"),66,Chalk);
        Pallet(9420,S*1150,162,Paper);
        Pallet(11510,S*1620,118,Wood);
        for(double X : {9690.,10700.,11950.,12600.})
        {
            Trim(X,S*1070,645,380,48,18,Lamp);
            Map.Light({X,S*1070,440},4900,1150,Lamp);
        }
    }
    // Teller windows, numbered strongboxes and inlaid floor lines.
    for(double S : {-1.,1.})
    {
        Paint(10020,S*1020,1620,9,Amber);
        Paint(10800,S*1290,10,550,Amber);
        Paint(11060,S*1560,530,10,Amber);
        Paint(11320,S*780,10,1560,Amber);
        Paint(11930,S*368,1180,8,Amber);
        Trim(9968,S*399,167,24,620,145,Glass);
        Trim(9952,S*399,94,58,640,12,Wood);
        for(int I=-4; I<=4; ++I) Trim(9951,S*399+I*72,167,9,7,145,Iron);
        Trim(11077,S*667,305,8,1280,110,Teal);
        Map.Sign({11070,S*667,304},180,S>0?TEXT("B   >"):TEXT("<   A"),76,Chalk);
        for(int I=0; I<6; ++I)
        {
            const double X=11620+120*I;
            for(int J=0; J<5; ++J)
            {
                Trim(X,S*832,48+68*J,106,12,60,Deep);
                Trim(X+31,S*823,48+68*J,15,9,8,Amber);
            }
        }
        Trim(12640,S*570,302,46,50,604,Deep);
    }
    Trim(12640,0,560,48,1190,87,Deep);
    Trim(12965,0,270,30,1230,196,Deep);
    Map.Sign({12940,0,266},180,TEXT("SHIPMENT   /   04"),76,Chalk);
    B(12640,0,51,168,1070,102,Deep);
    B(12640,0,107,180,1080,10,Wood);
    for(int I=-5; I<=5; ++I)
    {
        B(12660,I*86,138,77,62,52,0x92AA78);
        Trim(12660,I*86,139,80,12,52,Chalk);
    }
    Map.Light({12240,0,364},3400,1130,0xFFD487);
    // Suspended luminaires flank the central roof beam.
    for(double X : {408.,1460.,2640.,3520.})
    {
        for(double Y : {-260.,260.})
        {
            Trim(X,Y,702,238,47,22,Tin);
            Trim(X,Y,688,217,42,8,Lamp);
            Trim(X-98,Y,765,5,5,105,Iron);
            Trim(X+98,Y,765,5,5,105,Iron);
        }
        Map.Light(FVector(X,0,573),8500,1190,Lockdown?0xBADDF5:Lamp);
    }
    for(double X : {1100.,2900.})
        for(double Y : {-950.,950.})
            Map.Light(FVector(X,Y,440),4400,970,Lockdown?0xAACEEE:Lamp);

    // Uses the same collision, paint, prop and lighting helpers as the inner yard.
    #include "DockDistrict.inl"
}
}
