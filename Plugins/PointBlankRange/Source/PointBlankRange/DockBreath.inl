// Included by DockSound.cpp. Original noise synthesis at the shared sample rate.
namespace DockSound
{
namespace
{
const TArray<int16>& AirSamples(bool Sharp)
{
    static TArray<int16> Bank[2];
    auto& Data=Bank[Sharp?1:0];
    if (!Data.IsEmpty()) return Data;

    FRandomStream Stream(Sharp?759:178);
    // Two broad moving resonances for throat and mouth. No voiced oscillator.
    struct FBand
    {
        float Low=0,Mid=0;
        float Filter(float Input,float Step)
        {
            Low+=Step*Mid;
            Mid+=Step*(Input-Low-.55f*Mid);
            return Mid;
        }
    };
    FBand Chest,Lips;
    float Flutter=0;
    const int Count=int(Rate*(Sharp?.39f:1.16f));
    Data.Reserve(Count);
    for (int I=0;I<Count;++I)
    {
        const float T=float(I)/Rate;
        const bool In=Sharp || T>.62f;
        const float Phase=Sharp?T/.39f:In?(T-.62f)/.54f:T/.56f;
        const float Rise=FMath::Min(1.f,Phase*(Sharp?12.f:In?2.f:4.f));
        const float Fall=FMath::Min(1.f,FMath::Max(0.f,1.f-Phase)*(In&&!Sharp?2.f:1.2f));
        const float Open=Rise*Fall;
        const float Noise=Stream.FRandRange(-1.f,1.f);
        Flutter+=.002f*(Stream.FRandRange(-1.f,1.f)-Flutter);
        const float Body=Chest.Filter(Noise,.105f+(Sharp?.124f:.068f)*Open);
        const float Air=Lips.Filter(Noise,(In?.47f:.29f)+Open*.13f);
        const float V=(Body+(In?.47f:.24f)*Air)*Open*(1.f+Flutter*8.f);
        Data.Add(int16(30000.f*V/FMath::Sqrt(1.f+V*V)));
    }
    return Data;
}

void PlayAir(UWorld& World,FVector Point,bool Sharp)
{
    if (!World.AllowAudioPlayback() || !World.GetGameState() || World.GetNetMode()==NM_DedicatedServer) return;
    auto* Audio=NewObject<UAudioComponent>(World.GetGameState());
    Audio->bAutoActivate=false;
    Audio->bAutoDestroy=true;
    Audio->bAllowSpatialization=Sharp;
    Audio->bOverrideAttenuation=Sharp;
    Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(170,0,0);
    Audio->AttenuationOverrides.FalloffDistance=1120;
    Audio->SetWorldLocation(Point);
    Audio->RegisterComponent();

    const auto& Data=AirSamples(Sharp);
    auto* Wave=NewObject<USoundWaveProcedural>(Audio);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=float(Data.Num())/Rate;
    Wave->bLooping=false;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*sizeof(int16));
    const float Pitch=FMath::FRandRange(.89f,1.06f);
    Audio->SetSound(Wave);
    Audio->SetPitchMultiplier(Pitch);
    Audio->SetVolumeMultiplier(Sharp?.25f:.075f);
    Audio->Play();
    Audio->StopDelayed(Wave->Duration/Pitch+.04f);
}
}

void Breath(UWorld& World) { PlayAir(World,FVector::ZeroVector,false); }
void Gasp(UWorld& World,FVector Point) { PlayAir(World,Point,true); }
}
