// DIST-01. Ground level, centimetres. Included from Dock04::Build after the core.
// The side streets connect spawn, shed exit and vault approach independently.
for (double Side : {-1.,1.})
{
    const bool South=Side<0;
    const double Y=South?-3290:2490, Street=South?-3800:3400;
    for(double X : {-1000.,4300.,8700.})
    {
        const double Half=X<0?210:X<5000?190:140;
        const double H=South?550:380;
        B(X,Y,310+(H-310)*.5,Half*2,20,H-310,Iron);
        for(double Edge : {-1.,1.})
        {
            Trim(X+Edge*(Half+12),Y,150,25,32,300,Amber);
            Trim(X+Edge*110,(Y+Street)*.5,.7,8,FMath::Abs(Y-Street),.4,Chalk);
        }
        const TCHAR* Sign=South?(X>5000?TEXT("DEPOT"):TEXT("CUSTOMS")):
            (X>5000?TEXT("RELAY"):TEXT("ADMIN"));
        Map.Sign({X,Y-Side*19,345},-90*Side,Sign,43,Amber);
        Map.Sign({X,Y+Side*19,345},90*Side,X<0?TEXT("VAN"):X<5000?TEXT("DOCK 04"):TEXT("VAULT"),42,Chalk);
    }
    for(int I=0; I<25; ++I) Paint(-1700+I*550,Street,195,8,Chalk);
    // Staggered low cover and parked freight break up the longer crossing.
    Container(-90,Street+Side*340,0,South?Teal:Clay);
    Container(-90,Street+Side*340,266,Iron);
    Container(5520,Street+Side*353,0,South?Clay:Teal);
    // Opaque islands leave two foot routes. The wings are staggered along
    // the street so neither route becomes another straight firing lane.
    int Station=0;
    for (double X : {1460.,3750.,6320.,7900.,10400.})
    {
        ++Station;
        const double Y0=Street+Side*(Station%2?0:55);
        const bool Booth=(Station%2==1)==South;
        const double Top=Booth?310:230;
        B(X,Y0,Top/2,156,338,Top,Booth?Deep:Wall);
        Trim(X,Y0,Top+6,181,368,12,Booth?Amber:Iron);
        for (double Face : {-1.,1.})
        {
            const double Edge=X+Face*80;
            Trim(Edge,Y0,63,8,338,27,Iron);
            for (int K=-3;K<=3;++K)
                Trim(Edge+Face*5,Y0+43*K,63,5,22,26,Amber);
            if (Booth)
            {
                Trim(Edge,Y0,175,8,302,103,Glass);
                for (int K=-1;K<=1;++K) Trim(Edge+Face*5,Y0+K*95,175,6,8,105,Iron);
                Map.Sign({Edge+Face*6,Y0,260},Face<0?180:0,TEXT("CONTROL"),39,Chalk);
            }
            else
            {
                Trim(Edge,Y0,155,7,214,91,Teal);
                Map.Sign({Edge+Face*5,Y0,155},Face<0?180:0,TEXT("DESVIO"),36,Chalk);
            }
            // Projecting wall ends provide cover at each turn. Keep clear of
            // the X=4300 access and the X=8700 cash escort lane.
            const double Offset=Face<0?-1:1;
            const double SX=X+Face*296;
            const double Depth=Face<0?(South?445.:830.):(South && X<6000?1070.:535.);
            const double SY=Street+Side*Offset*(Depth*.5+90.);
            B(SX,SY,125,46,Depth,250,Face<0?Clay:Tin);
            Trim(SX,SY,252,56,Depth,8,Iron);
            B(SX,Street+Side*Offset*105,139,68,44,278,Iron);
            for (int J=0;J<4;++J)
                Trim(SX,Street+Side*Offset*105,35+56*J,70,46,20,Amber);
            Trim(SX,Street+Side*Offset*105,287,36,36,18,Lockdown?Red:Lamp);
        }
        for (double Lane : {-1.,1.})
            Paint(X,Y0+Side*Lane*253,280,10,Amber);
    }
    // Service garages with a covered west approach into the side entrances.
    const double Row=Street+Side*2500;
    B(-2370,Row,218,600,2800,436,Deep);
    B(-970,Row,435,2880,2800,26,Tin);
    for(int I=-1; I<=1; ++I)
    {
        const double Door=Row+I*925;
        Trim(-2060,Door,170,28,774,342,Glass);
        for(int J=0; J<9; ++J) Trim(-2040,Door,18+J*36,12,774,8,Iron);
        Map.Sign({-2030,Door,348},0,*FString::Printf(TEXT("BAY   %d"),I+1),63,Amber);
        B(350,Door+397,213,58,58,426,Iron);
        Trim(350,Door+397,74,64,64,148,Amber);
        Pallet(-1580,Door,206,Paper);
        if (I) Pallet(-280,Door,135,Wood);
        Trim(-900,Door,409,349,62,18,Lamp);
    }
    Map.Light({-800,Row,341},8200,1640,Lockdown?Red:Lamp);
}

