// The outer laboratory exists only after a shared fracture. All distances are
// centimetres. The original alley, warehouse and simulation stay at 1:1.
namespace Dollhouse
{
inline void Build(FDockBuilder& Map)
{
    enum EForm : uint32 { Block, Drum, Oval, Pane };
    UStaticMesh* Meshes[]={Map.Cube,
        LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
        LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")),
        LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"))};
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
    auto* Window=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
    auto* WhiteTex=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
    constexpr uint32 Night=0x142432,Metal=0x455D6E,Porcelain=0xC8E4DD,Blue=0x2F64A1,
        Cyan=0x97F5FF,Hot=0xFF5127,Amber=0xE09935,Black=0x08121D,Sea=0x3F898B;
    bool Observer=false;
    auto Part=[&](EForm Form,FVector P,FVector Size,uint32 Hue,FQuat Orientation=FQuat::Identity)
    {
        if (!Meshes[Form] || (Form==Pane && !Window)) return;
        // The engine's translucent widget and emissive materials do not support
        // instanced meshes. Keep the panes and diffusers on ordinary mesh components.
        const bool Lit=(Hue==Cyan || Hue==Hot) && Glow && !Observer && Form==Drum;
        const FLinearColor RGB=FLinearColor::FromSRGBColor(Paint(Hue));
        if (Form==Pane || Lit)
        {
            auto* Surface=NewObject<UStaticMeshComponent>(Map.Owner);
            Surface->SetStaticMesh(Meshes[Form]);
            Surface->SetWorldTransform(FTransform(Orientation,P,Size/100.));
            Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Surface->SetCanEverAffectNavigation(false);
            Surface->SetCastShadow(false);
            auto* Mat=UMaterialInstanceDynamic::Create(Form==Pane?Window:Glow,Surface);
            if (Form==Pane)
            {
                Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),RGB.CopyWithNewOpacity(Hue==Sea?.052f:.19f));
                Mat->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
                if (WhiteTex) Mat->SetTextureParameterValue(TEXT("SlateUI"),WhiteTex);
            }
            else
            {
                Mat->SetVectorParameterValue(TEXT("Color"),RGB*3.f);
                if (WhiteTex) Mat->SetTextureParameterValue(TEXT("Texture"),WhiteTex);
            }
            Surface->SetMaterial(0,Mat);
            Surface->RegisterComponent();
            return;
        }
        const uint32 Key=Hue|((2u+uint32(Form))<<24)|(Observer?0x10000000u:0);
        auto*& Group=Map.Groups.FindOrAdd(Key);
        if (!Group)
        {
            Group=NewObject<UInstancedStaticMeshComponent>(Map.Owner,
                FName(*FString::Printf(TEXT("PB_Doll_%08x"),Key)));
            Group->SetMobility(Observer?EComponentMobility::Movable:EComponentMobility::Static);
            Group->SetStaticMesh(Meshes[Form]);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetGenerateOverlapEvents(false);
            Group->SetCanEverAffectNavigation(false);
            Group->SetCastShadow(false);
            if (Observer) Group->ComponentTags.Add(TEXT("DollObserver"));
            auto* Mat=UMaterialInstanceDynamic::Create(Map.Finish,Group);
            Mat->SetVectorParameterValue(TEXT("Color"),Hue==Cyan?RGB*1.6f:RGB);
            Group->SetMaterial(0,Mat);
        }
        Group->AddInstance(FTransform(Orientation,P,Size/100.),false);
    };
    auto Beam=[&](FVector A,FVector B,double Diameter,uint32 Hue)
    {
        Part(Drum,(A+B)*.5,{Diameter,Diameter,(A-B).Size()},Hue,
            FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));
    };

    // Ceiling cassette grid, ducting and banks of fluorescent diffusers.
    Part(Block,{4000,0,28500},{72000,68000,500},Night);
    for (int I=-4;I<=4;++I)
    {
        const double X=4000+I*7400;
        Part(Block,{X,0,27600},{350,68000,800},Metal);
        for (double Y : {-21800.,-8500.,4800.,18100.})
        {
            Part(Block,{X+3450,Y,27900},{3340,10300,550},Metal);
            for (double D : {-990.,0.,990.})
                Part(Block,{X+3450+D,Y,27580},{680,9700,135},Cyan);
        }
    }
    // A suspended, three-tube examination head. Keep the centre of the
    // observer's sightline clear from the protected alley.
    for (double X : {-2150.,5300.})
        Beam({X,-5850,27000},{X,-5850,10600},110,Metal);
    Part(Block,{1575,-5850,10450},{10400,2670,550},Metal);
    Part(Block,{1575,-5850,10100},{10100,2460,180},Night);
    for (double Y : {-6660.,-5850.,-5040.})
        Beam({-3260,Y,9930},{6410,Y,9930},325,Cyan);
    for (double X : {-3240.,6400.})
        Part(Block,{X,-5850,9900},{310,2500,440},Porcelain);

    // Framed acrylic, paired edge glints, height graduations and reflected
    // light streaks. The external bench props are behind all four panes.
    for (int Face=0;Face<4; ++Face)
    {
        const FQuat Spin=FRotator(0,Face*90.,0).Quaternion();
        const FVector Origin(4000,-400,0);
        auto At=[&](double X,double Y,double Z){ return Origin+Spin.RotateVector({X,Y,Z}); };
        auto Rail=[&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Hue)
        {
            Part(Block,At(X,Y,Z),{DX,DY,DZ},Hue,Spin);
        };
        Rail(31600,0,13100,600,65600,31000,Metal);
        for (int J=-5;J<=5;++J)
        {
            Rail(31100,J*5630,12800,440,360,29000,Night);
            Rail(30750,J*5630,11100,280,84,12600,Cyan);
        }
        Rail(20100,0,650,16500,22400,500,Night);
        if (Face!=0) Rail(20100,0,8800,12800,21200,300,Metal);
        auto Glint=[&](double X,double Y,double Z,double Width,double Height,double Roll,uint32 Hue)
        {
            Part(Pane,At(X,Y,Z),{Height,Width,1},Hue,Spin*FRotator(0,0,Roll).Quaternion()*FRotator(90,0,0).Quaternion());
        };
        Glint(10800,0,9750,21600,19700,0,Sea);
        Rail(10800,0,650,320,21600,390,Night);
        Rail(10800,0,895,180,21600,42,Cyan);
        Rail(10800,0,19600,460,22100,760,Night);
        Rail(10800,0,19150,380,21500,94,Porcelain);
        for (double S : {-1.,1.})
        {
            Rail(10800,S*10620,9600,480,410,19400,Night);
            Rail(10530,S*10460,9600,95,68,19200,Porcelain);
            Rail(10760,S*9950,9700,34,26,18800,Cyan);
            for (int I=0;I<37;++I)
                Rail(10755,S*9420,1120+I*480,20,I%5?310:730,39,Porcelain);
            Glint(10755,S*7240,10100,135,9400,-22,Cyan);
            Glint(10755,S*7240+340,10100,310,9400,-22,Porcelain);
        }
        if (Face==0) continue;
        // Amber and blue reagent bottles with crimped caps and level bands.
        for (int I=-2;I<=2;++I)
        {
            const double Y=I*3720, H=I%2?4850.:6320.;
            auto Jar=[&](double Z,double D,double Height,uint32 Hue)
            {
                Part(Drum,At(14500,Y,Z),{D,D,Height},Hue);
            };
            Jar(900+H*.5,2920,H,I%2?Sea:Amber);
            Jar(900+H,2420,510,I%2?Sea:Amber);
            Jar(1490+H,1970,805,Night);
            Jar(1730+H,2120,390,I%2?Blue:Hot);
            Jar(850+H*.5,2960,1950,Porcelain);
            Jar(430+H*.5,2980,185,Black);
            Rail(13008,Y,1080+H*.5,85,920,352,Night);
            Rail(13008,Y,1200+H*.5,100,640,48,Cyan);
        }
    }

    // A masked technician leans over the far edge. Work in head space so
    // pupils, visor, pleats and cap follow the same downward gaze.
    Observer=true;
    const FVector Head(21900,1500,19400);
    const FQuat Gaze=FRotator(-40,180,-7).Quaternion();
    auto FacePart=[&](FVector Offset,FVector Size,uint32 Hue,double Tilt=0)
    {
        Part(Oval,Head+Gaze.RotateVector(Offset),Size,Hue,
            Gaze*FRotator(0,0,Tilt).Quaternion());
    };
    constexpr uint32 Skin=0xAF765A,Shadow=0x5D3931;
    Part(Oval,{29400,1500,3700},{14300,35200,15600},Porcelain);
    Part(Oval,{26700,1500,10300},{11200,15100,12200},Metal);
    FacePart({0,0,0},{9180,10920,13300},Skin);
    FacePart({-450,0,3980},{9480,11800,7040},Night);
    FacePart({-1380,0,4370},{8760,12400,6890},Sea);
    FacePart({2800,0,3430},{3190,10100,1670},Metal);
    FacePart({3960,0,860},{2050,10500,4190},Night);
    FacePart({4560,0,910},{1200,9920,3560},Porcelain);
    for (double S : {-1.,1.})
    {
        FacePart({4670,2210*S,880},{1250,4980,3170},Black,S*6);
        FacePart({4920,2210*S,840},{970,4340,2570},Shadow,S*6);
        FacePart({5230,2100*S,870},{550,2910,1200},Porcelain,S*9);
        FacePart({5480,1920*S,810},{440,1170,1160},Sea);
        FacePart({5640,1920*S,810},{305,850,880},Black);
        FacePart({5770,1920*S-165,1020},{112,300,160},Cyan);
        FacePart({5560,2100*S,1520},{290,3550,540},Black,S*14);
        FacePart({5430,3450*S,1610},{108,1100,102},Cyan,-24);
        FacePart({5460,3450*S,1430},{108,940,56},Cyan,-24);
        FacePart({1270,S*5130,-510},{3800,710,665},Porcelain);
    }
    FacePart({3580,0,-2580},{3820,9730,6570},Sea);
    FacePart({4660,0,-580},{2060,7220,1240},Porcelain);
    for (int I=0;I<4;++I)
        FacePart({5320-I*48.,0,-1290-I*760.},{370,5690-I*220.,328},Metal);
    // A blue nitrile glove grips the outer corner of the observation wall.
    Part(Oval,{18100,-9300,6900},{6400,7000,8000},Blue);
    for (int I=0;I<4;++I)
    {
        const double Y=-11400+I*1510, Top=12600-490*FMath::Abs(I-2);
        Beam({17800,Y,7420},{15780,Y,Top},1540,Blue);
        Part(Oval,{15780,Y,Top},{1590,1550,2210},Blue);
        Part(Oval,{15020,Y,Top},{135,930,1330},Metal);
    }
    Beam({18000,-8200,5970},{15900,-5170,8990},2150,Blue);
    Part(Oval,{15900,-5170,8990},{2180,2160,2300},Blue);
}
}
