#include "DockSound.h"
#include "Dock04.h"
#include "DockFruitMarkers.h"
#include "Components/PointLightComponent.h"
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
enum class EVoice { Stone, Steel, Fibre, Cloth, Chime, Horn, Motor, Bolt, Scanner, Count };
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
        case EVoice::Chime:
            V=.38f*Ring(704,9)+.19f*Ring(1409,13)+.42f*Ring(940,11,.11f);
            break;
        case EVoice::Horn:
            V=(.38f*Ring(413,1)+.26f*Ring(428,1)+.14f*Ring(826,2)+.09f*Ring(1239,2))*FMath::Min(T*60,1.f);
            break;
        case EVoice::Motor:
            V=(.28f*Ring(132,2)+.17f*Ring(396,2)+.16f*Ring(795,3)+.42f*Low+.06f*Noise)
                *(.73f+.27f*FMath::Sin(T*188))*FMath::Min(T*100,1.f);
            break;
        case EVoice::Bolt:
            V=.46f*Ring(88,17)+.23f*Ring(270,24)+.28f*Ring(610,27,.065f)+.65f*Low*FMath::Exp(-12*T);
            break;
        case EVoice::Scanner:
            V=.29f*Ring(1240,28)+.15f*Ring(2480,31)+.34f*Ring(980,26,.12f);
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
    const bool Yard=FMath::Abs(Source.X)>2700 || FMath::Abs(Source.Y)>2000;
    const bool SmallRoom=Source.Y>1200 || (Source.X<-1700 && Source.Y>500) ||
        (Source.X>900 && Source.Z<380);
    const int Room=IsNightShift()?(Yard?0:SmallRoom?2:1):ReportRoom(Source);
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

// Presentation follows replicated events. No new network traffic or AI stimuli.
void ADock04State::TickShiftCues()
{
    using namespace DockSound;
    const float Now=GetServerWorldTimeSeconds();
    const float End=DrillEnds.IsEmpty()?0.f:DrillEnds[0];
    const FVector Safe=FruitCo::Objective_Payroll+FVector(0,0,112);
    if (DeliveryUntil>Now && !bHeardCall) Play(*GetWorld(),FruitCo::Intercom,EVoice::Chime,.65f);
    bHeardCall=DeliveryUntil>0;
    if (bSecurityOff && !bHeardCut) Play(*GetWorld(),FruitCo::SecurityPanel,EVoice::Scanner,.6f);
    bHeardCut=bSecurityOff;
    if (LoadedCount() && !bHeardLoad) Play(*GetWorld(),FruitCo::VanLoading,EVoice::Bolt,.85f);
    bHeardLoad=LoadedCount()!=0;
    if (End>Now && Now>=NextMotor)
    {
        Play(*GetWorld(),Safe,EVoice::Motor,.42f);
        NextMotor=Now+.22f;
    }
    if (LastDrillEnd>0 && End==0 && OpenSafes) Play(*GetWorld(),Safe,EVoice::Bolt,.88f);
    LastDrillEnd=End;
    const bool Changed=SecurityLevel!=LastSignal;
    if (Changed) NextShiftCue=Now;
    if (Changed || SecurityLevel==2)
    {
        const float Power=SecurityLevel==2?480.f+300.f*FMath::Sin(6.f*Now):
            SecurityLevel==3?230.f:0.f;
        for (const auto& Lamp:WarningLights) Lamp->SetIntensity(Power);
    }
    if (Now>=NextShiftCue)
    {
        if (SecurityLevel==2)
        {
            Play(*GetWorld(),FVector(-1780,220,245),EVoice::Horn,.52f);
            Play(*GetWorld(),FVector(1610,0,245),EVoice::Horn,.52f);
        }
        else if (!SecurityLevel)
        {
            Play(*GetWorld(),FVector(160,880,105),EVoice::Scanner,.15f);
            Play(*GetWorld(),FVector(2210,-140,100),EVoice::Motor,.2f);
        }
        NextShiftCue=Now+(SecurityLevel==2?(EscalateAt-Now<4?.65f:1.45f):7.f);
    }
    if ((ClosedRoutes&1) && !(LastBarriers&1))
        Play(*GetWorld(),FruitCo::Shutter_Dock04_4_0x4_2,EVoice::Bolt,.9f);
    if ((ClosedRoutes&2) && !(LastBarriers&2))
        Play(*GetWorld(),FruitCo::Shutter_Ripening3_2_6x2_8,EVoice::Bolt,.9f);
    LastSignal=SecurityLevel;
    LastBarriers=ClosedRoutes;
}