// Each building has three ways in: street entrance, side passage and rear
// service exit. The long patrol aisle connects all three, with the desk in
// a recessed room. Mirror customs around its frontage to face the street.
auto Office=[&](double L,double R,double Front,double Back,double Aisle,
    double Door,double Desk,double WorkY,double Top,uint32 Color,const TCHAR* Title)
{
    const double Side=Front>0?1:-1;
    const double Width=R-L,Depth=FMath::Abs(Back-Front);
    const double CX=(L+R)*.5,CY=(Front+Back)*.5;
    const double RearDoor=R-1230;
    auto Portal=[&](double X,double Y)
    {
        B((L+X-170)*.5,Y,225,X-170-L,24,450,Color);
        B((R+X+170)*.5,Y,225,R-X-170,24,450,Color);
        B(X,Y,366,340,24,168,Iron);
        for(double S : {-1.,1.}) Trim(X+S*180,Y,140,22,38,280,Amber);
    };
    Portal(Door,Front);
    Portal(RearDoor,Back);
    for(double X : {L,R})
    {
        const double MidA=Front+(Aisle-Front)*.5-Side*76;
        const double MidB=Back+(Aisle-Back)*.5+Side*76;
        B(X,MidA,225,24,FMath::Abs(Aisle-Front)-152,450,Color);
        B(X,MidB,225,24,FMath::Abs(Aisle-Back)-152,450,Color);
        B(X,Aisle,365,24,304,170,Iron);
        Trim(X,Aisle,315,32,305,25,Amber);
    }
    B(CX,CY,460,Width+42,Depth+42,22,Tin);
    Trim(CX,Front-Side*36,366,Width+32,72,155,Deep);
    Map.Sign({CX,Front-Side*80,365},-90*Side,Title,87,Chalk);
    Map.Sign({RearDoor,Back+Side*18,366},90*Side,TEXT("SERVICE"),43,Amber);
    for(double X=L+1020; X<R-246; X+=530)
    {
        Trim(X,Front,189,416,27,159,Glass);
        Trim(X,Front,189,11,29,160,Iron);
        Trim(X,Front,109,424,42,11,Chalk);
    }
    // A high partition screens the objective from the entrance and leaves a
    // second passage around reception. No clutter in the main cross aisle.
    B(CX,Front+Side*915,182,65,1070,364,Deep);
    B(R-550,Front+Side*1090,55,775,102,110,Wood);
    Trim(R-550,Front+Side*1090,111,795,117,6,Paper);
    for(double X : {R-380,R-760})
    {
        Trim(X,Front+Side*1090,147,10,9,72,Tin);
        Trim(X,Front+Side*1090,168,84,13,51,Iron);
        Trim(X,Front+Side*1090-Side*8,168,78,4,45,Teal);
    }
    B(Desk,WorkY,Top*.5,106,380,Top,Wood);
    Trim(Desk,WorkY,Top-4,112,390,8,Paper);
    Trim(R-15,WorkY,175,9,720,200,Deep);
    Map.Sign({R-26,WorkY,183},180,TEXT("RESTRICTED"),60,Amber);
    B(L+504,WorkY,133,592,88,266,Tin);
    for(int I=0; I<6; ++I)
    {
        Trim(L+255+I*100,WorkY-Side*46,126,87,6,224,Teal);
        Trim(L+255+I*100,WorkY-Side*51,179,47,5,16,Chalk);
    }
    for(double X : {Door,Desk-192})
    {
        for (double Y : {Front+Side*590,Aisle,WorkY})
            Trim(X,Y,435,265,55,15,Lamp);
        Map.Light({X,Aisle,355},5900,1300,Lockdown?0xF89382:Lamp);
    }
    Paint(CX,Aisle,Width-30,8,Chalk);
};
Office(1700,4800,4400,7300,6050,2300,4300,6650,116,Wall,TEXT("05    /    ADMINISTRATION"));
Office(6000,8500,4200,7100,5850,6600,8000,6450,121,Deep,TEXT("06    /    RELAY"));
Office(1500,5100,-5200,-8100,-6850,2100,4600,-7450,121,Clay,TEXT("07    /    CUSTOMS"));

