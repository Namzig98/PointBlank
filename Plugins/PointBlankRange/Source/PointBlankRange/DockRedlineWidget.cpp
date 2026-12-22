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
#include "Styling/CoreStyle.h"

UTexture2D* UDockRedlineWidget::LoadArt(const FString& Path,int Width,int Height)
{
    FImage Source;
    if (!FImageUtils::LoadImage(*Path,Source)) return nullptr;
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
}

void UDockRedlineWidget::BeginLayout(float Scale,bool Combat)
{
    bCombat=Combat;
    ImageCount=LineCount=PanelCount=Layer=0;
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
    auto* Brush=Place(Images,ImageCount,X,Y,Width,Height);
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

void UDockRedlineWidget::Label(float X,float Y,const FString& Text,FLinearColor Tint,float Size,bool Italic,bool Right,bool Center,bool Heavy,int32 Tracking,float HudRatio)
{
    // A right-justified line ends exactly at X, including when its numeric value changes.
    const bool New=LineCount==Lines.Num();
    auto* Line=Place(Lines,LineCount,Center?X-400:Right?X-520:X,Y,Center?800:520,Size*1.6f);
    if (New)
    {
        Line->SetRenderTransformPivot({1,0});
        Line->SetShadowOffset({0,1});
        Line->SetShadowColorAndOpacity(FLinearColor(0,0,0,.8f));
    }
    // Keep HUD readouts anchored at the top right. Scale after font selection
    // so inventory zoom cannot round the point size or change glyph spacing.
    const float RelativeScale=HudRatio>0?HudRatio:1.f;
    const FVector2D TextScale(RelativeScale,RelativeScale);
    if (Line->GetRenderTransform().Scale!=TextScale) Line->SetRenderScale(TextScale);
    auto Face=FCoreStyle::GetDefaultFontStyle(Italic?TEXT("BlackItalic"):Heavy?TEXT("Black"):TEXT("BoldCondensed"),
        FMath::Max(9,FMath::RoundToInt(Size*.72f)));
    Face.LetterSpacing=Tracking;
    // The live scene can be as bright as the lettering. Keep the inventory glass unoutlined.
    if (bCombat || HudRatio>0) Face.OutlineSettings=FFontOutlineSettings(1,FLinearColor(0,0,0,.52f));
    if (Line->GetFont()!=Face) Line->SetFont(Face);
    const auto Align=Center?ETextJustify::Center:Right?ETextJustify::Right:ETextJustify::Left;
    Line->SetJustification(Align);
    if (Line->GetColorAndOpacity()!=FSlateColor(Tint)) Line->SetColorAndOpacity(FSlateColor(Tint));
    if (Line->GetText().ToString()!=Text) Line->SetText(FText::FromString(Text));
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
