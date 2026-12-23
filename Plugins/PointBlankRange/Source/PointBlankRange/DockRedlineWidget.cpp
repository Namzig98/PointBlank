#include "DockRedlineWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

UTexture2D* UDockRedlineWidget::LoadArt(const FString& Path,int Width,int Height)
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
    Board=WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget=Board;
    Board->SetRenderTransformPivot(FVector2D::ZeroVector);
    // Barlow Condensed, and Anton leaned to match the logo. Both SIL Open Font License, staged beside the art.
    const TCHAR* Files[]={TEXT("BarlowCondensed-SemiBold"),TEXT("BarlowCondensed-Bold"),TEXT("RiftHeadline")};
    static_assert(UE_ARRAY_COUNT(Files)==int32(EFace::Count));
    for (int32 I=0;I<int32(EFace::Count);++I)
    {
        const FString Path=FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04/Fonts")/(FString(Files[I])+TEXT(".ttf"));
        if (FPaths::FileExists(Path))
            Faces[I]=MakeShared<FStandaloneCompositeFont>(NAME_None,Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        else UE_LOG(LogTemp,Warning,TEXT("Dock UI font missing: %s"),*Path);
    }
}

void UDockRedlineWidget::BeginLayout(float Scale)
{
    ImageCount=LineCount=PanelCount=Layer=0;
    Tilt();
    const float Factor=Scale/FMath::Max(.01f,UWidgetLayoutLibrary::GetViewportScale(this));
    Board->SetRenderScale({Factor,Factor});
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