// Admin boardroom, relay battery banks and bonded inspection scales.
B(4040,4950,42,772,201,84,Band);
for(int I=0;I<4;++I)
{
    const double X=3760+I*186;
    for (double S : {-1.,1.})
    {
        Trim(X,4950+S*154,27,65,65,54,Tin);
        Trim(X,4950+S*184,76,68,11,67,Deep);
    }
    B(7590+I*204,4670,160,188,295,320,Iron);
    for(int J=0;J<6;++J)
    {
        Trim(7590+I*204,4820,41+J*46,171,13,32,Glass);
        Trim(7650+I*204,4831,41+J*46,10,5,10,Lockdown?Red:Lamp);
    }
    Pallet(3590+I*380,-5630,120+I*36,I%2?Wood:Teal);
}
B(4330,-5930,31,1060,222,62,Tin);
Trim(4330,-5930,63,1050,216,5,Amber);

// 50 x 37 m vehicle depot. Reserve the X=8700 convoy lane and
// Y=-6400 cross aisle, with cover built around the loading apron.
B(8500,-6250,620,5040,3740,28,Iron);
B(7140,-4400,300,2280,26,600,Clay);
B(10060,-4400,300,1880,26,600,Clay);
B(8700,-4400,524,840,26,152,Deep);
Map.Sign({8700,-4380,523},90,TEXT("08    /    MOTOR POOL"),69,Chalk);
for (double X : {6000.,11000.})
{
    B(X,-5220,300,26,1640,600,Tin);
    B(X,-7430,300,26,1340,600,Tin);
    B(X,-6400,517,26,720,166,Deep);
    Trim(X,-6400,452,38,740,29,Amber);
}
B(7840,-8100,300,3680,26,600,Clay);
B(10640,-8100,300,720,26,600,Clay);
B(9980,-8100,520,600,26,160,Deep);
for(double X : {6600.,7750.,9780.})
{
    Trim(X,-5880,573,35,3400,67,Tin);
    for(double Y : {-5180.,-7260.}) Trim(X,Y,537,370,61,12,Lamp);
    Map.Light({X,-6210,463},7200,1410,Lockdown?Red:0xD9E7FF);
}
for(double X : {8400.,9000.}) Paint(X,-5250,10,2350,Amber);
for(double Y : {-6660.,-6140.}) Paint(8590,Y,4650,9,Chalk);
auto Truck=[&](double X,double Y,uint32 Color)
{
    B(X,Y,83,746,248,60,Iron);
    B(X-294,Y,183,161,238,179,Color);
    B(X+105,Y,214,531,246,212,Chalk);
    for(double S : {-1.,1.})
    {
        Trim(X-297,Y+S*122,219,123,11,75,Glass);
        Trim(X+105,Y+S*124,172,531,4,46,Color);
        for(double Axle : {-297.,196.,284.})
        {
            B(X+Axle,Y+S*108,46,92,44,92,Rubber);
            Trim(X+Axle,Y+S*131,46,46,6,46,Tin);
        }
    }
    Trim(X-375,Y,219,5,223,71,Glass);
    Trim(X+371,Y,217,5,225,187,Tin);
    for(int J=0;J<8;++J) Trim(X+376,Y,136+J*23,6,219,6,Iron);
};
Truck(6810,-5150,Clay);
Truck(7570,-7340,Teal);
Truck(10010,-5180,Red);
Truck(12010,-6850,Deep);
Truck(11640,4110,Teal);
B(9960,-7080,59,800,184,118,Wood);
Trim(9960,-7080,119,822,203,7,Amber);
for(double X : {9690.,9880.,10070.}) Pallet(X,-7330,163,Paper);
Map.Sign({10470,-4420,279},-90,TEXT("SECURE   /   08"),70,Iron);

// A second way round both districts, screened from the through roads.
for(double X : {920.,3600.,7140.,11160.})
{
    Container(X,-8630,0,Deep);
    Container(X,7840,0,Clay);
}
for(double X : {9840.,11540.})
{
    B(X,6100,303,1040,1450,606,Deep);
    for(int J=-3; J<=3; ++J) Trim(X+J*143,6100,306,27,1466,599,Tin);
    Trim(X,6100,615,1090,1500,33,Amber);
    Trim(X,6100,997,282,318,753,Iron);
    for(double Z : {1040.,1230.}) Trim(X,6100,Z,286,322,83,Clay);
    Map.Sign({X,5350,362},-90,TEXT("FUEL"),125,Chalk);
}
for(double Y : {-4220.,-5570.,3140.,4880.})
{
    Pallet(12240,Y,216,Wood);
    Pallet(12090,Y,111,Teal);
}
