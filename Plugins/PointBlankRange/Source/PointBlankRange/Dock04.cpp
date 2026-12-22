#include "Dock04.h"
#include "CombatLab.h"
#include "GuardLab.h"
#include "DockDevTuning.h"
#include "Engine/Engine.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DockMarket.h"
#include "DockContracts.h"
#include "DockRedlineWidget.h"
#include "Misc/ScopeExit.h"
#include "Engine/Texture2D.h"
#include "AudioMixerBlueprintLibrary.h"
#include "DockGuard.h"
#include "DockSound.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "DockNavigation.h"
#include "Net/UnrealNetwork.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Dock04Layout.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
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
    ADock04State* Owner;
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Finish = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    TMap<uint32,UInstancedStaticMeshComponent*> Groups;
    TMap<FName,UInstancedStaticMeshComponent*> Fittings;
    bool bFruitPartitions=false;
    bool bOverhead=false;
    int32 Boxes = 0;

    const TCHAR* Prefix;
    explicit FDockBuilder(ADock04State* InOwner,const TCHAR* InPrefix=TEXT("Dock04")) : Owner(InOwner),Prefix(InPrefix) {}

    void Box(FVector Center, FVector Size, uint32 RGB, double Yaw=0, bool Solid=true, double Pitch=0)
    {
        if (!ensure(Size.GetMin()>0 && !Center.ContainsNaN())) return;
        if (Solid && Owner->Navigation) Owner->Navigation->AddBox(Center,Size);
        const uint32 Key = RGB | (Solid ? 0x1000000u : 0u);
        auto*& Group = Groups.FindOrAdd(Key);
        if (!Group)
        {
            Group = NewObject<UInstancedStaticMeshComponent>(Owner,
                FName(*FString::Printf(TEXT("%s_%07x"), Prefix, Key)));
            Group->SetMobility(EComponentMobility::Static);
            Group->SetNetAddressable();
            // The blockout uses one basic mesh material. Classify the
            // authored finishes once rather than sampling colour at runtime.
            if (RGB==Dock04::Wood || RGB==Dock04::Paper || RGB==Dock04::Band)
                Group->ComponentTags.Add(TEXT("PBWood"));
            else if (RGB==Dock04::Iron || RGB==Dock04::Tin || RGB==Dock04::Teal ||
                     RGB==Dock04::Deep || RGB==Dock04::Amber)
                Group->ComponentTags.Add(TEXT("PBMetal"));
            Group->SetStaticMesh(Cube);
            Group->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
            Group->SetGenerateOverlapEvents(false);
            Group->SetCanEverAffectNavigation(false);
            auto* Mat = UMaterialInstanceDynamic::Create(Finish, Group);
            Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Paint(RGB)));
            Group->SetMaterial(0, Mat);
        }
        Group->AddInstance(FTransform(FRotator(Pitch,Yaw,0), Center, Size/100.), false);
        ++Boxes;
    }

    UTextRenderComponent* Sign(FVector Center, double FacingYaw, const TCHAR* Text, float HeightCm, uint32 RGB)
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
        return Label;
    }

    UPointLightComponent* Light(FVector Position, float Lumens, float RadiusCm, uint32 RGB)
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
        return Lamp;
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

