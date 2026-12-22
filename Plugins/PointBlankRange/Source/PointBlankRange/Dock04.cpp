#include "Dock04.h"
#include "DockDevTuning.h"
#include "Engine/Engine.h"
#include "Camera/CameraActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DockProof.h"
#include "DockMarket.h"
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
    int32 Boxes = 0;

    const TCHAR* Prefix;
    explicit FDockBuilder(ADock04State* InOwner,const TCHAR* InPrefix=TEXT("Dock04")) : Owner(InOwner),Prefix(InPrefix) {}

    void Box(FVector Center, FVector Size, uint32 RGB, double Yaw=0, bool Solid=true)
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

#include "DockNightLayout.inl"
namespace NightShift
{
constexpr int SafeBox=6;
constexpr uint16 Unlocked=1u<<SafeBox;
const FVector Boxes[]={{-1170,-800,86},{-735,-1650,86},{550,-750,86},{2000,1200,86},{-740,-1620,462},{1660,-1560,462},{1970,50,86}};
const FVector Payroll=Boxes[SafeBox]+FVector(0,0,11);
const FVector ServiceEntry(-400,1800,150);
}
#include "DockKillhouse.inl"
#include "DockSecurity.inl"
#include "DockGarageLayout.inl"
#include "DockGarage.inl"
#include "DockArtifact.inl"
#include "DockDollhouse.inl"

namespace Contracts
{
void Build(FDockBuilder& Map);
const FVector PayrollCase(10000,-6400,21);
}

namespace
{
enum class EJob : uint8 { None, Manifest, Seal, Power, Cash, Load, Code, Goods, Jewels, Stow, Badge, Bypass, Specimen };
constexpr uint8 ManifestRead=1, SealFound=2, PowerCut=4, Delivered=8, CodeFound=16;
constexpr uint8 Access=SealFound|PowerCut;
const FVector Dispatch(3690,-1180,130), Switch(6860,2290,149), Cash(12550,0,120), Van=Dock04::VanRear+FVector(0,0,108);
const FVector AdminCard(4300,6650,116.8), VaultMarker(8972,0,126);
const FVector Shelf(12592,0,136), CaseHalfSize(29,34,18);
FVector Freight(uint8 Bay) { return FVector(5250+1300*Bay,-2375,127); }

bool SecurityOpen(const ADock04State& State)
{
    return State.bBreached || ((State.Progress & Access)==Access && (!State.Route || (State.Progress & CodeFound)));
}

FVector Ledger(const ADock04State& State)
{
    return State.Route==1 ? FVector(4600,-7450,125) : FVector(8000,6450,125);
}

FVector CasePoint(const ADock04State& State,bool Teller)
{
    const auto& Drop=Teller!=State.bSwapCases?State.JewelDrop:State.GoodsDrop;
    if (!Drop.IsZero()) return FVector(Drop);
    return Teller?FVector(10550,1595,142):Freight((State.Bay+1)%3)+FVector(147,-80,25);
}

struct FTask
{
    EJob Kind;
    FVector Point;
    FString Label;
};

TArray<FTask,TInlineAllocator<2>> Tasks(const ADock04State& State,const ACoopOperator& Player)
{
    TArray<FTask,TInlineAllocator<2>> Result;
    if (State.IsTraining()) return Result;
    if (State.IsNightShift())
    {
        if ((State.OpenSafes&NightShift::Unlocked) && !(State.Progress&Delivered))
        {
            if (!IsValid(State.Carrier.Get()))
                Result.Add(FTask{EJob::Cash,State.DropPoint.IsZero()?NightShift::Payroll:FVector(State.DropPoint),TEXT("Take payroll")});
            else if (State.Carrier==&Player)
                Result.Add(FTask{EJob::Load,Van+Dock04::NightOffset,TEXT("Load payroll")});
        }
        return Result;
    }
    const bool Special=State.IsPayroll() || State.IsWiretap();
    const bool Locked=!SecurityOpen(State);
    // Breaching opens the vault, but cannot forge clearance or tap Relay.
    if (Special || Locked)
    {
        if (!(State.Progress & ManifestRead))
            Result.Add(FTask{EJob::Manifest,Dispatch,TEXT("Dispatch  /  Read manifest")});
        else if (State.Route && !(State.Progress & CodeFound))
            Result.Add(FTask{EJob::Code,Ledger(State),State.IsWiretap()?TEXT("Relay  /  Tap communications"):
                State.IsPayroll()?TEXT("Customs  /  Clear payroll shipment"):State.Route==1 ?
                TEXT("Customs  /  Copy vault code") : TEXT("Relay  /  Copy vault code")});
    }
    if (Locked)
    {
        if ((State.Progress & ManifestRead) && !(State.Progress & SealFound))
            Result.Add(FTask{EJob::Seal,Freight(State.Bay),FString::Printf(TEXT("Freight 0%d  /  Take seal"),State.Bay+1)});
        if (!(State.Progress & PowerCut))
            Result.Add(FTask{EJob::Power,Switch,TEXT("Power  /  Override security")});
        if (State.Route && (State.Progress & ManifestRead) && !State.bHasBadge)
            Result.Add(FTask{EJob::Badge,AdminCard,TEXT("Admin  /  Take manager card")});
        if (State.bHasCharge || State.bHasBadge)
            Result.Add(FTask{EJob::Bypass,VaultMarker,TEXT("Vault  /  Bypass security")});
    }
    if (!(State.Progress & Delivered) && (State.IsPayroll() ? (State.Progress & CodeFound)!=0 : !Special && Result.IsEmpty()))
    {
        if (!IsValid(State.Carrier.Get()))
        {
            if (State.IsPayroll() && State.DropPoint.IsZero())
                Result.Add(FTask{EJob::Cash,Contracts::PayrollCase,TEXT("Motor pool  /  Take payroll")});
            else if (State.Transit==1)
                Result.Add(FTask{EJob::None,State.CashTarget(),TEXT("Intercept cash courier")});
            else if (State.Transit || !State.DropPoint.IsZero())
                Result.Add(FTask{EJob::Cash,State.CashTarget(),State.Transit==3 && State.DropPoint.X>9400 && State.DropPoint.Y<-4400
                    ? TEXT("Vehicle depot  /  Take shipment") : TEXT("Recover shipment")});
            else Result.Add(FTask{EJob::Cash,Cash,TEXT("Counting house  /  Take shipment")});
        }
        else Result.Add(FTask{State.Carrier==&Player ? EJob::Load : EJob::None,Van,
            State.Carrier==&Player ? TEXT("Van  /  Load shipment") : TEXT("Van  /  Escort carrier")});
    }
    if (State.Route && !State.bBonusLoaded && ((State.Progress & ManifestRead) || State.bBreached))
    {
        if (State.HasBonus(&Player) && State.Carrier!=&Player)
            Result.Add(FTask{EJob::Stow,Van,State.BonusKind==3?TEXT("Van  /  Stow specimen $16,000"):State.BonusKind==1 ?
                TEXT("Van  /  Stow goods $4,000") : TEXT("Van  /  Stow jewels $8,000")});
        if (!State.BonusKind)
        {
            if (State.InRift() && State.RiftAge()>=2)
                Result.Add(FTask{EJob::Specimen,State.SpecimenDrop.IsZero()?RiftProps::Specimen:FVector(State.SpecimenDrop),TEXT("Inspect specimen")});
            auto AddCase=[&](bool Teller,FString Label)
            {
                const bool Jewel=Teller!=State.bSwapCases;
                const auto& Drop=Jewel?State.JewelDrop:State.GoodsDrop;
                Result.Add(FTask{Jewel?EJob::Jewels:EJob::Goods,CasePoint(State,Teller),
                    Drop.IsZero()?Label:FString(TEXT("Dropped case"))});
            };
            AddCase(false,FString::Printf(TEXT("Freight 0%d  /  Case"),1+(State.Bay+1)%3));
            if (SecurityOpen(State)) AddCase(true,TEXT("Teller B  /  Case"));
        }
    }
    return Result;
}

bool InReach(const ACoopOperator& Player, const FTask& Task)
{
    if (Task.Kind==EJob::None || Task.Kind==EJob::Bypass || FVector::DistSquared(Player.GetActorLocation(),Task.Point)>FMath::Square(225.)) return false;
    const FVector Eye=Player.GetPawnViewLocation();
    // Stop just short of the panel surface. Reject use through a wall.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DockUse),false,&Player);
    return !Player.GetWorld()->LineTraceTestByChannel(Eye,Task.Point+(Eye-Task.Point).GetSafeNormal()*24.,ECC_Visibility,Params);
}
}

