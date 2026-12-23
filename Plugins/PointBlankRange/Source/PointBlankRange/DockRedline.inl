// Shared palette, art and small parts for every Dock 04 screen. Included first by DockHUD.inl.
// Colors come from the Style B concepts: rack teal, floor-line amber, van white, beacon red.
// Amber means money or something to do. Mint means safe or secured. Red means danger, nothing else.
enum class EArt : uint8 { Pistol, Carbine, Rifle, Daypack, Armor, Cash, Ledger, Phone, Watch, Halo, Passport, Drive, Ingot, Cigars, Sapphire, Chip, Freight, Hatch, GoldBars, LongCase, Manager, OffBooksCash, Stained, CustomsSeal, CashTips, ColdShipment, Manifest, Relay, SilverBars, StolenJewels, SealedKilo, Bonds, CipherKit,
    Pegboard, Stripe, Hazard, HazardThin, Plan, RouteStaff, RouteLoading, RouteReefer,
    IconVan, IconBag, IconVest, IconTrauma, IconInjector, IconPick, IconAmmo, IconSeen, IconHidden, IconDown, IconDead, IconDrill, IconPayroll, Count };
if (GearIcons.IsEmpty())
{
    const TCHAR* Names[]={TEXT("Pistol"),TEXT("Carbine"),TEXT("Rifle"),TEXT("Daypack"),
        TEXT("Armor"),TEXT("Cash"),TEXT("Ledger"),TEXT("Phone"),TEXT("Watch"),TEXT("Halo"),
        TEXT("Passport"),TEXT("Drive"),TEXT("Ingot"),TEXT("Cigars"),TEXT("Sapphire"),TEXT("Chip"),TEXT("Freight"),
        TEXT("Proof/Hatch"),TEXT("GoldBars"),TEXT("LongCase"),TEXT("Manager"),TEXT("OffBooksCash"),TEXT("Stained"),
        TEXT("CustomsSeal"),TEXT("CashTips"),TEXT("ColdShipment"),TEXT("Manifest"),TEXT("Relay"),TEXT("SilverBars"),TEXT("StolenJewels"),TEXT("SealedKilo"),TEXT("Bonds"),TEXT("CipherKit"),
        TEXT("HUD/Pegboard"),TEXT("HUD/Stripe"),TEXT("HUD/Hazard"),TEXT("HUD/HazardThin"),TEXT("HUD/Plan"),TEXT("HUD/RouteStaff"),TEXT("HUD/RouteLoading"),TEXT("HUD/RouteReefer"),
        TEXT("HUD/IconVan"),TEXT("HUD/IconBag"),TEXT("HUD/IconVest"),TEXT("HUD/IconTrauma"),TEXT("HUD/IconInjector"),TEXT("HUD/IconPick"),TEXT("HUD/IconAmmo"),
        TEXT("HUD/IconSeen"),TEXT("HUD/IconHidden"),TEXT("HUD/IconDown"),TEXT("HUD/IconDead"),TEXT("HUD/IconDrill"),TEXT("HUD/IconPayroll")};
    static_assert(UE_ARRAY_COUNT(Names)==uint8(EArt::Count));
    for (const TCHAR* Name : Names)
    {
        const FString Path=FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04")/(FString(Name)+TEXT(".png"));
        const auto Kind=EArt(GearIcons.Num());
        // Runtime PNGs have no mip chain. Match the aspect ratio of each prop when prefiltering.
        FIntPoint Size(0,0);
        if (Kind>=EArt::IconVan) Size={48,48};
        else if (Kind==EArt::Pistol) Size={130,104};
        else if (Kind==EArt::Carbine) Size={420,114};
        else if (Kind==EArt::Rifle) Size={420,105};
        else if (Kind==EArt::Cash) Size={133,89};
        else if (Kind==EArt::Daypack) Size={108,120};
        else if (Kind==EArt::Watch || Kind==EArt::Phone) Size={36,60};
        else if (Kind==EArt::Ingot || Kind==EArt::Cigars || Kind==EArt::Freight) Size={100,60};
        else if (Kind==EArt::Armor) Size={106,120};
        else if (Kind==EArt::Sapphire || Kind==EArt::Chip) Size={72,72};
        else if (Kind==EArt::Ledger) Size={60,72};
        else if (Kind==EArt::Drive) Size={96,60};
        else if (Kind==EArt::Passport) Size={60,80};
        else if (Kind==EArt::LongCase) Size={192,64};
        else if (Kind==EArt::Manager || Kind==EArt::OffBooksCash || Kind==EArt::GoldBars || Kind==EArt::Stained) Size={144,112};
        GearIcons.Add(UDockRedlineWidget::LoadArt(Path,Size.X,Size.Y));
    }
}