namespace ReceivingArt
{
    static bool PrepareOverhead(FDockBuilder& Map);
    static void CeilingLight(FDockBuilder& Map,FVector P,uint32 Tint,float Power,float Reach);
}
#include "DockNightLayout.inl"
#include "DockReceivingArt.inl"
#include "DockKillhouse.inl"
#include "DockGarageLayout.inl"
#include "DockGarage.inl"
#if !UE_BUILD_SHIPPING
#include "DockGarageCheck.inl"
#endif
namespace
{
enum class EJob : uint8 { None, Power=3, Cash=4, Load=5 };
constexpr uint8 Delivered=8;
const FVector Van=Dock04::VanRear+FVector(0,0,108);
const FVector CaseHalfSize(29,34,18);
struct FTask
{
    EJob Kind;
    FVector Point;
    FString Label;
};

TArray<FTask,TInlineAllocator<2>> Tasks(const ADock04State& State,const ACoopOperator& Player)
{
    TArray<FTask,TInlineAllocator<2>> Result;
    if (State.IsNightShift())
    {
        if ((State.OpenSafes&NightShift::Unlocked) && !(State.Progress&Delivered))
        {
            if (!IsValid(State.Carrier.Get()))
                Result.Add(FTask{EJob::Cash,State.DropPoint.IsZero()?NightShift::Payroll:FVector(State.DropPoint),TEXT("Take payroll")});
            else if (State.Carrier==&Player)
                Result.Add(FTask{EJob::Load,FruitCo::VanLoading+FVector(-12,0,108),TEXT("Load payroll")});
        }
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

#include "TimerManager.h"
namespace
{
namespace Freight { bool Sealed(const ADock04State&,int); }
bool BoxUnlocked(const ADock04State& State,int Index)
{
    if (State.IsNightShift()) return Index==NightShift::SafeBox ? !!(State.OpenSafes&NightShift::Unlocked) : !Freight::Sealed(State,Index);
    if (!State.IsExpedition()) return true;
    if (Index!=0) return true;
    return (State.OpenSafes&(1u<<Index))!=0;
}
}
#include "DockFinds.inl"
#include "DockSecurity.inl"
#include "DockSafe.inl"
#include "DockUITuning.inl"
#if !UE_BUILD_SHIPPING
#include "CombatLab.inl"
#include "DockDevInput.inl"
#endif
#include "DockPack.inl"

void ADock04Controller::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController()) return;
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State) return;
    ReportAge=State->Outcome && ExitResult?FMath::Min(1.f,ReportAge+Dt):0.f;
    if (State->IsGarage() || State->IsExpedition())
    {
        if (!bRegistered && GetPawn()) RegisterOperator();
        if (GetWorld()->TimeSeconds>NoteUntil) HQNote.Reset();
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("GarageCheck")) &&
            FParse::Param(FCommandLine::Get(),TEXT("Dock04Check"))) CheckGarage(*State);
#endif
        if (State->IsGarage())
        {
            if (HQPanel) GaragePointer(false);
            // The separate solo shortcut still travels through the real crew manifest.
            static bool PreviewStarted=false;
            if (!PreviewStarted && GetNetMode()==NM_Standalone && !AccountSlot.IsEmpty() &&
                AccountSlot.StartsWith(TEXT("PB_Dock04_NS01_")) && FParse::Param(FCommandLine::Get(),TEXT("NightPreview")))
            {
                PreviewStarted=true;
                State->Contract=6;
                bReady=true;
                GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.Add(AccountSlot,Kit);
                GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Expedition"))+HQ::Job(6).Options,true);
            }
            return;
        }
        if (!State->Outcome)
            if (const auto* LocalOp=Cast<ACoopOperator>(GetPawn())) TickDistress(*LocalOp);
        if (!bPacking && WasInputKeyJustPressed(EKeys::H)) ServerHeal();
    }
    if (bSuppressShot && !IsInputKeyDown(EKeys::LeftMouseButton)) bSuppressShot=false;
    if (CombatLab::Active(GetWorld()) || PackInput()) return;
    if (State->Outcome)
    {
        if (HasAuthority() && GetWorld()->NextURL.IsEmpty() && WasInputKeyJustPressed(EKeys::F5))
            GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"))+
                (GetNetMode()==NM_ListenServer?TEXT("?listen"):TEXT("")),true);
        return;
    }
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (Op && WasInputKeyJustPressed(EKeys::F) && Safes::Nearby(*State,*Op)>=0) ServerDrill();
    if (WasInputKeyJustPressed(EKeys::V)) ServerDepart();
    else if (WasInputKeyJustPressed(EKeys::E)) ServerUse();
    else if (WasInputKeyJustPressed(EKeys::G)) ServerDropShipment();
}

void ADock04Controller::ServerDropShipment_Implementation()
{
    if (auto* State=GetWorld()->GetGameState<ADock04State>())
        State->DropShipment(Cast<ACoopOperator>(GetPawn()),true);
}

void ADock04Controller::PawnLeavingGame()
{
    // Logout can run after the leaving pawn is already destroyed.
    if (HasAuthority())
        if (auto* State=GetWorld()->GetGameState<ADock04State>())
            State->DropShipment(Cast<ACoopOperator>(GetPawn()));
    Super::PawnLeavingGame();
}

