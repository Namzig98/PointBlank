#pragma once
#include "Blueprint/UserWidget.h"
#include "DockRedlineWidget.generated.h"

// Hit-test invisible UMG surface shared by the Combat, Inventory and After Action views.
UCLASS()
class UDockRedlineWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void BeginLayout(float Scale,bool Combat);
    void FinishLayout();
    void Suppression(float Width,float Height,float Amount);
    void Image(UTexture2D* Texture,float X,float Y,float Width,float Height,FLinearColor Tint=FLinearColor::White,
        float Angle=0,FVector2D Mirror=FVector2D(1,1));
    void Label(float X,float Y,const FString& Text,FLinearColor Tint,float Size,bool Italic=false,bool Right=false,
        bool Center=false,bool Heavy=false,int32 Tracking=0,float HudRatio=0);
    void Blur(float X,float Y,float Width,float Height);
    static UTexture2D* LoadArt(const FString& Path,int Width=0,int Height=0);
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> Board;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PeripheralMask;
    UPROPERTY(Transient) TArray<TObjectPtr<class UImage>> Images;
    UPROPERTY(Transient) TArray<TObjectPtr<class UTextBlock>> Lines;
    UPROPERTY(Transient) TArray<TObjectPtr<class UBackgroundBlur>> Panels;
    bool bCombat=false;
    int32 ImageCount=0,LineCount=0,PanelCount=0,Layer=0;
    template<class T> T* Place(TArray<TObjectPtr<T>>& Pool,int32& Used,float X,float Y,float Width,float Height);
};