#include "TimerManager.h"
namespace
{
bool BoxUnlocked(const ADock04State& State,int Index)
{
    if (State.IsNightShift()) return Index!=NightShift::SafeBox || (State.OpenSafes&NightShift::Unlocked);
    if (!State.IsExpedition()) return true;
    if (State.IsTraining()?Index!=0:(Index!=2 && Index!=9)) return true;
    return (State.OpenSafes&(1u<<Index))!=0;
}
}
#include "DockFinds.inl"
#include "DockSafe.inl"
#include "DockUITuning.inl"
#if !UE_BUILD_SHIPPING
#include "DockDevInput.inl"
#endif
#include "DockPack.inl"

void ADock04Controller::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController()) return;
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!State) return;
    if (State->IsGarage() || State->IsExpedition())
    {
        if (!bRegistered && GetPawn()) RegisterOperator();
        if (GetWorld()->TimeSeconds>NoteUntil) HQNote.Reset();
        if (FParse::Param(FCommandLine::Get(),TEXT("GarageCheck")) &&
            FParse::Param(FCommandLine::Get(),TEXT("Dock04Check"))) CheckGarage(*State);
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
                GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Expedition"))+HQ::Jobs[5].Options,true);
            }
            return;
        }
        if (!bPacking && WasInputKeyJustPressed(EKeys::H)) ServerHeal();
    }
    if (bSuppressShot && !IsInputKeyDown(EKeys::LeftMouseButton)) bSuppressShot=false;
    if (PackInput()) return;
    if (State->Outcome)
    {
        PaymentChanged();
        // Exercise the same travel path as F5 with a disposable test profile.
        static bool TestedReplay=false;
        const bool Repeat=!TestedReplay && FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) &&
            FParse::Param(FCommandLine::Get(),TEXT("Dock04Raid")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RaidRepeat"));
        if (HasAuthority() && GetWorld()->NextURL.IsEmpty() && (WasInputKeyJustPressed(EKeys::F5) || Repeat))
        {
            if (Repeat) TestedReplay=true;
            const FString Options=State->IsExpedition()?TEXT("?Garage"):State->IsA<ADock04LockdownState>()?TEXT("?Lockdown"):TEXT("");
            GetWorld()->ServerTravel(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode")+Options+
                (GetNetMode()==NM_ListenServer?TEXT("?listen"):TEXT("")),true);
        }
        return;
    }
    PrepareStock();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State->IsExpedition() && HasAuthority() && Op && !Op->Life && State->AtVan(*Op) && !State->bHasCharge &&
        !SecurityOpen(*State) && Balance>=State->ChargePrice && IsInputKeyDown(EKeys::B))
    {
        const float Previous=BuyHold;
        BuyHold+=Dt;
        if (Previous<1.f && BuyHold>=1.f) BuyCharge();
    }
    else BuyHold=0;
    if (!State->IsNightShift() && BreachInput()) return;
    if (Op && WasInputKeyJustPressed(EKeys::F) && Safes::Nearby(*State,*Op)>=0) ServerDrill();
    if (State->InRift() && WasInputKeyJustPressed(EKeys::T)) ServerUnloadCase();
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
    if (HasAuthority())
        if (auto* State=GetWorld()->GetGameState<ADock04State>())
            State->DropShipment(Cast<ACoopOperator>(GetPawn()));
    Super::OnUnPossess();
}

int32 ADock04State::LoadedCount() const
{
    return int32((Progress & Delivered)!=0)+int32(bBonusLoaded);
}

int32 ADock04State::CargoValue() const
{
    if (IsTraining()) return (Progress&Delivered)?TrainingAward:0;
    return StowedValue(*this)+((Progress & Delivered)?(IsWiretap()?24000:18000):0)+(bBonusLoaded?(BonusKind==3?SpecimenPrice:BonusKind==1?4000:8000):0);
}

