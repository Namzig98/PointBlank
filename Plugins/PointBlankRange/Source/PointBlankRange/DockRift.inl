// The entire expedition stays in one world. Only the server commits a fracture.
bool ADock04State::CanInspect(const ACoopOperator& Op) const
{
    return Route && !IsGarage() && !Outcome && !bLeaving && !InRift() && !Op.Life &&
        SecurityOpen(*this) && Deadline>GetServerWorldTimeSeconds() &&
        FVector::Dist2D(Op.GetActorLocation(),RiftProps::Artifact)<182 &&
        InReach(Op,{EJob::Cash,RiftProps::Artifact,{}});
}

void ADock04Controller::ServerUnloadCase_Implementation()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || State->Outcome || State->bLeaving || !Op || Op->Life ||
        State->Deadline<=State->GetServerWorldTimeSeconds()) return;
    // Host can free the second cargo slot. Return the actual case to the ground.
    if (IsLocalController() && State->InRift() && State->AtVan(*Op) &&
        State->bBonusLoaded && State->BonusKind!=3)
    {
        State->bBonusLoaded=false;
        State->BonusCarrier=Op;
        State->DropShipment(Op,true,true);
    }
}

void ADock04State::StartSplit(ACoopOperator& Op)
{
    if (!HasAuthority() || !CanInspect(Op)) return;
    RiftStart=float(GetServerWorldTimeSeconds());
    Deadline=RiftStart+360.f;
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Fracture committed cargo=%d deadline=%.2f"),CargoValue(),Deadline);
}

namespace
{
// Short electrical cut, transformer restart and the descending shutter.
void LabSound(ADock04State& State,bool Shutter)
{
    if (!State.GetWorld()->AllowAudioPlayback()) return;
    auto* Audio=NewObject<UAudioComponent>(&State);
    Audio->bAutoActivate=false;
    Audio->bAutoDestroy=true;
    Audio->bIsUISound=true;
    Audio->RegisterComponent();
    auto* Wave=NewObject<USoundWaveProcedural>(Audio);
    constexpr int Rate=24000;
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=Shutter?1.3f:3.6f;
    Wave->bLooping=false;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(int(Wave->Duration*Rate));
    FRandomStream Random(47);
    float Low=0;
    for (int I=0;I<Samples.Num();++I)
    {
        const float T=float(I)/Rate,A=T*2*PI;
        Low+=.14f*(Random.FRandRange(-1.f,1.f)-Low);
        const float Start=FMath::Max(0.f,T-1.24f);
        const float Tone=Shutter?
            (.44f*FMath::Sin(A*74)+Low)*FMath::Exp(-6*T)+.12f*FMath::Sin(A*590)*FMath::Exp(-2*T):
            (.36f*FMath::Sin(A*(183-95*T))+Low)*FMath::Exp(-6*T)+
            FMath::Min(1.f,Start*42)*(.22f*FMath::Sin(2*PI*Start*59)+.12f*FMath::Sin(A*121)+Low*.6f)*FMath::Exp(-1.6f*Start);
        Samples[I]=int16(20000*FMath::Clamp(Tone,-1.f,1.f)*FMath::Min(1.f,(Wave->Duration-T)*18));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2);
    Audio->SetSound(Wave);
    Audio->Play();
    Audio->StopDelayed(Wave->Duration+.05f);
}
}

#include "DockInspection.inl"