void ADock04Controller::OnUnPossess()
{
    CancelHeal();
    if (HasAuthority())
        if (auto* State=GetWorld()->GetGameState<ADock04State>())
            State->DropShipment(Cast<ACoopOperator>(GetPawn()));
    Super::OnUnPossess();
}

int32 ADock04State::LoadedCount() const
{
    return (Progress&Delivered)?1:0;
}

int32 ADock04State::PayrollValue() const
{
    return IsTraining()?TrainingAward:PayrollPerOperator*DeployedCrew;
}

int32 ADock04State::AbandonedValue(const ACoopOperator& Op) const
{
    if (!IsNightShift()) return 0;
    int32 Value=0;
    for (int I=0;I<Finds.Num();++I)
    {
        const auto& F=Finds[I];
        if (!F.Stowed && (F.Holder==&Op || F.DroppedBy.Get()==&Op))
            Value+=LootValue(*this,EJob(FirstFind+I));
    }
    return Value;
}

bool ADock04State::OrderFilled() const
{
    if (!IsNightShift() || OrderTypes.Num()!=2 || OrderTypes[0]==OrderTypes[1]) return false;
    for (uint8 Type:OrderTypes)
        if (!Type || !Finds.ContainsByPredicate([Type](const FDockFind& F){return F.Type==Type && F.Stowed;})) return false;
    return true;
}

int32 ADock04State::CargoValue() const
{
    if (IsTraining()) return (Progress&Delivered)?TrainingAward:0;
    return StowedValue(*this)+((Progress&Delivered)?PayrollValue():0);
}

void ADock04State::DropShipment(ACoopOperator* Holder,bool bManual,int32 FindIndex)
{
    if (!HasAuthority() || Outcome || !Holder) return;
    if (!bManual)
        for (int I=0; I<Finds.Num(); ++I)
            if (Finds[I].Holder==Holder)
            {
                Finds[I].DroppedBy=Holder;
                DropShipment(Holder,true,I);
            }
    FDockFind* Find=Finds.IsValidIndex(FindIndex)?&Finds[FindIndex]:nullptr;
    if (Find && Find->Holder!=Holder) return;
    const bool Main=!Find && Carrier==Holder && !(Progress & Delivered);
    if (!Find && !Main) return;
    FVector_NetQuantize& Spot=Find?Find->Drop:DropPoint;
    // Try the carrier's facing first, then the space at their feet. Only
    // accept level, supported surfaces still reachable by the same operator.
    Spot=FVector::ZeroVector;
    const FVector Here=Holder->GetActorLocation();
    const double Feet=Here.Z-Holder->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DockDrop),false,Holder);
    for (int I=0; I<=8; ++I)
    {
        const FVector Offset=FRotator(0,Holder->GetControlRotation().Yaw+45*I,0).Vector()*(I==8?0.:86.);
        const FVector Probe(Here.X+Offset.X,Here.Y+Offset.Y,Feet+38);
        FHitResult Floor;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,Probe,Probe-FVector(0,0,190),ECC_Visibility,Params)
            || Floor.ImpactNormal.Z<.98 || Floor.GetActor()!=this) continue;
        const FVector Center=Floor.ImpactPoint+FVector(0,0,CaseHalfSize.Z+1);
        if (!InReach(*Holder,{EJob::Cash,Center,FString()}) ||
            GetWorld()->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeBox(CaseHalfSize),Params)) continue;
        bool Supported=true;
        for (double X : {-1.,1.})
            for (double Y : {-1.,1.})
            {
                const FVector Corner=Floor.ImpactPoint+FVector(X*CaseHalfSize.X,Y*CaseHalfSize.Y,2);
                if (!GetWorld()->LineTraceTestByChannel(Corner,Corner-FVector(0,0,4),ECC_Visibility,Params))
                    Supported=false;
            }
        if (!Supported) continue;
        auto Occupied=[&](const FVector& Other)
        {
            return !Other.IsZero() && FVector::DistSquared(Other,Center)<FMath::Square(92.);
        };
        if (Occupied(DropPoint) ||
            Finds.ContainsByPredicate([&](const FDockFind& F){ return Occupied(F.Drop); })) continue;
        Spot=Center;
        break;
    }
    // No valid floor (for example in midair) restores the original pickup.
    if (Find)
    {
        if (Spot.IsZero()) RecoverFind(*this,FindIndex);
        Find->Holder=nullptr;
    }
    else if (Main) Carrier=nullptr;
    ApplyProgress();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("Dock04 shipment dropped at %s"),Spot.IsZero()?TEXT("origin"):*Spot.ToCompactString());

}

