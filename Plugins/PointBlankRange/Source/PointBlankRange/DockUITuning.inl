// Local development controls shared by the sandbox and the actual Dock HUD.
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace
{
struct FDockUI
{
    struct FSetting
    {
        const TCHAR* Key;
        const TCHAR* Label;
        int Min,Max,Default;
        int Value=Default;
        float Factor() const { return Value*.01f; }
    };
    enum { Hud,Inset,Shade,HealthWidth,Pack,Labels,Veil,Tiles,Icons,Count };
    FSetting Rows[Count]={
        {TEXT("HUD"),TEXT("HUD size"),70,130,85},
        {TEXT("Inset"),TEXT("Edge spacing"),45,175,88},
        {TEXT("Shade"),TEXT("HUD shadow"),0,150,0},
        {TEXT("HealthWidth"),TEXT("Health length"),60,145,100},
        {TEXT("Pack"),TEXT("Inventory size"),75,115,90},
        {TEXT("Labels"),TEXT("Inventory text"),85,110,85},
        {TEXT("Veil"),TEXT("Panel shade"),0,100,20},
        {TEXT("Tiles"),TEXT("Slot opacity"),0,100,25},
        {TEXT("Icons"),TEXT("Loot size"),60,100,75}
    };
    bool Visible=false;
    int Selected=0;
    FString Status;
    const FString Path=FPaths::ProjectSavedDir()/TEXT("RiftUI/Tuning.ini");
    FDateTime Stamp=FDateTime::MinValue();
    double NextPoll=0;

    float operator[](int Index) const { return Rows[Index].Factor(); }
    void Refresh()
    {
#if !UE_BUILD_SHIPPING
        const double Now=FPlatformTime::Seconds();
        if (Now<NextPoll) return;
        NextPoll=Now+.25;
        const auto Modified=IFileManager::Get().GetTimeStamp(*Path);
        if (Modified==Stamp || Modified==FDateTime::MinValue()) return;
        TArray<FString> Lines;
        if (!FFileHelper::LoadFileToStringArray(Lines,*Path)) return;
        for (auto& Row : Rows)
        {
            for (const auto& Line : Lines)
            {
                FString Key,Number;
                int Value=Row.Default;
                if (Line.Split(TEXT("="),&Key,&Number) && Key.TrimStartAndEnd().Equals(Row.Key) &&
                    LexTryParseString(Value,*Number.TrimStartAndEnd()))
                    Row.Value=FMath::Clamp(Value,Row.Min,Row.Max);
            }
        }
        Stamp=Modified;
        Status=TEXT("Loaded");
#endif
    }
    bool Handle(const FInputKeyEventArgs& Event)
    {
        const auto Key=Event.Key;
        const bool Press=Event.Event==IE_Pressed;
        if (Key==EKeys::F7)
        {
            if (Press) Visible=!Visible;
            return true;
        }
        if (!Visible) return false;
        if (Key==EKeys::Enter || Key==EKeys::BackSpace)
        {
            if (!Press) return true;
            if (Key==EKeys::BackSpace)
            {
                for (auto& Row : Rows) Row.Value=Row.Default;
                Status=TEXT("Defaults *");
                return true;
            }
            FString Data=TEXT("[DockUI]\n");
            for (const auto& Row : Rows) Data+=FString::Printf(TEXT("%s=%d\n"),Row.Key,Row.Value);
            if (FFileHelper::SaveStringToFile(Data,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            {
                Stamp=IFileManager::Get().GetTimeStamp(*Path);
                Status=TEXT("Saved");
            }
            else Status=TEXT("Save failed");
            return true;
        }
        const int Move=Key==EKeys::Down?1:Key==EKeys::Up?-1:0;
        const int Delta=Key==EKeys::Right?1:Key==EKeys::Left?-1:0;
        if (!Move && !Delta) return false;
        if (Press || Event.Event==IE_Repeat)
        {
            Selected=(Selected+Move+Count)%Count;
            auto& Row=Rows[Selected];
            if (Delta)
            {
                Row.Value=FMath::Clamp(Row.Value+Delta,Row.Min,Row.Max);
                Status=TEXT("Preview *");
            }
        }
        return true;
    }
};
FDockUI& DockUI()
{
    static FDockUI Settings;
    return Settings;
}
}