bool ADock04State::HasBonus(const ACoopOperator* Holder) const
{
    return Holder && BonusCarrier==Holder;
}

void ADock04State::DropShipment(ACoopOperator* Holder,bool bManual,bool bBonusOnly,int32 FindIndex)
{
    if (!HasAuthority() || Outcome || !Holder) return;
    if (!bManual)
        for (int I=0; I<Finds.Num(); ++I)
            if (Finds[I].Holder==Holder) DropShipment(Holder,true,false,I);
    FDockFind* Find=Finds.IsValidIndex(FindIndex)?&Finds[FindIndex]:nullptr;
    if (Find && Find->Holder!=Holder) return;
    const bool Main=!Find && !bBonusOnly && Carrier==Holder && !(Progress & Delivered);
    if (!Find && !Main && !HasBonus(Holder)) return;
    FVector_NetQuantize& Spot=Find?Find->Drop:Main ? DropPoint : (BonusKind==3 ? SpecimenDrop : BonusKind==1 ? GoodsDrop : JewelDrop);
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
        if (Occupied(DropPoint) || Occupied(GoodsDrop) || Occupied(JewelDrop) || Occupied(SpecimenDrop) ||
            Finds.ContainsByPredicate([&](const FDockFind& F){ return Occupied(F.Drop); })) continue;
        Spot=Center+FVector(0,0,(!Find && !Main && BonusKind==3)?8:0);
        break;
    }
    // No valid floor (for example in midair) restores the original pickup.
    if (Find)
    {
        if (Spot.IsZero()) RecoverFind(*this,FindIndex);
        Find->Holder=nullptr;
    }
    else if (Main) Carrier=nullptr;
    else
    {
        BonusCarrier=nullptr;
        BonusKind=0;
    }
    if (!bManual && HasBonus(Holder)) DropShipment(Holder);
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
    if (!Requested && State->CanInspect(*Operator))
    {
        State->StartSplit(*Operator);
        return;
    }
    if (!Requested && State->AtVan(*Operator))
    {
        for (auto& F : State->Finds)
            if (F.Holder==Operator)
            {
                F.Stowed=true;
                F.Holder=nullptr;
                if (State->IsTraining() && F.Type==Killhouse::Bills) State->Progress|=Delivered;
                State->ForceNetUpdate();
            }
    }
    if (GetNetMode()!=NM_Standalone && State->ReviewIndex==0 && FParse::Param(FCommandLine::Get(),TEXT("Dock04Cargo")) &&
        InReach(*Operator,{EJob::Cash,Cash,FString()}))
    {
        // Record every eligible requester, including those rejected after the first.
        if (State->CargoClaims.Num() && !ensureAlways(State->Carrier!=nullptr)) return;
        State->CargoClaims.Add(Operator);
    }
    for (const auto& Task : Tasks(*State,*Operator))
    {
        if (!InReach(*Operator,Task)) continue;
        if (Requested && (uint8(Task.Kind)!=Requested || !IsPickup(Task.Kind))) continue;
        if (IsPickup(Task.Kind))
        {
            if (!Requested) { ClientInspect(); return; }
            if (UnknownCase(*this,Task.Kind))
            {
                ClientPackNotice(TEXT("Search this case before packing it."));
                return;
            }
            if (UsesGrid(Task.Kind) && !PlaceCargo(*State,*Operator,Task.Kind,Place))
            {
                ClientPackNotice(TEXT("No fit. Rearrange or rotate with R."));
                return;
            }
        }
        switch (Task.Kind)
        {
        case EJob::Manifest: State->Progress |= ManifestRead; break;
        case EJob::Seal: State->Progress |= SealFound; break;
        case EJob::Power: State->Progress |= PowerCut; break;
        case EJob::Badge: State->bHasBadge=true; break;
        case EJob::Code: State->Progress |= CodeFound; break;
        case EJob::Specimen:
        case EJob::Goods:
        case EJob::Jewels:
            State->BonusKind=Task.Kind==EJob::Specimen?3:Task.Kind==EJob::Goods ? 1 : 2;
            State->BonusCarrier=Operator;
            if (State->BonusKind==3) State->SpecimenDrop=FVector::ZeroVector;
            else if (State->BonusKind==1) State->GoodsDrop=FVector::ZeroVector;
            else State->JewelDrop=FVector::ZeroVector;
            break;
        case EJob::Stow:
            State->bBonusLoaded=true;
            State->BonusCarrier=nullptr;
            break;
        case EJob::Cash: State->Carrier=Operator; State->DropPoint=FVector::ZeroVector; break;
        case EJob::Load: State->Progress |= Delivered; State->Carrier=nullptr; break;
        default: return;
        }
        State->ApplyProgress();
        State->ForceNetUpdate();
        State->EmitStimulus({EDockCue::Handling,Task.Point,Task.Kind==EJob::Power?1700.f:850.f,420.f});
        UE_LOG(LogTemp,Display,TEXT("Dock04 action=%d progress=%d bay=%d"),int32(Task.Kind),State->Progress,State->Bay+1);
        if (Requested) ClientPackNotice(UsesGrid(Task.Kind)?TEXT("Packed. Unload at the van to secure the payout."):TEXT("Quest item shared with crew. Hover for details."));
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
    if (State && State->BonusCarrier && State->BonusCarrier->GetController()==Exiting)
        State->DropShipment(State->BonusCarrier.Get());
    if (State && State->IsGarage()) State->RefreshCrew(Exiting);
    Super::Logout(Exiting);
}

