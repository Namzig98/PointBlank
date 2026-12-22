// Both anchors sit 33 cm above their existing support. Nothing here changes
// the receiving aisle, AI raster or visibility traces used for interaction.
namespace RiftProps
{
inline const FVector Artifact(12586,350,145);
inline const FVector Specimen(1080,235,161);

inline void Build(FDockBuilder& Map)
{
    if (Map.Owner->GetNetMode()==NM_DedicatedServer) return;
    constexpr uint32 Ink=0x14202C, Brass=0xE38C38, Bone=0xE8E1C7, Oxide=0x983A30;
    constexpr uint32 Signal=0x6EFFF3, Orchid=0xF478C9, Marine=0x146074;
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Barrel=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

    auto Make=[&](bool Sample)
    {
        auto* Root=NewObject<USceneComponent>(Map.Owner);
        Root->SetMobility(EComponentMobility::Movable);
        Root->SetWorldLocation(Sample?Specimen:Artifact);
        Root->RegisterComponent();
        auto* Rotor=NewObject<USceneComponent>(Map.Owner);
        Rotor->SetMobility(EComponentMobility::Movable);
        Rotor->SetupAttachment(Root);
        Rotor->RegisterComponent();

        // Batch each finish in the fixed frame and the rotating payload.
        TMap<uint32,UInstancedStaticMeshComponent*> Batches;
        auto Part=[&](FVector Offset,FVector Size,uint32 Hue,FRotator Tilt=FRotator::ZeroRotator,
                      bool Mobile=false,int Shape=0)
        {
            const uint32 Key=Hue|(Mobile?0x1000000u:0u)|(uint32(Shape)<<25);
            auto*& Batch=Batches.FindOrAdd(Key);
            if (!Batch)
            {
                Batch=NewObject<UInstancedStaticMeshComponent>(Map.Owner);
                Batch->SetMobility(EComponentMobility::Movable);
                Batch->SetupAttachment(Mobile?Rotor:Root);
                Batch->SetStaticMesh(Shape==1?Sphere:Shape==2?Barrel:Map.Cube);
                Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Batch->SetGenerateOverlapEvents(false);
                Batch->SetCanEverAffectNavigation(false);
                Batch->SetCastShadow(false);
                auto* Finish=UMaterialInstanceDynamic::Create(Map.Finish,Batch);
                Finish->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Paint(Hue)));
                Batch->SetMaterial(0,Finish);
            }
            Batch->AddInstance(FTransform(Tilt,Offset,Size/100.),false);
        };
        auto Inscription=[&](const TCHAR* Line,double Z,double Height)
        {
            auto* Label=NewObject<UTextRenderComponent>(Map.Owner);
            Label->SetupAttachment(Root);
            Label->SetRelativeLocationAndRotation({Sample?-27.2:-24.2,0,Z},FRotator(0,180,0));
            Label->SetText(FText::FromString(Line));
            Label->SetHorizontalAlignment(EHTA_Center);
            Label->SetVerticalAlignment(EVRTA_TextCenter);
            Label->SetWorldSize(Height);
            Label->SetTextRenderColor(Paint(Bone));
            Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Label->RegisterComponent();
        };

