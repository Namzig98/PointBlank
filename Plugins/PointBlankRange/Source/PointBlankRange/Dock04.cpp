#include "Dock04.h"
#include "DockGuard.h"
#include "Net/UnrealNetwork.h"
#include "InputCoreTypes.h"
#include "Dock04Layout.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

namespace
{
FColor Paint(uint32 RGB)
{
    return FColor((RGB>>16)&255, (RGB>>8)&255, RGB&255);
}

// A single collision component per finish and solidity. Movement bases
// need the same stable name on the server and each joining machine.
struct FDockBuilder
{
    AActor* Owner;
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Finish = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    TMap<uint32,UInstancedStaticMeshComponent*> Groups;
    int32 Boxes = 0;

    explicit FDockBuilder(AActor* InOwner) : Owner(InOwner) {}

    void Box(FVector Center, FVector Size, uint32 RGB, double Yaw=0, bool Solid=true)
    {
        if (!ensure(Size.GetMin()>0 && !Center.ContainsNaN())) return;
        const uint32 Key = RGB | (Solid ? 0x1000000u : 0u);
        auto*& Group = Groups.FindOrAdd(Key);
        if (!Group)
        {
            Group = NewObject<UInstancedStaticMeshComponent>(Owner,
                FName(*FString::Printf(TEXT("Dock04_%07x"), Key)));
            Group->SetMobility(EComponentMobility::Static);
            Group->SetNetAddressable();
            Group->SetStaticMesh(Cube);
            Group->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
            Group->SetGenerateOverlapEvents(false);
            Group->SetCanEverAffectNavigation(false);
            auto* Mat = UMaterialInstanceDynamic::Create(Finish, Group);
            Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Paint(RGB)));
            Group->SetMaterial(0, Mat);
        }
        Group->AddInstance(FTransform(FRotator(0,Yaw,0), Center, Size/100.), false);
        ++Boxes;
    }

    void Sign(FVector Center, double FacingYaw, const TCHAR* Text, float HeightCm, uint32 RGB)
    {
        auto* Label = NewObject<UTextRenderComponent>(Owner);
        Label->SetWorldLocationAndRotation(Center, FRotator(0,FacingYaw,0));
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetWorldSize(HeightCm);
        Label->SetTextRenderColor(Paint(RGB));
        Label->SetText(FText::FromString(Text));
        Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Label->RegisterComponent();
    }

    void Light(FVector Position, float Lumens, float RadiusCm, uint32 RGB)
    {
        auto* Lamp = NewObject<UPointLightComponent>(Owner);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetWorldLocation(Position);
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetIntensity(Lumens*.55f);
        Lamp->SetLightColor(FLinearColor::FromSRGBColor(Paint(RGB)));
        Lamp->SetAttenuationRadius(RadiusCm);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
    }

    void FinishScene(bool Locked)
    {
        for (const auto& Pair : Groups) Pair.Value->RegisterComponent();
        auto* Sun = NewObject<UDirectionalLightComponent>(Owner);
        Sun->SetMobility(EComponentMobility::Movable);
        Sun->SetWorldRotation(FRotator(Locked ? -72 : -32, 26, 0));
        Sun->SetAtmosphereSunLight(true);
        Sun->SetIntensity(Locked ? 3.f : 8.f);
        Sun->SetLightColor(Locked ? FLinearColor(.47f,.72f,1.f) : FLinearColor(1.f,.82f,.60f));
        Sun->SetLightSourceAngle(2.f);
        Sun->RegisterComponent();
        NewObject<USkyAtmosphereComponent>(Owner)->RegisterComponent();
        auto* Sky = NewObject<USkyLightComponent>(Owner);
        Sky->SetMobility(EComponentMobility::Movable);
        Sky->SetIntensity(Locked ? .55f : 1.1f);
        Sky->SetWorldLocation(FVector(-1400,0,1600));
        Sky->RegisterComponent();
    }
};
}

