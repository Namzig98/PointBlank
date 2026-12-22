#include "Dock04.h"
#include "DockGuard.h"
#include "DockSound.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
const FVector Panel(8958,0,142);

void Boom(ADock04State& State)
{
    if (!State.GetWorld()->AllowAudioPlayback()) return;
    auto* Audio=NewObject<UAudioComponent>(&State);
    Audio->bAutoActivate=false;
    Audio->bAutoDestroy=true;
    Audio->bOverrideAttenuation=true;
    Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(800,0,0);
    Audio->AttenuationOverrides.FalloffDistance=9000;
    Audio->SetWorldLocation(Panel);
    Audio->RegisterComponent();
    auto* Wave=NewObject<USoundWaveProcedural>(Audio);
    constexpr int Rate=24000;
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=1.5f;
    Wave->bLooping=false;
    TArray<int16> Data;
    Data.Reserve(Rate*3/2);
    FRandomStream Random(343);
    float Bass=0;
    for (int I=0;I<Rate*3/2;++I)
    {
        const float T=float(I)/Rate;
        const float N=Random.FRandRange(-1.f,1.f);
        Bass+=.07f*(N-Bass);
        const float Punch=FMath::Sin(2*PI*(49*T+1.3f*(1-FMath::Exp(-40*T))));
        const float Rumble=2.1f*Bass*FMath::Exp(-3.4f*T);
        const float V=Rumble+.56f*Punch*FMath::Exp(-12*T)+.43f*N*FMath::Exp(-26*T);
        Data.Add(int16(30500*FMath::Clamp(V,-1.f,1.f)));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*sizeof(int16));
    Audio->SetSound(Wave);
    Audio->Play();
    Audio->StopDelayed(1.55f);
}
}

bool ADock04State::CanBreach(const ACoopOperator& Op) const
{
    if (!Route || Outcome || Op.Life || Op.bReloading || bBreached || (Progress&23)==23 ||
        (Deadline>0 && GetServerWorldTimeSeconds()>=Deadline)) return false;
    const FVector Eye=Op.GetPawnViewLocation();
    const FVector To=Panel-Eye;
    if (Eye.X>Panel.X || To.SizeSquared()>FMath::Square(215.) ||
        Op.GetControlRotation().Vector().Dot(To.GetSafeNormal())<.52) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DockBreach),false,&Op);
    return !GetWorld()->LineTraceTestByChannel(Eye,Panel,ECC_Visibility,Params);
}

bool ADock04Controller::BreachInput()
{
    if (HeldBreach)
    {
        if (!IsInputKeyDown(HeldBreach==1?EKeys::E:EKeys::F))
        {
            ServerBreach(HeldBreach,false);
            HeldBreach=0;
        }
        return true;
    }
    const auto* State=GetWorld()->GetGameState<ADock04State>();
    const auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !Op || Op!=GetViewTarget()) return false;
    const bool Charge=State->bHasCharge && WasInputKeyJustPressed(EKeys::E);
    const bool Badge=State->bHasBadge && WasInputKeyJustPressed(EKeys::F);
    if ((!Charge && !Badge) || State->BreachPhase || !State->CanBreach(*Op)) return false;
    HeldBreach=Charge?1:2;
    ServerBreach(HeldBreach,true);
    return true;
}

void ADock04State::SetBreach(uint8 Phase,ACoopOperator* Actor)
{
    BreachPhase=Phase;
    Breacher=Actor;
    BreachStart=GetServerWorldTimeSeconds();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock breach phase=%d"),Phase);
}

void ADock04Controller::ServerBreach_Implementation(uint8 Mode,bool Held)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !Op || (Mode!=1 && Mode!=2)) return;
    if (Held)
    {
        if (State->BreachPhase || !State->CanBreach(*Op)) return;
        if (Mode==1 && (TryRevive() || !State->bHasCharge)) return;
        if (Mode==2 && !State->bHasBadge) return;
        State->BreachHealth=Health;
        State->SetBreach(Mode,Op);
        return;
    }
    if (State->Breacher!=Op || State->BreachPhase!=Mode) return;
    const double Time=State->GetServerWorldTimeSeconds()-State->BreachStart;
    if (Mode==2 && State->bHasBadge && State->CanBreach(*Op) && Health==State->BreachHealth)
    {
        if (Time>=1.05 && Time<=1.85) State->OpenBreach(false);
        else State->SetBreach(4);
    }
    else State->SetBreach(0);
}

void ADock04State::OpenBreach(bool Loud)
{
    if (!HasAuthority() || bBreached || Outcome) return;
    bBreached=true;
    if (Loud && IsExpedition()) RaiseSecurity(Panel,true);
    SetBreach(0);
    ApplyProgress();
    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        It->Noise(Panel,Loud?18000.f:650.f,Loud?12500.f:250.f,Loud);
    BreachCue(Loud);
    UE_LOG(LogTemp,Display,TEXT("Dock vault open loud=%d"),Loud);
}

void ADock04State::BreachCue_Implementation(bool Loud)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    DockSound::Contact(*GetWorld(),Panel,EDockSurface::Metal,2);
    if (!Loud) return;
    Boom(*this);
    FlashLeft=.28f;
    // Anchor the particles and persistent scorches to the two surviving jambs.
    for (int Side : {-1,1})
        for (int I=0;I<3;++I)
            Impacts.Emit(*GetWorld(),FVector(8974,Side*186,82+I*56),FVector(-1,0,0),EDockSurface::Metal,2);
}

