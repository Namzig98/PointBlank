#include "DockGuard.h"
#include "Dock04.h"
#include "Dock04Layout.h"
#include "RangeImpact.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"

namespace
{
const FVector Eyes(0,0,154);
bool Safe(const FVector& P)
{
    return P.X < -540 && FMath::Abs(P.Y)<490;
}
}

ADockGuard::ADockGuard()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(25);
    bExternalOrders=true;
    Bay=7;
}

void ADockGuard::Deploy(UWorld& World,int32 BayIndex)
{
    // Cross-aisle, receiving, office, street, freight, power, gate, teller and vault.
    const double X=5250+1300*BayIndex;
    struct FPost { FVector Start, End; double Yaw; };
    const FPost Posts[]={
        {{1460,645,2},{1460,-665,2},180},
        {{2570,-365,2},{2570,440,2},180},
        {{3220,-1270,2},{3220,-835,2},155},
        {{2020,-2120,2},{2020,-1660,2},180},
        {{X-314,-2000,2},{X+314,-2000,2},90},
        {{5700,2040,2},{7710,2040,2},-90},
        {{8400,690,2},{8400,-870,2},180},
        {{9680,-830,2},{9680,830,2},180},
        {{12020,550,2},{12020,-550,2},180}
    };
    for (int32 I=0; I<UE_ARRAY_COUNT(Posts); ++I)
    {
        const auto& P=Posts[I];
        const FTransform T(FRotator(0,P.Yaw-180,0),P.Start);
        auto* G=World.SpawnActorDeferred<ADockGuard>(StaticClass(),T);
        if (!ensure(G)) continue;
        G->Post=I;
        G->A=P.Start;
        G->Goal=G->B=P.End;
        G->Watch=T.Rotator().Vector()*-1;
        G->Hold=.4f+.19f*I;
        G->Scan=.02f*I;
        G->FinishSpawning(T);
    }
}

void ADockGuard::BeginPlay()
{
    Body->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
    Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    Jog=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
    StepLeft=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Left.MF_Unarmed_Walk_Left"));
    StepRight=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Right.MF_Unarmed_Walk_Right"));
    PistolPose=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"));
    Sidearm->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol")));
    Report=LoadObject<USoundBase>(nullptr,TEXT("/Game/XRFramework/Audio/Fire01.Fire01"));
    Super::BeginPlay();
    for (int32 I=0; I<Body->GetNumMaterials(); ++I)
        if (auto* Jacket=Body->CreateDynamicMaterialInstance(I))
        {
            Jacket->SetVectorParameterValue(TEXT("Paint Tint"),FLinearColor(.68f,.035f,.018f));
            Jacket->SetVectorParameterValue(TEXT("LogoTint"),FLinearColor(.85f,.16f,.02f));
        }
    Pace=FVector::ZeroVector;
    if (HasAuthority()) Focus=GetActorLocation()+Eyes+Watch*900;
}

void ADockGuard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADockGuard,Post);
    DOREPLIFETIME(ADockGuard,bAlert);
    DOREPLIFETIME(ADockGuard,bDown);
    DOREPLIFETIME(ADockGuard,Reports);
    DOREPLIFETIME(ADockGuard,Focus);
    DOREPLIFETIME(ADockGuard,Pace);
    DOREPLIFETIME(ADockGuard,bAiming);
}

bool ADockGuard::Clear(FVector Origin,FVector End,const AActor* Ignore) const
{
    FCollisionQueryParams Q(NAME_None,false,this);
    if (Ignore) Q.AddIgnoredActor(Ignore);
    return !GetWorld()->LineTraceTestByChannel(Origin,End,ECC_Visibility,Q);
}

void ADockGuard::Hear(const FHitResult& Hit)
{
    if (bDown) return;
    const FVector Here=GetActorLocation()+Eyes;
    const bool Near=FMath::PointDistToSegment(Here,Hit.TraceStart,Hit.bBlockingHit?Hit.ImpactPoint:Hit.TraceEnd)<145;
    if (!Near && (FVector::Dist(Here,Hit.TraceStart)>1300 || !Clear(Here,Hit.TraceStart+(Here-Hit.TraceStart).GetSafeNormal()*70))) return;
    if (!bSaw) Focus=Hit.TraceStart;
    Memory=FMath::Max(Memory,3.f);
    if (Near && Hide<=0 && Cooldown<=0)
    {
        Hide=1.65f;
        Decision=0;
    }
}

