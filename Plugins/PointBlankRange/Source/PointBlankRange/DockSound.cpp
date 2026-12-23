#include "DockSound.h"
#include "CombatLab.h"
#include "Dock04.h"
#include "Dock04Layout.h"
#include "DockGuard.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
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
enum class EVoice { Stone, Steel, Fibre, Cloth, Chime, Horn, Motor, Bolt, Scanner, Crack, Plate, Wound, Heart, Pressure, Whistle,
    Sole, Boot, Grate, Release, Seat, Latch, Departure, Yard, Vent, Shop, Idle, Mark, Count };
constexpr int Rate=24000;
bool Outside(FVector P) { return FMath::Abs(P.X)>2700 || FMath::Abs(P.Y)>2000 || P.Z>=920; }
bool Bed(EVoice Voice) { return Voice>=EVoice::Yard && Voice<=EVoice::Shop; }
bool Step(EVoice Voice) { return Voice>=EVoice::Sole && Voice<=EVoice::Grate; }
bool TraceMix()
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("Dock04Audio"));
    return Enabled;
}
const TArray<int16>& Samples(EVoice Voice)
{
    static TArray<int16> Bank[int(EVoice::Count)];
    auto& Wave=Bank[int(Voice)];
    if (Wave.Num()) return Wave;
    FRandomStream Random(1409+int(Voice));
    const float Seconds=Bed(Voice)?2.4f:Voice==EVoice::Idle?1.32f:Voice==EVoice::Motor?.81f:.26f;
    Wave.Reserve(int(Rate*Seconds));
    float Low=0,Slow=0,Sub=0;
    for (int I=0; I<int(Rate*Seconds); ++I)
    {
        const float T=float(I)/Rate;
        const float Noise=Random.FRandRange(-1.f,1.f);
        Low+=.23f*(Noise-Low);
        Slow+=.041f*(Low-Slow);
        Sub+=.012f*(Slow-Sub);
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
        case EVoice::Crack:
            // Shock front, then falling air noise as the round passes.
            V=.63f*Snap+.27f*Ring(3410,225)+(.85f*Low+.12f*Noise)
                *FMath::Min(1.f,90*T)*FMath::Exp(-23*T)
                +.14f*Ring(1780-4400*T,34,.008f);
            break;
        case EVoice::Plate:
            V=.51f*Snap+.61f*Ring(167-415*T,28)+.14f*Ring(1802,73)
                +.085f*Ring(2960,90)+.14f*Ring(710,58,.016f)+.67f*Low*FMath::Exp(-38*T);
            break;
        case EVoice::Wound:
            V=.27f*Snap+.58f*Ring(152-395*T,29)+.76f*Low*FMath::Exp(-23*T)
                +.2f*Ring(93,36,.028f);
            break;
        case EVoice::Heart:
            V=.61f*Ring(71,35)+.2f*Ring(124,42)+.42f*Ring(86,39,.133f)
                +.16f*Ring(141,48,.133f);
            break;
        case EVoice::Pressure:
            V=.68f*Ring(132-298*T,30)+.23f*Ring(78,23)+.41f*Low*FMath::Exp(-58*T);
            break;
        case EVoice::Whistle:
        {
            // Quick lip whistle from the guard giving cover as his partner breaks.
            const float A=T<.109f?T:T-.127f;
            if (A<=0) break;
            const float Open=FMath::SmoothStep(0.f,.012f,A)*(1.f-FMath::SmoothStep(.066f,.104f,A));
            const float Tone=T<.109f?1440.f:1780.f;
            const float Phase=2*PI*A*(Tone+940.f*A-9150.f*A*A);
            V=Open*(.31f*FMath::Sin(Phase+.025f*Low)+.032f*Noise);
            break;
        }
        case EVoice::Sole:
        case EVoice::Boot:
        case EVoice::Grate:
        {
            // Heel compression, toe roll, then a short grit scrape. A stiffer
            // tread and small gear knock distinguish a patrol from the crew.
            const bool Guard=Voice==EVoice::Boot;
            const float Roll=FMath::Max(0.f,T-.063f);
            V=.44f*Ring(Guard?138:104,37)+.18f*Ring(184,51,.061f)
                +(.65f*Low+1.8f*Slow)*FMath::Exp(-34*T)
                +(.53f*Low+.07f*Noise)*FMath::Min(1.f,Roll*160)*FMath::Exp(-22*Roll);
            if (Guard) V+=.11f*Ring(612,50,.083f)+.08f*Ring(1035,74,.104f);
            if (Voice==EVoice::Grate) V+=.22f*Ring(328,22)+.12f*Ring(1274,37,.012f)+.08f*Ring(1912,40);
            break;
        }
        case EVoice::Release:
            V=.28f*Snap+.26f*Ring(1590,64)+.19f*Ring(826,54,.021f)
                +.64f*Low*FMath::Min(1.f,T*12)*FMath::Exp(-10*T);
            break;
        case EVoice::Seat:
            V=.5f*Snap+.42f*Ring(202,39)+.16f*Ring(840,68)+.19f*Ring(1327,42,.065f)
                +.21f*Ring(430,64,.077f)+.56f*Low*FMath::Exp(-18*T);
            break;
        case EVoice::Latch:
            V=.33f*Snap+.32f*Ring(517,48)+.18f*Ring(1184,55,.046f)
                +.32f*Ring(121,28,.14f)+.12f*Ring(394,33,.149f);
            break;
        case EVoice::Departure:
            // Single short radio pip, distinct from the two-note intercom.
            V=(.42f*Ring(806,17)+.12f*Ring(1612,24))*FMath::Min(1.f,T*240);
            break;
        case EVoice::Shop:
        case EVoice::Yard:
        case EVoice::Vent:
        {
            // Diffuse wind, shop transformer and warehouse refrigeration.
            // Band-limited air keeps the speech band and step attacks clear.
            const float Surge=.76f+.22f*FMath::Sin(T*3.9f+.9f*FMath::Sin(T*5));
            const float Air=(Slow-Sub)*Surge;
            V=Voice==EVoice::Yard ? 1.65f*Air+.34f*Low :
                Voice==EVoice::Shop ? .91f*Air+.064f*Ring(60,0)+.041f*Ring(120,0) :
                1.19f*Air+.066f*Ring(86,0)+.037f*Ring(171,0)+.096f*Low*Surge;
            break;
        }
        case EVoice::Idle:
            V=(.22f*Ring(53,0)+.14f*Ring(106,0)+.045f*Ring(212,0)+.46f*Slow)
                *(.69f+.28f*FMath::Sin(T*166)+.03f*FMath::Sin(T*18));
            break;
        case EVoice::Mark:
            // Two short, rounded radio tones. Keep the attack softer than the
            // van countdown and leave the low end for steps and incoming fire.
            V=FMath::SmoothStep(0.f,.006f,T)*(.34f*Ring(720,47)+.09f*Ring(1440,56));
            V+=FMath::SmoothStep(.052f,.058f,T)*(.39f*Ring(1000,32,.052f)+.08f*Ring(2000,65,.052f));
            break;
        case EVoice::Count: checkNoEntry(); break;
        }
        // Crossfade adjacent beds. Motor tails taper if a drill stops mid-cycle.
        const float Fade=Bed(Voice)?.48f:Voice==EVoice::Idle?.24f:Voice==EVoice::Motor?.13f:0.f;
        if (Fade>0) V*=FMath::SmoothStep(0.f,Fade,FMath::Min(T,Seconds-T));
        // Keep hard transients below full scale without flattening the attack.
        const float Excess=FMath::Max(0.f,FMath::Abs(V)-.8f);
        V-=FMath::Sign(V)*Excess*Excess/(.2f+Excess);
        Wave.Add(int16(V*30000*FMath::Clamp((Seconds-T)*150,0.f,1.f)));
    }
    return Wave;
}