void ADock04Controller::ServerUse_Implementation()
{
    UseNearby(0);
}

void ADock04Controller::UseNearby(uint8 Requested,uint8 Place)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Operator=Cast<ACoopOperator>(GetPawn());
    if (!State || State->IsGarage() || !Operator || State->Outcome ||
        (State->Deadline>0 && State->GetServerWorldTimeSeconds()>=State->Deadline)) return;
    if ((!Requested && TryRevive()) || Operator->Life) return;
    if (!Requested && Safes::Interact(*State,*this,*Operator,false)) return;
    if (!Requested && Freight::AtBoard(*State,*Operator) && !(State->Progress&Freight::Clearance))
    {
        State->Progress|=Freight::Clearance;
        State->ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("NS05 crew pass issued for %s"),Freight::Room(Freight::SpecialBox(*State)));
        return;
    }
    if (!Requested && State->AtVan(*Operator))
    {
        const bool WasFilled=State->OrderFilled();
        for (auto& F : State->Finds)
            if (F.Holder==Operator)
            {
                F.Stowed=true;
                F.Holder=nullptr;
                if (State->IsTraining() && F.Type==Killhouse::Bills) State->Progress|=Delivered;
                State->ForceNetUpdate();
            }
        if (!WasFilled && State->OrderFilled())
            ClientPackNotice(FString::Printf(TEXT("Side order secured. Board for +$%d each."),State->OrderReward));
    }
    for (const auto& Task : Tasks(*State,*Operator))
    {
        if (!InReach(*Operator,Task)) continue;
        if (Requested && (Task.Kind!=EJob::Cash || uint8(Task.Kind)!=Requested)) continue;
        if (Task.Kind==EJob::Cash)
        {
            if (!Requested) { ClientInspect(); return; }
            if (!PlaceCargo(*State,*Operator,Task.Kind,Place))
            {
                ClientPackNotice(TEXT("No fit. Rearrange or rotate with R."));
                return;
            }
        }
        switch (Task.Kind)
        {
        case EJob::Cash: State->Carrier=Operator; State->DropPoint=FVector::ZeroVector; break;
        case EJob::Load: State->Progress |= Delivered; State->Carrier=nullptr; break;
        default: return;
        }
        State->ApplyProgress();
        State->ForceNetUpdate();
        State->EmitStimulus({EDockCue::Handling,Task.Point,850.f,420.f});
        UE_LOG(LogTemp,Display,TEXT("Heist action=%d progress=%d"),int32(Task.Kind),State->Progress);
        if (Requested) ClientPackNotice(TEXT("Packed. Unload at the van to secure the payout."));
        return;
    }
    if (Requested) ClientPackNotice(TEXT("Item no longer in reach or already claimed."));
    else if (ReachableBox(*State,*Operator)!=INDEX_NONE || NearbyFinds(*State,*Operator).Num()) ClientInspect();
}

void ADock04Mode::Logout(AController* Exiting)
{
    auto* State=GetGameState<ADock04State>();
    if (State && State->Carrier && State->Carrier->GetController()==Exiting)
        State->DropShipment(State->Carrier.Get());
    if (State && State->IsGarage()) State->RefreshCrew(Exiting);
    Super::Logout(Exiting);
}

