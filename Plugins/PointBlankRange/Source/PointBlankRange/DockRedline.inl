// Shared Canvas treatment for combat and field gear. Resolve staged icons once per HUD.
enum class EArt : uint8 { Pistol, Carbine, Rifle, Daypack, Operator, Armor, Cash, Ledger, Phone, Watch, Brush, Wordmark, Halo, Veil, Paint, Passport, Drive, Ingot, Cigars, Sapphire, Chip, Freight, Jewels, Badge, Seal, Count };
if (GearIcons.IsEmpty())
{
    const TCHAR* Names[]={TEXT("Pistol"),TEXT("Carbine"),TEXT("Rifle"),TEXT("Daypack"),
        TEXT("Operator"),TEXT("Armor"),TEXT("Cash"),TEXT("Ledger"),TEXT("Phone"),TEXT("Watch"),TEXT("Brush"),TEXT("Wordmark"),
        TEXT("Halo"),TEXT("Veil"),TEXT("Paint"),TEXT("Passport"),TEXT("Drive"),TEXT("Ingot"),TEXT("Cigars"),TEXT("Sapphire"),TEXT("Chip"),TEXT("Freight"),TEXT("Jewels"),TEXT("Badge"),TEXT("Seal")};
    static_assert(UE_ARRAY_COUNT(Names)==uint8(EArt::Count));
    for (const TCHAR* Name : Names)
    {
        const FString Path=FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04")/(FString(Name)+TEXT(".png"));
        GearIcons.Add(FImageUtils::ImportFileAsTexture2D(Path));
    }
}
// Fade toward the world instead of masking a fixed rectangle behind each readout.
auto RWash=[&](float X,float Y,float DX,float DY,FLinearColor Tint)
{
    if (auto* Tex=GearIcons[uint8(EArt::Halo)].Get())
        DrawTexture(Tex,X-DX*.5f,Y-DY*.5f,DX,DY,0,0,1,1,Tint);
};
struct FRedlineText final : FCanvasTextItem
{
    using FCanvasTextItem::FCanvasTextItem;
    float Width() const { return GetTextSize(1.f).X; }
};
auto RText=[&](float X,float Y,const FString& Label,FLinearColor Color,float Pixels,bool Italic=false,bool Right=false)
{
    const auto Face=FCoreStyle::GetDefaultFontStyle(Italic?TEXT("BlackItalic"):TEXT("BoldCondensed"),FMath::Max(8,FMath::RoundToInt(Pixels*.72f)));
    FRedlineText Run(FVector2D(X,Y),FText::FromString(Label),Face,Color);
    // A Slate composite face has no FontObject. Canvas still queries the UFont
    // cache type for measurement and blend mode before using SlateFontInfo.
    Run.Font=GEngine->GetSmallFont();
    if (!Run.Font) return;
    if (Italic) Run.Scale=FVector2D(.88f,1.07f);
    if (Right) Run.Position.X-=Run.Width();
    Run.EnableShadow(FLinearColor(0,0,0,.94f),FVector2D(1,1));
    Canvas->DrawItem(Run);
};
auto RBrush=[&](float X,float Y,float DX,float DY,FLinearColor Color)
{
    if (auto* Tex=GearIcons[uint8(EArt::Paint)].Get()) DrawTexture(Tex,X,Y,DX,DY,0,0,1,1,Color);
    else DrawRect(Color,X,Y,DX,DY);
};
auto RHealth=[&](float X,float Y,float DX,float DY,int HP)
{
    const float Step=DX/10.f;
    const FLinearColor Alive=HP<=36?Red:FLinearColor(1,.48f,.06f);
    for(int I=0;I<10;++I)
    {
        const float Fill=FMath::Clamp(HP*.1f-I,0.f,1.f);
        const float Left=X+I*Step,Width=Step*.83f;
        // Slanted ticks with a fractionally filled last segment.
        const int Lines=FMath::Max(1,FMath::CeilToInt(DY));
        for(int J=0;J<Lines;++J)
        {
            const float A=Left+(Lines-1-J)*.32f;
            DrawRect(FLinearColor(.045f,.046f,.049f,.91f),A,Y+J,Width,1);
            if (Fill>0) DrawRect(Alive,A,Y+J,Width*Fill,1);
        }
    }
};
