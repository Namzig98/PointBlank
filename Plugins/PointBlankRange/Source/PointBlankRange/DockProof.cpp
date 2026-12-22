#include "DockProof.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "DockRedlineWidget.h"
#include "Styling/CoreStyle.h"

namespace DockProofStyle
{
    FLinearColor Hex(const TCHAR* Value) { return FLinearColor::FromSRGBColor(FColor::FromHex(Value)); }
    const FLinearColor Paper=Hex(TEXT("FFF2DF")), Steel=Hex(TEXT("D4D2C8")), Gold=Hex(TEXT("FFD180")),
        Night=Hex(TEXT("101215")), Rule=FLinearColor(1,1,1,.15f);
}


UCanvasPanelSlot* UDockProof::Place(UWidget* Child,float X,float Y,float W,float H)
{
    using namespace DockProofStyle;
    auto* Layout=Board->AddChildToCanvas(Child);
    Layout->SetPosition({X,Y});
    Layout->SetSize({W,H});
    return Layout;
}

void UDockProof::Image(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint)
{
    using namespace DockProofStyle;
    auto* Layer=WidgetTree->ConstructWidget<UImage>();
    if (Name)
    {
        const FString Key(Name);
        auto& Texture=Art.FindOrAdd(Key);
        if (!Texture)
        {
            const FString File=Key==TEXT("Scene") ? FPaths::ProjectDir()/TEXT("Docs/Art/Style-B/Compound-Firefight.png") :
                FPaths::ProjectPluginsDir()/TEXT("PointBlankRange/Resources/Dock04")/(Key+TEXT(".png"));
            Texture=UDockRedlineWidget::LoadArt(File,int32(W),int32(H));
            if (!ensureMsgf(Texture,TEXT("Missing proof artwork %s"),*File)) return;
        }
        Layer->SetBrushFromTexture(Texture);
    }
    Layer->SetColorAndOpacity(Tint);
    Place(Layer,X,Y,W,H);
}

void UDockProof::Rect(float X,float Y,float W,float H,FLinearColor Tint)
{
    using namespace DockProofStyle;
    Image(nullptr,X,Y,W,H,Tint);
}

UTextBlock* UDockProof::Label(const TCHAR* Text,float X,float Y,float W,float H,int Size,
    FLinearColor Ink,bool Right,FName Weight,int Tracking)
{
    using namespace DockProofStyle;
    auto* Line=WidgetTree->ConstructWidget<UTextBlock>();
    auto Face=FCoreStyle::GetDefaultFontStyle(Weight,Size);
    Face.LetterSpacing=Tracking;
    Line->SetFont(Face);
    Line->SetColorAndOpacity(FSlateColor(Ink));
    Line->SetShadowColorAndOpacity(FLinearColor(0,0,0,.7f));
    Line->SetShadowOffset({0,1});
    Line->SetText(FText::FromString(Text));
    if (Right) Line->SetJustification(ETextJustify::Right);
    Place(Line,X,Y,W,H);
    return Line;
}

void UDockProof::Panel(float X,float W)
{
    using namespace DockProofStyle;
    auto* Blur=WidgetTree->ConstructWidget<UBackgroundBlur>();
    Blur->SetBlurStrength(9.f);
    Place(Blur,X,130,W,550);
    Image(TEXT("Proof/Glass"),X,130,W,550);
}

void UDockProof::Item(float X,float Y,float W,float H,FLinearColor Tint,bool Cash)
{
    using namespace DockProofStyle;
    if (Cash) Image(TEXT("Proof/CashTile"),X,Y,W,H);
    else Rect(X,Y,W,H,FLinearColor(.03f,.032f,.036f,.30f));
    Rect(X,Y,W,1,Tint);
    Rect(X,Y+H-1,W,1,Tint);
    Rect(X,Y,1,H,Tint);
    Rect(X+W-1,Y,1,H,Tint);
}

void UDockProof::Equipment()
{
    using namespace DockProofStyle;
    Panel(20,318);
    Image(TEXT("Proof/Equipment"),29,153,210,48);
    Label(TEXT("OPERATOR A"),188,159,131,24,11,Steel,true,TEXT("BoldCondensed"),65);
    Image(TEXT("Operator"),50,183,259,487,FLinearColor(0.04f,.045f,.05f,.72f));
    auto Cap=[this](const TCHAR* Text,float X,float Y,float W,bool Active=false)
    {
        Image(TEXT("Proof/Tab"),X,Y,W,21,Active?Gold:Hex(TEXT("343537")));
        Label(Text,X+7,Y+1,W-7,20,10,Active?Night:Paper,false,TEXT("BoldCondensed"),55);
    };
    Cap(TEXT("BODY ARMOR"),119,267,110);
    Item(119,288,120,99,Rule);
    Image(TEXT("Proof/Hatch"),119,288,120,99);
    Image(TEXT("Armor"),150,302,58,58,FLinearColor(1,1,1,.47f));
    Label(TEXT("Empty"),159,365,72,21,10,Steel,true);
    auto Weapon=[this](int X,int Y,int W,int H,const TCHAR* Name,const TCHAR* Icon,
        int Top,int Height,const TCHAR* Key,const TCHAR* Ammo,bool Active)
    {
        Item(X,Y,W,H,Active?Gold:Rule);
        if (Active) Rect(X,Y,W,H,FLinearColor(1,.43f,.05f,.075f));
        Label(Name,X+8,Y+5,W-10,20,11,Paper);
        const int Width=W<120?62:W-12;
        const int Left=X+(W-Width)/2;
        Image(Icon,Left+2,Y+Top+4,Width,Height,FLinearColor(0,0,0,.46f));
        Image(Icon,Left,Y+Top,Width,Height,FLinearColor(1.45f,1.45f,1.45f));
        Item(X+7,Y+H-25,19,19,Rule);
        Label(Key,X+12,Y+H-25,17,20,10,Steel);
        Label(Ammo,X+20,Y+H-29,W-28,26,14,Paper,true,TEXT("BlackItalic"));
    };
    Cap(TEXT("IN HAND"),33,399,76,true);
    Weapon(33,420,184,97,TEXT("5.56 Carbine"),TEXT("Carbine"),25,46,TEXT("2"),TEXT("24 /30"),true);
    Cap(TEXT("ON BACK"),33,529,76);
    Weapon(33,550,184,91,TEXT("7.62 Rifle"),TEXT("Rifle"),24,43,TEXT("3"),TEXT("30 /30"),false);
    Cap(TEXT("HOLSTER"),225,399,76);
    Weapon(225,420,101,97,TEXT("Pistol"),TEXT("Pistol"),23,49,TEXT("1"),TEXT("15 /15"),false);
}