void ADock04State::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADock04State,Progress);
    DOREPLIFETIME(ADock04State,bHasCharge);
    DOREPLIFETIME(ADock04State,bHasBadge);
    DOREPLIFETIME(ADock04State,bBreached);
    DOREPLIFETIME(ADock04State,BreachPhase);
    DOREPLIFETIME(ADock04State,BreachStart);
    DOREPLIFETIME(ADock04State,Breacher);
    DOREPLIFETIME(ADock04State,Transit);
    DOREPLIFETIME(ADock04State,Courier);
    DOREPLIFETIME(ADock04State,RaidId);
    DOREPLIFETIME(ADock04State,Deadline);
    DOREPLIFETIME(ADock04State,bLeaving);
    DOREPLIFETIME(ADock04State,Passengers);
    DOREPLIFETIME(ADock04State,RiftStart);
    DOREPLIFETIME(ADock04State,ReleasedAt);
    DOREPLIFETIME(ADock04State,SpecimenDrop);
    DOREPLIFETIME(ADock04State,bSealed);
    DOREPLIFETIME(ADock04State,SecurityLevel);
    DOREPLIFETIME(ADock04State,EscalateAt);
    DOREPLIFETIME(ADock04State,bSecurityOff);
    DOREPLIFETIME(ADock04State,DeliveryUntil);
    DOREPLIFETIME(ADock04State,OpenSafes);
    DOREPLIFETIME(ADock04State,ClosedRoutes);
    DOREPLIFETIME(ADock04State,bServiceOpen);
    DOREPLIFETIME(ADock04State,DrillEnds);
    DOREPLIFETIME(ADock04State,TrainingDoor);
    DOREPLIFETIME(ADock04State,LessonUntil);
    DOREPLIFETIME(ADock04State,Contract);
    DOREPLIFETIME(ADock04State,UploadStart);

    DOREPLIFETIME(ADock04State,ReadyCount);
    DOREPLIFETIME(ADock04State,Outcome);
    DOREPLIFETIME(ADock04State,Finds);
    DOREPLIFETIME(ADock04State,Bay);
    DOREPLIFETIME(ADock04State,Route);
    DOREPLIFETIME(ADock04State,bSwapCases);
    DOREPLIFETIME(ADock04State,CashCell);
    DOREPLIFETIME(ADock04State,BonusCell);
    DOREPLIFETIME(ADock04State,BonusKind);
    DOREPLIFETIME(ADock04State,BonusCarrier);
    DOREPLIFETIME(ADock04State,bBonusLoaded);
    DOREPLIFETIME(ADock04State,GoodsDrop);
    DOREPLIFETIME(ADock04State,JewelDrop);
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
    if (!Gate) return;
    const bool Open=SecurityOpen(*this);
    CodeBook->SetWorldLocation(Ledger(*this));
    CodeBook->SetVisibility(Route && (!Open || IsPayroll() || IsWiretap()) && (Progress & ManifestRead) && !(Progress & CodeFound));
    Badge->SetVisibility(Route && !Open && (Progress & ManifestRead) && !bHasBadge,true);
    GoodsCase->SetWorldLocation(CasePoint(*this,false));
    JewelCase->SetWorldLocation(CasePoint(*this,true));
    GoodsCase->SetVisibility(Route && ((Progress & ManifestRead) || bBreached) && !BonusKind);
    JewelCase->SetVisibility(Route && Open && !BonusKind);
    Gate->SetCollisionEnabled(Open ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    Gate->SetVisibility(!Open);
    if (Navigation) Navigation->Gate=Open?FBox(ForceInit):Gate->Bounds.GetBox().ExpandBy(40.);
    Shipment->SetWorldLocation(Transit?CashTarget():(DropPoint.IsZero()?(IsPayroll()?Contracts::PayrollCase:Shelf):FVector(DropPoint)));
    Shipment->SetVisibility(!IsWiretap() && (!IsPayroll() || (Progress&CodeFound)) && !IsValid(Carrier.Get()) && !(Progress & Delivered));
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
    const bool Garage=UGameplayStatics::HasOption(Options,TEXT("Garage"));
    if (Garage) GameStateClass=ADockGarageState::StaticClass();
    else if (UGameplayStatics::HasOption(Options,TEXT("Expedition")))
    {
        if (UGameplayStatics::HasOption(Options,TEXT("NightShift"))) GameStateClass=ADockNightShiftState::StaticClass();
        else if (UGameplayStatics::HasOption(Options,TEXT("Killhouse"))) GameStateClass=ADockTrainingState::StaticClass();
        else if (UGameplayStatics::HasOption(Options,TEXT("Payroll"))) GameStateClass=ADockPayrollState::StaticClass();
        else if (UGameplayStatics::HasOption(Options,TEXT("Wiretap"))) GameStateClass=ADockWiretapState::StaticClass();
        else GameStateClass=UGameplayStatics::HasOption(Options,TEXT("Lockdown"))?ADockNightState::StaticClass():ADockExpeditionState::StaticClass();
    }
    else if (UGameplayStatics::HasOption(Options, TEXT("Lockdown")))
        GameStateClass = ADock04LockdownState::StaticClass();
    const FVector Offset=GameStateClass==ADockNightShiftState::StaticClass()?Dock04::NightOffset:FVector::ZeroVector;
    for (int32 I=0; I<4; ++I)
        if (auto* Spot = GetWorld()->SpawnActor<APlayerStart>(Garage?FVector(-620,-225+150*I,92):Dock04::Spawn(I)+Offset, FRotator(0,Dock04::SpawnYaw,0)))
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
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceCheck")) || FParse::Param(FCommandLine::Get(),TEXT("NightCheck"))) SetActorTickEnabled(true);
        return;
    }
    const bool Locked = IsA<ADock04LockdownState>();
    if (HasAuthority()) Navigation=MakeShared<FDockNavigation>();
    if (IsExpedition()) Contract=IsA<ADockNightShiftState>()?6:IsA<ADockTrainingState>()?5:IsA<ADockPayrollState>()?3:IsA<ADockWiretapState>()?4:Locked?2:1;
    FDockBuilder Map(this);
    if (IsNightShift()) { NightShift::Build(Map); BuildLockboxes(Map,*this); }
    else if (IsTraining()) { Killhouse::Build(Map); BuildLockboxes(Map,*this); }
    else
    {
        Dock04::Build(Map, Locked);
        Contracts::Build(Map);
        BuildLockboxes(Map,*this);
    }
    if (IsExpedition()) Safes::Build(Map);
    Map.FinishScene(Locked || IsNightShift());
    auto DressReceiving=[&](FName Label,const TCHAR* Path)
    {
        auto* BayAsset=LoadObject<UStaticMesh>(nullptr,Path);
        if (!BayAsset) return;
        auto* Skin=NewObject<UStaticMeshComponent>(this,Label);
        Skin->SetStaticMesh(BayAsset);
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Skin->SetCanEverAffectNavigation(false);
        const TMap<FName,uint32> Colors={{TEXT("M_PB_Teal"),0x25646A},{TEXT("M_PB_Shade"),0x152A31},
            {TEXT("M_PB_Ochre"),0xE49D38},{TEXT("M_PB_Wheat"),0xF1D8A1},
            {TEXT("M_PB_Steel"),0x789093},{TEXT("M_PB_Oxide"),0x914630}};
        for (const auto& Pair:Colors)
        {
            const int Index=Skin->GetMaterialIndex(Pair.Key);
            if (!ensure(Index!=INDEX_NONE)) continue;
            auto* Surface=UMaterialInstanceDynamic::Create(Map.Finish,Skin);
            Surface->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Paint(Pair.Value)));
            Skin->SetMaterial(Index,Surface);
        }
        Skin->RegisterComponent();
    };
    if (!IsTraining() && !IsNightShift()) DressReceiving(TEXT("Bay01"),TEXT("/Game/PointBlank/Environment/Dock04/Bay/SM_PB_Bay_01.SM_PB_Bay_01"));
    if (!IsTraining() && !IsNightShift()) DressReceiving(TEXT("ReceivingWings"),TEXT("/Game/PointBlank/Environment/Dock04/Receiving/SM_PB_Receiving.SM_PB_Receiving"));
    if (HasAuthority() && !IsTraining() && !IsNightShift())
    {
        Bay=FMath::RandRange(0,2);
        bSwapCases=FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) ?
            FParse::Param(FCommandLine::Get(),TEXT("SwapCases")) : FMath::RandBool();
        if (IsExpedition() || FParse::Param(FCommandLine::Get(),TEXT("RiftPreview")) || FParse::Param(FCommandLine::Get(),TEXT("RiftCheck")) || !FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")) || FParse::Param(FCommandLine::Get(),TEXT("Dock04Raid"))
            || FParse::Param(FCommandLine::Get(),TEXT("Dock04District")))
        {
            int32 Selected=FMath::RandRange(1,2);
            FParse::Value(FCommandLine::Get(),TEXT("Dock04Route="),Selected);
            Route=IsPayroll()?1:IsWiretap()?2:FMath::Clamp(Selected,1,2);
            UE_LOG(LogTemp,Display,TEXT("Dock04 code route=%d freight=%d"),Route,Bay+1);
        }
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
            for (int I=0;I<3;++I)
            {
                auto* Beam=Prop(*FString::Printf(TEXT("LightCurtain%d"),I),{-2234,100,40.+56*I},{3,555,3},Dock04::Red);
                Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                LoadingBeams.Add(Beam);
            }
            ServiceDoor=Prop(TEXT("ServiceShutter"),NightShift::ServiceEntry,{340,32,300},Dock04::Iron);
            RouteShutters.Add(Prop(TEXT("LoadingShutter"),{-2200,100,180},{30,560,360},Dock04::Red));
            RouteShutters.Add(Prop(TEXT("PayrollShutter"),{1100,100,150},{30,340,300},Dock04::Red));
            for (int I=0;I<RouteShutters.Num();++I)
            {
                auto* Door=RouteShutters[I].Get();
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
        else
        {
            RouteShutters.Add(Prop(TEXT("ReceivingShutter"),{0,0,230},{26,700,460},Dock04::Red));
            RouteShutters.Add(Prop(TEXT("MotorPoolShutter"),{6000,-6400,217},{26,720,434},Dock04::Red));
        }
    }
    for (int I=0; I<(IsTraining()?PerBox:IsNightShift()?NightShift::SafeBox*PerBox:FindCount); ++I)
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
            // Snapshot the departing roster before registration consumes the
            // manifest. During travel PlayerArray may include only the host.
            if (DeployPatrols)
                NightShift::Deploy(*GetWorld(),FMath::Clamp(GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.Num(),1,4));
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
    Gate=Prop(TEXT("VaultDoor"),{9000,0,160},{48,360,320},0xBB4128);
    Gate->ComponentTags.Add(TEXT("PBMetal"));
    Shipment=Prop(TEXT("Shipment"),Shelf,CaseHalfSize*2,0x202C31);
    Shipment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GoodsCase=Prop(TEXT("GoodsCase"),CasePoint(*this,false),CaseHalfSize*2,0x338F84);
    JewelCase=Prop(TEXT("JewelCase"),CasePoint(*this,true),CaseHalfSize*2,0x338F84);
    Badge=Prop(TEXT("ManagerCard"),AdminCard,FVector(18,26,1.5),0xE0E3D4);
    Badge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto PrintCard=[&](FName Name,double X,double Y,double W,double D,uint32 Color)
    {
        auto* Ink=Prop(Name,AdminCard+FVector(X,Y,.83),FVector(W,D,.15),Color);
        Ink->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ink->AttachToComponent(Badge,FAttachmentTransformRules::KeepWorldTransform);
    };
    PrintCard(TEXT("CardStripe"),6,0,5,26,0x178F88);
    PrintCard(TEXT("CardPhoto"),-1,-7,7,7,0x26353D);
    PrintCard(TEXT("CardName"),1,5,1.5,12,0x36434D);
    PrintCard(TEXT("CardID"),-2,4,1,10,0x708584);
    CodeBook=Prop(TEXT("CodeBook"),Ledger(*this),FVector(40,52,8),0xEFE198);
    GoodsCase->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    JewelCase->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CodeBook->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RiftProps::Build(Map);
    LabDoor=Prop(TEXT("LabShutter"),{0,0,700},{28,700,460},0x395763);
    LabDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LabDoor->SetVisibility(false);
    LabDoor->ComponentTags.Add(TEXT("PBMetal"));
    TickRift();
    ApplyProgress();
    const bool Review=FParse::Param(FCommandLine::Get(),TEXT("Dock04Check"));
    if (HasAuthority() && (!Review || FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards"))
        || (FParse::Param(FCommandLine::Get(),TEXT("Dock04District")) && FParse::Param(FCommandLine::Get(),TEXT("DistrictLive")))))
        ADockGuard::Deploy(*GetWorld(),Bay);
    SceneBuiltFrame = GFrameCounter;
    UE_LOG(LogTemp,Display,TEXT("PB06 Dock04 ready locked=%d boxes=%d groups=%d authority=%d"),
        Locked, Map.Boxes, Map.Groups.Num(), HasAuthority());
    if (GetNetMode()!=NM_DedicatedServer)
    {
        Impacts.Prepare(*GetWorld());
        LoadReports();
    }
    bReview=Review;
    SetActorTickEnabled(Review || GetNetMode()!=NM_DedicatedServer);
}