void ADock04State::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADock04State,Progress);
    DOREPLIFETIME(ADock04State,RaidId);
    DOREPLIFETIME(ADock04State,Deadline);
    DOREPLIFETIME(ADock04State,CrewPaid);
    DOREPLIFETIME(ADock04State,GuardsDown);
    DOREPLIFETIME(ADock04State,ElapsedSeconds);
    DOREPLIFETIME(ADock04State,AlarmSeconds);
    DOREPLIFETIME(ADock04State,DeployedCrew);
    DOREPLIFETIME(ADock04State,Survived);
    DOREPLIFETIME(ADock04State,bLeaving);
    DOREPLIFETIME(ADock04State,Passengers);
    DOREPLIFETIME(ADock04State,SecurityLevel);
    DOREPLIFETIME(ADock04State,bWestOrdered);
    DOREPLIFETIME(ADock04State,EscalateAt);
    DOREPLIFETIME(ADock04State,bSecurityOff);
    DOREPLIFETIME(ADock04State,DeliveryUntil);
    DOREPLIFETIME(ADock04State,DyeAt);
    DOREPLIFETIME(ADock04State,OpenSafes);
    DOREPLIFETIME(ADock04State,ClosedRoutes);
    DOREPLIFETIME(ADock04State,bServiceOpen);
    DOREPLIFETIME(ADock04State,DrillEnds);
    DOREPLIFETIME(ADock04State,TrainingDoor);
    DOREPLIFETIME(ADock04State,LessonUntil);
    DOREPLIFETIME(ADock04State,Contract);
    DOREPLIFETIME(ADock04State,BriefRoute);

    DOREPLIFETIME(ADock04State,ReadyCount);
    DOREPLIFETIME(ADock04State,Outcome);
    DOREPLIFETIME(ADock04State,Finds);
    DOREPLIFETIME(ADock04State,OrderTypes);
    DOREPLIFETIME(ADock04State,CashCell);
    DOREPLIFETIME(ADock04State,Carrier);
    DOREPLIFETIME(ADock04State,DropPoint);
}