bool ADockGuard::ReceiveShot(const FHitResult& Hit,uint8 Slot)
{
    if (Hit.GetComponent()!=Body || Hit.BoneName.IsNone()) return false;
    FString Effect;
    const bool Applied=RangeImpact::Apply(*this,Hit,Slot,false,false,true,Effect);
    if (Applied)
    {
        bDown|=Dead || Motion.Drop || Reaction->State==ECombatReaction::Collapsed;
        ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("Dock guard %d hit %s down=%d"),Post,*Effect,bDown);
    }
    return Applied;
}

void ADockGuard::Sense()
{
    // Sample actual exposed body points, retaining a small preference for
    // the current target. Sound grants attention but never permission to fire.
    const FVector Origin=GetActorLocation()+Eyes;
    ACoopOperator* Best=nullptr;
    double Score=2600;
    FVector Seen;
    for (TActorIterator<ACoopOperator> It(GetWorld()); It; ++It)
    {
        if (!It->GetController() || Safe(It->GetActorLocation())) continue;
        const FVector To=It->GetActorLocation()-Origin;
        const double D=To.Size();
        if (D>2450 || (!bAlert && D>420 && (-GetActorForwardVector()).Dot(To.GetSafeNormal2D())<.32)) continue;
        const double Rank=D-(Threat.Get()==*It?300:0);
        if (Rank>=Score) continue;
        FVector Point=It->GetActorLocation()+FVector(0,0,22);
        if (!Clear(Origin,Point,*It))
        {
            Point=It->GetPawnViewLocation();
            if (!Clear(Origin,Point,*It)) continue;
        }
        Score=Rank;
        Best=*It;
        Seen=Point;
    }
    if (Best)
    {
        if (!bSaw || Best!=Threat.Get()) Windup=.65f+.08f*(Post%4);
        // A direct sighting can warn a nearby partner in the same space.
        // No relays, and partners still need their own clear line of fire.
        if (!bAlert)
            for (TActorIterator<ADockGuard> Other(GetWorld()); Other; ++Other)
            {
                if (*Other==this || Other->bDown || Other->bAlert || Other->Memory>0) continue;
                const FVector Partner=Other->GetActorLocation()+Eyes;
                if (FVector::Dist(Origin,Partner)>1450 || !Clear(Origin,Partner,*Other)) continue;
                Other->Focus=Seen;
                Other->Memory=3.5f;
            }
        Focus=Seen;
        Memory=5.5f;
    }
    bSaw=Best!=nullptr;
    Threat=Best;
    if ((Memory>0)!=bAlert)
    {
        bAlert=Memory>0;
        Decision=0;
        Hold=0;
        if (!bAlert) Goal=FVector::DistSquared(GetActorLocation(),A)<FVector::DistSquared(GetActorLocation(),B)?A:B;
    }
}

void ADockGuard::Decide()
{
    // Probe firing lanes and adjacent concealment along this post. After a
    // burst or near miss favor a screened spot before exposing again.
    const FVector Here=GetActorLocation();
    const bool Retreat=Hide>0;
    // The last known point can still be inside a capsule after losing
    // sight. Inspect the lane up to it without looking up the hidden target.
    const FVector LaneEnd=Threat.IsValid()?FVector(Focus):Focus+(Here-Focus).GetSafeNormal()*65;
    double Best=-1.e9;
    Goal=Here;
    for (int I=0; I<=12; ++I)
    {
        const FVector P=FMath::Lerp(A,B,I/12.);
        const double Travel=FVector::Dist2D(P,Here);
        if (Travel>755) continue;
        const bool Lane=Clear(P+Eyes,LaneEnd,Threat.Get()) &&
            Clear(P+FVector(0,0,125),LaneEnd,Threat.Get());
        const bool Screen=!Clear(P+FVector(0,0,90),LaneEnd,Threat.Get());
        double Value=(Lane!=Retreat?880.:0.)+(Screen?180.:0.)-Travel*.63;
        if (FVector::Dist2D(P,Focus)<360) Value-=520;
        if (Lane && !Retreat)
        {
            const FVector Side=(B-A).GetSafeNormal()*140;
            if (!Clear(P+Eyes+Side,LaneEnd,Threat.Get()) || !Clear(P+Eyes-Side,LaneEnd,Threat.Get())) Value+=140;
        }
        if (Value>Best) { Goal=P; Best=Value; }
    }
    if (Retreat && FVector::Dist2D(Goal,Here)>65)
    {
        ++CoverMoves;
        Hide=FMath::Max(Hide,float(FVector::Dist2D(Goal,Here)/180.+.48));
    }
    if (Post==0 && FParse::Param(FCommandLine::Get(),TEXT("Dock04Guards")))
        UE_LOG(LogTemp,Display,TEXT("Post check y=%.0f goal=%.0f retreat=%d saw=%d shots=%d"),Here.Y,Goal.Y,Retreat,bSaw,Reports);
    Decision=.64f;
}

