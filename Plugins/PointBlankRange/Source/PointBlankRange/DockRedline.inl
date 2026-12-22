// Combat and field gear resolve their staged textures only once per HUD.
enum class EArt : uint8 { Pistol, Carbine, Rifle, Daypack, Operator, Armor, Cash, Ledger, Phone, Watch, Brush, Wordmark, Halo, Veil, Paint, Passport, Drive, Ingot, Cigars, Sapphire, Chip, Freight, Jewels, Badge, Seal, GlassPanel, CashTile, Tab, Hatch, Equipment, Backpack, Vicinity, Lockbox, Secure, Load, Escort, Extract, Board, Stay, Swash, Tick, Corner, Plate, GarageMark, GoldBars, LongCase, Manager, OffBooksCash, Stained, CustomsSeal, CashTips, ColdShipment, Manifest, Relay, SilverBars, StolenJewels, SealedKilo, Bonds, CipherKit, Count };
if (GearIcons.IsEmpty())
{
    const TCHAR* Names[]={TEXT("Pistol"),TEXT("Carbine"),TEXT("Rifle"),TEXT("Daypack"),
        TEXT("Operator"),TEXT("Armor"),TEXT("Cash"),TEXT("Ledger"),TEXT("Phone"),TEXT("Watch"),TEXT("Brush"),TEXT("Wordmark"),
        TEXT("Halo"),TEXT("Veil"),TEXT("Paint"),TEXT("Passport"),TEXT("Drive"),TEXT("Ingot"),TEXT("Cigars"),TEXT("Sapphire"),TEXT("Chip"),TEXT("Freight"),TEXT("Jewels"),TEXT("Badge"),TEXT("Seal"),
        TEXT("Proof/Glass"),TEXT("Proof/CashTile"),TEXT("Proof/Tab"),TEXT("Proof/Hatch"),
        TEXT("Proof/Equipment"),TEXT("Proof/Backpack"),TEXT("Proof/Vicinity"),TEXT("Proof/Lockbox"),
        TEXT("Combat/Secure"),TEXT("Combat/Load"),TEXT("Combat/Escort"),TEXT("Combat/Extract"),
        TEXT("Combat/Board"),TEXT("Combat/Stay"),TEXT("Combat/Swash"),TEXT("Combat/Tick"),
        TEXT("Combat/Corner"),TEXT("Combat/Plate"),TEXT("Garage/Signal"),TEXT("GoldBars"),TEXT("LongCase"),TEXT("Manager"),TEXT("OffBooksCash"),TEXT("Stained"),
        TEXT("CustomsSeal"),TEXT("CashTips"),TEXT("ColdShipment"),TEXT("Manifest"),TEXT("Relay"),TEXT("SilverBars"),TEXT("StolenJewels"),TEXT("SealedKilo"),TEXT("Bonds"),TEXT("CipherKit")};
    static_assert(UE_ARRAY_COUNT(Names)==uint8(EArt::Count));
    for (const TCHAR* Name : Names)
    {
        const FString Path=FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04")/(FString(Name)+TEXT(".png"));
        const auto Kind=EArt(GearIcons.Num());
        FIntPoint Size(0,0);
        if (Kind==EArt::GarageMark) Size={540,150};
        else if (Kind>=EArt::Secure && Kind<=EArt::Stay) Size={264,32};
        else if (Kind==EArt::Swash) Size={248,13};
        else if (Kind==EArt::Tick) Size={20,12};
        else if (Kind>=EArt::Equipment && Kind<=EArt::Lockbox) Size={210,48};
        else if (Kind==EArt::Pistol) Size={65,52};
        else if (Kind==EArt::Carbine) Size={172,46};
        else if (Kind==EArt::Rifle) Size={172,43};
        else if (Kind==EArt::Tab) Size={80,21};
        else if (Kind==EArt::Cash) Size={133,89};
        else if (Kind==EArt::Daypack) Size={54,60};
        else if (Kind==EArt::Watch || Kind==EArt::Phone) Size={40,60};
        else if (Kind==EArt::Ingot || Kind==EArt::Cigars || Kind==EArt::Freight) Size={100,60};
        else if (Kind==EArt::Ledger || Kind==EArt::Armor || Kind==EArt::Jewels ||
            Kind==EArt::Sapphire || Kind==EArt::Chip || Kind==EArt::Seal) Size={72,72};
        else if (Kind==EArt::Drive) Size={96,60};
        else if (Kind==EArt::Passport) Size={60,80};
        // Match the aspect ratio of the rendered props when prefiltering.
        if (Kind==EArt::Watch) Size={36,60};
        if (Kind==EArt::Phone) Size={36,60};
        if (Kind==EArt::Ledger) Size={60,72};
        if (Kind==EArt::LongCase) Size={192,64};
        if (Kind==EArt::Manager || Kind==EArt::OffBooksCash || Kind==EArt::GoldBars || Kind==EArt::Stained)
            Size={144,112};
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
