// Shared palette, art and small parts for every Dock 04 screen. Included first by DockHUD.inl.
// Nothing here is a box. Information is lettering, a cut from the logo slash, or a real object.
// Rift orange is danger in the field and the current choice in a menu. Gold is money. Mint is safe.
enum class EArt : uint8 { Pistol, Carbine, Rifle, Daypack, Armor, Cash, Ledger, Phone, Watch, Halo, Passport, Drive, Ingot, Cigars, Sapphire, Chip, Freight, GoldBars, LongCase, Manager, OffBooksCash, Stained, CustomsSeal, CashTips, ColdShipment, Manifest, Relay, SilverBars, StolenJewels, SealedKilo, Bonds, CipherKit,
    Logo, Slash, Sliver, Rip, RiftOpen, RiftInside, Edge, Key, KeyWide, Glow, Bundle, Stamp,
    Plan, RouteStaff, RouteLoading, RouteReefer, Duffel3, Duffel4, Case, Mat, ReceiptLong, ReceiptShort,
    IconVan, IconBag, IconVest, IconTrauma, IconInjector, IconPick, IconAmmo, IconSeen, IconHidden, IconDown, IconDead, IconDrill, IconPayroll, Count };
if (GearIcons.IsEmpty())
{
    const TCHAR* Names[]={TEXT("Pistol"),TEXT("Carbine"),TEXT("Rifle"),TEXT("Daypack"),
        TEXT("Armor"),TEXT("Cash"),TEXT("Ledger"),TEXT("Phone"),TEXT("Watch"),TEXT("Halo"),
        TEXT("Passport"),TEXT("Drive"),TEXT("Ingot"),TEXT("Cigars"),TEXT("Sapphire"),TEXT("Chip"),TEXT("Freight"),
        TEXT("GoldBars"),TEXT("LongCase"),TEXT("Manager"),TEXT("OffBooksCash"),TEXT("Stained"),
        TEXT("CustomsSeal"),TEXT("CashTips"),TEXT("ColdShipment"),TEXT("Manifest"),TEXT("Relay"),TEXT("SilverBars"),TEXT("StolenJewels"),TEXT("SealedKilo"),TEXT("Bonds"),TEXT("CipherKit"),
        TEXT("HUD/Logo"),TEXT("HUD/Slash"),TEXT("HUD/Sliver"),TEXT("HUD/Rip"),TEXT("HUD/RiftOpen"),TEXT("HUD/RiftInside"),TEXT("HUD/Edge"),TEXT("HUD/Key"),TEXT("HUD/KeyWide"),TEXT("HUD/Glow"),TEXT("HUD/Bundle"),TEXT("HUD/Stamp"),
        TEXT("HUD/Plan"),TEXT("HUD/RouteStaff"),TEXT("HUD/RouteLoading"),TEXT("HUD/RouteReefer"),TEXT("HUD/Duffel3"),TEXT("HUD/Duffel4"),TEXT("HUD/Case"),TEXT("HUD/Mat"),TEXT("HUD/ReceiptLong"),TEXT("HUD/ReceiptShort"),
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
        else if (Kind==EArt::Pistol) Size={260,208};
        else if (Kind==EArt::Carbine) Size={768,208};
        else if (Kind==EArt::Rifle) Size={768,192};
        else if (Kind==EArt::Cash) Size={133,89};
        else if (Kind==EArt::Daypack) Size={216,240};
        else if (Kind==EArt::Watch || Kind==EArt::Phone) Size={36,60};
        else if (Kind==EArt::Ingot || Kind==EArt::Cigars || Kind==EArt::Freight) Size={100,60};
        else if (Kind==EArt::Armor) Size={213,240};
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
const auto Art=[&](EArt Id,float X,float Y,float DX,float DY,FLinearColor Tint=FLinearColor::White,float Angle=0)
{
    if (auto* Tex=GearIcons[uint8(Id)].Get()) Redline->Image(Tex,X,Y,DX,DY,Tint,Angle);
};
// Darken the scene behind a group of readouts. Fades to nothing, so there is no edge to notice.
const auto Dim=[&](float X,float Y,float DX,float DY,float Amount)
{
    Art(EArt::Halo,X-DX*.5f,Y-DY*.5f,DX,DY,FLinearColor(.004f,.007f,.009f,Amount));
};
const auto Glyph=[&](EArt Id,float X,float Y,float Size,FLinearColor Tint)
{
    Art(Id,X+Size*.05f,Y+Size*.08f,Size,Size,Coal);
    Art(Id,X,Y,Size,Size,Tint);
};
// Fit a picture inside an area without stretching it.
const auto Picture=[&](EArt Id,float X,float Y,float DX,float DY,FLinearColor Tint=FLinearColor::White)
{
    auto* Tex=GearIcons[uint8(Id)].Get();
    if (!Tex) return;
    const float Fit=FMath::Min(DX/Tex->GetSizeX(),DY/Tex->GetSizeY());
    const float TW=Fit*Tex->GetSizeX(),TH=Fit*Tex->GetSizeY();
    Redline->Image(Tex,X+(DX-TW)*.5f,Y+(DY-TH)*.5f,TW,TH,Tint);
};
// The one meter in the game: a row of cuts from the logo slash. Each one lost is one gone.
// Heights vary a little so a full row reads as a torn stroke, not a bar.
const auto Slashes=[&](float X,float Y,int Count,float Filled,float Pitch,float Tall,FLinearColor On)
{
    static constexpr float Uneven[]={1.f,.9f,1.06f,.94f,1.02f,.86f,1.08f,.96f};
    const float Thick=FMath::Max(Pitch*.98f,3.f);
    for (int I=0;I<Count;++I)
    {
        const float Fill=FMath::Clamp(Filled-I,0.f,1.f),High=Tall*Uneven[I%8];
        const float SX=X+I*Pitch,SY=Y+(Tall-High)*.5f;
        Art(EArt::Sliver,SX+1.5f,SY+2.5f,Thick,High,FLinearColor(.01f,.012f,.014f,Fill>0?.95f:.5f));
        if (Fill<1) Art(EArt::Sliver,SX,SY,Thick,High,White.CopyWithNewOpacity(.17f));
        if (Fill>0) Art(EArt::Sliver,SX,SY+High*(1-Fill)*.5f,Thick,High*(.4f+.6f*Fill),On);
    }
};
// Two words split by the logo's own slash. Returns the width. Align: 0 left, 1 center, 2 right.
const auto Lockup=[&](float X,float Y,const FString& First,const FString& Second,float Size,FLinearColor Tint,int Align=0)
{
    const float A=Redline->HeadlineWidth(First,Size),B=Second.IsEmpty()?0.f:Redline->HeadlineWidth(Second,Size);
    const float Gap=Second.IsEmpty()?0.f:Size*.44f,Whole=A+Gap+B;
    X-=Align==2?Whole:Align==1?Whole*.5f:0.f;
    Redline->Headline(X,Y,First,Tint,Size);
    if (!Second.IsEmpty())
    {
        const float ST=Size*1.5f,SW=ST*160/300,SX=X+A+Gap*.5f-SW*.5f,SY=Y-Size*.25f;
        Redline->Headline(X+A+Gap,Y,Second,Tint,Size);
        Art(EArt::Slash,SX+Size*.05f,SY+Size*.08f,SW,ST,FLinearColor(.022f,.02f,.02f,1));
        Art(EArt::Slash,SX,SY,SW,ST,Red);
    }
    return Whole;
};
// A keyboard key, leaned like the lettering. Returns the width it used.
const auto KeyWidth=[&](const FString& Key,float Size){ return Key.Len()<2?Size*1.5f:Redline->TextWidth(Key,Size,true)+Size*1.1f; };
const auto Keycap=[&](float X,float Y,const FString& Key,float Size,float Alpha=1)
{
    const float Broad=KeyWidth(Key,Size),Tall=Size*1.5f;
    Art(Key.Len()<2?EArt::Key:EArt::KeyWide,X,Y,Broad,Tall,FLinearColor(1,1,1,Alpha));
    Redline->Label(X+Broad*.5f-Size*.04f,Y+Size*.03f,Key,Deep.CopyWithNewOpacity(Alpha),Size,false,false,true,true);
    return Broad;
};
// Key plus what it does. Returns the total width.
const auto Hint=[&](float X,float Y,const FString& Key,const FString& Does,float Size,FLinearColor Tint)
{
    const float Broad=Keycap(X,Y,Key,Size);
    Redline->Label(X+Broad+Size*.45f,Y+Size*.03f,Does,Tint,Size,false,false,false,true);
    return Broad+Size*.45f+Redline->TextWidth(Does,Size,true);
};
const auto HintWidth=[&](const FString& Key,const FString& Does,float Size)
{
    return KeyWidth(Key,Size)+Size*.45f+Redline->TextWidth(Does,Size,true);
};
// Clock digits sit in fixed cells so a passing 1 never makes the readout shiver.
const auto Digits=[&](float Right,float Y,const FString& Text,FLinearColor Tint,float Size)
{
    const float Cell=Redline->HeadlineWidth(TEXT("4"),Size),Colon=Cell*.52f;
    float X=Right;
    for (int I=Text.Len()-1;I>=0;--I)
    {
        const FString One=Text.Mid(I,1);
        const float Step=One==TEXT(":")?Colon:Cell;
        X-=Step;
        Redline->Headline(X+Step*.5f,Y,One,Tint,Size,1);
    }
    return Right-X;
};
// Wrap a sentence. Returns the line below the last one.
const auto Para=[&](float X,float Y,const FString& Text,float Size,float Broad,FLinearColor Tint)
{
    FString Line,Word;
    for (int I=0;I<=Text.Len();++I)
    {
        const FString One=I<Text.Len()?Text.Mid(I,1):FString(TEXT(" "));
        if (One!=TEXT(" ")) { Word+=One; continue; }
        const FString Longer=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
        if (!Line.IsEmpty() && Redline->TextWidth(Longer,Size)>Broad)
        {
            Redline->Label(X,Y,Line,Tint,Size);
            Y+=Size*1.35f;
            Line=Word;
        }
        else Line=Longer;
        Word=FString();
    }
    if (!Line.IsEmpty()) { Redline->Label(X,Y,Line,Tint,Size); Y+=Size*1.35f; }
    return Y;
};