namespace
{
enum class EJob : uint8 { None, Manifest, Seal, Power, Cash, Load };
constexpr uint8 ManifestRead=1, SealFound=2, PowerCut=4, Delivered=8;
constexpr uint8 Access=SealFound|PowerCut;
const FVector Dispatch(3690,-1180,130), Switch(6860,2290,149), Cash(12550,0,120), Van(-1500,0,108);
FVector Freight(uint8 Bay) { return FVector(5250+1300*Bay,-2375,127); }

struct FTask
{
    EJob Kind;
    FVector Point;
    FString Label;
};

TArray<FTask,TInlineAllocator<2>> Tasks(const ADock04State& State,const ACoopOperator& Player)
{
    TArray<FTask,TInlineAllocator<2>> Result;
    if (State.Progress & Delivered) return Result;
    if (!(State.Progress & ManifestRead))
        Result.Add(FTask{EJob::Manifest,Dispatch,TEXT("Dispatch  /  Read manifest")});
    else if (!(State.Progress & SealFound))
        Result.Add(FTask{EJob::Seal,Freight(State.Bay),FString::Printf(TEXT("Freight 0%d  /  Take seal"),State.Bay+1)});
    if (!(State.Progress & PowerCut))
        Result.Add(FTask{EJob::Power,Switch,TEXT("Power  /  Override security")});
    if (Result.IsEmpty())
    {
        if (!IsValid(State.Carrier.Get())) Result.Add(FTask{EJob::Cash,Cash,TEXT("Counting house  /  Take shipment")});
        else Result.Add(FTask{State.Carrier==&Player ? EJob::Load : EJob::None,Van,
            State.Carrier==&Player ? TEXT("Van  /  Load shipment") : TEXT("Van  /  Escort carrier")});
    }
    return Result;
}

bool InReach(const ACoopOperator& Player, const FTask& Task)
{
    if (Task.Kind==EJob::None || FVector::DistSquared(Player.GetActorLocation(),Task.Point)>FMath::Square(225.)) return false;
    const FVector Eye=Player.GetPawnViewLocation();
    // Stop just short of the panel surface. Reject use through a wall.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DockUse),false,&Player);
    return !Player.GetWorld()->LineTraceTestByChannel(Eye,Task.Point+(Eye-Task.Point).GetSafeNormal()*24.,ECC_Visibility,Params);
}
}

void ADock04Controller::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (IsLocalController() && WasInputKeyJustPressed(EKeys::E)) ServerUse();
}

void ADock04Controller::ServerUse_Implementation()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Operator=Cast<ACoopOperator>(GetPawn());
    if (!State || !Operator) return;
    for (const auto& Task : Tasks(*State,*Operator))
    {
        if (!InReach(*Operator,Task)) continue;
        switch (Task.Kind)
        {
        case EJob::Manifest: State->Progress |= ManifestRead; break;
        case EJob::Seal: State->Progress |= SealFound; break;
        case EJob::Power: State->Progress |= PowerCut; break;
        case EJob::Cash: State->Carrier=Operator; break;
        case EJob::Load: State->Progress |= Delivered; State->Carrier=nullptr; break;
        default: return;
        }
        State->ApplyProgress();
        State->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock04 action=%d progress=%d bay=%d"),int32(Task.Kind),State->Progress,State->Bay+1);
        return;
    }
}

void ADock04Mode::Logout(AController* Exiting)
{
    auto* State=GetGameState<ADock04State>();
    if (State && State->Carrier && State->Carrier->GetController()==Exiting)
    {
        State->Carrier=nullptr;
        State->ApplyProgress();
        State->ForceNetUpdate();
    }
    Super::Logout(Exiting);
}

void ADock04State::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADock04State,Progress);
    DOREPLIFETIME(ADock04State,Bay);
    DOREPLIFETIME(ADock04State,Carrier);
}

void ADock04State::ApplyProgress()
{
    if (!Gate) return;
    const bool Open=(Progress & Access)==Access;
    Gate->SetCollisionEnabled(Open ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    Gate->SetVisibility(!Open);
    Shipment->SetVisibility(!IsValid(Carrier.Get()) && !(Progress & Delivered));
}

ADock04Mode::ADock04Mode()
{
    GameStateClass = ADock04State::StaticClass();
    PlayerControllerClass = ADock04Controller::StaticClass();
    HUDClass = ADock04HUD::StaticClass();
}

void ADock04Mode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    // Retain the crew rules and operator, skip the firing line starts.
    AGameModeBase::InitGame(MapName, Options, Error);
    GameSession->MaxPlayers = 4;
    if (UGameplayStatics::HasOption(Options, TEXT("Lockdown")))
        GameStateClass = ADock04LockdownState::StaticClass();
    for (int32 I=0; I<4; ++I)
        if (auto* Spot = GetWorld()->SpawnActor<APlayerStart>(Dock04::Spawn(I), FRotator(0,Dock04::SpawnYaw,0)))
            Spot->PlayerStartTag = TEXT("Crew");
}