        const double W=Sample?78:60,D=Sample?54:48;
        const uint32 Glow=Sample?Orchid:Signal;
        Part({0,0,-26},{D,W,14},Ink);
        Part({0,0,-19},{D-1,W-1,3},Sample?Bone:Brass);
        Part({0,0,-17},{D-5,W-5,2},Marine);
        for (double S : {-1.,1.})
        {
            Part({0,S*(W/2-4),-26},{D+1,5,15},Brass);
            Part({-D/2-1,S*(W/2-4),-26},{2,4,7},Ink);
            Part({-D/2-2,S*(W/2-4),-26},{1,2,2},Glow);
        }
        Inscription(Sample?TEXT("LIVE   /   04-B"):TEXT("RETURN TO ENCLOSURE"),-26,Sample?6:3.6);
        Part({0,0,-15},{32,32,3},Ink,FRotator::ZeroRotator,false,2);
        Part({0,0,-13},{25,25,1.5},Glow,FRotator::ZeroRotator,false,2);
        Part({0,0,-12},{21,21,1.5},Ink,FRotator::ZeroRotator,false,2);
        if (!Sample)
        {
            // Nested, incomplete calibration rings turn around a suspended
            // brass cube. The bore is deliberately too small for its payload.
            for (double S : {-1.,1.})
            {
                Part({0,S*23,-2},{11,6,30},Ink);
                Part({0,S*23,8},{12,7,3},Brass);
            }
            for (int I=0;I<32;++I)
            {
                const double A=I*PI/16;
                const double C=FMath::Cos(A),S=FMath::Sin(A);
                if (I!=7 && I!=9)
                    Part({0,20*C,8+20*S},{4,1.9,4.05},I%4?Brass:Bone,FRotator(0,0,-11.25*I));
                if (I%8!=0)
                    Part({0,14*C,14*S},{2.4,2.1,2.85},I%4?Marine:Signal,FRotator(0,0,-11.25*I),true);
            }
            Part({0,0,0},{12,12,12},Brass,FRotator(35,45,0),true);
            Part({0,0,0},{12.5,12.5,4},Ink,FRotator(35,45,0),true);
            Part({0,0,0},{13,13,1.3},Signal,FRotator(35,45,0),true);
        }
        else
        {
            // Reinforced laboratory carrier. A luminous whorl of small
            // nodules encloses the same impossible shape inside the cage.
            for (double S : {-1.,1.})
            {
                for (double T : {-1.,1.})
                {
                    Part({S*22,T*34,5},{5,5,43},Ink);
                    Part({S*22,T*34,16},{6,6,7},Oxide);
                }
                Part({0,S*34,1},{44,3,8},Bone);
                Part({0,S*22,29},{5,5,9},Ink);
            }
            Part({0,0,25},{54,78,5},Bone);
            Part({0,0,28},{50,70,2},Marine);
            Part({0,0,34},{5,49,4},Ink);
            Part({0,0,21},{36,36,3},Ink,FRotator::ZeroRotator,false,2);
            Part({0,0,19},{29,29,1.5},Glow,FRotator::ZeroRotator,false,2);
            Part({0,0,0},{14,14,14},Oxide,FRotator(35,45,0),true);
            for (int I=0;I<20;++I)
            {
                const double A=I*2.4;
                const double Z=I-9.5,R=FMath::Sqrt(110.-Z*Z);
                Part({R*FMath::Cos(A),R*FMath::Sin(A),Z},FVector(5+I%4),
                     I%3?Orchid:Bone,FRotator::ZeroRotator,true,1);
            }
        }
        for (auto& Pair:Batches) Pair.Value->RegisterComponent();
        auto* Lamp=NewObject<UPointLightComponent>(Map.Owner);
        Lamp->SetupAttachment(Root);
        Lamp->SetRelativeLocation({-18,0,8});
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetIntensity(28);
        Lamp->SetLightColor(FLinearColor::FromSRGBColor(Paint(Glow)));
        Lamp->SetAttenuationRadius(162);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
        return Root;
    };
    Map.Owner->ArtifactRoot=Make(false);
    Map.Owner->SpecimenRoot=Make(true);
}

inline void Update(ADock04State& State,float Time)
{
    for (auto* Root : {State.ArtifactRoot.Get(),State.SpecimenRoot.Get()})
    {
        if (!Root || !Root->IsVisible()) continue;
        const bool Sample=Root==State.SpecimenRoot.Get();
        const float Wave=FMath::Sin(Time*(Sample?4.2f:2.3f));
        for (USceneComponent* Child : Root->GetAttachChildren())
        {
            if (auto* Lamp=Cast<UPointLightComponent>(Child)) Lamp->SetIntensity(9.f+5.f*Wave);
            else if (Child->GetClass()==USceneComponent::StaticClass())
                Child->SetRelativeLocationAndRotation({0,0,Sample?3.:8.+1.4*Wave},
                    FRotator(Sample?12.*Wave:0.,Time*(Sample?-19.:46.),0.));
        }
    }
}
}
