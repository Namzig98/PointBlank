#include "DockRedlineWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontCache.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

UTexture2D* UDockRedlineAssets::LoadArt(const FString& Path,int Width,int Height)
{
    FImage Source;
    // Read through Unreal's virtual file system in both the editor and cooked archives.
    TArray<uint8> Png;
    if (!FFileHelper::LoadFileToArray(Png,*Path) || Png.IsEmpty() ||
        !FImageUtils::DecompressImage(Png.GetData(),Png.Num(),Source)) return nullptr;
    // Runtime PNG brushes have no mip chains. Filter large illustrations once at design scale.
    if (Width>0 && Source.SizeX>Width*1.25f)
    {
        FImage Filtered;
        Source.ResizeTo(Filtered,Width,Height,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        return FImageUtils::CreateTexture2DFromImage(Filtered);
    }
    return FImageUtils::CreateTexture2DFromImage(Source);
}

// Run only on the game thread behind the viewport loading card. Yield between
// images so the world, replication and the loading indicator keep ticking.
bool UDockRedlineAssets::Warm()
{
    if (!FApp::CanEverRender() || IsRunningDedicatedServer() || IsRunningCommandlet() ||
        !FSlateApplication::IsInitialized()) return true;
    static const TCHAR* const Names[]={TEXT("Pistol"),TEXT("Carbine"),TEXT("Rifle"),TEXT("Daypack"),
        TEXT("Armor"),TEXT("Cash"),TEXT("Ledger"),TEXT("Phone"),TEXT("Watch"),TEXT("Halo"),
        TEXT("Passport"),TEXT("Drive"),TEXT("Ingot"),TEXT("Cigars"),TEXT("Sapphire"),TEXT("Chip"),TEXT("Freight"),
        TEXT("GoldBars"),TEXT("LongCase"),TEXT("Manager"),TEXT("OffBooksCash"),TEXT("Stained"),
        TEXT("CustomsSeal"),TEXT("CashTips"),TEXT("ColdShipment"),TEXT("Manifest"),TEXT("Relay"),TEXT("SilverBars"),TEXT("StolenJewels"),TEXT("SealedKilo"),TEXT("Bonds"),TEXT("CipherKit"),
        TEXT("HUD/Logo"),TEXT("HUD/Slash"),TEXT("HUD/Sliver"),TEXT("HUD/Rip"),TEXT("HUD/RiftOpen"),TEXT("HUD/RiftInside"),TEXT("HUD/Edge"),TEXT("HUD/Key"),TEXT("HUD/KeyWide"),TEXT("HUD/Glow"),TEXT("HUD/Bundle"),TEXT("HUD/Stamp"),
        TEXT("HUD/Plan"),TEXT("HUD/RouteStaff"),TEXT("HUD/RouteLoading"),TEXT("HUD/RouteReefer"),TEXT("HUD/Duffel3"),TEXT("HUD/Duffel4"),TEXT("HUD/Case"),TEXT("HUD/Mat"),TEXT("HUD/ReceiptLong"),TEXT("HUD/ReceiptShort"),
        TEXT("HUD/IconVan"),TEXT("HUD/IconBag"),TEXT("HUD/IconVest"),TEXT("HUD/IconTrauma"),TEXT("HUD/IconInjector"),TEXT("HUD/IconPick"),TEXT("HUD/IconAmmo"),
        TEXT("HUD/IconSeen"),TEXT("HUD/IconHidden"),TEXT("HUD/IconDown"),TEXT("HUD/IconDead"),TEXT("HUD/IconDrill"),TEXT("HUD/IconPayroll")};
    static_assert(UE_ARRAY_COUNT(Names)==uint8(EArt::Count));
    const int32 Count=int32(EArt::Count);
    const bool Reused=Icons.Num()==Count;
    if (Icons.IsEmpty()) Icons.Reserve(Count);
    const double Until=FPlatformTime::Seconds()+.004;
    while (Icons.Num()<Count)
    {
        const FString Path=FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04")/(FString(Names[Icons.Num()])+TEXT(".png"));
        const auto Kind=EArt(Icons.Num());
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
        UTexture2D* Texture=LoadArt(Path,Size.X,Size.Y);
        if (!Texture) UE_LOG(LogTemp,Warning,TEXT("Dock UI image missing or invalid: %s"),*Path);
        Icons.Add(Texture);
        if (Icons.Num()<Count && FPlatformTime::Seconds()>=Until) return false;
    }

    // Constructing a LazyLoad face does not read the font. Measure on each
    // arrival in case Slate flushed its font cache during the map change.
    const auto& Renderer=FSlateApplication::Get().GetRenderer();
    const TCHAR* Files[]={TEXT("BarlowCondensed-SemiBold"),TEXT("BarlowCondensed-Bold"),TEXT("RiftHeadline")};
    static_assert(UE_ARRAY_COUNT(Files)==int32(EFace::Count));
    int32 LoadedFaces=0;
    for (int32 I=0;I<int32(EFace::Count);++I)
    {
        if (!Faces[I])
        {
            const FString Path=FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04/Fonts")/(FString(Files[I])+TEXT(".ttf"));
            if (!FPaths::FileExists(Path))
            {
                UE_LOG(LogTemp,Warning,TEXT("Dock UI font missing: %s"),*Path);
                continue;
            }
            Faces[I]=MakeShared<FStandaloneCompositeFont>(NAME_None,Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        }
        // Check against the actual face, without Slate substituting another font.
        const auto& Face=Faces[I]->DefaultTypeface.Fonts[0].Font;
        if (Renderer->GetFontCache()->CanLoadCodepoint(Face,'R')) ++LoadedFaces;
        else UE_LOG(LogTemp,Warning,TEXT("Dock UI font unavailable: %s"),Files[I]);
        Renderer->GetFontMeasureService()->Measure(FStringView(TEXT("RIFT HEIST 0123456789 $:")),
            FSlateFontInfo(Faces[I],I==int32(EFace::Headline)?40.f:16.f));
    }
    int32 LoadedIcons=0;
    for (const auto& Icon:Icons) if (Icon) ++LoadedIcons;
    UE_LOG(LogTemp,Display,TEXT("Dock UI warm images=%d/%d fonts=%d/%d reused=%d"),
        LoadedIcons,Count,LoadedFaces,int32(EFace::Count),Reused);
    return true;
}

void UDockRedlineAssets::Deinitialize()
{
    Icons.Reset();
    for (auto& Face:Faces) Face.Reset();
    Super::Deinitialize();
}

bool UDockRedlineWidget::BindAssets(TArray<TObjectPtr<UTexture2D>>& OutIcons)
{
    const auto* Assets=UGameInstance::GetSubsystem<UDockRedlineAssets>(GetGameInstance());
    if (!Assets || Assets->Icons.Num()!=int32(UDockRedlineAssets::EArt::Count)) return false;
    OutIcons=Assets->Icons;
    for (int32 I=0;I<int32(EFace::Count);++I) Faces[I]=Assets->Faces[I];
    return true;
}

// One soft oval per HUD. Stretch the upper/lower falloff more than the
// sides as the eyelids reopen. The center stays transparent even at peak.
void UDockRedlineWidget::Suppression(float Width,float Height,float Amount)
{
    if (Amount<=.001f) return;
    if (!PeripheralMask)
    {
        constexpr int Size=256;
        FImage Mask(Size,Size,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        auto Pixels=Mask.AsBGRA8();
        for (int Y=0;Y<Size;++Y)
            for (int X=0;X<Size;++X)
            {
                const float U=(X+.5f)*2/Size-1, V=(Y+.5f)*2/Size-1;
                const float Radius=FMath::Sqrt(.72f*U*U+V*V);
                const float Alpha=FMath::SmoothStep(.24f,1.06f,Radius);
                Pixels[Y*Size+X]=FColor(255,255,255,FMath::RoundToInt(255*Alpha));
            }
        PeripheralMask=FImageUtils::CreateTexture2DFromImage(Mask);
    }
    if (!PeripheralMask) return;
    const float XPad=Width*.10f*(1-Amount), YPad=Height*.32f*(1-Amount);
    Image(PeripheralMask,-XPad,-YPad,Width+2*XPad,Height+2*YPad,FLinearColor(0,0,0,.86f*Amount));
}

void UDockRedlineWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    // Use a layout transform so Slate rasterizes each glyph at the final
    // resolution. Magnifying the whole board after paint softened the lettering.
    LayoutBox=WidgetTree->ConstructWidget<UScaleBox>();
    WidgetTree->RootWidget=LayoutBox;
    LayoutBox->SetStretch(EStretch::UserSpecified);
    Board=WidgetTree->ConstructWidget<UCanvasPanel>();
    auto* BoardSlot=CastChecked<UScaleBoxSlot>(LayoutBox->AddChild(Board));
    BoardSlot->SetHorizontalAlignment(HAlign_Fill);
    BoardSlot->SetVerticalAlignment(VAlign_Fill);
}

void UDockRedlineWidget::BeginLayout(float Scale)
{
    ImageCount=LineCount=PanelCount=Layer=0;
    Tilt();
    const float Factor=Scale/FMath::Max(.01f,UWidgetLayoutLibrary::GetViewportScale(this));
    if (LayoutBox->GetUserSpecifiedScale()!=Factor) LayoutBox->SetUserSpecifiedScale(Factor);
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

// Separate pools keep the widget tree stable as the number and shape of loot cards changes.
template<class T>
T* UDockRedlineWidget::Place(TArray<TObjectPtr<T>>& Pool,int32& Used,float X,float Y,float Width,float Height)
{
    if (Used==Pool.Num())
    {
        auto* Added=WidgetTree->ConstructWidget<T>();
        Board->AddChildToCanvas(Added);
        Pool.Add(Added);
    }
    auto* Child=Pool[Used++].Get();
    if (Child->GetVisibility()==ESlateVisibility::Collapsed) Child->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Layout=CastChecked<UCanvasPanelSlot>(Child->Slot);
    const FVector2D Position(X,Y),Dimensions(Width,Height);
    if (Layout->GetPosition()!=Position) Layout->SetPosition(Position);
    if (Layout->GetSize()!=Dimensions) Layout->SetSize(Dimensions);
    if (Layout->GetZOrder()!=Layer) Layout->SetZOrder(Layer);
    ++Layer;
    return Child;
}

void UDockRedlineWidget::Image(UTexture2D* Texture,float X,float Y,float Width,float Height,FLinearColor Tint,float Angle,FVector2D Mirror)
{
    if (Width<=0 || Height<=0) return;
    const FVector2D At=Turned(X,Y,Width,Height);
    Angle+=TiltAngle;
    auto* Brush=Place(Images,ImageCount,At.X,At.Y,Width,Height);
    if (Brush->GetBrush().GetResourceObject()!=Texture)
    {
        if (Texture) Brush->SetBrushFromTexture(Texture);
        else Brush->SetBrush(FSlateBrush());
    }
    // A hit marker or mirrored wash can occupy an ordinary item slot next frame.
    if (Brush->GetRenderTransformAngle()!=Angle) Brush->SetRenderTransformAngle(Angle);
    if (Brush->GetRenderTransform().Scale!=Mirror) Brush->SetRenderScale(Mirror);
    if (Brush->GetColorAndOpacity()!=Tint) Brush->SetColorAndOpacity(Tint);
}

FSlateFontInfo UDockRedlineWidget::Font(EFace Face,float Size) const
{
    // Headlines are sized by capital height. The leaned Anton draws capitals at 0.859 em.
    const float Points=FMath::Max(9,FMath::RoundToInt(Size*(Face==EFace::Headline?.873f:.72f)));
    if (Faces[int32(Face)].IsValid()) return FSlateFontInfo(Faces[int32(Face)],Points);
    // A missing font file should cost the look, never the readout.
    return FCoreStyle::GetDefaultFontStyle(Face==EFace::Text?TEXT("BoldCondensed"):Face==EFace::Bold?TEXT("Black"):TEXT("BlackItalic"),FMath::RoundToInt(Points));
}

float UDockRedlineWidget::Measure(const FString& Value,EFace Face,float Size) const
{
    if (Value.IsEmpty() || !FSlateApplication::IsInitialized()) return 0;
    return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Font(Face,Size)).X;
}

float UDockRedlineWidget::TextWidth(const FString& Value,float Size,bool Heavy) { return Measure(Value,Heavy?EFace::Bold:EFace::Text,Size); }
float UDockRedlineWidget::HeadlineWidth(const FString& Value,float Size) { return Measure(Value,EFace::Headline,Size); }

void UDockRedlineWidget::Tilt(FVector2D Pivot,float Degrees)
{
    TiltPivot=Pivot;
    TiltAngle=Degrees;
}

// Move the box so that turning it about its own center equals turning it about the shared pivot.
FVector2D UDockRedlineWidget::Turned(float X,float Y,float Width,float Height) const
{
    if (TiltAngle==0) return FVector2D(X,Y);
    const float A=FMath::DegreesToRadians(TiltAngle),C=FMath::Cos(A),S=FMath::Sin(A);
    const float DX=X+Width*.5f-float(TiltPivot.X),DY=Y+Height*.5f-float(TiltPivot.Y);
    return FVector2D(TiltPivot.X+DX*C-DY*S-Width*.5f,TiltPivot.Y+DX*S+DY*C-Height*.5f);
}

void UDockRedlineWidget::Label(float X,float Y,const FString& Value,FLinearColor Tint,float Size,bool Italic,bool Right,bool Center,bool Heavy,int32 Tracking)
{
    // Italic survives in the signature for the development panels. It reads as emphasis, not a slant.
    Write(X,Y,Value,Tint,Heavy || Italic?EFace::Bold:EFace::Text,Size,Center?1:Right?2:0,Tracking,FVector2D(1.2,1.8));
}

void UDockRedlineWidget::Headline(float X,float Y,const FString& Value,FLinearColor Tint,float Size,int32 Align)
{
    // The logo's hard offset shadow is what lets this sit on a busy scene without a plate.
    Write(X,Y-Size*.369f,Value,Tint,EFace::Headline,Size,Align,0,FVector2D(FMath::Max(1.5f,Size*.045f),FMath::Max(2.f,Size*.07f)));
}

void UDockRedlineWidget::Write(float X,float Y,const FString& Value,FLinearColor Tint,EFace Face,float Size,int32 Align,int32 Tracking,FVector2D Drop)
{
    // A right-justified line ends exactly at X, including when its numeric value changes.
    const bool New=LineCount==Lines.Num();
    const bool Center=Align==1,Right=Align==2;
    const float Width=Center?1000:Right?620:900,Height=Size*2.1f;
    const FVector2D At=Turned(Center?X-Width*.5f:Right?X-Width:X,Y,Width,Height);
    auto* Line=Place(Lines,LineCount,At.X,At.Y,Width,Height);
    if (New) Line->SetRenderTransformPivot({.5,.5});
    if (Line->GetRenderTransformAngle()!=TiltAngle) Line->SetRenderTransformAngle(TiltAngle);
    auto Style=Font(Face,Size);
    Style.LetterSpacing=Tracking;
    // Light lettering always carries its own edge and shadow, so nothing needs a panel behind it.
    // Dark lettering is ink on paper and stays clean.
    const bool Lit=Tint.R*.21f+Tint.G*.72f+Tint.B*.07f>.2f;
    if (Lit) Style.OutlineSettings=FFontOutlineSettings(Face==EFace::Headline?2:1,FLinearColor(.022f,.02f,.02f,(Face==EFace::Headline?.9f:.72f)*Tint.A));
    const FLinearColor Shadow(.022f,.02f,.02f,Lit?Tint.A:0.f);
    if (Line->GetShadowColorAndOpacity()!=Shadow) Line->SetShadowColorAndOpacity(Shadow);
    if (Line->GetShadowOffset()!=Drop) Line->SetShadowOffset(Drop);
    if (Line->GetFont()!=Style) Line->SetFont(Style);
    Line->SetJustification(Center?ETextJustify::Center:Right?ETextJustify::Right:ETextJustify::Left);
    if (Line->GetColorAndOpacity()!=FSlateColor(Tint)) Line->SetColorAndOpacity(FSlateColor(Tint));
    if (Line->GetText().ToString()!=Value) Line->SetText(FText::FromString(Value));
}

void UDockRedlineWidget::Blur(float X,float Y,float Width,float Height)
{
    const bool New=PanelCount==Panels.Num();
    auto* Glass=Place(Panels,PanelCount,X,Y,Width,Height);
    if (New) Glass->SetBlurStrength(9.f);
}

void UDockRedlineWidget::FinishLayout()
{
    auto HideUnused=[](auto& Pool,int32 Used)
    {
        for (int32 I=Used;I<Pool.Num();++I)
            if (Pool[I]->GetVisibility()!=ESlateVisibility::Collapsed) Pool[I]->SetVisibility(ESlateVisibility::Collapsed);
    };
    HideUnused(Images,ImageCount);
    HideUnused(Lines,LineCount);
    HideUnused(Panels,PanelCount);
}
