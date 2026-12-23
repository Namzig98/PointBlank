#include "DockBank.h"
#include "Kismet/GameplayStatics.h"

#if PLATFORM_WINDOWS
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "PlatformFeatures.h"
#include "Windows/WindowsHWrapper.h"

namespace DockSave
{
enum class EResult { Failed, ShortWrite, Committed };

static bool UsesWindowsFiles()
{
    // Respect any override of Unreal's default file-based save system.
    auto& Features=IPlatformFeaturesModule::Get();
    return Features.GetSaveGameSystem()==Features.IPlatformFeaturesModule::GetSaveGameSystem();
}

static FString WindowsFilename(const FString& Path)
{
    FString Absolute=IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*Path);
    FPaths::MakePlatformFilename(Absolute);
    if (Absolute.Len()<WINDOWS_MAX_PATH || Absolute.StartsWith(TEXT("\\\\?\\"))) return Absolute;
    if (Absolute.StartsWith(TEXT("\\\\"))) return TEXT("\\\\?\\UNC\\")+Absolute.RightChop(2);
    return TEXT("\\\\?\\")+Absolute;
}

// UE's generic Move deletes the destination before the rename. On Windows
// publish a verified sibling in a single same-volume rename instead.
static EResult Replace(const FString& Slot,const TArray<uint8>& Bytes,int32 WriteLength)
{
    if (WriteLength<=0 || WriteLength>Bytes.Num()) return EResult::Failed;
    const FString Directory=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    if (!IFileManager::Get().MakeDirectory(*Directory,true)) return EResult::Failed;
    const FString Target=WindowsFilename(Directory/(Slot+TEXT(".sav")));
    const FString Temp=WindowsFilename(Directory/(FGuid::NewGuid().ToString()+TEXT(".tmp")));
    const auto File=::CreateFileW(*Temp,GENERIC_READ|GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (File==INVALID_HANDLE_VALUE) return EResult::Failed;

    TArray<uint8> Readback;
    Readback.SetNumUninitialized(Bytes.Num());
    unsigned long Written=0,Read=0;
    const bool Verified=::WriteFile(File,Bytes.GetData(),uint32(WriteLength),&Written,nullptr) &&
        ::FlushFileBuffers(File) && ::SetFilePointerEx(File,LARGE_INTEGER{},nullptr,FILE_BEGIN) &&
        ::ReadFile(File,Readback.GetData(),uint32(Bytes.Num()),&Read,nullptr) && Read==Written &&
        Read>0 && FMemory::Memcmp(Readback.GetData(),Bytes.GetData(),Read)==0;
    const bool Closed=::CloseHandle(File)!=0;
    if (Verified && Closed && Read==uint32(Bytes.Num()) &&
        ::MoveFileExW(*Temp,*Target,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return EResult::Committed;
    const bool Removed=::DeleteFileW(*Temp)!=0;
    return Verified && Closed && Removed && Read<uint32(Bytes.Num()) ? EResult::ShortWrite : EResult::Failed;
}

#if !UE_BUILD_SHIPPING
// Only the host's disposable session slots may exercise the short-write path.
static bool TestSlot(const FString& Slot)
{
    const TCHAR* Args=FCommandLine::Get();
    FString Profile;
    if (!FParse::Param(Args,TEXT("SliceShortWrite")) || !FParse::Param(Args,TEXT("SliceIOCheck")) ||
        !FParse::Param(Args,TEXT("Dock04Check")) || !FParse::Param(Args,TEXT("NightCheck")) ||
        !FParse::Param(Args,TEXT("SliceSession")) || !FParse::Value(Args,TEXT("DockProfile="),Profile)) return false;
    const FString Prefix=TEXT("Test_Night_");
    if (!Profile.StartsWith(Prefix) || Profile.Len()!=Prefix.Len()+14 || !Profile.EndsWith(TEXT("_0"))) return false;
    for (int I=Prefix.Len();I<Prefix.Len()+12;++I)
        if (!FChar::IsHexDigit(Profile[I])) return false;
    const FString Local=TEXT("PB_Dock04_")+Profile;
    if (Slot==Local) return true;
    const FString Guest=Local+TEXT("_Guest_");
    FGuid Id;
    return Slot.StartsWith(Guest) && FGuid::ParseExact(Slot.RightChop(Guest.Len()),EGuidFormats::Digits,Id) && Id.IsValid();
}

static void CheckShortWrite(const FString& Slot,const TArray<uint8>& Bytes)
{
    TArray<uint8> Before,After;
    if (!ensureAlways(UGameplayStatics::LoadDataFromSlot(Before,Slot,0) && !Before.IsEmpty() && Before!=Bytes)) return;
    const bool Staged=Replace(Slot,Bytes,Bytes.Num()/2)==EResult::ShortWrite;
    const bool Preserved=UGameplayStatics::LoadDataFromSlot(After,Slot,0) && After==Before;
    ensureAlwaysMsgf(Staged && Preserved,TEXT("Interrupted receipt must leave the full previous profile intact"));
    UE_LOG(LogTemp,Display,TEXT("VS02 short write staged=%d preserved=%d"),Staged,Preserved);
}
#endif
}
#endif

UDockBank* UDockBank::OpenLocal(FString& Slot)
{
    FString Profile;
    FParse::Value(FCommandLine::Get(),TEXT("DockProfile="),Profile);
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) && !Profile.StartsWith(TEXT("Test_"))) return nullptr;
    if (Profile.Len()>48) return nullptr;
    for (TCHAR C : Profile)
        if (!FChar::IsAlnum(C) && C!='_') return nullptr;
    Slot=TEXT("PB_Dock04_")+(Profile.IsEmpty()?FString(TEXT("Local")):Profile);
    return OpenOrCreate(Slot);
}

UDockBank* UDockBank::OpenOrCreate(const FString& Slot)
{
    // Never replace an unreadable existing account with an empty stash.
    return UGameplayStatics::DoesSaveGameExist(Slot,0) ? LoadExisting(Slot) : NewObject<UDockBank>();
}

UDockBank* UDockBank::LoadExisting(const FString& Slot)
{
    return Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Slot,0));
}

bool UDockBank::SaveTo(const FString& Slot,bool SimulateLostAck,bool SimulateShortWrite)
{
    if (!Slot.StartsWith(TEXT("PB_Dock04_"))) return false;
    for (TCHAR C : Slot)
        if (!FChar::IsAlnum(C) && C!='_') return false;
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(this,Bytes) || Bytes.IsEmpty()) return false;
    if (SimulateShortWrite)
    {
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
        if (DockSave::TestSlot(Slot) && DockSave::UsesWindowsFiles()) DockSave::CheckShortWrite(Slot,Bytes);
#endif
        return false;
    }
    bool Written;
#if PLATFORM_WINDOWS
    if (DockSave::UsesWindowsFiles())
        Written=DockSave::Replace(Slot,Bytes,Bytes.Num())==DockSave::EResult::Committed;
    else
#endif
        Written=UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);

    // Only an exact match in the published slot resolves a lost acknowledgement.
    if (Written && !SimulateLostAck) return true;
    TArray<uint8> Stored;
    const bool Matches=UGameplayStatics::LoadDataFromSlot(Stored,Slot,0) && Bytes==Stored;
    if (SimulateLostAck)
        UE_LOG(LogTemp,Display,TEXT("VS02 save readback written=%d matches=%d"),Written,Matches);
    return Matches;
}

bool UDockBank::EnsureSaved(const FString& Slot)
{
    return UGameplayStatics::DoesSaveGameExist(Slot,0) || SaveTo(Slot);
}