void ADock04State::TickRift()
{
    auto Show=[](USceneComponent* Root,bool Visible,const FVector& Point)
    {
        if (!Root) return;
        if (Root->IsVisible()!=Visible) Root->SetVisibility(Visible,true);
        if (Visible && !Root->GetComponentLocation().Equals(Point)) Root->SetWorldLocation(Point);
    };
    Show(ArtifactRoot,Route && !InRift() && SecurityOpen(*this),RiftProps::Artifact);
    Show(SpecimenRoot,InRift() && RiftAge()>=2 && BonusKind!=3,
        SpecimenDrop.IsZero()?RiftProps::Specimen:FVector(SpecimenDrop));
    RiftProps::Update(*this,float(GetServerWorldTimeSeconds()));
    if (!InRift()) return;
    const float ElapsedRift=FMath::Max(0.f,RiftAge());
    if (LastRiftAge<0 && ElapsedRift<2) LabSound(*this,false);
    const float Previous=LastRiftAge;
    LastRiftAge=ElapsedRift;
    if (!bLabBuilt && ElapsedRift>=.38f)
    {
        bLabBuilt=true;
        if (GetNetMode()!=NM_DedicatedServer)
        {
            FDockBuilder Lab(this,TEXT("Enclosure"));
            Dollhouse::Build(Lab);
            Inspection::Build(Lab);
            for (const auto& Pair:Lab.Groups)
            {
                if (Pair.Value->ComponentHasTag(TEXT("DollObserver"))) Pair.Value->SetVisibility(false);
                Pair.Value->RegisterComponent();
            }
            if (auto* Sun=FindComponentByClass<UDirectionalLightComponent>())
            {
                Sun->SetLightColor(FLinearColor(.47f,.76f,1.f));
                Sun->SetIntensity(4.5f);
            }
            for (const FVector P : {FVector(-155,0,362),FVector(165,0,367),FVector(-4070,-1900,285),FVector(1080,235,340)})
            {
                auto* Lamp=NewObject<UPointLightComponent>(this);
                Lamp->SetWorldLocation(P);
                Lamp->SetIntensityUnits(ELightUnits::Lumens);
                Lamp->SetLightColor(FLinearColor(1,.026f,.008f));
                Lamp->SetAttenuationRadius(660);
                Lamp->SetCastShadows(false);
                Lamp->RegisterComponent();
                LabBeacons.Add(Lamp);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Dollhouse enclosure ready authority=%d"),HasAuthority());
    }
    if (ElapsedRift>=2.6f && Previous<5.3f)
    {
        const float Lean=FMath::SmoothStep(2.6f,5.3f,ElapsedRift);
        for (auto* Child:GetComponentsByTag(USceneComponent::StaticClass(),TEXT("DollObserver")))
        {
            auto* Part=CastChecked<USceneComponent>(Child);
            Part->SetWorldLocation(FVector(0,0,-11400*(1-Lean)));
            if (!bObserverVisible) Part->SetVisibility(true,true);
        }
        bObserverVisible=true;
    }
    const float Pulse=.5f+.5f*FMath::Sin(ElapsedRift*4.1f);
    for (const auto& Lamp:LabBeacons) Lamp->SetIntensity(115+780*Pulse*Pulse);
    TickInspection(ElapsedRift,Previous);
    if (HasAuthority() && !bSealed && ElapsedRift>=6)
    {
        // Never trap an operator or guard in the threshold.
        auto Occupies=[](AActor* Actor)
        {
            const FVector P=Actor->GetActorLocation();
            return FMath::Abs(P.X)<92 && FMath::Abs(P.Y)<418 && P.Z<550;
        };
        for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
            if (It->Life!=2 && Occupies(*It)) return;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (!It->bDown && Occupies(*It)) return;
        bSealed=true;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (!It->bDown) It->Noise(RiftProps::Specimen,3400.f,900.f,true);
        ForceNetUpdate();
    }
    if (bSealed && !bDoorApplied && LabDoor)
    {
        bDoorApplied=true;
        if (!IsA<ADock04LockdownState>())
        {
            LabDoor->SetWorldLocation({0,0,230});
            LabDoor->SetVisibility(true);
            FDockBuilder Trim(this,TEXT("Shutter"));
            for (double Side : {-1.,1.})
            {
                for (int I=0;I<15;++I)
                    Trim.Box({Side*14.5,0,18.+I*30},{2,699,3},Dock04::Iron,0,false);
                Trim.Box({Side*17,0,180},{5,695,91},0x78271D,0,false);
                Trim.Sign({Side*20,0,180},Side<0?180:0,TEXT("QUARANTINE"),49,Dock04::Chalk);
                for (int I=-8;I<=8;++I)
                    Trim.Box({Side*16,38.*I,26},{3,22,24},Dock04::Amber,0,false);
            }
            for (const auto& Pair:Trim.Groups) Pair.Value->RegisterComponent();
            LabDoor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            if (Navigation) Navigation->AddBox({0,0,230},{28,700,460});
        }
        LabSound(*this,true);
        UE_LOG(LogTemp,Display,TEXT("Dollhouse shutter sealed deadline=%.2f"),Deadline);
    }
}

#include "DockRiftCheck.inl"