// Existing gameplay anchors are in viewport pixels. Both modes share one DPI correction.
auto ScreenRect=[&](FLinearColor Tint,float X,float Y,float DX,float DY)
{
    Redline->Image(nullptr,X/LayoutScale,Y/LayoutScale,DX/LayoutScale,DY/LayoutScale,Tint);
};
auto RWash=[&](float X,float Y,float DX,float DY,FLinearColor Tint)
{
    Redline->Image(GearIcons[uint8(EArt::Halo)],(X-DX*.5f)/LayoutScale,(Y-DY*.5f)/LayoutScale,
        DX/LayoutScale,DY/LayoutScale,Tint);
};
auto RText=[&](float X,float Y,const FString& Text,FLinearColor Color,float Pixels,bool Italic=false,bool Right=false)
{
    Redline->Label(X/LayoutScale,Y/LayoutScale,Text,Color,Pixels/LayoutScale,Italic,Right);
};

// Everything below works in layout units.
const auto Money=[](int64 Amount)
{
    return FString(Amount<0?TEXT("-$"):TEXT("$"))+FText::AsNumber(Amount<0?-Amount:Amount).ToString();
};
const auto MinSec=[](double Time)
{
    const int Left=FMath::Max(0,FMath::CeilToInt32(Time));
    return FString::Printf(TEXT("%d:%02d"),Left/60,Left%60);
};
// Room names are stored in capitals for the signs in the level.
const auto Sentence=[](const FString& Name){ return Name.Left(1).ToUpper()+Name.Mid(1).ToLower(); };
const auto NameOf=[](const ACoopOperator* Who)
{
    const auto* Player=Who?Who->GetPlayerState():nullptr;
    const FString Name=Player?Player->GetPlayerName():FString();
    return Name.IsEmpty()?FString(TEXT("Crewmate")):Name.Len()>16?Name.Left(15)+TEXT("."):Name;
};
const auto Block=[&](float X,float Y,float DX,float DY,FLinearColor Tint){ Redline->Image(nullptr,X,Y,DX,DY,Tint); };
const auto Glyph=[&](EArt Id,float X,float Y,float Size,FLinearColor Tint)
{
    if (auto* Tex=GearIcons[uint8(Id)].Get()) Redline->Image(Tex,X,Y,Size,Size,Tint);
};
// Fit a picture inside a box without stretching it.
const auto Picture=[&](EArt Id,float X,float Y,float DX,float DY,FLinearColor Tint=FLinearColor::White)
{
    auto* Tex=GearIcons[uint8(Id)].Get();
    if (!Tex) return;
    const float Fit=FMath::Min(DX/Tex->GetSizeX(),DY/Tex->GetSizeY());
    const float TW=Fit*Tex->GetSizeX(),TH=Fit*Tex->GetSizeY();
    Redline->Image(Tex,X+(DX-TW)*.5f,Y+(DY-TH)*.5f,TW,TH,Tint);
};
const auto Meter=[&](float X,float Y,float DX,float DY,float Amount,FLinearColor Tint)
{
    Block(X,Y,DX,DY,Well);
    if (Amount>0) Block(X,Y,DX*FMath::Min(1.f,Amount),DY,Tint);
};
// A keyboard key. Returns the width it used.
const auto Keycap=[&](float X,float Y,const FString& Key,float Size,bool Live=true)
{
    const float Wide=FMath::Max(Size*1.4f,Redline->TextWidth(Key,Size,true)+Size*.7f),Tall=Size*1.4f;
    Block(X,Y,Wide,Tall,Live?White:Muted);
    Block(X,Y+Tall-3,Wide,3,FLinearColor(0,0,0,.38f));
    Redline->Label(X+Wide*.5f,Y+Size*.06f,Key,Deep,Size,false,false,true,true);
    return Wide;
};
// Key plus what it does. Returns the total width.
const auto Hint=[&](float X,float Y,const FString& Key,const FString& Does,float Size,FLinearColor Tint)
{
    const float Wide=Keycap(X,Y,Key,Size);
    Redline->Label(X+Wide+Size*.5f,Y+Size*.06f,Does,Tint,Size);
    return Wide+Size*.5f+Redline->TextWidth(Does,Size);
};
const auto HintWidth=[&](const FString& Key,const FString& Does,float Size)
{
    return FMath::Max(Size*1.4f,Redline->TextWidth(Key,Size,true)+Size*.7f)+Size*.5f+Redline->TextWidth(Does,Size);
};
// Clock digits sit in fixed cells so a passing 1 never makes the readout shiver.
const auto Digits=[&](float Right,float Y,const FString& Text,FLinearColor Tint,float Size)
{
    const float Cell=Redline->HeadlineWidth(TEXT("4"),Size),Colon=Cell*.46f;
    float X=Right;
    for (int I=Text.Len()-1;I>=0;--I)
    {
        const FString One=Text.Mid(I,1);
        const float Wide=One==TEXT(":")?Colon:Cell;
        X-=Wide;
        Redline->Headline(X+Wide*.5f,Y,One,Tint,Size,1);
    }
    return Right-X;
};
