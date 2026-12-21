#pragma once
#include "Blueprint/UserWidget.h"
#include "DockProof.generated.h"

// Standalone art review only. Inventory transactions remain on ADock04Controller.
UCLASS()
class UDockProof : public UUserWidget
{
    GENERATED_BODY()
public:
    void ToggleScene();
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> Board;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> Sample;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> Mode;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<class UTexture2D>> Art;
    class UCanvasPanelSlot* Place(UWidget* Child,float X,float Y,float W,float H);
    void Image(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint=FLinearColor::White);
    void Rect(float X,float Y,float W,float H,FLinearColor Tint);
    void Panel(float X,float W);
    void Item(float X,float Y,float W,float H,FLinearColor Tint,bool Cash=false);
    class UTextBlock* Label(const TCHAR* Text,float X,float Y,float W,float H,int Size,
        FLinearColor Ink,bool Right=false,FName Weight=TEXT("BoldCondensed"),int Tracking=0);
    void Equipment();
    void Backpack();
};
