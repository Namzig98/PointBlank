// The observer takes one sample of the crew each cycle. Reading the operator
// on the gantry spoofs the lab's exit interlock, even for separated players.
namespace Inspection
{
constexpr float Period=14.f, Begin=10.f, End=12.5f, Warning=7.f;
inline const FVector Pad(Dock04::Gantry::X,Dock04::Gantry::Y,Dock04::Gantry::Rise);
float Phase(float Seconds) { return FMath::Fmod(FMath::Max(0.f,Seconds),Period); }
bool OnPad(const ACoopOperator& Op)
{
    const FVector Offset=Op.GetActorLocation()-Pad;
    return Offset.SizeSquared2D()<=FMath::Square(172.) && Offset.Z>34 && Offset.Z<131;
}
bool Shelter(const ACoopOperator& Op)
{
    const FVector P=Op.GetActorLocation();
    return P.X < -2700 && FMath::Abs(P.Y-Dock04::VanRear.Y)<1200;
}
void Build(FDockBuilder& Map)
{
    // A large instrument frame reads from either flight of stairs.
    constexpr uint32 Ice=0x5CFFF4,Dark=0x153343;
    for (double S:{-1.,1.})
    {
        Map.Box(Pad+FVector(0,S*246,224),{22,22,448},Dark,0,false);
        Map.Box(Pad+FVector(0,S*245,242),{26,26,318},Ice,0,false);
        Map.Box(Pad+FVector(S*19,0,402),{14,462,84},Dark,0,false);
        Map.Sign(Pad+FVector(S*28,0,404),S>0?0:180,TEXT("01    /    SCAN"),47,Ice);
        Map.Box(Pad+FVector(S*19,0,337),{14,300,43},Dark,0,false);
        Map.Sign(Pad+FVector(S*28,0,337),S>0?0:180,TEXT("HOLD STILL"),24,Dock04::Chalk);
        for (int I=0;I<8;++I)
        {
            const double X=S*(230+I*62);
            for (double Y:{-1.,1.})
                Map.Box(Pad+FVector(X,26*Y,1.4),{17,68,2},Ice,S*Y*40,false);
        }
    }
    for (int I=0;I<40;++I)
    {
        const double A=I*2.*PI/40;
        Map.Box(Pad+FVector(172*FMath::Cos(A),172*FMath::Sin(A),1.6),{13,26,2},Ice,I*9.,false);
    }
    // Count-room calibration stripes replace the artifact when the lights return.
    for (int I=-4;I<=4;++I)
    {
        Map.Box({12460.,350.+I*66,392},{730,5,4},Ice,0,false);
        Map.Box({12852.,350.+I*66,238},{8,4,310},Ice,0,false);
    }
    Map.Sign({12530,350,250},180,TEXT("SUBJECT    /    01"),26,Ice);
    Map.Sign({12530,350,210},180,TEXT("MOTION TEST"),20,Dock04::Chalk);
    Map.Sign({9034,0,364},0,TEXT("SCAN    /    FREIGHT GANTRY"),28,Ice);
    auto* Light=NewObject<UPointLightComponent>(Map.Owner);
    Light->SetWorldLocation(Pad+FVector(0,0,220));
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetCastShadows(false);
    Light->SetAttenuationRadius(870);
    Light->RegisterComponent();
    Map.Owner->ReaderLight=Light;
    auto* Sheet=NewObject<UStaticMeshComponent>(Map.Owner);
    Sheet->SetStaticMesh(Map.Cube);
    Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sheet->SetCanEverAffectNavigation(false);
    Sheet->SetCastShadow(false);
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
    auto* Mat=UMaterialInstanceDynamic::Create(Glow?Glow:Map.Finish,Sheet);
    Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.06f,3.f,2.f));
    Sheet->SetMaterial(0,Mat);
    Sheet->SetWorldTransform(FTransform(FQuat::Identity,Pad+FVector(0,0,280),{.06,4.8,.05}));
    Sheet->RegisterComponent();
    Map.Owner->ScanSheet=Sheet;
}
}

void ADock04State::TickInspection(float Seconds,float Previous)
{
    using namespace Inspection;
    if (Outcome || bLeaving) return;
    const int Cycle=FMath::FloorToInt(Seconds/Period);
    const float T=Phase(Seconds);
    const bool Reading=T>=Inspection::Begin && T<Inspection::End;
    const bool Warn=T>=Warning && T<Inspection::Begin;
    if (ReaderLight && ScanSheet)
    {
        ReaderLight->SetLightColor(Reading?FLinearColor(1,.035f,.02f):Warn?FLinearColor(1,.4f,.01f):FLinearColor(.02f,.85f,1));
        ReaderLight->SetIntensity(Reading?3900:Warn?2100+1100*FMath::Sin(T*7):1850);
        const float Fraction=FMath::Clamp((T-Inspection::Begin)/(Inspection::End-Inspection::Begin),0.f,1.f);
        ScanSheet->SetWorldLocation(Pad+FVector(0,0,Reading?285-276*Fraction:285));
        if (Previous<Seconds-T+Warning && Warn) LabSound(*this,true);
    }
    if (!HasAuthority() || GetServerWorldTimeSeconds()>=Deadline) return;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
    {
        auto* PC=Cast<ADock04Controller>(It->GetController());
        if (!PC || It->Life) continue;
        if (Reading && PC->ScanNumber!=Cycle)
        {
            PC->ScanNumber=Cycle;
            PC->ScanOrigin=It->GetActorLocation();
            PC->ScanShots=It->Shots;
            PC->bOnReader=OnPad(**It) && T<Inspection::Begin+.25f;
        }
        if (PC->ScanNumber!=Cycle || T<Inspection::Begin) continue;
        if (PC->DetectedAt<RiftStart+Cycle*Period && !Shelter(**It) &&
            (FVector::Dist2D(PC->ScanOrigin,It->GetActorLocation())>24 || PC->ScanShots!=It->Shots))
        {
            PC->DetectedAt=GetServerWorldTimeSeconds();
            PC->bOnReader=false;
            PC->GuardHit();
            PC->ForceNetUpdate();
            for (TActorIterator<ADockGuard> Guard(GetWorld());Guard;++Guard)
                if (!Guard->bDown) Guard->Noise(It->GetActorLocation(),3600.f,1250.f,true);
        }
        PC->bOnReader &= OnPad(**It);
        if (T>=Inspection::End)
        {
            if (PC->bOnReader && ExitLocked())
            {
                ReleasedAt=GetServerWorldTimeSeconds();
                ForceNetUpdate();
                UE_LOG(LogTemp,Display,TEXT("Observer accepted gantry reading at %.2f"),ReleasedAt);
            }
            PC->ScanNumber=INDEX_NONE;
        }
    }
}
