#include "DockSound.h"
#include "Dock04.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Sound/SoundWaveProcedural.h"

namespace DockSound
{
namespace
{
// Original, short mono layers. The weapon report remains the primary sound.
// Cache the waveforms so automatic fire never synthesizes on the audio thread.
enum class EVoice { Stone, Steel, Fibre, Cloth, Count };
constexpr int Rate=24000;
constexpr float Seconds=.26f;
const TArray<int16>& Samples(EVoice Voice)
{
    static TArray<int16> Bank[int(EVoice::Count)];
    auto& Wave=Bank[int(Voice)];
    if (Wave.Num()) return Wave;
    FRandomStream Random(1409+int(Voice));
    float Low=0;
    for (int I=0; I<int(Rate*Seconds); ++I)
    {
        const float T=float(I)/Rate;
        const float Noise=Random.FRandRange(-1.f,1.f);
        Low+=.23f*(Noise-Low);
        auto Ring=[T](float Hz,float Decay,float Delay=0.f)
        {
            const float Age=T-Delay;
            return Age<0 ? 0.f : FMath::Sin(2*PI*Hz*Age)*FMath::Exp(-Decay*Age);
        };
        const float Snap=Noise*FMath::Exp(-140*T);
        float V=0;
        switch (Voice)
        {
        case EVoice::Steel:
            V=.49f*Snap+.24f*Ring(1951,19)+.18f*Ring(3260,31)+.15f*Ring(821,52);
            break;
        case EVoice::Fibre:
            V=.64f*Snap+.32f*Ring(326,59)+.21f*Ring(524,80,.013f)+.49f*Low*FMath::Exp(-33*T);
            break;
        case EVoice::Cloth:
            V=.28f*Snap+.45f*Ring(122,36)+Low*FMath::Exp(-43*T);
            break;
        case EVoice::Stone:
            V=.68f*Snap+.87f*Low*FMath::Exp(-25*T)+.21f*Ring(652,72);
            break;
        case EVoice::Count: checkNoEntry(); break;
        }
        Wave.Add(int16(FMath::Clamp(V,-1.f,1.f)*30000*FMath::Clamp((Seconds-T)*150,0.f,1.f)));
    }
    return Wave;
}

void Play(UWorld& World,FVector Point,EVoice Voice,float Gain)
{
    if (!World.AllowAudioPlayback() || !World.GetGameState() || World.GetNetMode()==NM_DedicatedServer) return;
    auto* Audio=NewObject<UAudioComponent>(World.GetGameState());
    Audio->bAutoActivate=false;
    Audio->bAutoDestroy=true;
    Audio->bAllowSpatialization=true;
    Audio->bOverrideAttenuation=true;
    Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(480,0,0);
    Audio->AttenuationOverrides.FalloffDistance=2300;
    Audio->SetWorldLocation(Point);
    Audio->RegisterComponent();
    auto* Wave=NewObject<USoundWaveProcedural>(Audio);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=Seconds;
    Wave->bLooping=false;
    const auto& Data=Samples(Voice);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*sizeof(int16));
    Audio->SetSound(Wave);
    Audio->SetVolumeMultiplier(Gain);
    Audio->SetPitchMultiplier(FMath::FRandRange(.94f,1.06f));
    Audio->Play();
    Audio->StopDelayed(Seconds+.035f);
}
}

void Contact(UWorld& World,FVector Point,EDockSurface Surface,uint8 Slot)
{
    const EVoice Voice=Surface==EDockSurface::Body?EVoice::Cloth:Surface==EDockSurface::Metal?
        EVoice::Steel:Surface==EDockSurface::Wood?EVoice::Fibre:EVoice::Stone;
    Play(World,Point,Voice,.27f+.04f*Slot);
}
}