void ADockGuard::Advance(float Dt)
{
    const FVector Here=GetActorLocation();
    const FVector Dir=(Goal-Here).GetSafeNormal2D();
    double Step=FMath::Min(FVector::Dist2D(Here,Goal),Dt*(bAlert?180.:116.));
    if (!bAlert && Step<.1 && Hold<=0)
    {
        Hold=1.6f+.24f*(Post%5);
        Goal=Goal.Equals(A)?B:A;
    }
    if (Hold>0 || SinceImpact<.48f || Stance.Grounded || Stance.Knee) Step=0;
    const FVector Look=bAlert?(Focus-Here).GetSafeNormal2D():Hold>0?Watch:(Dir+Watch*.90).GetSafeNormal2D();
    if (!Look.IsNearlyZero())
    {
        const double Yaw=FMath::FixedTurn(GetActorRotation().Yaw,Look.Rotation().Yaw-180.,Dt*245.);
        SetActorRotation(FRotator(0,Yaw,0));
    }
    if (Step<.01) Step=0;
    if (Step>0)
    {
        const FVector Height(0,0,88);
        FHitResult H;
        if (GetWorld()->SweepSingleByChannel(H,Here+Height,Here+Height+Dir*Step,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeCapsule(31,83),FCollisionQueryParams(NAME_None,false,this)))
        {
            if (!bAlert) { Goal=Goal.Equals(A)?B:A; Hold=.5f; }
            Step=0;
        }
    }
    Pace=Dir*(Step/Dt);
    if (Step>0) SetActorLocation(Here+Dir*Step);
}

