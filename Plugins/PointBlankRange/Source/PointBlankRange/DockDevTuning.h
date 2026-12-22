#pragma once

#include "CoreMinimal.h"
#include "Dock04.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Game thread only. The standalone sandbox owns polling and explicit saves.
// Gameplay can read the defaults without touching the filesystem.
namespace DockDev
{
struct FTuning
{
    float Patrol=116, Run=350, Sight=6000, Hearing=1, Reaction=1;
    float Alarm=12, Drill=22, Delivery=180, Camera=4, Loot=1;
};

inline FTuning& Values()
{
    static FTuning Current;
    return Current;
}

inline bool Enabled(const ADock04State& S)
{
#if UE_BUILD_SHIPPING
    return false;
#else
    return S.bDevSandbox;
#endif
}
inline const FTuning& For(const ADock04State& S)
{
    static const FTuning Defaults;
    return Enabled(S)?Values():Defaults;
}

struct FSetting
{
    const TCHAR* Key;
    float FTuning::*Field;
    float Min,Max,Step;
    const TCHAR* Unit;
};

inline constexpr FSetting Settings[]={
    {TEXT("Patrol"),&FTuning::Patrol,60,200,5,TEXT("cm/s")},
    {TEXT("Run"),&FTuning::Run,220,600,10,TEXT("cm/s")},
    {TEXT("Sight"),&FTuning::Sight,300,12000,250,TEXT("cm")},
    {TEXT("Hearing"),&FTuning::Hearing,0,3,.1f,TEXT("range multiplier")},
    {TEXT("Reaction"),&FTuning::Reaction,.1f,4,.1f,TEXT("time multiplier")},
    {TEXT("Alarm"),&FTuning::Alarm,1,120,1,TEXT("seconds")},
    {TEXT("Drill"),&FTuning::Drill,1,180,1,TEXT("seconds")},
    {TEXT("Delivery"),&FTuning::Delivery,5,600,5,TEXT("seconds")},
    {TEXT("Camera"),&FTuning::Camera,.5f,30,.5f,TEXT("seconds")},
    {TEXT("Loot"),&FTuning::Loot,.1f,10,.1f,TEXT("value multiplier")}
};
inline constexpr int Count=UE_ARRAY_COUNT(Settings);

inline const TCHAR* Name(int I) { return Settings[I].Key; }
inline float Read(int I) { return Values().*Settings[I].Field; }
inline FString& Status()
{
    static FString Message;
    return Message;
}

inline void Adjust(int I,int Direction)
{
    if (I<0 || I>=Count || !Direction) return;
    const auto& Item=Settings[I];
    float& V=Values().*Item.Field;
    V=FMath::Clamp(V+Item.Step*Direction,Item.Min,Item.Max);
    Status()=TEXT("Live changes pending save");
}

inline FString TuningPath() { return FPaths::ProjectSavedDir()/(FParse::Param(FCommandLine::Get(),TEXT("NightDevCheck"))?TEXT("Dock04/NightShiftTest.ini"):TEXT("Dock04/NightShift.ini")); }
// Two edits can share a filesystem timestamp. Compare the tiny sandbox
// config itself, including rejected edits, to avoid missing a correction.
inline TOptional<FString>& LastRead()
{
    static TOptional<FString> Snapshot;
    return Snapshot;
}

inline bool Reject(const FString& Problem)
{
    Status()=Problem;
    UE_LOG(LogTemp,Warning,TEXT("NightShift.ini rejected - %s"),*Problem);
    return false;
}

inline bool Save()
{
#if !UE_BUILD_SHIPPING
    const FString File=TuningPath();
    FString Text=TEXT("[NightShift]\n");
    for (int I=0;I<Count;++I)
    {
        const auto& Item=Settings[I];
        const float V=Read(I);
        if (!FMath::IsFinite(V) || V<Item.Min || V>Item.Max)
            return Reject(FString::Printf(TEXT("Invalid %s"),Name(I)));
        Text+=FString::Printf(TEXT("; %s (%g to %g)\n%s=%s\n"),Item.Unit,Item.Min,Item.Max,Item.Key,*FString::SanitizeFloat(V));
    }
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
    if (!FFileHelper::SaveStringToFile(Text,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        return Reject(TEXT("Cannot save NightShift.ini"));
    LastRead()=Text;
    Status()=TEXT("Saved NightShift.ini");
    UE_LOG(LogTemp,Display,TEXT("Night Shift tuning saved %s"),*File);
    return true;
#else
    return false;
#endif
}

inline void Poll(bool Force=false)
{
#if !UE_BUILD_SHIPPING
    static double NextPoll=0;
    const double Now=FPlatformTime::Seconds();
    if (!Force && Now<NextPoll) return;
    NextPoll=Now+.5;
    const FString File=TuningPath();
    if (!IFileManager::Get().FileExists(*File))
    {
        Save();
        return;
    }
    FString Contents;
    if (!FFileHelper::LoadFileToString(Contents,*File))
    {
        Reject(TEXT("Cannot read NightShift.ini"));
        return;
    }
    if (!Force && LastRead().IsSet() && LastRead().GetValue().Equals(Contents,ESearchCase::CaseSensitive)) return;
    LastRead()=Contents;
    TArray<FString> Lines;
    Contents.ParseIntoArrayLines(Lines);
    // Replace the complete snapshot or keep the previous one. This also
    // protects against partial writes while another editor saves the file.
    FTuning Candidate;
    bool Seen[Count]={};
    for (FString& Line:Lines)
    {
        Line.TrimStartAndEndInline();
        if (Line.IsEmpty() || Line.StartsWith(TEXT(";")) || Line.StartsWith(TEXT("#")) || Line==TEXT("[NightShift]")) continue;
        FString Key,Raw;
        if (!Line.Split(TEXT("="),&Key,&Raw))
        {
            Reject(TEXT("Expected key=value"));
            return;
        }
        Key.TrimStartAndEndInline();
        Raw.TrimStartAndEndInline();
        int I=0;
        while (I<Count && !Key.Equals(Name(I),ESearchCase::IgnoreCase)) ++I;
        if (I==Count || Seen[I])
        {
            Reject(FString::Printf(TEXT("Unknown or duplicate key %s"),*Key.Left(32)));
            return;
        }
        const auto& Item=Settings[I];
        float V=0;
        if (!Raw.IsNumeric() || !LexTryParseString(V,*Raw) || !FMath::IsFinite(V) || V<Item.Min || V>Item.Max)
        {
            Reject(FString::Printf(TEXT("Expected %s from %g to %g"),Name(I),Item.Min,Item.Max));
            return;
        }
        Candidate.*Item.Field=V;
        Seen[I]=true;
    }
    for (int I=0;I<Count;++I)
        if (!Seen[I])
        {
            Reject(FString::Printf(TEXT("Missing %s"),Name(I)));
            return;
        }
    Values()=Candidate;
    Status()=TEXT("Loaded NightShift.ini");
    UE_LOG(LogTemp,Display,TEXT("Night Shift tuning reloaded %s"),*File);
#endif
}
}
