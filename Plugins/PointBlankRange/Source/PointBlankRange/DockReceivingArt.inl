// NS-06. Contents are visual only. Original Fruit Co blocks remain the trace and navigation authority.
namespace ReceivingArt
{
using namespace Dock04;
static bool Active(const FDockBuilder& Map)
{
    return Map.Owner->IsNightShift() && Map.Owner->GetNetMode()!=NM_DedicatedServer &&
        !FParse::Param(FCommandLine::Get(),TEXT("StockWarehouse"));
}

static bool Piece(FDockBuilder& Map,const TCHAR* Stem,FVector Base,double Yaw=0,FVector Scale=FVector::OneVector)
{
    auto*& Group=Map.Fittings.FindOrAdd(FName(Stem));
    if (!Group)
    {
        const auto Path=FString::Printf(TEXT("/Game/PointBlank/Environment/NightShift/SM_PB_%s.SM_PB_%s"),Stem,Stem);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if (!Mesh) return false;
        Group=NewObject<UInstancedStaticMeshComponent>(Map.Owner);
        Group->SetMobility(EComponentMobility::Static);
        Group->SetStaticMesh(Mesh);
        SceneFinish::Art(*Group);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->SetGenerateOverlapEvents(false);
    }
    Group->AddInstance(FTransform(FRotator(0,Yaw,0),Base,Scale));
    return true;
}

#include "DockOverhead.inl"

static UMaterialInterface* FloorFinish()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("StockFloors"))) return nullptr;
    return SceneFinish::Material(TEXT("FruitFloorDetail"),
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PointBlank/Environment/NightShift/M_PB_FruitFloor.M_PB_FruitFloor")));
}

#include "DockShutterArt.inl"