#include "DockRift.inl"
#include "DockContracts.inl"
#if !UE_BUILD_SHIPPING
#include "DockSliceCheck.inl"
#include "DockNightCheck.inl"
#if !UE_BUILD_SHIPPING
#include "DockDevActions.inl"
#include "DockDevCheck.inl"
#endif
#endif
#include "DockHUD.inl"
#include "DockPackCheck.inl"
#include "DockFindCheck.inl"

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
    Sight(TEXT("van"), {3100,0,163}, Van,true);
    for (int I=0;I<4;++I)
        for (FVector Eye : {FVector(3100,0,163),FVector(2020,-2120,160),FVector(6460,570,410)})
            Sight(TEXT("alley"),Eye,Dock04::Spawn(I)+FVector(0,0,65),true);
    Route(TEXT("yard exit"),{{-3740,-1900},{-2950,-1900},{-2950,-950},{-1900,-950},{-1900,0},{-1000,0}});
    Route(TEXT("street exit"),{{-3740,-1900},{-2950,-1900},{-2950,-2850},{-1800,-2850},{-1800,-1900},{-1000,-1900}});
    Sight(TEXT("crouch"), {750,235,115}, {1450,235,115}, true);
    Sight(TEXT("stand"), {750,235,163}, {1450,235,163}, false);
}
}