void ADockGuard::Engage(float Dt)
{
    Scan-=Dt;
    Memory-=Dt;
    Hold-=Dt;
    Windup-=Dt;
    Cooldown-=Dt;
    Hide-=Dt;
    Decision-=Dt;
    if (Scan<=0) { Scan=.14f; Sense(); }
    if (bAlert && Decision<=0) Decide();
    Advance(Dt);
    bAiming=bSaw && Threat.IsValid() && Hide<=0 && SinceImpact>ResumeTime() && !DroppedGun && Function.Hand && !Stance.Grounded;
    if (!bAiming || Windup>0 || Ready<.9f || Cooldown>0 || !Pace.IsNearlyZero()) return;
    auto* Victim=Threat.Get();
    const FVector Origin=Muzzle->GetComponentLocation();
    const FVector Target=Victim->GetActorLocation()+FVector(0,0,FMath::Clamp(Focus.Z-Victim->GetActorLocation().Z,0.,68.));
    const FVector Ray=Target-Origin;
    if (Safe(Target) || Ray.Size()>2450 || (-GetActorForwardVector()).Dot(Ray.GetSafeNormal2D())<.97 ||
        !Clear(GetActorLocation()+Eyes,Target,Victim) || !Clear(GetActorLocation()+Eyes,Origin) ||
        !Clear(Origin,Target,Victim)) return;
    FHitResult H;
    const FVector Direction=FMath::VRandCone(Ray.GetSafeNormal(),FMath::DegreesToRadians(2.75f));
    GetWorld()->LineTraceSingleByChannel(H,Origin,Origin+Direction*2600,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
    ++Reports;
    if (auto* HitPlayer=Cast<ACoopOperator>(H.GetActor()))
        if (auto* PC=Cast<ADock04Controller>(HitPlayer->GetController())) PC->GuardHit();
    if (++Salvo>=2+Post%2)
    {
        Salvo=0;
        Hide=FMath::FRandRange(1.4f,2.3f);
        Cooldown=Hide+.35f;
        Decision=0;
    }
    else Cooldown=.36f;
    ForceNetUpdate();
}

void ADockGuard::Tick(float Dt)
{
    if (Dt<=0) return;
    if (HasAuthority())
    {
        bDown|=Dead || Motion.Drop || Reaction->State==ECombatReaction::Collapsed;
        if (!bDown) Engage(Dt);
        else { Pace=FVector::ZeroVector; bAiming=false; }
    }
    if (bDown || Reaction->State==ECombatReaction::Collapsed)
    {
        Sidearm->SetVisibility(false);
        Muzzle->SetIntensity(0);
        if (HasAuthority()) Super::Tick(Dt);
        if (Reaction->State==ECombatReaction::Collapsed && FallAge>.86f) SetActorTickEnabled(false);
        return;
    }
    if (HasAuthority()) Super::Tick(Dt);
    RunVelocity=Pace;
    Moving=!Pace.IsNearlyZero();
    Engaged=true;
    LateralSpeed=Pace.Dot(GetActorRightVector());
    RunSpeed=FMath::Abs(Pace.Dot(GetActorForwardVector()));
    JogWeight=FMath::FInterpTo(JogWeight,FMath::Clamp(RunSpeed/125.f,0.f,1.f),Dt,9.f);
    Ready=FMath::FInterpConstantTo(Ready,bAiming?1.f:0.f,Dt,3.f);
    ShotAge+=Dt;
    PistolAim=FRotator(0,GetActorRotation().Yaw+180,0);
    if (bAlert) PistolAim.Pitch=FMath::Clamp((Focus-GetActorLocation()-Eyes).Rotation().Pitch,-40.,40.);
    PistolAim.Pitch-=32*(1-Ready);
    if (!DroppedGun) Sidearm->SetVisibility(Function.Hand!=0);
    if (Reports!=Played)
    {
        Played=Reports;
        ShotAge=0;
        if (Report) UGameplayStatics::PlaySoundAtLocation(this,Report,GetActorLocation(),.24f,.94f);
    }
    Muzzle->SetIntensity(ShotAge<.06f?3200:0);
}

bool ADock04State::Strike(const FHitResult& Hit,int32 Shooter,uint8 Slot)
{
    if (!HasAuthority()) return false;
    for (TActorIterator<ADockGuard> It(GetWorld()); It; ++It) It->Hear(Hit);
    auto* Guard=Cast<ADockGuard>(Hit.GetActor());
    return Guard && Guard->ReceiveShot(Hit,Slot);
}

void ADock04Controller::OnPossess(APawn* PawnToOwn)
{
    Super::OnPossess(PawnToOwn);
    if (auto* Op=Cast<ACoopOperator>(PawnToOwn))
        Op->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
}

void ADock04Controller::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADock04Controller,Health);
    DOREPLIFETIME(ADock04Controller,Retries);
}

void ADock04Controller::HealthChanged()
{
    LastDamage=GetWorld()->GetTimeSeconds();
}

void ADock04Controller::GuardHit()
{
    auto* Op=Cast<ACoopOperator>(GetPawn());
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!HasAuthority() || !Op || !State || Safe(Op->GetActorLocation()) || (State->Progress&8)) return;
    HealthChanged();
    Health-=12;
    UE_LOG(LogTemp,Display,TEXT("Dock guard damage remaining=%d"),Health);
    if (Health<=0)
    {
        if (State->Carrier==Op)
        {
            State->Carrier=nullptr;
            State->ApplyProgress();
            State->ForceNetUpdate();
        }
        auto* Start=GetWorld()->GetAuthGameMode()->ChoosePlayerStart(this);
        Op->GetCharacterMovement()->StopMovementImmediately();
        Op->TeleportTo(Start?Start->GetActorLocation():Dock04::Spawn(0),FRotator::ZeroRotator);
        ClientSetRotation(FRotator::ZeroRotator,true);
        Health=100;
        ++Retries;
    }
    ForceNetUpdate();
}

