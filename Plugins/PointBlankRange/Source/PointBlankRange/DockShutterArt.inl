// Inside ReceivingArt. Leave collision, alarm timing and navigation on the original solids.
static bool ShutterKit(const FDockBuilder& Map)
{
    return Active(Map) && !FParse::Param(FCommandLine::Get(),TEXT("StockShutters"));
}
static void ShutterFrames(FDockBuilder& M)
{
    if (!ShutterKit(M)) return;
    auto Frame=[&](FVector Center,double Width,double Height,double Yaw,bool Fixed)
    {
        FVector Base=Center-FVector(0,0,Height*.5);
        FVector Scale(Width/300.,1.,Height/300.);
        Piece(M,TEXT("ShutterFrame"),Base,Yaw,Scale);
        if (Fixed) Piece(M,TEXT("ShutterLeaf"),Base,Yaw,{Scale.X,.4,Scale.Z});
    };
    Frame(NightShift::Loading,400,420,90,false);
    Frame(NightShift::Counting,260,280,0,false);
    Frame(NightShift::ServiceEntry,280,300,0,false);
    for (const auto& B:FruitCo::Blocks)
        if (B.Color==0x697A79 && B.W==10 && B.H==300 && B.Z==150 &&
            ((B.X==-2700 && B.D==270) || (B.X==2700 && B.D==300)))
            Frame({B.X,B.Y,B.Z},B.D,B.H,90,true);
}
static bool ShutterLeaf(FDockBuilder& Map,UStaticMeshComponent* Door,bool AlongY)
{
    if (!ShutterKit(Map)) return false;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PointBlank/Environment/NightShift/SM_PB_ShutterLeaf.SM_PB_ShutterLeaf"));
    if (!Mesh) return false;
    const FVector Size=Door->GetComponentScale()*100.;
    auto* Leaf=NewObject<UStaticMeshComponent>(Map.Owner);
    Leaf->SetStaticMesh(Mesh);
    SceneFinish::Art(*Leaf);
    Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Leaf->SetCanEverAffectNavigation(false);
    Leaf->SetGenerateOverlapEvents(false);
    Leaf->SetWorldTransform(FTransform(FRotator(0,AlongY ? 90. : 0.,0),
        Door->GetComponentLocation()-FVector(0,0,Size.Z*.5),
        FVector((AlongY ? Size.Y : Size.X)/300.,(AlongY ? Size.X : Size.Y)/30.,Size.Z/300.)));
    Leaf->AttachToComponent(Door,FAttachmentTransformRules::KeepWorldTransform);
    Leaf->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("NS06 shutter %s"),*Door->GetName());
    return true;
}