void ADock04State::BeginPlay()
{
    // The co-op range owns a separate room, targets and benchmark.
    AGameStateBase::BeginPlay();
    SetActorHiddenInGame(false);
    const bool Locked = IsA<ADock04LockdownState>();
    FDockBuilder Map(this);
    Dock04::Build(Map, Locked);
    Map.FinishScene(Locked);
    if (HasAuthority())
    {
        Bay=FMath::RandRange(0,2);
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) &&
            FParse::Param(FCommandLine::Get(),TEXT("Dock04Platform"))) Bay=1;
    }
    auto Prop = [&](FName Name,FVector Location,FVector Size,uint32 Color)
    {
        auto* Mesh=NewObject<UStaticMeshComponent>(this,Name);
        Mesh->SetNetAddressable();
        Mesh->SetStaticMesh(Map.Cube);
        Mesh->SetWorldTransform(FTransform(FRotator::ZeroRotator,Location,Size/100.));
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
        auto* Mat=UMaterialInstanceDynamic::Create(Map.Finish,Mesh);
        Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Paint(Color)));
        Mesh->SetMaterial(0,Mat);
        Mesh->RegisterComponent();
        return Mesh;
    };
    Gate=Prop(TEXT("VaultDoor"),{9000,0,160},{48,360,320},0xBB4128);
    Shipment=Prop(TEXT("Shipment"),{12592,0,136},{76,150,48},0x202C31);
    Shipment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ApplyProgress();
    const bool Review=FParse::Param(FCommandLine::Get(),TEXT("Dock04Check"));
    if (HasAuthority() && (!Review || FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards"))))
        ADockGuard::Deploy(*GetWorld(),Bay);
    SceneBuiltFrame = GFrameCounter;
    UE_LOG(LogTemp,Display,TEXT("PB06 Dock04 ready locked=%d boxes=%d groups=%d authority=%d"),
        Locked, Map.Boxes, Map.Groups.Num(), HasAuthority());
    SetActorTickEnabled(FParse::Param(FCommandLine::Get(), TEXT("Dock04Check")));
}

void ADock04HUD::DrawHUD()
{
    AHUD::DrawHUD();
    auto* View = Cast<ACoopOperator>(GetOwningPlayerController()->GetViewTarget());
    auto* State = GetWorld()->GetGameState<ADock04State>();
    if (!Canvas || !State || !View) return;
    DrawRect(FLinearColor(0,0,0,.58f), 20,20,262,48);
    DrawText(State->IsA<ADock04LockdownState>() ? TEXT("DOCK 04    /    LOCKDOWN") : TEXT("THE COMPOUND    /    DOCK 04"),
        FLinearColor(1.f,.75f,.34f),30,25,nullptr,1.1f);
    DrawText(FString::Printf(TEXT("CREW %d/4     %s     %d / %d"), State->PlayerArray.Num(),
        View->bReloading ? TEXT("RELOADING") : View->WeaponSlot==0 ? TEXT("PISTOL") : View->WeaponSlot==1 ? TEXT("5.56") : TEXT("7.62"),
        View->Ammo(),View->Spec().Capacity), FLinearColor::White,30,46);
    const auto Jobs=Tasks(*State,*View);
    const float W=Canvas->SizeX, H=Canvas->SizeY;
    float Row=78;
    if (Jobs.IsEmpty())
    {
        DrawRect(FLinearColor(0,0,0,.76f),20,Row,300,30);
        DrawText(TEXT("SHIPMENT LOADED   /   ROUTE COMPLETE"),FLinearColor::Green,30,Row+7);
    }
    for (const auto& Task : Jobs)
    {
        const FVector To=Task.Point-View->GetActorLocation();
        const float Delta=FRotator::NormalizeAxis(To.Rotation().Yaw-View->GetControlRotation().Yaw);
        const bool Near=InReach(*View,Task) && View==GetOwningPlayerController()->GetPawn();
        const TCHAR* Arrow=FMath::Abs(Delta)<14 ? TEXT("^") : Delta<0 ? TEXT("<") : TEXT(">");
        DrawRect(FLinearColor(0,0,0,.73f),20,Row,302,26);
        DrawText(FString::Printf(TEXT("%s   %s   %.0f m"),Near?TEXT("[E]"):Arrow,*Task.Label,To.Size2D()/100.),
            Near?FLinearColor::Green:FLinearColor::White,30,Row+5,nullptr,1.05f);
        Row+=28;
        if (Near)
        {
            DrawRect(FLinearColor(0,0,0,.8f),W*.5f-132,H*.68f,264,32);
            DrawText(TEXT("[E]   ")+Task.Label,FLinearColor::White,W*.5f-120,H*.68f+6,nullptr,1.2f);
        }
        else if (FMath::Abs(Delta)<65 && To.Size2D()>225)
        {
            const FVector Screen=Project(Task.Point+FVector(0,0,104));
            if (Screen.X>20 && Screen.X<W-20 && Screen.Y>144 && Screen.Y<H-30 && Screen.Z>0)
            {
                DrawRect(FLinearColor(0,0,0,.68f),Screen.X-19,Screen.Y-10,38,20);
                DrawText(FString::Printf(TEXT("%.0fm"),To.Size2D()/100.),FLinearColor(1.f,.79f,.32f),Screen.X-13,Screen.Y-7);
            }
        }
    }
    if (auto* OwnerPC=Cast<ADock04Controller>(GetOwningPlayerController()))
    {
        const float Age=GetWorld()->GetTimeSeconds()-OwnerPC->LastDamage;
        DrawRect(FLinearColor(0,0,0,.7f),20,H-66,212,44);
        DrawText(FString::Printf(TEXT("HEALTH   %d     /     RETRIES   %d"),OwnerPC->Health,OwnerPC->Retries),
            FLinearColor::White,30,H-61);
        DrawRect(FLinearColor(.24f,.26f,.26f),30,H-39,190,7);
        DrawRect(OwnerPC->Health>36?FLinearColor(.25f,.81f,.64f):FLinearColor::Red,30,H-39,1.9f*OwnerPC->Health,7);
        if (Age<.36f) DrawRect(FLinearColor(1,0,0,.38f*(.36f-Age)),0,0,W,H);
        if (Age<3.f && OwnerPC->Retries && OwnerPC->Health==100)
            DrawText(TEXT("DOWNED    /    BACK AT VAN"),FLinearColor::White,W*.5f-105,H*.67f,nullptr,1.3f);
    }
    if (View->HitTime>0)
        for (int X : {-1,1}) for (int Y : {-1,1})
            DrawLine(W*.5f+X*5,H*.5f+Y*5,W*.5f+X*10,H*.5f+Y*10,FLinearColor(1,.55f,.15f),2);
    if (View->Sight()<.65f && !View->bReloading)
        DrawRect(FLinearColor::White, Canvas->SizeX*.5f-2, Canvas->SizeY*.5f-2,4,4);
}

namespace
{
// Probe the collision used by CharacterMovement, independent of any crew
// members currently standing in an aisle. Check ground support as well.
void ProbeDock(UWorld& World, ACoopOperator& Player, bool Locked)
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DockRoute), false);
    for (TActorIterator<ACoopOperator> It(&World); It; ++It) Params.AddIgnoredActor(*It);
    const auto Shape = Player.GetCapsuleComponent()->GetCollisionShape();
    auto Route = [&](const TCHAR* Name, TArray<FVector2D> Points, bool Open = true)
    {
        FHitResult Hit;
        double Distance = 0;
        bool Clear = true;
        for (int32 I=1; I<Points.Num(); ++I)
        {
            const FVector From(Points[I-1], Shape.GetCapsuleHalfHeight()+2);
            const FVector To(Points[I], From.Z);
            Distance += FVector::Distance(From, To);
            if (World.SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,Shape,Params))
            {
                Clear = false;
                break;
            }
            for (int32 N=0; N<=20; ++N)
            {
                const FVector P = FMath::Lerp(From,To,N/20.);
                if (!World.LineTraceTestByChannel(P,P-FVector(0,0,From.Z+5),ECC_Pawn,Params)) Clear=false;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Dock04 route %s open=%d cm=%.0f contact=%s"),Name,Clear,Distance,*Hit.ImpactPoint.ToCompactString());
        ensureAlways(Clear==Open);
    };
    Route(TEXT("direct"), {{-1300,0},{3100,0}}, !Locked);
    Route(TEXT("service"), {{3100,0},{2800,0},{2800,1200},{-1000,1200},{-1000,0},{-1300,0}});
    Route(TEXT("crossing"), {{1450,-1000},{1450,1000}});
    Route(TEXT("street"), {{-1300,0},{-1000,0},{-1000,-1900},{3100,-1900},{3100,-1100},{2800,-1100},{2800,0},{3100,0}});
    Route(TEXT("shop"), {{1900,-1900},{1900,-2740},{2260,-2740}});
    Route(TEXT("case"), {{3100,0},{2800,0},{2800,1200},{-540,1200},{-540,2020},{-1000,2020},{-1000,0},{-1300,0}});
    Route(TEXT("secure"),{{8700,0},{9580,0}},false);
    Route(TEXT("power"),{{4350,1100},{5600,1030},{5600,2070},{6860,2160},{8020,2070},{8020,1000},{8670,1000},{8670,0}});
    Route(TEXT("freight"),{{4350,-1050},{5250,-1050},{5250,-2240},{5250,-1050},{6550,-1050},{6550,-2240},{6550,-1050},{7850,-1050},{7850,-2240}});
    auto Sight = [&](const TCHAR* Name,FVector From,FVector To,bool Blocked)
    {
        FHitResult Hit;
        const bool Obstructed = World.LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
        UE_LOG(LogTemp,Display,TEXT("Dock04 sight %s blocked=%d contact=%s"), Name, Obstructed, *Hit.ImpactPoint.ToCompactString());
        ensureAlways(Obstructed==Blocked);
    };
    Sight(TEXT("van"), {3100,0,163}, {-1518,0,152}, Locked);
    Sight(TEXT("crouch"), {750,235,115}, {1450,235,115}, true);
    Sight(TEXT("stand"), {750,235,163}, {1450,235,163}, false);
}
}