void ADock04State::CheckCrewCargo(ADock04Controller& OwnerPC,ACoopOperator& Local,float Dt)
{
    if (ReviewIndex==5) return;
    if (!HasAuthority())
    {
        // All remote owners submit once at the same replicated unlock,
        // including late receivers who can already see the winner.
        if (ReviewIndex<0 && (Progress & Access)==Access && Local.GetActorLocation().X>12300)
        {
            ReviewIndex=0;
            OwnerPC.ServerPack(uint8(EJob::Cash),false);
        }
        if (ReviewIndex==0 && Carrier==&Local && Local.GetActorLocation().X<1000 && !Shipment->IsVisible())
        {
            ReviewIndex=5;
            UE_LOG(LogTemp,Display,TEXT("Dock04 cargo peer verified winner disconnecting"));
            OwnerPC.ConsoleCommand(TEXT("quit"));
            return;
        }
        if (ReviewIndex==0 && !Carrier && !DropPoint.IsZero() && Shipment->IsVisible() &&
            Shipment->GetComponentLocation().Equals(DropPoint,.1))
        {
            ReviewIndex=1;
            UE_LOG(LogTemp,Display,TEXT("Dock04 cargo replicated disconnect drop"));
        }
        if (ReviewIndex==1 && InReach(Local,{EJob::Cash,DropPoint,FString()}))
        {
            ReviewIndex=2;
            OwnerPC.CheckUse();
        }
        if (ReviewIndex==2 && Carrier==&Local && InReach(Local,{EJob::Load,Van,FString()}))
        {
            ReviewIndex=3;
            OwnerPC.CheckUse();
        }
        if (ReviewIndex<1) return;
    }
    else
    {
        ReviewTime+=Dt;
        if (ReviewIndex<0)
        {
            if (PlayerArray.Num()!=4) return;
            TArray<ACoopOperator*> Crew;
            for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
                if (*It!=&Local && It->GetController()) Crew.Add(*It);
            if (Crew.Num()!=3) return;
            for (int I=0; I<3; ++I)
                if (!ensureAlways(Crew[I]->TeleportTo({12425.,110.*(I-1),91},FRotator::ZeroRotator))) return;
            ReviewTime=0;
            ReviewIndex=0;
        }
        // Solo covers the prerequisites. Synchronize requests after all
        // three pawns have settled into distinct valid pickup positions.
        if (ReviewIndex==0 && ReviewTime>.8f && !Progress)
        {
            Progress=ManifestRead|Access;
            ApplyProgress();
            ForceNetUpdate();
        }
        if (ReviewIndex==0 && CargoClaims.Num()==3 && Carrier)
        {
            if (!ensureAlways(CargoClaims.Contains(Carrier.Get()) && !Shipment->IsVisible())) return;
            UE_LOG(LogTemp,Display,TEXT("Dock04 cargo race requests=3 winner=%s"),*Carrier->GetName());
            ReviewIndex=1;
            Carrier->TeleportTo({720,0,92},FRotator::ZeroRotator);
        }
        if (ReviewIndex==1 && PlayerArray.Num()==3 && !Carrier)
        {
            if (!ensureAlways(Shipment->IsVisible() && FVector::Dist2D(DropPoint,FVector(720,0,0))<100)) return;
            ReviewIndex=2;
            ReviewTime=0;
        }
        if (ReviewIndex==2 && ReviewTime>1.f)
        {
            for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
                if (*It!=&Local && It->GetController())
                {
                    It->TeleportTo({720,0,92},FRotator::ZeroRotator);
                    ReviewIndex=3;
                    break;
                }
        }
        if (ReviewIndex==3 && Carrier)
        {
            if (!ensureAlways(CargoClaims.Contains(Carrier.Get()) && DropPoint.IsZero())) return;
            ReviewIndex=4;
            Carrier->TeleportTo(Dock04::LoadingPoint(),FRotator::ZeroRotator);
        }
        if (ReviewIndex!=4) return;
    }
    if ((Progress & Delivered) && !Carrier && !Shipment->IsVisible())
    {
        ReviewIndex=5;
        UE_LOG(LogTemp,Display,TEXT("Dock04 cargo peer verified delivery authority=%d"),HasAuthority());
    }
}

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
    if (bReview && FParse::Param(FCommandLine::Get(),TEXT("Dock04Feel")))
        UE_LOG(LogTemp,Display,TEXT("Dock cue surface=%d slot=%d point=%s"),Surface,Slot,*Point.ToCompactString());
}