void ADock04State::ApplyProgress()
{
    if (Navigation) Navigation->Shutters.Reset();
    auto Block=[&](UStaticMeshComponent* Door,bool Closed)
    {
        Door->SetVisibility(Closed,true);
        Door->SetCollisionEnabled(Closed?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        if (Navigation && Closed) Navigation->Shutters.Add(Door->Bounds.GetBox().ExpandBy(40.));
    };
    for (auto& Beam:LoadingBeams) Beam->SetVisibility(!bSecurityOff);
    if (SecurityDisplay)
    {
        SecurityDisplay->SetText(FText::FromString(bSecurityOff?TEXT("OFFLINE"):TEXT("ONLINE")));
        SecurityDisplay->SetTextRenderColor(Paint(bSecurityOff?0x96FFBE:Dock04::Chalk));
    }
    if (ServiceDoor) Block(ServiceDoor,!bServiceOpen);
    if (EscapeDoor) Block(EscapeDoor,!ClosedRoutes);
    for (int I=0;I<RouteShutters.Num();++I) Block(RouteShutters[I],ClosedRoutes&(1<<I));
    for (int I=0;I<MountedDrills.Num();++I)
        MountedDrills[I]->SetVisibility(DrillEnds.IsValidIndex(I) && DrillEnds[I]>0);
    for (int I=0;I<Finds.Num() && I<LooseFinds.Num();++I)
    {
        const bool Visible=!Finds[I].Drop.IsZero();
        LooseFinds[I]->SetVisibility(Visible);
        if (Visible) LooseFinds[I]->SetWorldLocation(FVector(Finds[I].Drop)-FVector(0,0,7));
    }
    if (IsTraining())
    {
        for (int I=0;I<TrainingDoors.Num();++I)
        {
            const bool Closed=I>=TrainingDoor;
            TrainingDoors[I]->SetVisibility(Closed);
            TrainingDoors[I]->SetCollisionEnabled(Closed?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        }
        if (Navigation) Navigation->Gate=TrainingDoors.IsValidIndex(TrainingDoor)?
            TrainingDoors[TrainingDoor]->Bounds.GetBox().ExpandBy(40.):FBox(ForceInit);
        return;
    }
    if (IsNightShift())
    {
        if (Shipment)
        {
            Shipment->SetWorldLocation(DropPoint.IsZero()?NightShift::Payroll:FVector(DropPoint));
            Shipment->SetVisibility((OpenSafes&NightShift::Unlocked) && !Carrier && !(Progress&Delivered));
        }
        return;
    }
}

ADock04Mode::ADock04Mode()
{
    GameStateClass = ADockGarageState::StaticClass();
    PlayerControllerClass = ADock04Controller::StaticClass();
    HUDClass = ADock04HUD::StaticClass();
}

void ADock04Mode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    // Retain the crew rules and operator, skip the firing line starts.
    AGameModeBase::InitGame(MapName, Options, Error);
    GameSession->MaxPlayers = 4;
    // Stale travel URLs must never fall through to an unregistered raid.
    GameStateClass=ADockGarageState::StaticClass();
    if (!UGameplayStatics::HasOption(Options,TEXT("Garage")) && UGameplayStatics::HasOption(Options,TEXT("Expedition")))
    {
        if (UGameplayStatics::HasOption(Options,TEXT("NightShift"))) GameStateClass=ADockNightShiftState::StaticClass();
        else if (UGameplayStatics::HasOption(Options,TEXT("Killhouse"))) GameStateClass=ADockTrainingState::StaticClass();
    }
    const bool Garage=GameStateClass==ADockGarageState::StaticClass();
    const bool Night=GameStateClass==ADockNightShiftState::StaticClass();
    for (int32 I=0; I<4; ++I)
        if (auto* Spot = GetWorld()->SpawnActor<APlayerStart>(Garage?FVector(-620,-225+150*I,92):Night?Dock04::NightSpawn(I):Dock04::Spawn(I), FRotator(0,Night?180.:Dock04::SpawnYaw,0)))
            Spot->PlayerStartTag = TEXT("Crew");
}

void ADock04State::BeginPlay()
{
    // The co-op range owns a separate room, targets and benchmark.
    AGameStateBase::BeginPlay();
    SetActorHiddenInGame(false);
    if (IsGarage())
    {
        FDockBuilder Room(this);
        DockGarage::Build(Room);
        CastChecked<ADockGarageState>(this)->ResolveStations();
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceCheck")) || FParse::Param(FCommandLine::Get(),TEXT("NightCheck"))) SetActorTickEnabled(true);
        return;
    }
    if (HasAuthority()) Navigation=MakeShared<FDockNavigation>();
    Contract=IsA<ADockNightShiftState>()?6:5;
    // Freeze this before registration consumes the manifest during travel.
    if (HasAuthority())
        DeployedCrew=FMath::Clamp(GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.Num(),1,4);
    FDockBuilder Map(this);
    if (IsNightShift()) NightShift::Build(Map);
    else Killhouse::Build(Map);
    BuildLockboxes(Map,*this);
    Safes::Build(Map);
    ReceivingArt::Dress(Map);
    ReceivingArt::Finish(Map);
    Map.FinishScene(IsNightShift());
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
    if (IsExpedition())
    {
        if (HasAuthority()) DrillEnds.SetNumZeroed(Safes::Sites(*this).Num());
        for (const auto& Site:Safes::Sites(*this))
        {
            auto* Drill=Prop(*FString::Printf(TEXT("SafeDrill%d"),Site.Box),
                BoxLocation(*this,Site.Box)+FVector(0,0,9),{31,19,34},0xE98920);
            Drill->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            MountedDrills.Add(Drill);
        }
        if (IsNightShift())
        {
            if (GetNetMode()!=NM_DedicatedServer)
                for (FVector P:{FVector(-2570,-200,395),FVector(1990,-620,272),FVector(2460,-252,267),
                    FVector(420,1330,270),FVector(-2520,890,269)})
                    WarningLights.Add(Map.Light(P,0,430,0xff3410));
            for (int I=0;I<3;++I)
            {
                auto* Beam=Prop(*FString::Printf(TEXT("LightCurtain%d"),I),FruitCo::Beams_Dock04+FVector(0,0,40.+56*I),{3,400,3},Dock04::Red);
                Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                LoadingBeams.Add(Beam);
            }
            if (GetNetMode()!=NM_DedicatedServer)
                for (double Side:{-1.,1.})
                    TailLamps.Add(Map.Light(FruitCo::VanLoading+FVector(-30,Side*99,126),0,118,0xff280c));
            ServiceDoor=Prop(TEXT("ServiceShutter"),NightShift::ServiceEntry,{280,26,300},Dock04::Iron);
            RouteShutters.Add(Prop(TEXT("LoadingShutter"),NightShift::Loading,{30,400,420},Dock04::Red));
            RouteShutters.Add(Prop(TEXT("PayrollShutter"),NightShift::Counting,{260,24,280},Dock04::Red));
            ReceivingArt::ShutterLeaf(Map,ServiceDoor,false);
            for (int I=0;I<RouteShutters.Num();++I)
            {
                auto* Door=RouteShutters[I].Get();
                if (ReceivingArt::ShutterLeaf(Map,Door,I==0)) continue;
                const FVector P=Door->GetComponentLocation(),Size=Door->GetComponentScale()*100.;
                for (int J=0;J<9;++J)
                {
                    auto* Rib=Prop(*FString::Printf(TEXT("Roller%d_%d"),I,J),P+FVector(0,0,(J-4)*Size.Z/10.),
                        {Size.X+4,Size.Y,J==4?33.:5.},J==4?Dock04::Iron:0x913C2D);
                    Rib->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Rib->AttachToComponent(Door,FAttachmentTransformRules::KeepWorldTransform);
                }
            }
            Shipment=Prop(TEXT("Payroll"),NightShift::Payroll,CaseHalfSize*2,Dock04::Amber);
            Shipment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        else if (IsTraining())
        {
            EscapeDoor=Prop(TEXT("SideExit"),Killhouse::Bypass,{26,240,294},Dock04::Teal);
            RouteShutters.Add(Prop(TEXT("CashShutter"),Killhouse::Door(2),{28,300,294},Dock04::Red));
        }
    }
    for (int I=0; I<(IsTraining()?PerBox:FindCount); ++I)
    {
        auto* Parcel=Prop(*FString::Printf(TEXT("LooseFind%d"),I),FVector::ZeroVector,{36,28,22},0xF2A52E);
        Parcel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parcel->SetVisibility(false);
        LooseFinds.Add(Parcel);
    }
    if (IsTraining() || IsNightShift())
    {
        if (IsNightShift())
        {
            bool DeployPatrols=HasAuthority();
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) && FParse::Param(FCommandLine::Get(),TEXT("NightCheck"))
                && !FParse::Param(FCommandLine::Get(),TEXT("NightStairs"))) DeployPatrols=false;
#endif
            if (DeployPatrols) NightShift::Deploy(*GetWorld(),DeployedCrew);
            UE_LOG(LogTemp,Display,TEXT("NS01 warehouse ready authority=%d boxes=%d"),HasAuthority(),Map.Boxes);
        }
        else for (int I=0;I<Killhouse::DoorCount;++I)
        {
            auto* Door=Prop(*FString::Printf(TEXT("TrainingDoor%d"),I),Killhouse::Door(I),{26,300,294},Dock04::Iron);
            Door->ComponentTags.Add(TEXT("PBMetal"));
            TrainingDoors.Add(Door);
        }
        ApplyProgress();
        if (GetNetMode()!=NM_DedicatedServer)
        {
            Impacts.Prepare(*GetWorld());
            LoadReports();
        }
        SetActorTickEnabled(true);
        return;
    }
}

