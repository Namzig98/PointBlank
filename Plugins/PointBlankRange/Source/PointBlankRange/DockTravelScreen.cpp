#include "DockTravelScreen.h"
#include "Dock04.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "MoviePlayer.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
TSharedPtr<FSlateDynamicImageBrush> ReadPlate(const TCHAR* Path)
{
    const FName Name(*(FPaths::ProjectDir()/Path));
    const auto Size=FSlateApplication::Get().GetRenderer()->GenerateDynamicImageResource(Name);
    if (Size.X<=0 || Size.Y<=0)
    {
        UE_LOG(LogTemp,Warning,TEXT("Dock loading artwork unavailable %s"),Path);
        return {};
    }
    return MakeShared<FSlateDynamicImageBrush>(Name,FVector2f(Size.X,Size.Y));
}
}

// No UObject, world, font asset or streaming lookups on the loading thread.
// Only the viewport copy receives new status text, always from the game thread.
class SDockTravelCard final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SDockTravelCard) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,uint8 Job,TSharedPtr<FSlateDynamicImageBrush> Art,TSharedPtr<FSlateDynamicImageBrush> Mark)
    {
        Photo=MoveTemp(Art);
        Wordmark=MoveTemp(Mark);
        Heading=Job==6?TEXT("NIGHT SHIFT"):Job==5?TEXT("KILLHOUSE"):TEXT("GARAGE");
        Place=Job==6?TEXT("DOCK  04     /     FRUIT CO."):Job==5?TEXT("TUTORIAL     /     LIVE FIRE"):TEXT("SAFEHOUSE     /     DISPATCH");
        Brief=Job==6?TEXT("Steal the payroll and get back to the van."):
            Job==5?TEXT("Clear the rooms and extract the marked bills."):
            TEXT("Choose a job at the table. Ready up at the van.");
        Phase=TEXT("LOADING");
        SetVisibility(EVisibility::HitTestInvisible);
        SetCanTick(false);
        ForceVolatile(true);
    }

    void Update(const FString& Label,int Ready,int Total)
    {
        Phase=Label;
        Crew=Total>1?FString::Printf(TEXT("CREW     %02d / %02d"),Ready,Total):FString();
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1280,720); }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Draw,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2f Size=G.GetLocalSize();
        const float W=Size.X,H=Size.Y,K=FMath::Min(W/1280.f,H/720.f);
        if (K<=0) return Layer;
        const float X=70*K,Y=H-263*K;
        auto Area=[&](float Left,float Top,float Width,float Height)
        {
            return G.ToPaintGeometry(FVector2f(Width,Height),FSlateLayoutTransform(FVector2f(Left,Top)));
        };
        const FLinearColor Paper(.99f,.90f,.75f),Amber(1.f,.49f,.092f),Signal(1.f,.115f,.042f);
        auto Box=[&](const FPaintGeometry& Rect,const FLinearColor& Color,const FSlateBrush* Brush=nullptr)
        {
            FSlateDrawElement::MakeBox(Draw,Layer++,Rect,Brush?Brush:FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
        };
        auto Text=[&](float L,float T,float Points,const FString& Value,const FLinearColor& Color,bool Bold=true)
        {
            const auto Font=FCoreStyle::GetDefaultFontStyle(Bold?TEXT("Bold"):TEXT("Regular"),FMath::Max(8,FMath::RoundToInt(K*Points)));
            FSlateDrawElement::MakeText(Draw,Layer++,Area(L,T,W-L,H-T),Value,Font,ESlateDrawEffect::None,Color);
        };
        Box(Area(0,0,W,H),FLinearColor(.008f,.013f,.019f));
        if (Photo)
        {
            const float Ratio=Photo->ImageSize.X/Photo->ImageSize.Y;
            const float PW=FMath::Max(W,H*Ratio),PH=PW/Ratio;
            Box(Area((W-PW)*.5f,(H-PH)*.5f,PW,PH),FLinearColor(.82f,.84f,.88f),Photo.Get());
        }
        auto Shade=[&](float A){return FLinearColor(.003f,.006f,.012f,A);};
        FSlateDrawElement::MakeGradient(Draw,Layer++,Area(0,0,W,H),{
            FSlateGradientStop(FVector2f(0,0),Shade(.52f)),FSlateGradientStop(FVector2f(0,H*.32f),Shade(.035f)),
            FSlateGradientStop(FVector2f(0,H*.57f),Shade(.17f)),FSlateGradientStop(FVector2f(0,H*.85f),Shade(.92f)),
            FSlateGradientStop(FVector2f(0,H),Shade(1.f))},Orient_Horizontal);
        FSlateDrawElement::MakeGradient(Draw,Layer++,Area(0,0,W,H),{
            FSlateGradientStop(FVector2f(0,0),Shade(.77f)),FSlateGradientStop(FVector2f(W*.56f,0),Shade(.04f)),
            FSlateGradientStop(FVector2f(W,0),Shade(.075f))},Orient_Vertical);
        if (Wordmark) Box(Area(X,42*K,179*K,179*K*Wordmark->ImageSize.Y/Wordmark->ImageSize.X),FLinearColor::White,Wordmark.Get());
        Text(X,Y,14,Place,Amber);
        Text(X-3*K,Y+18*K,54,Heading,Paper);
        Text(X,Y+112*K,16,Brief,Paper,false);
        const float Base=H-88*K;
        Box(Area(X,Base,W-2*X,1.5f*K),FLinearColor(.72f,.65f,.56f,.35f));
        Box(Area(X,Base,89*K,2*K),Signal);
        const int Cycle=int(FMath::Fmod(FPlatformTime::Seconds()*5.,3.));
        for (int I=0;I<3;++I)
        {
            const float Start=X+(4+I*10)*K;
            TArray<FVector2f> Ends{FVector2f(Start,Base+44*K),FVector2f(Start+7*K,Base+25*K)};
            FSlateDrawElement::MakeLines(Draw,Layer++,G.ToPaintGeometry(),Ends,ESlateDrawEffect::None,
                Cycle==I?Paper:Signal,true,4.f*K);
        }
        Text(X+48*K,Base+22*K,14,Phase,Paper);
        if (!Crew.IsEmpty()) Text(W-X-140*K,Base+22*K,14,Crew,Amber);
        return Layer;
    }