void ADock04State::Tick(float Dt)
{
    AGameStateBase::Tick(Dt);
#if !UE_BUILD_SHIPPING
    if (DockDev::Enabled(*this))
    {
        DockDev::Poll();
        if (FParse::Param(FCommandLine::Get(),TEXT("NightDevCheck"))) DockDev::Check(*this);
    }
#endif
    if (HasAuthority() && IsExpedition() && !Outcome) TickHeist(Dt);
#if !UE_BUILD_SHIPPING
    if (IsNightShift() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("NightContact")))
        NightContactCheck(*GetWorld());
    if (FParse::Param(FCommandLine::Get(),TEXT("NightCheck")) && FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
    {
        if (IsNightShift() && HasAuthority()) TickEscape();
        CheckNightShift();
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("SliceCheck")) && FParse::Param(FCommandLine::Get(),TEXT("Dock04Check")))
    {
        if (IsTraining()) { TickEscape(); TickTraining(); }
        else if (!IsGarage()) { TickRift(); TickUplink(); }
        CheckSlice();
        return;
    }
#endif
    if (IsGarage()) return;
    if (IsTraining() || IsNightShift())
    {
        Impacts.Tick(Dt);
        if (HasAuthority())
        {
            TickSurvival(Dt);
            TickEscape();
            if (IsNightShift()) return;
            TickTraining();
            for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
                if (It->Issued && !It->Reserve[It->WeaponSlot])
                {
                    It->Reserve[It->WeaponSlot]=30;
                    It->ForceNetUpdate();
                }
        }
        return;
    }
    TickRift();
#if !UE_BUILD_SHIPPING
    // Separate, disposable solo preview. The ordinary contract still starts empty.
    if (bReview && GetNetMode()==NM_Standalone && !IsExpedition() &&
        FParse::Param(FCommandLine::Get(),TEXT("RiftPreview")))
    {
        if (!bPreviewPlaced)
        {
            auto* PC=GetWorld()->GetFirstPlayerController();
            auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
            if (!Op || GFrameCounter<=SceneBuiltFrame+1) return;
            bPreviewPlaced=true;
            Progress=ManifestRead|Access|CodeFound;
            Carrier=Op;
            Op->SetActorLocation({12425,350,92});
            PC->SetControlRotation({-7,0,0});
            ApplyProgress();
        }
        TickSurvival(Dt);
        TickEscape();
        Impacts.Tick(Dt);
        return;
    }
