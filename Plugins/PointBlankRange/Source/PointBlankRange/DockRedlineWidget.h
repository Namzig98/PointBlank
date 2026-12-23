#pragma once
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DockRedlineWidget.generated.h"

// Decode once per local game instance. Menus, raids and returns replace the HUD,
// but must not re-read the same files or hand world objects to the loading thread.
UCLASS()
class UDockRedlineAssets final : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    enum class EArt : uint8 { Pistol, Carbine, Rifle, Daypack, Armor, Cash, Ledger, Phone, Watch, Halo, Passport, Drive, Ingot, Cigars, Sapphire, Chip, Freight, GoldBars, LongCase, Manager, OffBooksCash, Stained, CustomsSeal, CashTips, ColdShipment, Manifest, Relay, SilverBars, StolenJewels, SealedKilo, Bonds, CipherKit,
        Logo, Slash, Sliver, Rip, RiftOpen, RiftInside, Edge, Key, KeyWide, Glow, Bundle, Stamp,
        Plan, RouteStaff, RouteLoading, RouteReefer, Duffel3, Duffel4, Case, Mat, ReceiptLong, ReceiptShort,
        IconVan, IconBag, IconVest, IconTrauma, IconInjector, IconPick, IconAmmo, IconSeen, IconHidden, IconDown, IconDead, IconDrill, IconPayroll, Count };
    bool Warm();
    virtual void Deinitialize() override;
private:
    friend class UDockRedlineWidget;
    enum class EFace : uint8 { Text, Bold, Headline, Count };
    TSharedPtr<const FCompositeFont> Faces[int32(EFace::Count)];
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Icons;
    static UTexture2D* LoadArt(const FString& Path,int Width,int Height);
};

// Hit-test invisible UMG surface shared by the Combat, Inventory and After Action views.
UCLASS()
class UDockRedlineWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void BeginLayout(float Scale);
    void FinishLayout();
    void Suppression(float Width,float Height,float Amount);
    void Image(UTexture2D* Texture,float X,float Y,float Width,float Height,FLinearColor Tint=FLinearColor::White,
        float Angle=0,FVector2D Mirror=FVector2D(1,1));
    void Label(float X,float Y,const FString& Text,FLinearColor Tint,float Size,bool Italic=false,bool Right=false,
        bool Center=false,bool Heavy=false,int32 Tracking=0);
    // Logo lettering. Y is the top of the capitals and Size is their height. Align: 0 left, 1 center, 2 right.
    void Headline(float X,float Y,const FString& Text,FLinearColor Tint,float Size,int32 Align=0);
    // Widths in layout units, so keys, meters and wrapped lines can sit beside words.
    float TextWidth(const FString& Text,float Size,bool Heavy=false);
    float HeadlineWidth(const FString& Text,float Size);
    // Everything drawn until the next call turns together around a point, like a sheet of paper on a table.
    void Tilt(FVector2D Pivot=FVector2D::ZeroVector,float Degrees=0);
    void Blur(float X,float Y,float Width,float Height);
    bool BindAssets(TArray<TObjectPtr<UTexture2D>>& OutIcons);
protected:
    virtual void NativeOnInitialized() override;
private:
    using EFace=UDockRedlineAssets::EFace;
    TSharedPtr<const FCompositeFont> Faces[int32(EFace::Count)];
    FSlateFontInfo Font(EFace Face,float Size) const;
    float Measure(const FString& Value,EFace Face,float Size) const;
    void Write(float X,float Y,const FString& Value,FLinearColor Tint,EFace Face,float Size,int32 Align,int32 Tracking,FVector2D Drop);
    FVector2D Turned(float X,float Y,float Width,float Height) const;
    FVector2D TiltPivot=FVector2D::ZeroVector;
    float TiltAngle=0;
    UPROPERTY(Transient) TObjectPtr<class UScaleBox> LayoutBox;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> Board;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PeripheralMask;
    UPROPERTY(Transient) TArray<TObjectPtr<class UImage>> Images;
    UPROPERTY(Transient) TArray<TObjectPtr<class UTextBlock>> Lines;
    UPROPERTY(Transient) TArray<TObjectPtr<class UBackgroundBlur>> Panels;
    int32 ImageCount=0,LineCount=0,PanelCount=0,Layer=0;
    template<class T> T* Place(TArray<TObjectPtr<T>>& Pool,int32& Used,float X,float Y,float Width,float Height);
};