private:
    FString Heading,Place,Brief,Phase,Crew;
    TSharedPtr<FSlateDynamicImageBrush> Photo,Wordmark;
};

void UDockTravelScreen::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (!FApp::CanEverRender() || IsRunningCommandlet() || IsRunningDedicatedServer()) return;
    const TCHAR* Cmd=FCommandLine::Get();
    bEnabled=FString(Cmd).Contains(TEXT("PointBlankRange.Dock04Mode")) || FString(Cmd).Contains(TEXT("-DockProfile="));
#if !WITH_EDITOR
    int32 Bay;
    bEnabled|=!FParse::Param(Cmd,TEXT("RangeCheck")) && !FParse::Value(Cmd,TEXT("RangeBay="),Bay);
#endif
    GetGameInstance()->OnNotifyPreClientTravel().AddUObject(this,&UDockTravelScreen::Travel);
    FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this,&UDockTravelScreen::Prepare);
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this,&UDockTravelScreen::Loaded);
}

void UDockTravelScreen::Deinitialize()
{
    Dismiss();
    GetGameInstance()->OnNotifyPreClientTravel().RemoveAll(this);
    FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    Photo.Reset();
    Wordmark.Reset();
    Super::Deinitialize();
}

void UDockTravelScreen::SetDestination(uint8 Job)
{
    if (Job==Destination) return;
    Dismiss();
    const bool DifferentPlate=!Photo || (Job==6)!=(Destination==6);
    Destination=Job;
    if (!Wordmark) Wordmark=ReadPlate(TEXT("Plugins/PointBlankRange/Resources/Dock04/Wordmark.png"));
    if (DifferentPlate) Photo=ReadPlate(Job==6?TEXT("Docs/Art/Style-B/Compound-Firefight.png"):TEXT("Docs/Art/Style-B/Garage.png"));
    UE_LOG(LogTemp,Display,TEXT("DockScreen job=%d art=%d mark=%d"),Job,Photo.IsValid(),Wordmark.IsValid());
}

TSharedPtr<SDockTravelCard> UDockTravelScreen::MakeCard() const
{
    return SNew(SDockTravelCard,Destination,Photo,Wordmark);
}

void UDockTravelScreen::Travel(const FString& URL,ETravelType,bool)
{
    if (!URL.Contains(TEXT("Dock04Mode")) || !FSlateApplication::IsInitialized()) return;
    bEnabled=true;
    SetDestination(URL.Contains(TEXT("NightShift"))?6:URL.Contains(TEXT("Killhouse"))?5:0);
}

void UDockTravelScreen::Prepare(const FWorldContext& Context,const FString& Map)
{
    if (Context.OwningGameInstance!=GetGameInstance() || !bEnabled || !FSlateApplication::IsInitialized()) return;
    Dismiss();
    bPreparing=Map.EndsWith(TEXT("/Entry"));
    if (!bPreparing) return;
    if (Destination==255) SetDestination(0);
    if (IsMoviePlayerEnabled() && GetMoviePlayer() && !GetMoviePlayer()->IsMovieCurrentlyPlaying())
    {
        FLoadingScreenAttributes Params;
        Params.bAutoCompleteWhenLoadingCompletes=true;
        Params.bMoviesAreSkippable=false;
        Params.WidgetLoadingScreen=MakeCard();
        GetMoviePlayer()->SetupLoadingScreen(Params);
        UE_LOG(LogTemp,Display,TEXT("DockScreen blocking job=%d"),Destination);
    }
}

void UDockTravelScreen::Loaded(UWorld* World)
{
    if (!bPreparing || (World && World->GetGameInstance()!=GetGameInstance())) return;
    bPreparing=false;
    if (!World || (World->GetAuthGameMode() && !World->GetAuthGameMode<ADock04Mode>()))
    {
        Dismiss();
        return;
    }
    Show(Destination);
}

void UDockTravelScreen::Show(uint8 Job)
{
    if (!FApp::CanEverRender() || !FSlateApplication::IsInitialized()) return;
    auto* Viewport=GetGameInstance()->GetGameViewportClient();
    if (!Viewport) return;
    SetDestination(Job);
    if (Overlay && Viewport==Attached.Get()) return;
    Dismiss();
    Overlay=MakeCard();
    Attached=Viewport;
    Viewport->AddViewportWidgetContent(Overlay.ToSharedRef(),10000);
}

void UDockTravelScreen::Status(const FString& Phase,int Ready,int Total)
{
    if (Overlay) Overlay->Update(Phase,Ready,Total);
}

void UDockTravelScreen::Dismiss()
{
    if (Overlay && Attached.IsValid()) Attached->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Overlay.Reset();
    Attached.Reset();
}