#endif
    if (bReview && !IsExpedition() && FParse::Param(FCommandLine::Get(),TEXT("RiftCheck")))
    {
        CheckRift();
        return;
    }
    if (bReview && IsExpedition() && FParse::Param(FCommandLine::Get(),TEXT("GarageCheck"))) return;
    Impacts.Tick(Dt);
    const bool RaidCheck=bReview && FParse::Param(FCommandLine::Get(),TEXT("Dock04Raid"));
    const bool DistrictCheck=bReview && FParse::Param(FCommandLine::Get(),TEXT("Dock04District"));
    if (DistrictCheck && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DockUI")) &&
        FParse::Param(FCommandLine::Get(),TEXT("PackManual")))
    {
        Deadline=float(GetServerWorldTimeSeconds())+1200.f;
        if (GFrameCounter>SceneBuiltFrame+1) CheckPack(Dt);
        return;
    }
    if (!bReview || DistrictCheck)
    {
        TickBreach(Dt);
        if (GFrameCounter>SceneBuiltFrame+1) TickTransfer(Dt);
    }
    if (HasAuthority() && (!bReview || RaidCheck || DistrictCheck))
    {
        TickSurvival(Dt);
        TickUplink();
        TickEscape();
    }
    if (DistrictCheck && FParse::Param(FCommandLine::Get(),TEXT("Dock04Finds")))
    {
        if (GFrameCounter>SceneBuiltFrame+1) CheckFinds(Dt);
        return;
    }
    if (DistrictCheck && FParse::Param(FCommandLine::Get(),TEXT("Dock04Pack")))
    {
        if (GFrameCounter>SceneBuiltFrame+1) CheckPack(Dt);
        return;
    }
    if (DistrictCheck)
    {
        if (GFrameCounter>SceneBuiltFrame+1) CheckDistrict(Dt);
        return;
    }
    if (RaidCheck)
    {
        if (GFrameCounter>SceneBuiltFrame+1) CheckRaid(Dt);
        return;
    }
    if (!bReview || FParse::Param(FCommandLine::Get(),TEXT("Dock04Feel"))) return;
    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Player = PC ? Cast<ACoopOperator>(PC->GetPawn()) : nullptr;
    if (!PC || !PC->IsLocalController() || !Player) return;
    const bool Locked = IsA<ADock04LockdownState>();
    // Clients can receive the game state during a tick. Let physics register
    // the new static bodies before probing either support or cover.
    if (GFrameCounter <= SceneBuiltFrame + 1) return;
    if (GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("Dock04Audio")))
    {
        const FVector Sites[]={{8400,0,92},{720,0,92},{3220,-1100,92}};
        if (ReviewIndex<0)
        {
            UAudioMixerBlueprintLibrary::StartRecordingOutput(this,22.f);
            ReviewIndex=0;
        }
        const float Before=ReviewTime;
        ReviewTime+=Dt;
        if (ReviewIndex>=9)
        {
            if (ReviewTime>1.5f) PC->ConsoleCommand(TEXT("quit"));
            return;
        }
        if (Before==0)
        {
            Player->SetActorLocation(Sites[ReviewIndex/3]);
            PC->SetControlRotation(FRotator::ZeroRotator);
            Player->ServerEquip(ReviewIndex%3);
        }
        if (Before<.5f && ReviewTime>=.5f) Player->SetTrigger(true);
        if (Before<.82f && ReviewTime>=.82f) Player->SetTrigger(false);
        if (ReviewTime>=2.f)
        {
            ReviewTime=0;
            if (++ReviewIndex==9)
                UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                    TEXT("CompoundAudio"),TEXT(""));
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Crate")) && GetNetMode()==NM_Standalone)
    {
        // PB-05 uses a disposable component in the review world only.
        const FVector Base(-800,0,0);
        if (ReviewIndex<0)
        {
            auto* Asset=LoadObject<UStaticMesh>(nullptr,
                TEXT("/Game/PointBlank/Environment/Dock04/SM_PB_Crate_01.SM_PB_Crate_01"));
            if (!ensureAlways(Asset)) { PC->ConsoleCommand(TEXT("quit")); return; }
            if (Asset->IsCompiling()) return;
            auto* Box=NewObject<UStaticMeshComponent>(this,TEXT("ReviewCrate"));
            Box->SetStaticMesh(Asset);
            Box->SetWorldLocation(Base);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            const uint32 Colors[]={0xBA8E5D,0x336A6D,0x3B4348,0xBFBCAF};
            for (int I=0;I<4;++I)
            {
                auto* Mat=UMaterialInstanceDynamic::Create(Finish,Box);
                Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Paint(Colors[I])));
                Box->SetMaterial(I,Mat);
            }
            Box->RegisterComponent();
            ReviewIndex=0;
        }
        PC->SetControlRotation((Base+FVector(0,0,50)-Player->GetPawnViewLocation()).Rotation());
        ReviewTime+=Dt;
        if (!ReviewIndex && ReviewTime>2)
        {
            auto* Box=FindObjectFast<UStaticMeshComponent>(this,TEXT("ReviewCrate"));
            if (!ensureAlways(Box)) { PC->ConsoleCommand(TEXT("quit")); return; }
            const FVector From=Base+FVector(-165,0,90), To=Base+FVector(0,0,90);
            FHitResult Trace,Walk;
            auto& World=*GetWorld();
            const bool Bullet=World.LineTraceSingleByChannel(Trace,From,To,ECC_Visibility) && Trace.GetComponent()==Box;
            const bool Body=World.SweepSingleByChannel(Walk,From,To,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(34,85)) && Walk.GetComponent()==Box;
            UE_LOG(LogTemp,Display,TEXT("PB05 trace=%d sweep=%d center=%s extent=%s"),Bullet,Body,
                *Box->Bounds.Origin.ToCompactString(),*Box->Bounds.BoxExtent.ToCompactString());
            if (ensureAlways(Bullet && Body && Box->Bounds.BoxExtent.Equals(FVector(50),.1) &&
                Box->Bounds.Origin.Equals(Base+FVector(0,0,50),.1)))
                UE_LOG(LogTemp,Display,TEXT("PB05 verified floor pivot, bounds, trace and pawn sweep"));
            FScreenshotRequest::RequestScreenshot(Locked?TEXT("DockCrateLock.png"):TEXT("DockCrateDay.png"),false,false);
            ++ReviewIndex;
        }
        if (ReviewTime>2.5f) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Cargo")))
    {
        if (GetNetMode()!=NM_Standalone)
        {
            CheckCrewCargo(*CastChecked<ADock04Controller>(PC),*Player,Dt);
            return;
        }
        if (ReviewIndex>=0) return;
        ReviewIndex=0;
        auto* OwnerPC=CastChecked<ADock04Controller>(PC);
        auto UseAt=[&](FVector Position)
        {
            if (!Player->TeleportTo(Position,FRotator::ZeroRotator)) return false;
            OwnerPC->CheckUse();
            return true;
        };
        bool Passed=UseAt({3550,-1180,91}) && UseAt({Freight(Bay).X,-2240,91}) &&
            UseAt({6860,2160,91}) && UseAt({12410,0,91}) && Carrier==Player && !Shipment->IsVisible();
        OwnerPC->CheckUse(); // duplicate pickup
        Passed&=Carrier==Player && !(Progress & Delivered);
        Passed&=Player->TeleportTo({720,0,92},FRotator::ZeroRotator);
        OwnerPC->ServerDropShipment();
        const FVector Dropped=DropPoint;
        OwnerPC->ServerDropShipment(); // duplicate drop
        Passed&=!Carrier && !Dropped.IsZero() && Dropped.Equals(DropPoint) && Shipment->IsVisible() &&
            Shipment->GetComponentLocation().Equals(Dropped,.1);
        Passed&=UseAt({12410,0,91}) && !Carrier; // cannot reclaim at original location
        Passed&=UseAt({720,0,92}) && Carrier==Player && !Shipment->IsVisible();
        Passed&=UseAt(Dock04::LoadingPoint()) && !Carrier && (Progress & Delivered);
        OwnerPC->CheckUse();
        OwnerPC->ServerDropShipment();
        Passed&=!Carrier && (Progress & Delivered) && !Shipment->IsVisible();
        if (ensureAlways(Passed))
            UE_LOG(LogTemp,Display,TEXT("Dock04 cargo verified drop=%s progress=%d"),*Dropped.ToCompactString(),Progress);
        OwnerPC->ConsoleCommand(TEXT("quit"));
        return;
    }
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
            Carrier->TeleportTo(Dock04::LoadingPoint(),FRotator::ZeroRotator);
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
            CastChecked<ADock04Controller>(PC)->CheckUse();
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
        Path.Insert({{-2950,-1900},{-2950,-950},{-1900,-950},{-1900,0}},0);
        Path.Append({{2800,-1110},{3550,-1180},{2800,-1110},{2800,1100},{4350,1100},
            {4350,-1050},{X,-1050},{X,-2240},{X,-1050},{4350,-1050},{4350,1020},
            {5600,1020},{5600,2070},{6860,2160},{8020,2070},{8020,1000},{8670,1000},{8670,0},
            {9610,0},{9610,1040},{10810,1040},{10810,1470},{11310,1470},{11310,0},{12410,0},
            {11310,0},{11310,-1470},{10810,-1470},{10810,-1040},{9610,-1040},{9610,0},
            {8640,0},{8640,-1050},{4340,-1050},{4340,-2630},{3090,-2630},{3090,-1900},
            {-1000,-1900},{-1800,-1900},{-1800,-2850},{-2950,-2850},{-2950,-1900},{-4000,-1900}});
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
            CastChecked<ADock04Controller>(PC)->CheckUse();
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
    const FView Views[] = {{{-3740,-2020},0}, {{3100,0},180}, {{370,0},0}, {{-1000,-1900},0},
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