void ADock04State::TickBreach(float Dt)
{
    if (!Route || !Gate) return;
    const double PhaseAge=GetServerWorldTimeSeconds()-BreachStart;
    if (HasAuthority() && BreachPhase)
    {
        if (Outcome || (Deadline>0 && GetServerWorldTimeSeconds()>=Deadline))
            SetBreach(0);
        else if (BreachPhase==3)
        {
            if (PhaseAge>=3.) OpenBreach(true);
        }
        else if (BreachPhase==4)
        {
            if (PhaseAge>=1.) SetBreach(0);
        }
        else
        {
            const auto* PC=IsValid(Breacher.Get())?Cast<ADock04Controller>(Breacher->GetController()):nullptr;
            if (!PC || PC->Health!=BreachHealth || !CanBreach(*Breacher) ||
                (BreachPhase==1?!bHasCharge:!bHasBadge)) SetBreach(0);
            else if (BreachPhase==2 && PhaseAge>2.1) SetBreach(4);
            else if (BreachPhase==1 && PhaseAge>=2.)
            {
                if (SpendCharge()) SetBreach(3);
                else SetBreach(0);
            }
        }
    }

    if (GetNetMode()==NM_DedicatedServer) return;
    if (!GateReader)
    {
        auto Part=[&](FVector Position,FVector Size,FLinearColor Tint)
        {
            auto* Mesh=NewObject<UStaticMeshComponent>(this);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetStaticMesh(Gate->GetStaticMesh());
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetWorldTransform(FTransform(FRotator::ZeroRotator,Position,Size/100.));
            auto* Material=UMaterialInstanceDynamic::Create(Gate->GetMaterial(0)->GetMaterial(),Mesh);
            Material->SetVectorParameterValue(TEXT("Color"),Tint);
            Mesh->SetMaterial(0,Material);
            Mesh->RegisterComponent();
            return Mesh;
        };
        GateReader=Part({8970,0,142},{12,40,58},{.024f,.063f,.075f});
        const FLinearColor Black(.008f,.013f,.016f),Steel(.18f,.23f,.24f),Amber(.94f,.43f,.028f);
        auto Detail=[&](UStaticMeshComponent* Parent,FVector Pos,FVector Size,FLinearColor Color)
        {
            auto* Shape=Part(Pos,Size,Color);
            Shape->AttachToComponent(Parent,FAttachmentTransformRules::KeepWorldTransform);
        };
        auto Letter=[&](UStaticMeshComponent* Parent,FVector Pos,const TCHAR* Label,float Size)
        {
            auto* Text=NewObject<UTextRenderComponent>(this);
            Text->SetWorldLocationAndRotation(Pos,FRotator(0,180,0));
            Text->SetHorizontalAlignment(EHTA_Center);
            Text->SetVerticalAlignment(EVRTA_TextCenter);
            Text->SetWorldSize(Size);
            Text->SetText(FText::FromString(Label));
            Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Text->RegisterComponent();
            Text->AttachToComponent(Parent,FAttachmentTransformRules::KeepWorldTransform);
        };
        Detail(GateReader,{8963,0,160},{2,33,13},Black);
        Letter(GateReader,{8961.8,0,160},TEXT("ACCESS   03"),4.4f);
        Detail(GateReader,{8963,0,150},{2,32,2},{.02f,.7f,.52f});
        for (int Row=0;Row<3;++Row)
            for (int Col=-1;Col<=1;++Col)
                Detail(GateReader,{8962.5,Col*8.,144.-Row*6},{3,6,4},Steel);
        Detail(GateReader,{8963,0,121},{2,30,5},Black);
        for (double Side : {-1.,1.})
            for (double Top : {-1.,1.})
                Detail(GateReader,{8963,Side*17,142+Top*26},{2,1.7,1.7},Steel);
        GateCharge=Part({8957,0,138},{8,36,26},Amber);
        Detail(GateCharge,{8952,0,138},{2,30,18},Black);
        Letter(GateCharge,{8950.8,0,138},TEXT("C4"),11);
        for (double Side : {-1.,1.})
            Detail(GateCharge,{8955,Side*17,138},{11,3,28},Steel);
        GateLight=NewObject<UPointLightComponent>(this);
        GateLight->SetWorldLocation(Panel-FVector(12,0,0));
        GateLight->SetAttenuationRadius(320);
        GateLight->SetCastShadows(false);
        GateLight->RegisterComponent();
    }
    const bool Closed=Gate->IsVisible();
    GateReader->SetVisibility(Closed,true);
    const bool ShowCharge=Closed && (BreachPhase==1 || BreachPhase==3);
    GateCharge->SetVisibility(ShowCharge,true);
    if (BreachPhase==1)
        GateCharge->SetWorldLocation(FVector(8957,0,138)-FVector(20,0,30)*
            (1.-FMath::SmoothStep(0.,.65,PhaseAge)));
    else if (ShowCharge) GateCharge->SetWorldLocation(FVector(8957,0,138));
    const bool Flash=FlashLeft>0;
    const bool Pulse=BreachPhase==3 || BreachPhase==4;
    GateLight->SetVisibility(Flash || Closed);
    GateLight->SetLightColor(Flash?FLinearColor(1,.43f,.13f):Pulse?FLinearColor(1,.025f,.01f):
        BreachPhase==2?FLinearColor(.1f,1,.43f):FLinearColor(.1f,.62f,1));
    GateLight->SetIntensity(Flash?FlashLeft*2800000.f:Pulse?1200.f+950.f*FMath::Sin(float(PhaseAge)*22):290.f);
    FlashLeft=FMath::Max(0.f,FlashLeft-Dt);
}