void ADock04State::CheckGuards(ACoopOperator& Player,float Dt)
{
    if (GetNetMode()!=NM_Standalone && PlayerArray.Num()!=4) return;
    auto* PC=CastChecked<ADock04Controller>(Player.GetController());
    ReviewTime+=Dt;
    int32 Count=0;
    ADockGuard* First=nullptr;
    int32 Shots=0,Far=0,MovingCount=0;
    for (TActorIterator<ADockGuard> It(GetWorld()); It; ++It)
    {
        ++Count;
        if (It->Post==0) First=*It;
        if (It->Moving) ++MovingCount;
        if (It->Post>=4 && It->bAlert) ++Far;
        Shots+=It->Reports;
        if (HasAuthority() && !It->bDown)
            ensureAlways(FMath::PointDistToSegment(It->GetActorLocation(),It->A,It->B)<120);
    }
    if (!First || Count!=9) return;
    if (ReviewIndex<0)
    {
        ReviewIndex=0;
        ReviewTime=0;
        UE_LOG(LogTemp,Display,TEXT("Dock guards ready count=%d authority=%d"),Count,HasAuthority());
    }
    if (ReviewTime>3.5 && ReviewIndex==0)
    {
        ++ReviewIndex;
        UE_LOG(LogTemp,Display,TEXT("Dock guards patrol moving=%d shots=%d"),MovingCount,Shots);
        if (GetNetMode()==NM_Standalone) ensureAlways(MovingCount>=5 && Shots==0);
        if (HasAuthority()) Player.TeleportTo({442,0,92},FRotator::ZeroRotator);
    }
    if (!HasAuthority())
    {
        if (ReviewIndex==1 && First->bDown && Shots && First->Reaction->State==ECombatReaction::Collapsed)
        {
            ++ReviewIndex;
            UE_LOG(LogTemp,Display,TEXT("Dock guards verified remote down=1 shots=%d far=%d"),Shots,Far);
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Photos")))
    {
        const float Times[]={3.1f,4.6f,6.2f,8.6f,11.1f,14.5f};
        for (int32 I=0;I<UE_ARRAY_COUNT(Times);++I)
            if (ReviewTime>=Times[I] && ReviewTime-Dt<Times[I])
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Dock04Guard%d.png"),I),false,false);
    }
    if (ReviewIndex==1 && ReviewTime>11)
    {
        ++ReviewIndex;
        UE_LOG(LogTemp,Display,TEXT("Dock guards fight shots=%d cover=%d far=%d health=%d"),Shots,First->CoverMoves,Far,PC->Health);
        ensureAlways(Shots>0 && Far==0);
    }
    if (ReviewIndex==2 && ReviewTime>11.3)
    {
        FHitResult H;
        const FVector From=Player.GetPawnViewLocation();
        const FVector To=First->Body->GetSocketLocation("head");
        GetWorld()->LineTraceSingleByChannel(H,From,To+(To-From).GetSafeNormal()*25,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&Player));
        if (H.GetActor()==First && Strike(H,0,2)) ++ReviewIndex;
    }
    if (ReviewTime>18 && ReviewIndex<4)
    {
        ReviewIndex=4;
        UE_LOG(LogTemp,Display,TEXT("Dock guards down=%d ragdoll=%d shots=%d far=%d"),First->bDown,
            First->Reaction->State==ECombatReaction::Collapsed,Shots,Far);
        ensureAlways(First->bDown && First->Reaction->State==ECombatReaction::Collapsed && Far==0);
        if (Player.GetActorLocation().X>0)
            for (int I=0; I<9; ++I) PC->GuardHit();
        ensureAlways(PC->Retries>0 && Safe(Player.GetActorLocation()));
        UE_LOG(LogTemp,Display,TEXT("Dock guards verified retries=%d"),PC->Retries);
    }
    if (ReviewTime>20) PC->ConsoleCommand(TEXT("quit"));
}