static void Dress(FDockBuilder& M)
{
    if (!Active(M)) return;
    ShutterFrames(M);
    if (!FParse::Param(FCommandLine::Get(),TEXT("StockWorkshop")))
    {
        for (const auto& B:FruitCo::Blocks)
        {
            const TCHAR* Stem=NightShift::WorkshopPiece(B);
            if (!Stem || !Piece(M,Stem,{B.X,B.Y,0},B.W<B.D ? -90. : 0.)) continue;
            auto* Proxy=M.Groups.FindChecked(NightShift::WorkshopLayer|B.Color|0x1000000u);
            Proxy->SetVisibility(false);
            Proxy->SetCastShadow(false);
            UE_LOG(LogTemp,Display,TEXT("NS06 workshop %s"),Stem);
        }
    }
    auto Part=[&](FVector P,FVector S,uint32 C,double Yaw=0.){ M.Box(P,S,C,Yaw,false); };
    auto Panel=[&](double X,double Y,double Length,double Yaw)
    {
        int N=FMath::CeilToInt(Length/105.);
        double Span=Length/N;
        for (int I=0;I<N;++I)
            Piece(M,TEXT("WallLiner"),FVector(X,Y,0)+FRotator(0,Yaw,0).Vector()*((I+.5-N*.5)*Span),Yaw,{Span/100,1,1});
    };
    if (!M.bFruitPartitions)
    {
        for (double Y:{487.,513.})
        {
            Panel(-2417,Y,534,0);
            Panel(-1861,Y,298,0);
        }
        Panel(-2048,1187,674,0);
        Panel(-1713,695,960,90);
    }
    Panel(-2682,185,760,90);
    Panel(-2682,1045,250,90);
    const bool bPallets=!FParse::Param(FCommandLine::Get(),TEXT("StockPallets"));
    if (!FParse::Param(FCommandLine::Get(),TEXT("StockForklifts")))
    {
        int32 Trucks=0;
        for (const auto& B:FruitCo::Blocks)
            if (NightShift::IsLiftBody(B) && Piece(M,TEXT("DockForklift"),{B.X,B.Y,0},-90))
                ++Trucks;
        if (Trucks)
        {
            for (auto& Entry:M.Groups)
                if (Entry.Key&NightShift::ForkliftLayer)
                {
                    Entry.Value->SetVisibility(false);
                    Entry.Value->SetCastShadow(false);
                }
            UE_LOG(LogTemp,Display,TEXT("NS06 forklifts %d"),Trucks);
        }
    }
    int32 Skids=0, Bases=0;
    for (const auto& B:FruitCo::Blocks)
    {
        if (bPallets && NightShift::IsTimberPallet(B))
        {
            ++Bases;
            if (Piece(M,TEXT("TimberPallet"),{B.X,B.Y,B.Z-B.H*.5},0,{B.W/120.,B.D/100.,B.H/15.}))
                ++Skids;
        }
        if (B.Color==0xE8C23A && B.W==114 && B.D==94 && (B.H==165 || B.H==105))
            Piece(M,B.H==165?TEXT("FruitHigh"):TEXT("FruitLow"),{B.X,B.Y,15});
        if (B.Color==Teal && B.W==36 && B.D==36) Piece(M,TEXT("Boot"),{B.X,B.Y,0});
    }
    if (Skids && Skids==Bases)
    {
        auto* Solid=M.Groups.FindChecked(NightShift::PalletLayer|NightShift::PalletColor|0x1000000u);
        Solid->SetVisibility(false);
        Solid->SetCastShadow(false);
        UE_LOG(LogTemp,Display,TEXT("NS06 timber pallets %d"),Skids);
    }
    // Steel threshold, paired jambs and transom with an illuminated station number.
    for (double X:{-2156.,-2004.})
    {
        Part({X,500,115},{12,34,230},Iron);
        Part({X,500,49},{15,38,98},Amber);
        for (double Z:{19.,41.,63.}) Part({X,500,Z},{16,39,8},Rubber);
    }
    Part({-2080,500,238},{166,34,16},Iron);
    Part({-2080,479,285},{288,15,65},Rubber);
    Part({-2188,470,285},{64,5,62},Amber);
    M.Sign({-2188,466,285},-90,TEXT("S2"),29,Rubber);
    M.Sign({-2047,468,287},-90,TEXT("SECURITY"),30,Chalk);
    Part({-2080,466,321},{301,34,7},Iron);
    Part({-2080,461,316},{268,14,4},Lamp);
    for (double X:{-2630.,-2390.,-1723.})
    {
        Piece(M,TEXT("Stanchion"),{X,478,0},0,{1,1,.948});
        Part({X,481,370},{32,18,11},Tin);
    }
    Part({-2190,484,371},{1000,20,14},Iron);
    for (double Z:{342.,355.}) Part({-2190,474,Z},{998,6,6},Tin);
    if (M.bOverhead) Overhead(M);
    else
    {
        for (int I=0;I<3;++I)
        {
            Piece(M,TEXT("CableRun"),{-2470.+400*I,360,405});
            Piece(M,TEXT("CableRun"),{-2470.+400*I,-390,663});
        }
        for (double X:{-2560.,-2180.,-1800.})
            for (double Y:{360.,-390.}) Part({X,Y,Y>0?600.:733.},{4,4,Y>0?360.:105.},Iron);
    }
    // Receiving scale pedestal. The inset drawer face points into the loading aisle.
    Part({-1820,360,105},{165,85,5},Iron);
    Part({-1820,319,53},{158,4,100},Deep);
    Part({-1902,360,53},{5,80,100},Deep);
    for (double Z:{26.,51.,76.})
    {
        Part({-1905,360,Z},{4,70,22},Teal);
        Part({-1908,360,Z+4},{3,20,3},Tin);
    }
    Part({-1820,316,82},{160,4,7},Amber);
    M.Sign({-1820,313,51},-90,TEXT("04   /   SCALE"),16,Chalk);
    // Security desk, terminal, pass drawer, tagged lockout cabinet and document shelf.
    Piece(M,TEXT("Cabinet"),{-1800,652,2});
    Piece(M,TEXT("Cabinet"),{-1800,588,2});
    Part({-2260,890,110},{96,266,6},Iron);
    Part({-2306,890,54},{4,260,107},Deep);
    Part({-2309,890,94},{2,260,7},Amber);
    Part({-2309,890,7},{3,260,14},Rubber);
    for (int Y=765;Y<1025;Y+=50) Part({-2309.,double(Y),50},{3,4,73},Teal);
    for (double Y:{773.,1007.})
    {
        Part({-2310,Y,54},{4,5,103},Tin);
        for (double Z:{19.,27.,35.}) Part({-2311,Y+(Y<800?18:-18),Z},{2,22,3},Rubber);
    }
    Part({-2311,890,53},{3,152,36},Iron);
    M.Sign({-2314,890,53},180,TEXT("FRUIT CO.  /  04"),14,Chalk);
    Piece(M,TEXT("ShiftTerminal"),{-2256,801,113},87);
    Piece(M,TEXT("ShiftTerminal"),{-1825,357,107.5},0);
    for (int I=0;I<4;++I)
        Part({-2267.,978.,114.+2*I},{34,25,2},I==3?Chalk:Band,3*I);
    for (int I=0;I<6;++I) Part({-2072.+I*25,806,132},{22,33,2},I%2?Paper:Chalk,5);
    // Backplate stops below the interactive security label. Leave panel hit tests untouched.
    Part({-1716,960,148},{6,152,148},Iron);
    for (double Y:{884.,1036.}) Part({-1721,Y,147},{7,6,148},Amber);
    Part({-1720,960,222},{16,161,8},Tin);
    Part({-1723,960,217},{12,125,3},Lamp);
    for (double Y:{922.,934.}) Part({-1715,Y,299},{6,6,150},Tin);
    if (!M.bOverhead)
    {
        Part({-2200,855,372},{976,670,5},0x475A5B);
        for (int I=0;I<8;++I) Part({-2640.+125*I,855,364},{7,670,12},Iron);
    }
    // The new paint is part of the slab. Keep the original raised markings for comparison.
    for (int I=0;I<2;++I) Piece(M,TEXT("Drain"),{-2630,-300.+200*I,0},90);
    if (!FloorFinish())
    {
        // Paint and drainage indicate the truck lane, leaving the alarm beams exposed.
        for (double Y:{-374.,-26.})
        {
            Part({-2040,Y,.10},{1230,9,.19},0xD09436);
            for (int I=0;I<6;++I) Part({-2600.+210*I,Y+17,.11},{108,4,.2},0xE2CF9B);
        }
        for (double X:{-2140.,-2040.}) Piece(M,TEXT("Caution"),{X,449,.02});
        for (double Y:{565.,1150.}) Part({-2080,Y,.1},{600,5,.19},0xD09436);
        for (int I=0;I<6;++I) Piece(M,TEXT("Caution"),{-2570.+I*100,-418,.02});
    }
    for (double X:{-2560.,-1830.})
    {
        Part({X,486,230},{196,6,90},Deep);
        Part({X,482,267},{196,3,8},Amber);
        M.Sign({X,478,240},-90,X<-2000?TEXT("04"):TEXT("FRUIT CO."),X<-2000?49:24,Chalk);
        M.Sign({X,478,202},-90,X<-2000?TEXT("RECEIVING"):TEXT("WEIGH  /  IN"),14,Chalk);
    }
    if (!M.bOverhead)
    {
        Piece(M,TEXT("Troffer"),{-2200,1000,341});
        Piece(M,TEXT("Troffer"),{-2080,255,460});
        for (double X:{-2150.,-2010.}) Part({X,255,627},{3,3,310},Iron);
        for (auto P:{FVector(-2200,1000,341),FVector(-2080,255,460)})
            Part(P-FVector(0,0,1),{166,16,3},Lamp);
    }
    if (!FParse::Param(FCommandLine::Get(),TEXT("StockTaskLights")))
    {
        if (!M.bOverhead) M.Light({-2000,989,283},220,462,0x9FDFFF);
        auto* SignLight=M.Light({-2070,399,290},M.bOverhead ? 24.f : 65.f,362,0xFFCA85);
        if (M.bOverhead) SignLight->SetSpecularScale(.15f);
        if (!M.bOverhead) M.Light({-2370,44,382},635,702,0xBFE8FF);
        M.Light({-1775,960,187},6,165,0x84F4D9);
    }
}