void UDockProof::Backpack()
{
    using namespace DockProofStyle;
    Panel(343,341);
    Image(TEXT("Proof/Backpack"),350,153,210,48);
    Label(TEXT("07 / 12 CELLS"),525,159,142,24,11,Steel,true,TEXT("BoldCondensed"),60);
    Image(TEXT("Daypack"),360,222,51,57);
    Label(TEXT("Daypack"),427,226,140,24,14,Paper);
    Label(TEXT("5 cells free"),427,253,145,22,11,Steel);
    Label(TEXT("4 \u00D7 3"),565,226,102,44,24,FLinearColor(1,1,1,.33f),true,TEXT("BlackItalic"));
    Rect(360,298,307,1,Rule);
    for (int i=7;i<12;++i) Item(360+77*(i%4),331+77*(i/4),74,74,Rule);
    Item(360,331,228,151,Rule,true);
    Label(TEXT("Cash shipment"),368,336,186,24,11,Paper);
    Image(TEXT("Cash"),408,369,133,89);
    Label(TEXT("$18,000"),438,456,142,24,12,Gold,true,TEXT("Bold"),35);
    Item(591,331,74,74,Rule,true);
    Label(TEXT("Watch"),599,335,62,20,10,Paper);
    Image(TEXT("Watch"),616,351,24,36);
    Label(TEXT("$1,200"),592,384,67,18,10,Gold,true);
    Rect(360,582,307,1,Rule);
    Label(TEXT("CARRIED VALUE"),360,599,160,25,11,Steel,false,TEXT("BoldCondensed"),55);
    Label(TEXT("$19,200"),514,596,153,30,15,Gold,true,TEXT("Bold"),45);
}

void UDockProof::NativeOnInitialized()
{
    using namespace DockProofStyle;
    Super::NativeOnInitialized();
    auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();
    WidgetTree->RootWidget=Fit;
    Fit->SetStretch(EStretch::ScaleToFit);
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();
    Size->SetWidthOverride(1440);
    Size->SetHeightOverride(810);
    Fit->SetContent(Size);
    Board=WidgetTree->ConstructWidget<UCanvasPanel>();
    Size->SetContent(Board);
    // Extend the matte past the design bounds on taller and ultrawide screens.
    // Only the inspection window at right can expose the live game.
    Rect(-1440,-810,4320,891,Night);
    Rect(-1440,729,4320,891,Night);
    Rect(-1440,81,2168,648,Night);
    Rect(1432,81,1448,648,Night);
    const auto Accent=Hex(TEXT("FC5832"));
    for (int X : {0,720})
    {
        Rect(X+24,30,4,28,X?Accent:Steel);
        Label(X?TEXT("02    UNREAL  /  UMG"):TEXT("01    REDLINE  /  CONCEPT"),X+44,30,405,32,16,Paper,false,TEXT("BlackItalic"),35);
    }
    Mode=Label(TEXT("MATCHED SCENE"),1150,34,260,26,11,Gold,true,TEXT("BoldCondensed"),90);
    // Clip identical slices of the 1440 x 810 composition. Only the left pane is a capture.
    auto* Root=Board.Get();
    for (int X : {0,720})
    {
        auto* Clip=WidgetTree->ConstructWidget<UCanvasPanel>();
        Place(Clip,X+8,81,704,648);
        Clip->SetClipping(EWidgetClipping::ClipToBoundsAlways);
        Board=Clip;
        auto* Page=WidgetTree->ConstructWidget<UCanvasPanel>();
        Place(Page,0,-81,1440,810);
        Board=Page;
        if (!X) Image(TEXT("Proof/Reference"),0,0,1440,810);
        else
        {
            Sample=WidgetTree->ConstructWidget<UCanvasPanel>();
            Place(Sample,0,0,1440,810);
            Board=Sample;
            Image(TEXT("Scene"),0,0,1440,810);
            Rect(0,0,1440,810,FLinearColor(.004f,.006f,.009f,.36f));
            Board=Page;
            Equipment();
            Backpack();
        }
        Board=Root;
    }
    Rect(0,728,1440,1,Rule);
    Label(TEXT("F6    SANDBOX INVENTORY       /       F8    SWITCH BACKGROUND"),28,756,890,30,12,Steel,false,TEXT("BoldCondensed"),45);
    Label(TEXT("EQUIPMENT   +   PACK      /      VISUAL STUDY"),920,757,490,30,11,Steel,true,TEXT("BoldCondensed"),55);
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UDockProof::ToggleScene()
{
    using namespace DockProofStyle;
    const bool Live=Sample->GetVisibility()!=ESlateVisibility::Collapsed;
    Sample->SetVisibility(Live?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    Mode->SetText(FText::FromString(Live?TEXT("LIVE SANDBOX"):TEXT("MATCHED SCENE")));
}