void ADock04State::Tick(float Dt)
{
    AGameStateBase::Tick(Dt);
    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Player = PC ? Cast<ACoopOperator>(PC->GetPawn()) : nullptr;
    if (!PC || !PC->IsLocalController() || !Player) return;
    const bool Locked = IsA<ADock04LockdownState>();
    // Clients can receive the game state during a tick. Let physics register
    // the new static bodies before probing either support or cover.
    if (GFrameCounter <= SceneBuiltFrame + 1) return;
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
    {
        CheckGuards(*Player,Dt);
        return;
    }
    if (ReviewIndex<0)
    {
        ProbeDock(*GetWorld(), *Player, Locked);
        ReviewIndex = 0;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("Dock04JobTest")))
    {
        if (PlayerArray.Num()!=4) return;
        ReviewTime+=Dt;
        if (HasAuthority() && ReviewIndex==0)
        {
            // Isolate shared objectives from movement. Put a different operator
            // at each station and let the owning clients request use.
            const FVector Spots[]={{3550,-1180,91},{Freight(Bay).X,-2240,91},{6860,2160,91},{12410,0,91}};
            int32 I=0;
            for (TActorIterator<ACoopOperator> It(GetWorld()); It && I<4; ++It)
                It->TeleportTo(Spots[I++],FRotator::ZeroRotator);
            ensureAlways(I==4);
            ReviewIndex=1;
        }
        if (HasAuthority() && Carrier && ReviewIndex==1)
        {
            ReviewIndex=2;
            Carrier->TeleportTo({-1360,0,91},FRotator::ZeroRotator);
        }
        if ((Progress & Delivered) && ReviewIndex!=3)
        {
            ensureAlways(!Gate->IsVisible() && !Gate->IsCollisionEnabled() && !Shipment->IsVisible());
            UE_LOG(LogTemp,Display,TEXT("Dock04 job complete progress=%d bay=%d"),Progress,Bay+1);
            ReviewIndex=3;
        }
        if (ReviewTime>=.4f && ReviewIndex!=3)
        {
            ReviewTime=0;
            CastChecked<ADock04Controller>(PC)->ServerUse();
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("Dock04Crew")))
    {
        if (PlayerArray.Num()!=4) return;
        ReviewTime += Dt;
        if (ReviewTime<6.f) Player->AddMovementInput(FVector::ForwardVector);
        if (ReviewTime>=9.f && ReviewIndex==0)
        {
            ++ReviewIndex;
            int32 Count = 0;
            for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
            {
                const FVector P = It->GetActorLocation();
                UE_LOG(LogTemp,Display,TEXT("Dock04 crew local=%d location=%s"),It->IsLocallyControlled(),*P.ToCompactString());
                ensureAlways(P.X>0. && P.Z>85. && P.Z<95.);
                ++Count;
            }
            ensureAlways(Count==4);
            UE_LOG(LogTemp,Display,TEXT("Dock04 crew complete"));
        }
        return;
    }
    ReviewTime += Dt;
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Walk")))
    {
        const double X=Freight(Bay).X;
        TArray<FVector2D> Path = Locked
            ? TArray<FVector2D>{{-1000,0},{-1000,1200},{2800,1200},{2800,0}}
            : TArray<FVector2D>{{-1000,0},{2800,0}};
        Path.Append({{2800,-1110},{3550,-1180},{2800,-1110},{2800,1100},{4350,1100},
            {4350,-1050},{X,-1050},{X,-2240},{X,-1050},{4350,-1050},{4350,1020},
            {5600,1020},{5600,2070},{6860,2160},{8020,2070},{8020,1000},{8670,1000},{8670,0},
            {9610,0},{9610,1040},{10810,1040},{10810,1470},{11310,1470},{11310,0},{12410,0},
            {11310,0},{11310,-1470},{10810,-1470},{10810,-1040},{9610,-1040},{9610,0},
            {8640,0},{8640,-1050},{4340,-1050},{4340,-2630},{3090,-2630},{3090,-1900},
            {-1000,-1900},{-1000,0},{-1360,0}});
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Platform")))
        {
            // Walk over the steel platform on the way out.
            const int32 Turn=Path.IndexOfByKey(FVector2D(8640,0));
            Path.Insert({{8640,570},{5040,570},{4350,570},{4350,-1050}},Turn+1);
            Path.RemoveAt(Turn+5,2);
        }
        const FVector Offset = FVector(Path[ReviewIndex],0)-Player->GetActorLocation();
        if (Offset.Size2D()<32)
        {
            CastChecked<ADock04Controller>(PC)->ServerUse();
            if (++ReviewIndex==Path.Num())
            {
                ensureAlways(Progress==(Access|ManifestRead|Delivered));
                UE_LOG(LogTemp,Display,TEXT("Dock04 walk finished locked=%d seconds=%.2f"), Locked, ReviewTime);
                SetActorTickEnabled(false);
                PC->ConsoleCommand(TEXT("quit"));
            }
            return;
        }
        if (ReviewTime>290)
        {
            UE_LOG(LogTemp,Error,TEXT("Dock04 stuck goal=%d at %s"),ReviewIndex,*Player->GetActorLocation().ToString());
            PC->ConsoleCommand(TEXT("quit"));
        }
        PC->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
        Player->AddMovementInput(Offset.GetSafeNormal2D(), FMath::Min(1.,Offset.Size2D()/80.));
        return;
    }

    struct FView { FVector2D Position; double Yaw; };
    const FView Views[] = {{{-1100,-120},0}, {{3100,0},180}, {{370,0},0}, {{-1000,-1900},0},
        {{2800,1200},180}, {{-1000,1200},-110}, {{-1000,0},180},
        {{2860,-1190},15}, {{1450,-280},-164}, {{1900,-2100},-65}, {{-1900,320},-8},
        {{4380,150},-17},{{6460,402},-90},{{6860,1580},90},{{8000,12},0},
        {{9660,1040},-37},{{11320,0},0},{{5300,-1570},-93},{{8680,40},172}};
    const int32 Shot = FMath::FloorToInt(ReviewTime/1.5f);
    if (Shot>=UE_ARRAY_COUNT(Views)) { PC->ConsoleCommand(TEXT("quit")); return; }
    if (ReviewIndex==Shot)
    {
        Player->SetActorLocation(FVector(Views[Shot].Position,Shot==12?341:91), false, nullptr, ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(Shot==12?-8:-4,Views[Shot].Yaw,0));
        ++ReviewIndex;
    }
    const float Time = Shot*1.5f + 1.3f;
    if (ReviewTime>=Time && ReviewTime-Dt<Time)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Dock04Job%s%d.png"),Locked?TEXT("Lock"):TEXT("Day"),Shot),false,false);
}