namespace
{
constexpr int Takes=6;
constexpr int Rooms=3;
// Bank order matches ArtSource/Audio/mix.py. Dispatch is nested inside the shed.
int ReportRoom(FVector P)
{
    auto Inside=[P](double X0,double X1,double Y0,double Y1,double Roof)
    {
        return P.X>=X0 && P.X<=X1 && P.Y>=Y0 && P.Y<=Y1 && P.Z<Roof;
    };
    if (Inside(1700,4800,4400,7300,460) || Inside(6000,8500,4200,7100,460)
        || Inside(1500,5100,-8100,-5200,460) || Inside(2500,4000,-1500,-700,430) || Inside(1150,2700,-3290,-2290,430)
        || Inside(5340,8380,1180,2490,520)) return 2;
    if (Inside(6000,11000,-8100,-4400,620) || Inside(0,4000,-1500,1500,700) || Inside(4600,8500,-3290,-1380,600)
        || Inside(9000,13000,-1900,1900,690)) return 1;
    return 0;
}
}

void ADock04State::LoadReports()
{
    if (!GetWorld()->AllowAudioPlayback()) return;
    ShotGraph=LoadObject<USoundBase>(nullptr,TEXT("/Game/PointBlank/Audio/Guns/MS_PB_Shot.MS_PB_Shot"));
    for (int Slot=0; Slot<3; ++Slot)
        for (int Room=0; Room<Rooms; ++Room)
            for (int Take=0; Take<Takes; ++Take)
            {
                const FString Name=FString::Printf(TEXT("W%d_%d_%d"),Slot,Room,Take);
                ShotBank.Add(LoadObject<USoundWave>(nullptr,*FString::Printf(
                    TEXT("/Game/PointBlank/Audio/Guns/%s.%s"),*Name,*Name)));
            }
    UE_LOG(LogTemp,Display,TEXT("PB Audio graph=%s loaded=%d"),*GetNameSafe(ShotGraph.Get()),
        ShotBank.FilterByPredicate([](const auto& Wave){ return Wave!=nullptr; }).Num());
}

bool ADock04State::PlayReport(const AActor& Shooter,uint8 Slot,int32 Sequence,bool Local)
{
    if (!GetWorld()->AllowAudioPlayback() || GetNetMode()==NM_DedicatedServer) return true;
    FVector Source=Shooter.GetActorLocation();
    Source.Z+=Shooter.IsA<ACoopOperator>()?50:130;
    const int Room=ReportRoom(Source);
    const int Take=uint32(Sequence)%Takes;
    const int Index=(Slot*Rooms+Room)*Takes+Take;
    if (!ShotGraph || !ShotBank.IsValidIndex(Index) || !ShotBank[Index]) return false;

    bool Blocked=false;
    if (!Local)
    {
        if (auto* PC=GetWorld()->GetFirstPlayerController())
        {
            FVector Listener;
            FRotator View;
            PC->GetPlayerViewPoint(Listener,View);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(DockShot),false,&Shooter);
            Query.AddIgnoredActor(PC->GetViewTarget());
            Blocked=GetWorld()->LineTraceTestByChannel(Listener,Source,ECC_Visibility,Query);
        }
    }
    // Independent voices let room tails survive the next trigger event.
    auto* Audio=NewObject<UAudioComponent>(this);
    Audio->bAutoActivate=false;
    Audio->bAutoDestroy=true;
    Audio->bAllowSpatialization=!Local;
    Audio->bOverrideAttenuation=!Local;
    Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(500,0,0);
    Audio->AttenuationOverrides.FalloffDistance=4700;
    Audio->SetWorldLocation(Source);
    Audio->RegisterComponent();
    Audio->SetSound(ShotGraph);
    Audio->SetObjectParameter(TEXT("Report"),ShotBank[Index]);
    Audio->SetVolumeMultiplier(Local?.74f:Blocked?.21f:.43f);
    if (Blocked)
    {
        Audio->SetLowPassFilterEnabled(true);
        Audio->SetLowPassFilterFrequency(1500.f);
    }
    Audio->Play();
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Audio")))
        UE_LOG(LogTemp,Display,TEXT("PB Audio slot=%d room=%d take=%d local=%d blocked=%d"),Slot,Room,Take,Local,Blocked);
    return true;
}
