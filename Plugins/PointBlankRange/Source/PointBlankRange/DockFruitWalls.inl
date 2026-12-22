// Included inside NightShift. Only the ground-floor painted masonry partitions
// share this construction. Refrigerated rooms, shutters and office glazing differ.
// Separate visible skids from the original wood solids on every peer.
// The group still owns movement, projectile traces and navigation.
constexpr uint32 TallFruitLayer=0x10000000u, LowFruitLayer=0x20000000u;
constexpr uint32 WorkshopLayer=0x80000000u;
static const TCHAR* WorkshopPiece(const FruitCo::FBlock& B)
{
    if (B.Color==0x697A79 && B.W==320 && B.D==60 && B.H==160 && B.Z==80) return TEXT("ChargerBank");
    if (B.Color==0xB98854 && B.W==100 && B.D==300 && B.H==95 && B.Z==47.5) return TEXT("Workbench");
    return nullptr;
}
constexpr uint32 ForkliftLayer=0x40000000u;
static bool IsLiftBody(const FruitCo::FBlock& B)
{
    return B.Color==0xDD7A22 && B.W==120 && B.D==240 && B.H==105 && B.Z==52.5;
}
constexpr uint32 PalletLayer=0x8000000u;
constexpr uint32 PalletColor=0xB98854;
static bool IsTimberPallet(const FruitCo::FBlock& B)
{
    return B.Color==PalletColor && ((B.W==120 && B.D==100 && B.H==15) ||
        (B.W==110 && B.D==90 && B.H==13));
}

static void BuildPartitions(FDockBuilder& Map)
{
    using namespace Dock04;
    const bool bStock=FParse::Param(FCommandLine::Get(),TEXT("StockWarehouse"));
    bool bStudy=false, bFlip=false;
#if WITH_EDITOR
    bStudy=bStock && Map.Owner->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("FruitWallPreview"));
    bFlip=bStudy && FParse::Param(FCommandLine::Get(),TEXT("FlipWall"));
#endif
    UInstancedStaticMeshComponent* Walls=nullptr;
    if (Map.Owner->GetNetMode()!=NM_DedicatedServer && (bStudy ||
        (!bStock && !FParse::Param(FCommandLine::Get(),TEXT("StockPartitions")))))
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PointBlank/Environment/ScaleReview/FruitCoWall/SM_PB_FruitCoWall_01/StaticMeshes/SM_PB_FruitCoWall_01.SM_PB_FruitCoWall_01"));
        if (Mesh && Mesh->GetBoundingBox().GetSize().Equals({550,20,375},.1) &&
            Mesh->GetBoundingBox().GetCenter().Equals({0,0,187.5},.1))
        {
            Walls=NewObject<UInstancedStaticMeshComponent>(Map.Owner,TEXT("FruitPartitionPanels"));
            Walls->SetStaticMesh(Mesh);
            Walls->SetMobility(EComponentMobility::Static);
            Walls->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Walls->SetGenerateOverlapEvents(false);
            // The continuous interior core casts the partition shadow. Keep the
            // detailed panels out of the Nanite virtual shadow map raster pass.
            Walls->SetCastShadow(bStudy);
            Walls->SetCanEverAffectNavigation(false);
            Map.bFruitPartitions=!bStudy;
        }
        else UE_LOG(LogTemp,Warning,TEXT("Fruit Co panel unavailable or wrong size. Using stock partitions."));
    }
    // Allocate the same solid groups on all peers even when art is disabled.
    constexpr uint32 Masonry=0xB4AD92, StudyGroup=0x2000000, RunGroup=0x4000000;
    int Runs=0;
    for (const auto& B:FruitCo::Blocks)
    {
        const bool bRun=B.Color==Masonry && B.Z==187.5 && B.H==375 && (B.W==20 || B.D==20);
        const bool bOriginal=bRun && B.X==-2425 && B.Y==500;
        uint32 Layer=IsTimberPallet(B) ? PalletLayer : bRun ? (bOriginal ? StudyGroup : RunGroup) : 0;
        if (B.Color==0xE8C23A && B.W==106 && B.D==86 && (B.H==82 || B.H==122))
            Layer=B.H==122 ? TallFruitLayer : LowFruitLayer;
        if (IsLiftBody(B) || (B.Color==0x20272A && B.W==70 && B.D==190 && B.H==105 && B.Z==157.5))
            Layer=ForkliftLayer;
        if (WorkshopPiece(B)) Layer=WorkshopLayer;
        Map.Box({B.X,B.Y,B.Z},{B.W,B.D,B.H},B.Color|Layer);
        // Layer bits separate visuals but the original solids still own weapon impacts.
        if (Layer==WorkshopLayer)
        {
            auto* Body=Map.Groups.FindChecked(B.Color|Layer|0x1000000u);
            Body->ComponentTags.AddUnique(B.Color==Wood ? FName(TEXT("PBWood")) : FName(TEXT("PBMetal")));
        }
        if (!Walls || !bRun || (bStudy && !bOriginal)) continue;
        auto* Solid=Map.Groups.FindChecked(B.Color|Layer|0x1000000u);
        Solid->SetVisibility(false);
        Solid->SetCastShadow(false);
        ++Runs;
        const bool bVertical=B.W==20;
        const double Span=FMath::Max(B.W,B.D), Yaw=bVertical ? 90. : 0.;
        const FVector Origin(B.X,B.Y,0), Axis=bVertical ? FVector::RightVector : FVector::ForwardVector;
        const int Count=FMath::FloorToInt(Span/550.);
        const double Rest=Span-Count*550.;
        const double Start=Count && Rest>=100 ? Rest*.5 : 0.;
        auto Trim=[&](double Along,double Width,double Bottom,double Height,double Depth,uint32 Color)
        {
            Map.Box(Origin+Axis*(Along-Span*.5)+FVector(0,0,Bottom+Height*.5),
                {Width,Depth,Height},Color,Yaw,false);
        };
        // Short steel returns carry the painted stripe to corners and doorways.
        auto Return=[&](double Offset,double Width)
        {
            if (Width<=0.) return;
            const double Mid=Offset+Width*.5;
            Trim(Mid,Width,0,17,18,Iron);
            Trim(Mid,Width,17,122,16,0x24504B);
            Trim(Mid,Width,139,10,17,0xCC8436);
            Trim(Mid,Width,149,211,16,0xB9AD91);
            Trim(Mid,Width,360,15,18,Iron);
            const int Bays=FMath::CeilToInt(Width/105.);
            for (int I=1;I<Bays;++I) Trim(Offset+I*Width/Bays,2,17,343,18,Tin);
            for (double X:{Offset+3.,Offset+Width-3.}) Trim(X,6,0,375,20,Iron);
        };
        Return(0,Start);
        Return(Start+Count*550.,Rest-Start);
        for (int I=0;I<Count;++I)
        {
            const double X=Start+I*550.;
            const FVector Pivot=Origin+Axis*(X+275.-Span*.5);
            // Alternate branded faces on long runs. Leave the approved Security side intact.
            const bool Reverse=bStudy ? bFlip : (I%2==1 || (B.Y==1450 && Count==1));
            Walls->AddInstance(FTransform(FRotator(0,Yaw+(Reverse?180.:0.),0),Pivot));
            if (bStudy) continue;
            // A recessed core closes hairline gaps at the irregular rail edges.
            Trim(X+275,550,0,375,4,Iron);
            if (I>0) Trim(X,6,0,375,21,Iron);
        }
    }
    if (Walls)
    {
        Walls->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("NS06 Fruit Co walls: %d runs, %d unit panels"),Runs,Walls->GetInstanceCount());
    }
}
