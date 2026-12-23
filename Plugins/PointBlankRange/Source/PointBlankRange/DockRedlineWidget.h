#pragma once
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "DockRedlineWidget.generated.h"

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
    static UTexture2D* LoadArt(const FString& Path,int Width=0,int Height=0);
protected:
    virtual void NativeOnInitialized() override;
private:
    enum class EFace : uint8 { Text, Bold, Headline, Count };
    TSharedPtr<const FCompositeFont> Faces[int32(EFace::Count)];
    FSlateFontInfo Font(EFace Face,float Size) const;
    float Measure(const FString& Value,EFace Face,float Size) const;
    void Write(float X,float Y,const FString& Value,FLinearColor Tint,EFace Face,float Size,int32 Align,int32 Tracking,FVector2D Drop);
    FVector2D Turned(float X,float Y,float Width,float Height) const;
    FVector2D TiltPivot=FVector2D::ZeroVector;
    float TiltAngle=0;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> Board;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PeripheralMask;
    UPROPERTY(Transient) TArray<TObjectPtr<class UImage>> Images;
    UPROPERTY(Transient) TArray<TObjectPtr<class UTextBlock>> Lines;
    UPROPERTY(Transient) TArray<TObjectPtr<class UBackgroundBlur>> Panels;
    int32 ImageCount=0,LineCount=0,PanelCount=0,Layer=0;
    template<class T> T* Place(TArray<TObjectPtr<T>>& Pool,int32& Used,float X,float Y,float Width,float Height);
};