void Play(UWorld& World,FVector Point,EVoice Voice,float Gain,bool Spatial=true,float Pitch=1.f,bool Muffled=false)
{
    if (!World.AllowAudioPlayback() || !World.GetGameState() || World.GetNetMode()==NM_DedicatedServer) return;
    auto* Audio=NewObject<UAudioComponent>(World.GetGameState());
    Audio->bAutoActivate=false;
    Audio->bAutoDestroy=true;
    Audio->bAllowSpatialization=Spatial;
    Audio->bOverrideAttenuation=Spatial;
    Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(480,0,0);
    Audio->AttenuationOverrides.FalloffDistance=2300;
    if (Step(Voice))
    {
        Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(170,0,0);
        Audio->AttenuationOverrides.FalloffDistance=1100;
        Audio->AttenuationOverrides.bAttenuateWithLPF=true;
        Audio->AttenuationOverrides.LPFRadiusMin=250;
        Audio->AttenuationOverrides.LPFRadiusMax=1200;
        Audio->AttenuationOverrides.LPFFrequencyAtMax=2400;
    }
    else if (Voice==EVoice::Crack)
    {
        Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(85,0,0);
        Audio->AttenuationOverrides.FalloffDistance=230;
    }
    else if (Voice==EVoice::Stone || Voice==EVoice::Steel || Voice==EVoice::Fibre || Voice==EVoice::Cloth)
    {
        Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(180,0,0);
        Audio->AttenuationOverrides.FalloffDistance=2700;
        Audio->AttenuationOverrides.bAttenuateWithLPF=true;
        Audio->AttenuationOverrides.LPFRadiusMin=650;
        Audio->AttenuationOverrides.LPFRadiusMax=2600;
        Audio->AttenuationOverrides.LPFFrequencyAtMax=2800;
    }
    Audio->SetWorldLocation(Point);
    Audio->RegisterComponent();
    auto* Wave=NewObject<USoundWaveProcedural>(Audio);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    const auto& Data=Samples(Voice);
    Wave->Duration=float(Data.Num())/Rate;
    Wave->bLooping=false;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*sizeof(int16));
    Audio->SetSound(Wave);
    Audio->SetVolumeMultiplier(Gain);
    if (Muffled)
    {
        Audio->SetLowPassFilterEnabled(true);
        Audio->SetLowPassFilterFrequency(900.f);
    }
    // New local cues must never advance AI or combat random draws.
    if (Voice<EVoice::Sole && Voice!=EVoice::Motor)
    {
        static FRandomStream Variation(6379);
        Pitch*=Variation.FRandRange(.94f,1.06f);
    }
    Audio->SetPitchMultiplier(Pitch);
    Audio->Play();
    Audio->StopDelayed(Wave->Duration/Pitch+.035f);
}
}