static void Finish(FDockBuilder& Map)
{
    if (!Active(Map)) return;
    auto* Slab=FloorFinish();
    for (auto& Item:Map.Fittings)
    {
        if (!Item.Value) continue;
        if (Slab && Item.Key==FName(TEXT("Drain")))
        {
            auto* Grate=UMaterialInstanceDynamic::Create(Slab,Item.Value);
            Grate->SetScalarParameterValue(TEXT("Grate"),1.f);
            Item.Value->SetMaterial(0,Grate);
        }
        Item.Value->RegisterComponent();
    }
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PointBlank/Environment/NightShift/M_PB_Warehouse.M_PB_Warehouse"));
    Master=SceneFinish::Material(TEXT("WarehouseDetail"),Master);
    if (!Master) return;
    UE_LOG(LogTemp,Display,TEXT("NS06 slab %s"),Slab ? TEXT("installed") : TEXT("stock"));
    auto* Stack=FParse::Param(FCommandLine::Get(),TEXT("StockPallets")) ? nullptr :
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PointBlank/Environment/NightShift/M_PB_FruitStack.M_PB_FruitStack"));
    if (Stack) Stack=SceneFinish::Material(TEXT("FruitStackDetail"),Stack);
    for (auto& Item:Map.Groups)
    {
        if (Stack && (Item.Key&(NightShift::TallFruitLayer|NightShift::LowFruitLayer)))
        {
            auto* Cartons=UMaterialInstanceDynamic::Create(Stack,Item.Value);
            Cartons->SetScalarParameterValue(TEXT("Rows"),(Item.Key&NightShift::TallFruitLayer) ? 6.f : 4.f);
            Item.Value->SetMaterial(0,Cartons);
            UE_LOG(LogTemp,Display,TEXT("NS06 rack loads %d"),Item.Value->GetInstanceCount());
            continue;
        }
        const uint32 C=Item.Key&0xffffff;
        if (Slab && C==Tile)
        {
            Item.Value->SetMaterial(0,Slab);
            continue;
        }
        int Mode=0;
        float Rough=.58f,Metal=.12f;
        uint32 Tint=C;
        switch (C)
        {
        case Tile: Mode=1; Tint=0x687577; Rough=.79f; Metal=0; break;
        case Wall: Mode=2; Tint=0xA0A89A; Rough=.85f; Metal=0; break;
        case 0x83483B:
            if (SceneFinish::Active()) { Mode=2; Tint=0x734D45; Metal=0; Rough=.78f; }
            break;
        case 0xC9902F: Mode=3; Tint=0x9C783F; break;
        case Wood: case Paper: case Band: Mode=4; Metal=0; Rough=.78f; break;
        case Tin: case Iron: Metal=.49f; Rough=.42f; break;
        case 0xE8C23A: Tint=0x684328; break;
        default: break;
        }
        auto* Mat=UMaterialInstanceDynamic::Create(Master,Item.Value);
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Paint(Tint)));
        Mat->SetScalarParameterValue(TEXT("Finish"),Mode);
        Mat->SetScalarParameterValue(TEXT("Metallic"),Metal);
        Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);
        if (SceneFinish::Active()) SceneFinish::Coat(*Mat,SurfaceFor(C));
        if (C==Lamp || C==0xFFD490 || C==0xC7E9FF) Mat->SetScalarParameterValue(TEXT("Glow"),1.75f);
        Item.Value->SetMaterial(0,Mat);
    }
    UE_LOG(LogTemp,Display,TEXT("NS06 fittings=%d finishes=%d"),Map.Fittings.Num(),Map.Groups.Num());
}
}