#if !UE_BUILD_SHIPPING
#include "DockSliceCheck.inl"
#include "DockNightCheck.inl"
#include "DockGunReview.inl"
#include "DockDevActions.inl"
#include "DockDevCheck.inl"
#include "CombatLabCheck.inl"
#endif
#include "DockHUD.inl"
void ADock04State::PresentStrike(const FHitResult& Hit,uint8 Slot)
{
    if (!HasAuthority() || !Hit.bBlockingHit || !Hit.GetComponent()) return;
    const auto* Component=Hit.GetComponent();
    const EDockSurface Surface=Cast<ADockGuard>(Hit.GetActor()) || Cast<ACoopOperator>(Hit.GetActor()) ?
        EDockSurface::Body : Component->ComponentHasTag(TEXT("PBWood")) ? EDockSurface::Wood :
        Component->ComponentHasTag(TEXT("PBMetal")) ? EDockSurface::Metal : EDockSurface::Concrete;
    ImpactCue(Hit.ImpactPoint,Hit.ImpactNormal,uint8(Surface),Slot);
}

void ADock04State::ImpactCue_Implementation(FVector_NetQuantize10 Point,FVector_NetQuantizeNormal Normal,
    uint8 Surface,uint8 Slot)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    Impacts.Emit(*GetWorld(),Point,Normal,EDockSurface(Surface),Slot);
    DockSound::Contact(*GetWorld(),Point,EDockSurface(Surface),Slot);
}