void Mark(UWorld& World,bool Local)
{
    // Radio confirmation only. No world noise or direction through cover.
    Play(World,FVector::ZeroVector,EVoice::Mark,Local?.16f:.21f,false,Local?1.f:.93f);
    if (TraceMix() && World.AllowAudioPlayback())
        UE_LOG(LogTemp,Display,TEXT("VS01 mark audio local=%d"),Local);
}

void Signal(UWorld& World,FVector Point)
{
    Play(World,Point,EVoice::Whistle,.15f);
}

void NearMiss(UWorld& World,FVector Point)
{
    Play(World,Point,EVoice::Crack,.42f*CombatLab::Gain(&World,CombatLab::Pass));
}

void Hurt(UWorld& World,bool Armor)
{
    Play(World,FVector::ZeroVector,Armor?EVoice::Plate:EVoice::Wound,.39f*CombatLab::Gain(&World,CombatLab::Damage),false);
}

void Pulse(UWorld& World)
{
    Play(World,FVector::ZeroVector,EVoice::Heart,.21f*CombatLab::Gain(&World,CombatLab::Pulse),false);
}

void Contact(UWorld& World,FVector Point,EDockSurface Surface,uint8 Slot)
{
    const EVoice Voice=Surface==EDockSurface::Body?EVoice::Cloth:Surface==EDockSurface::Metal?
        EVoice::Steel:Surface==EDockSurface::Wood?EVoice::Fibre:EVoice::Stone;
    Play(World,Point,Voice,(.29f+.025f*Slot)*CombatLab::Gain(&World,CombatLab::Contact),true,1.09f-.09f*Slot);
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
    // Match the actual barrel used for ballistics, including a wounded
    // shooter leaning around cover. Keep a fallback before the first pose.
    if (const auto* Guard=Cast<ADockGuard>(&Shooter); Guard && Guard->Muzzle)
    {
        const FVector Barrel=Guard->Muzzle->GetComponentLocation();
        if (FVector::DistSquared(Barrel,Source)<FMath::Square(170.)) Source=Barrel;
    }
    const bool Yard=DockSound::Outside(Source);
    // Control cab sits on its own elevated platform above the open floor.
    const bool Cab=Source.Z>400 && Source.X>=360 && Source.X<900 && Source.Y>=-220 && Source.Y<200;
    const bool SmallRoom=Cab || Source.Y>1200 || (Source.X<-1700 && Source.Y>500 && Source.Z<380) ||
        (Source.X>900 && Source.Z<380);
    const int Room=IsNightShift()?(Yard?0:SmallRoom?2:1):ReportRoom(Source);
    const int Take=uint32(Sequence)%Takes;
    const int Index=(Slot*Rooms+Room)*Takes+Take;
    if (!ShotGraph || !ShotBank.IsValidIndex(Index) || !ShotBank[Index]) return false;

    float Distance=0.f;
    bool Blocked=false;
    if (!Local)
    {
        if (auto* PC=GetWorld()->GetFirstPlayerController())
        {
            FVector Listener;
            FRotator View;
            PC->GetPlayerViewPoint(Listener,View);
            Distance=FVector::Dist(Listener,Source);
            if (Distance>=5200.f) return true;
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
    const float ReportGain=CombatLab::Gain(GetWorld(),CombatLab::Shot);
    Audio->SetVolumeMultiplier(ReportGain*(Local?.91f:Blocked?.19f:.42f));
    if (Local)
    {
        // One close pressure transient per discharge. Keep the room tail in the bank.
        const float Pitch=Slot==0?1.22f:Slot==1?1.f:.83f;
        DockSound::Play(*GetWorld(),Source,DockSound::EVoice::Pressure,ReportGain*(Room==0?.205f:.225f),false,Pitch);
    }
    if (Blocked || Distance>900.f)
    {
        Audio->SetLowPassFilterEnabled(true);
        Audio->SetLowPassFilterFrequency(Blocked?1500.f:FMath::GetMappedRangeValueClamped(
            FVector2f(900,4700),FVector2f(18500,3300),Distance));
    }
    Audio->Play();
    if (DockSound::TraceMix())
        UE_LOG(LogTemp,Display,TEXT("PB Audio slot=%d room=%d take=%d local=%d blocked=%d distance=%.0f"),Slot,Room,Take,Local,Blocked,Distance);
    return true;
}

// Presentation follows replicated events. No new network traffic or AI stimuli.
void ADock04State::TickShiftCues()
{
    using namespace DockSound;
    const float Now=GetServerWorldTimeSeconds();
    // Local, edge-triggered captions follow replicated events. A late join
    // hears the latest relevant cue once. No additional AI hearing events.
    if (Deadline>Now)
    {
        const float Left=Deadline-Now;
        const bool Loaded=LoadedCount()>0;
        const bool Taken=Loaded || Carrier!=nullptr;
        const bool Late=Left<=60;
        const bool Final=Left<=15;
        const uint16 Events=1 | (bSecurityOff<<1) | ((SecurityLevel>=2)<<2) | ((SecurityLevel==3)<<3)
            | (Taken<<4) | (bWestOrdered<<5) | (Loaded<<6) | (Late<<7) | (Final<<8) | (bLeaving<<9);
        const uint16 NewEvents=Events & ~DriverEvents;
        DriverEvents|=Events;
        if (NewEvents)
        {
            const TCHAR* Line=nullptr;
            if (bLeaving) Line=TEXT("Rolling out. Stay in the van!");
            else if (Final) Line=Loaded?TEXT("Last call. Get aboard!"):TEXT("Last call. I need that payroll!");
            else if (NewEvents&64) Line=Late?TEXT("Payroll secure. Time to go!") : TEXT("Payroll secure. Call it or go back?");
            else if (NewEvents&32) Line=TEXT("They're covering the exits.");
            else if (NewEvents&128) Line=Loaded?TEXT("One minute. Get back to the van."):TEXT("One minute. Bring me the payroll.");
            else if (NewEvents&16) Line=SecurityLevel>=2?TEXT("Case is out. Watch the exits."):TEXT("No alarm. Keep it clean on the way out.");
            else if (NewEvents&8) Line=TEXT("Shutters down. Staff exit is open.");
            else if (NewEvents&4) Line=bSecurityOff?TEXT("Guards alerted. Shutters offline."):TEXT("They've hit the alarm. Shutters next.");
            else if (NewEvents&2) Line=SecurityLevel>=2?TEXT("Shutters released. Guards still alert."):TEXT("Sensors and lockdown disabled.");
            else if (NewEvents&1) Line=TEXT("Ten minutes. Keep it quiet for a bonus.");
            if (Line)
            {
                DriverLine=Line;
                DriverUntil=Now+3.6f;
                Play(*GetWorld(),FVector::ZeroVector,EVoice::Scanner,.22f,false,Final?1.25f:.8f);
                UE_LOG(LogTemp,Display,TEXT("NS12 driver %s"),Line);
            }
        }
        if (Loaded || bLeaving || Late)
        {
            const float Period=(bLeaving || Final)?.72f:1.6f;
            const float Glow=.5f+.5f*FMath::Cos(2.f*PI*Left/Period);
            for (const auto& Lamp:TailLamps) Lamp->SetIntensity(1.4f+12.f*Glow*Glow);
        }
    }
    if (DeliveryUntil>Now && !bHeardCall) Play(*GetWorld(),FruitCo::Intercom,EVoice::Chime,.65f);
    bHeardCall=DeliveryUntil>0;
    const bool Changed=SecurityLevel!=LastSignal;
    if (Changed) NextShiftCue=Now;
    if (Changed || SecurityLevel==2)
    {
        const float Power=bSecurityOff?0.f:SecurityLevel==2?480.f+300.f*FMath::Sin(6.f*Now):
            SecurityLevel==3?230.f:0.f;
        for (const auto& Lamp:WarningLights) Lamp->SetIntensity(Power);
    }
    if (SecurityLevel==2 && !bSecurityOff && Now>=NextShiftCue)
    {
        Play(*GetWorld(),FVector(-1780,220,245),EVoice::Horn,.36f);
        Play(*GetWorld(),FVector(1610,0,245),EVoice::Horn,.36f);
        NextShiftCue=Now+(EscalateAt-Now<4?.65f:1.45f);
    }
    if ((ClosedRoutes&1) && !(LastBarriers&1))
        Play(*GetWorld(),FruitCo::Shutter_Dock04_4_0x4_2,EVoice::Bolt,.9f);
    if ((ClosedRoutes&2) && !(LastBarriers&2))
        Play(*GetWorld(),FruitCo::Shutter_Ripening3_2_6x2_8,EVoice::Bolt,.9f);
    LastSignal=SecurityLevel;
    LastBarriers=ClosedRoutes;
}

#include "DockBreath.inl"

#include "DockSoundscape.inl"
