// Included after FDockBuilder. World centimetres. The worktops and rear bumper
// are approached from the central aisle. Only the large volumes block players.
namespace DockGarage
{
inline const FVector Armory(250,510,130);
inline const FVector Supplies(-285,-510,130);
inline const FVector Plan(-235,225,100);
inline const FVector Deploy(80,-210,110);

inline void Build(FDockBuilder& Map)
{
    constexpr uint32 Ink=0x20272A, Steel=0x455359, Zinc=0x899696, Cream=0xE6DCCD,
        Ochre=0xE2A543, Pine=0x976443, Khaki=0x626949, Brick=0x83483B, Signal=0xD9412E,
        Teal=0x235050, Light=0xFFF5D0, Screen=0x6DDEDF, Night=0x13252E;
    auto Solid=[&](double X,double Y,double Z,double W,double D,double H,uint32 Color)
    {
        Map.Box({X,Y,Z},{W,D,H},Color);
    };
    auto Trim=[&](double X,double Y,double Z,double W,double D,double H,uint32 Color,double Angle=0.)
    {
        Map.Box({X,Y,Z},{W,D,H},Color,Angle,false);
    };

    // 16 x 12 m motor pool, depressed service apron beyond the roller gate.
    Solid(0,0,-15,1620,1220,30,0x595A57);
    Solid(-810,0,240,20,1200,480,Steel);
    Solid(0,0,490,1640,1240,20,Ink);
    for (double X=-800;X<=800;X+=200) Trim(X,0,.08,1,1200,.15,Steel);
    for (double Y=-600;Y<=600;Y+=200) Trim(0,Y,.08,1600,1,.15,Steel);
    for (double Side : {-1.,1.})
    {
        Solid(0,610*Side,240,1600,20,480,Brick);
        Trim(0,599*Side,65,1600,3,130,Teal);
        Trim(0,597*Side,130,1600,3,4,Cream);
        for (int32 Row=0;Row<23;++Row)
        {
            Trim(0,599.6*Side,140+14*Row,1600,1,1,Steel);
            for (double X=-788+19*(Row%2);X<800;X+=38)
                Trim(X,599.6*Side,147+14*Row,1,1,13,Steel);
        }
        for (double X : {-770.,-440.,-90.,500.,770.})
        {
            Solid(X,589*Side,235,22,22,470,Ink);
            Trim(X,578*Side,225,32,4,450,Steel);
            Trim(X,575*Side,50,32,3,100,Ochre);
            Trim(X,575*Side,83,33,4,10,Ink);
        }
        for (double Z : {338.,350.,362.}) Trim(0,567*Side,Z,1600,7,7,Steel);
        Trim(0,442*Side,454,1580,32,14,Steel);
        Trim(350,-210+Side*158,.3,885,6,.3,Ochre);
    }
    for (double X : {-770.,-440.,-90.,500.,770.})
    {
        Trim(X,0,446,12,1190,66,Steel);
        Trim(X,0,414,32,1190,5,Ink);
        for (double Y : {-316.,316.})
        {
            Trim(X,Y,408,34,185,8,Ink);
            for (double N : {-8.,8.}) Trim(X+N,Y,402,5,171,5,Light);
        }
    }
    Map.Light({-445,-154,350},SceneFinish::Active()?2200:3400,630,0xFFE1B7);
    Map.Light({425,60,350},4200,640,0xC4DBFF);
    for (double X=-76;X<800;X+=46) Trim(X,65,.3,24,4,.3,Cream);
    // Open skyline through a barred security gate. No invisible perimeter wall.
    Solid(811,385,240,22,430,480,Steel);
    Solid(811,-545,240,22,110,480,Steel);
    Solid(811,-160,408,22,660,144,Ink);
    for (double Z=341;Z<480;Z+=12) Trim(797,-160,Z,6,660,10,Steel);
    for (double Y=-490;Y<=170;Y+=22) Solid(805,Y,168,10,5,336,Ink);
    for (double Z : {12.,122.,324.}) Trim(799,-160,Z,8,666,10,Ink);
    Trim(2000,0,-14,2400,5500,24,Steel);
    for (int32 I=0;I<16;++I)
    {
        const double Y=-2550+340*I, H=390+93*((I*7)%9);
        Trim(2920,Y,H/2,350,334,H,Night);
        Trim(2920,Y,H+36,90,120,72,Ink);
        for (double Z=230;Z<H-35;Z+=96)
            for (int32 K=0;K<5;++K)
                if ((K+I+int32(Z/96))%3) Trim(2744,Y-120+60*K,Z,3,34,46,(I+K)%2 ? Ochre : Zinc);
    }
    Map.Light({757,-160,215},2450,610,0x89BFFF);
    Map.Sign({797,385,218},180,TEXT("04"),140,Cream);
    Map.Sign({797,385,121},180,TEXT("MOTOR POOL"),24,Ochre);
    Map.Sign({-796,10,220},0,TEXT("SOUTH FREIGHT"),44,Cream);
    Map.Sign({-796,10,175},0,TEXT("AUTHORIZED PERSONNEL ONLY"),12,Ochre);

    // Stackable transit cases with latch plates, bands and serial labels.
    auto Case=[&](double X,double Y,double Base,uint32 Color)
    {
        Trim(X,Y,Base+13,56,38,26,Color);
        Trim(X,Y,Base+23,57,39,2,Ink);
        for (double Offset : {-18.,18.})
        {
            Trim(X+Offset,Y,Base+13,4,39,27,Steel);
            Trim(X+Offset,Y,Base+20,6,40,6,Zinc);
        }
        Trim(X,Y,Base+15,15,38.6,7,Cream);
    };
    for (double X : {-609.,637.})
        for (double Y : {-552.,552.})
        {
            Solid(X,Y,15,220,76,30,Ink);
            for (double A : {-108.,108.})
                for (double B : {-34.,34.}) Solid(X+A,Y+B,141,6,6,282,Steel);
            for (int32 ShelfIndex=0;ShelfIndex<5;++ShelfIndex)
            {
                const double Z=32+57*ShelfIndex;
                Solid(X,Y,Z,220,78,5,Steel);
                Trim(X,Y,Z,218,79,2,Ochre);
                for (int32 Slot=-1;Slot<=1;++Slot)
                {
                    const int32 Kind=(Slot+ShelfIndex+int32(X>0)+int32(Y>0))%3;
                    if (Kind==0) Case(X+Slot*64,Y,Z+3,Khaki);
                    else if (Kind==1)
                    {
                        Trim(X+Slot*64,Y,Z+24,52,51,43,Pine);
                        Trim(X+Slot*64,Y,Z+24,8,52,44,0xD3AC78);
                    }
                }
            }
        }

    // Lit pegboard. Use the same separate magazine and slide assets as WeaponView.
    Solid(250,553,46,360,86,92,Teal);
    Solid(250,552,94,366,90,6,Pine);
    Trim(250,589,182,360,12,159,Ink);
    Trim(250,581,182,348,6,150,0x879185);
    for (double Z=113;Z<254;Z+=9)
        for (double X=83;X<421;X+=9) Trim(X,578,Z,1.7,1,1.7,Steel);
    auto Display=[&](const TCHAR* Model,const TCHAR* Suffix,double X,double Z)
    {
        const FString Name=FString(TEXT("SM_"))+Model+Suffix;
        const FString Path=TEXT("/Game/RangeWeapons/")+Name+TEXT(".")+Name;
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if (!Mesh) return;
        auto* Part=NewObject<UStaticMeshComponent>(Map.Owner);
        Part->SetStaticMesh(Mesh);
        Part->SetWorldLocation(FVector(X,569,Z));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        for (int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
        {
            const FString Slot=Mesh->GetStaticMaterials()[I].MaterialSlotName.ToString();
            const uint32 Tone=Slot.Contains(TEXT("Walnut")) ? Pine : Slot.Contains(TEXT("Earth")) ? Khaki :
                Slot.Contains(TEXT("Steel")) || Slot.Contains(TEXT("Slide")) ? Zinc : Ink;
            auto* Tint=SceneFinish::Weapon(Map.Finish,Part,Slot,FLinearColor::FromSRGBColor(Paint(Tone)));
            Part->SetMaterial(I,Tint);
        }
        Part->RegisterComponent();
    };
    for (const TCHAR* Suffix : {TEXT("Body"),TEXT("Mag")})
    {
        Display(TEXT("Carbine"),Suffix,158,219);
        Display(TEXT("Rifle"),Suffix,158,161);
        Display(TEXT("Pistol"),Suffix,332,188);
    }
    Display(TEXT("Pistol"),TEXT("SlideSight"),332,188);
    Case(381,551,97,Khaki);
    Trim(210,539,97.7,122,49,1,Ink);
    for (double X : {116.,136.,156.})
    {
        Trim(X,559,101,17,12,8,Ochre);
        Trim(X,559,101,7,13,8.3,Cream);
    }
    for (int32 N=0;N<8;++N)
    {
        const double X=90+45*N;
        Trim(X,509,46,43,3,85,N<3 ? Signal : Steel);
        for (double Z : {25.,52.,79.}) Trim(X,506,Z,23,4,3,Zinc);
    }
    // Supply locker and purchasing terminal opposite the gun bench.
    const double Counter=Supplies.X;
    Solid(Counter,-554,47,314,88,94,Ink);
    Solid(Counter,-552,96,322,94,5,Zinc);
    Solid(Counter,-582,175,310,36,148,Teal);
    for (int32 Column=0;Column<5;++Column)
        for (int32 Row=0;Row<3;++Row)
        {
            const double X=Counter-120+Column*60,Z=126+Row*48;
            Trim(X,-563,Z,57,5,45,Column==4 ? Brick : Steel);
            Trim(X,-560,Z+10,17,2,5,Cream);
            Trim(X,-560,Z-4,23,3,3,Ink);
        }
    Trim(Counter,-536,124,9,7,52,Ink);
    Trim(Counter,-534,142,64,8,42,Ink);
    Trim(Counter,-529,142,59,3,37,Night);
    Map.Sign({Counter,-527,149},90,TEXT("SUPPLY"),8,Screen);
    for (int32 I=0;I<3;++I) Trim(Counter-5-I*3,-527,140-I*4,42-I*6,1,1.6,Screen);
    Trim(Counter,-516,100,43,15,3,Ink);
    Case(Counter+111,-537,99,Khaki);
    Trim(Counter-106,-539,119,52,32,40,Signal);
    Trim(Counter-106,-522,119,23,2,7,Cream);
    Trim(Counter-106,-522,119,7,2,23,Cream);
    for (double Side : {-1.,1.})
    {
        const double X=Side>0 ? Armory.X : Supplies.X;
        Trim(X,576*Side,286,311,12,44,Ink);
        Map.Sign({X,568*Side,286},-90*Side,Side>0 ? TEXT("01   ARMORY") : TEXT("02   SUPPLIES"),27,Light);
        Trim(X,551*Side,262,344,80,6,Steel);
        Trim(X,516*Side,258,328,5,4,Light);
        Map.Light({X,501*Side,220},SceneFinish::Active()?330:830,348,0xFFCA84);
    }

    // Walk-around plan table. Keep the top clear below standing sightlines.
    for (double X : {-295.,-175.})
        for (double Y : {182.,268.}) Solid(X,Y,46,9,9,92,Ink);
    Solid(-235,225,30,130,96,5,Steel);
    Solid(-235,225,94,140,106,8,Pine);
    Trim(-235,225,98.4,131,99,1,Ink);
    Trim(-235,225,99,114,80,.4,Cream);
    for (int32 I=0;I<5;++I)
        for (int32 J=0;J<4;++J)
        {
            const double X=-278+21*I,Y=197+18*J;
            Trim(X,Y,99.4,15,13,.4,(I+J)%3 ? Zinc : Steel);
            Trim(X+1,Y,99.7,9,9,.3,Teal);
        }
    Trim(-246,224,100,78,1,.4,Signal);
    Trim(-208,235,100,1,23,.4,Signal);
    for (double X : {-284.,-208.})
    {
        Trim(X,224,101.5,1,1,3,Ink);
        Trim(X,224,103,2,2,2,Signal);
    }
    Trim(-235,225,336,2,2,287,Ink);
    Trim(-235,225,198,21,78,11,Steel);
    Trim(-235,225,192,17,73,3,Light);
    Map.Light({-235,225,175},360,262,0xFFE3AA);
    Map.Sign({-306,225,94},180,TEXT("03   PLANNING"),6,Light);
    // A hanging placard stays legible from the crew starts, above the lamp.
    Trim(-235,225,241,4,166,38,Ink);
    Trim(-238,225,224,2,166,3,Ochre);
    Map.Sign({-239,225,243},180,TEXT("03   PLANNING"),18,Light);

    // White panel van. The doors are folded against the flanks to keep a clear
    // route between the bumper and the supply counter for a four-player crew.
    Solid(376,-210,48,542,198,32,Ink);
    Solid(376,-210,65,542,202,7,Steel);
    Solid(103,-210,39,23,206,17,Ink);
    Solid(299,-210,235,404,205,11,Cream);
    Solid(510,-210,148,28,200,166,Ink);
    Solid(551,-210,227,88,202,12,Cream);
    Solid(586,-210,176,9,194,92,Night);
    Solid(586,-210,101,130,198,74,Cream);
    for (double Side : {-1.,1.})
    {
        const double Y=-210+99*Side;
        Solid(304,Y,147,402,9,170,Cream);
        Solid(551,Y,181,93,7,81,Night);
        Trim(371,Y+5*Side,148,506,4,8,Teal);
        Trim(380,Y+5*Side,72,519,5,11,Ink);
        Trim(109,Y,150,15,13,159,Steel);
        Trim(99,Y,124,7,12,41,Signal);
        Trim(98,Y,132,8,12,9,Ochre);
        Trim(164,Y+9*Side,147,106,8,159,Cream);
        Trim(164,Y+14*Side,184,94,4,70,Night);
        Trim(186,Y+14*Side,131,18,5,5,Ink);
        Trim(548,Y+5*Side,135,22,5,6,Ink);
        Trim(582,Y+14*Side,169,14,26,21,Ink);
        Trim(303,Y-9*Side,166,386,5,7,Steel);
        Trim(302,Y-12*Side,214,340,6,4,Light);
        for (double X : {212.,567.})
        {
            // Layered tire and hub.
            if (auto* Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
            {
                auto Wheel=[&](double Offset,double Diameter,double Depth,uint32 RGB)
                {
                    auto* Part=NewObject<UStaticMeshComponent>(Map.Owner);
                    Part->SetStaticMesh(Drum);
                    Part->SetWorldTransform(FTransform(FRotator(0,0,90),FVector(X,Y+Side*Offset,36),
                        FVector(Diameter,Diameter,Depth)/100.));
                    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Part->SetCanEverAffectNavigation(false);
                    auto* Tint=UMaterialInstanceDynamic::Create(Map.Finish,Part);
                    Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Paint(RGB)));
                    SceneFinish::Coat(*Tint,SurfaceFor(RGB));
                    Part->SetMaterial(0,Tint);
                    Part->RegisterComponent();
                };
                Wheel(0,72,26,Ink);
                Wheel(13,44,4,Zinc);
                Wheel(16,23,3,Steel);
            }
        }
    }
    for (double X : {164.,226.,288.,350.,412.})
    {
        Case(X,-276,69,Khaki);
        Case(X,-276,96,Steel);
        Case(X,-144,69,Teal);
    }
    Trim(482,-210,165,14,143,53,Teal);
    Map.Sign({473,-210,165},180,TEXT("READY UP"),18,Light);
    Map.Sign({95,-210,235},180,TEXT("04   DEPLOY"),9,Ink);
    Map.Light({166,-210,190},SceneFinish::Active()?235:340,297,0xFFD29E);
    Map.Light({61,-210,125},SceneFinish::Active()?110:155,205,0xFF9D6A);
    Map.FinishScene(true);
    // A newly connected client can spend its first frames on a dark loading
    // view. Briefly accelerate eye adaptation as the illuminated room appears.
    // Keep the settled lighting and all mission cameras unchanged.
    if (Map.Owner->GetNetMode()!=NM_DedicatedServer &&
        !FParse::Param(FCommandLine::Get(),TEXT("StockGarageLighting")))
    {
        auto* Entry=NewObject<UPostProcessComponent>(Map.Owner);
        Entry->bUnbound=true;
        Entry->Settings.bOverride_AutoExposureSpeedUp=true;
        Entry->Settings.AutoExposureSpeedUp=16.f;
        Entry->RegisterComponent();
        FTimerHandle Restore;
        Map.Owner->GetWorldTimerManager().SetTimer(Restore,FTimerDelegate::CreateWeakLambda(Entry,
            [Entry](){ Entry->DestroyComponent(); }),1.5f,false);
    }
}
}