#if !UE_BUILD_SHIPPING
#include "DockArtReview.inl"
#endif
void ADock04State::Tick(float Dt)
{
    AGameStateBase::Tick(Dt);
    // Publish only this operator's strongest current sighting. Never send
    // detector identities, headings or remembered positions to the HUD.
    if (HasAuthority() && IsNightShift())
    {
        for (auto P=GetWorld()->GetPlayerControllerIterator();P;++P)
        {
            auto* PC=Cast<ADock04Controller>(P->Get());
            auto* Pawn=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
            if (!PC) continue;
            uint8 Seen=0, Hidden=0;
            if (Pawn && Pawn->bIsCrouched && !Pawn->Life && !Outcome && !bDevFreeze)
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                {
                    if (G->bDown || G->Blind>0 || !G->IsActorTickEnabled()) continue;
                    const auto* Sight=G->Sightings.Find(Pawn);
                    if (Sight && Sight->InView)
                        Seen=FMath::Max(Seen,uint8(FMath::Clamp(FMath::RoundToInt(100*Sight->Progress),1,Sight->Progress>=1?100:99)));
                    else if (G->Suppressing() && G->LastOpponent.Get()==Pawn) Hidden=102;
                    else if (!Hidden && ((G->Checking.Get()==Pawn && G->CheckUntil>0) ||
                        (G->LastOpponent.Get()==Pawn && G->LastVisual<5.f && G->Alerted()))) Hidden=101;
                }
            PC->Exposure=Seen?Seen:Hidden;
        }
    }
    // Remote owners and the local lab use the same authoritative treatment clock.
    if (HasAuthority() && IsExpedition())
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            if (auto* PC=Cast<ADock04Controller>(It->Get()); PC && PC->HealEnd>0)
                PC->TickHeal(*this);
#if !UE_BUILD_SHIPPING
    if (IsNightShift() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ReceivingReview"))) ReviewReceiving(*this);
    if (DockDev::Enabled(*this))
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("CombatLab")))
        {
            CombatLab::Tick(*this);
            if (GuardLab::Active(GetWorld()) && FParse::Param(FCommandLine::Get(),TEXT("GuardSightCheck")))
            {
#include "GuardSightCheck.inl"
            }
            if (GuardLab::Active(GetWorld()) && FParse::Param(FCommandLine::Get(),TEXT("GuardLegCheck")))
            {
#include "GuardLegCheck.inl"
            }
            if (GuardLab::Active(GetWorld()) && FParse::Param(FCommandLine::Get(),TEXT("GuardTacticsCheck")))
            {
#include "GuardTacticsCheck.inl"
            }
            Impacts.Tick(Dt);
            if (CombatLab::CheckMode()) CombatLab::Check(*this);
            return;
        }
        DockDev::Poll();
        if (FParse::Param(FCommandLine::Get(),TEXT("NightDevCheck"))) DockDev::Check(*this);
    }
#endif
    if (HasAuthority() && IsExpedition() && !Outcome) TickHeist(Dt);
    if (IsNightShift() && !Outcome && GetNetMode()!=NM_DedicatedServer) TickShiftCues();
#if !UE_BUILD_SHIPPING
    if (IsNightShift() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("NightContact")))
        NightContactCheck(*GetWorld());
    if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightGunReview")))
        NightGunReview(*GetWorld());
    if (FParse::Param(FCommandLine::Get(),TEXT("NightCheck")) && FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
    {
        if (IsNightShift() && HasAuthority()) TickEscape();
        CheckNightShift();
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("SliceCheck")) && FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
    {
        if (IsTraining()) { TickEscape(); TickTraining(); }
        CheckSlice();
        return;
    }
#endif
    if (IsGarage()) return;
    Impacts.Tick(Dt);
    if (!HasAuthority()) return;
    TickSurvival(Dt);
    TickEscape();
    if (!IsTraining()) return;
    TickTraining();
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
        It->SupplyEmptyReserve(30);
}
