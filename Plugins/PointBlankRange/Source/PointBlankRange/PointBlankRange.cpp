#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

IMPLEMENT_MODULE(FDefaultModuleImpl,PointBlankRange)

APointBlankRangeMode::APointBlankRangeMode()
{
    DefaultPawnClass=ARangeShooter::StaticClass();
    HUDClass=ARangeDisplay::StaticClass();
}

ARangeDummy::ARangeDummy()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>("Base"));
    Body=CreateDefaultSubobject<USkeletalMeshComponent>("Manny");
    Body->SetupAttachment(RootComponent);
    Sidearm=CreateDefaultSubobject<UStaticMeshComponent>("PracticePistol");
    Sidearm->SetupAttachment(RootComponent);
    Sidearm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sidearm->SetVisibility(false);
    Muzzle=CreateDefaultSubobject<UPointLightComponent>("PracticeFlash");
    Muzzle->SetupAttachment(Sidearm);
    Muzzle->SetIntensity(0);
    Muzzle->SetAttenuationRadius(135);
    Muzzle->SetLightColor(FLinearColor(1,.5f,.12f));
    Muzzle->SetCastShadows(false);
    Body->SetRelativeRotation(FRotator(0,90,0));
    Body->SetCollisionProfileName(TEXT("Ragdoll"));
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Reaction=CreateDefaultSubobject<UPhysicsHitReactionComponent>("Reaction");
}

ARangeShooter::ARangeShooter()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>("Stand"));
    View=CreateDefaultSubobject<UCameraComponent>("View");
    View->SetupAttachment(RootComponent);
    PlayerBody=CreateDefaultSubobject<UPoseableMeshComponent>("FirstPersonBody");
    PlayerBody->SetupAttachment(RootComponent);
    PlayerBody->SetOnlyOwnerSee(true);
    PlayerBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlayerBody->SetGenerateOverlapEvents(false);
    PlayerBody->SetForcedLOD(1);
    PlayerBody->SetCastShadow(false);
    PlayerBody->AddTickPrerequisiteActor(this);
    auto* GripSpace=CreateDefaultSubobject<USceneComponent>("GripSpace");
    GripSpace->SetupAttachment(View);
    Arms=CreateDefaultSubobject<UPoseableMeshComponent>("FirstPersonArms");
    Arms->SetupAttachment(GripSpace);
    Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Arms->SetGenerateOverlapEvents(false);
    Arms->SetCastShadow(false);
    Arms->SetOnlyOwnerSee(true);
    Arms->SetForcedLOD(1);
    Arms->SetBoundsScale(3.f);
    Arms->AddTickPrerequisiteActor(this);
    Weapon=CreateDefaultSubobject<UStaticMeshComponent>("Weapon");
    Weapon->SetupAttachment(GripSpace);
    Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Weapon->CastShadow=false;
    Magazine=CreateDefaultSubobject<UStaticMeshComponent>("Magazine");
    Slide=CreateDefaultSubobject<UStaticMeshComponent>("Slide");
    for(UStaticMeshComponent* Part:{Magazine.Get(),Slide.Get()})
    {
        Part->SetupAttachment(Weapon);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->CastShadow=false;
    }
    Flash=CreateDefaultSubobject<UPointLightComponent>("Pulse");
    Flash->SetupAttachment(GripSpace);
    Flash->SetRelativeLocation({85,14,-6});
    Flash->SetLightColor(FLinearColor(1,.44f,.12f));
    Flash->SetAttenuationRadius(220);
    Flash->SetCastShadows(false);
    Flash->SetIntensity(0);
    Recoil=CreateDefaultSubobject<UProceduralRecoilComponent>("Spring");
}

void ARangeShooter::BuildRoom(AActor* OwnerActor, int32 RoomBay)
{
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    const FLinearColor Dark(.042f,.063f,.085f), Steel(.15f,.20f,.24f), White(.72f,.79f,.78f), Orange(.95f,.22f,.035f);
    // CharacterMovement exchanges movement bases by name. All peers build
    // the same immutable Range 07 geometry in the same order.
    const bool bShared = !OwnerActor->IsA<ARangeShooter>();
    int32 BlockIndex = 0;
    auto Block=[&](FVector At,FVector Size,FLinearColor Color,bool Solid=false,FRotator Rotation=FRotator::ZeroRotator){
        const FName BlockName = bShared ? FName(*FString::Printf(TEXT("RoomBlock%d"), BlockIndex++)) : NAME_None;
        auto* C=NewObject<UStaticMeshComponent>(OwnerActor, BlockName);
        if (bShared)
        {
            C->SetMobility(EComponentMobility::Static);
            C->SetNetAddressable();
        }
        C->ComponentTags.Add("BayScenery");
        C->SetStaticMesh(Cube);
        C->SetWorldLocationAndRotation(At,Rotation);
        C->SetWorldScale3D(Size/100);
        C->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        C->SetCollisionObjectType(ECC_WorldStatic);
        auto* M=UMaterialInstanceDynamic::Create(Mat,C);
        M->SetVectorParameterValue(TEXT("Color"),Color);
        C->SetMaterial(0,M);
        C->RegisterComponent();
        return C;
    };
    auto Label=[&](FVector At,FString Text,float Size){
        auto* T=NewObject<UTextRenderComponent>(OwnerActor);
        T->ComponentTags.Add("BayScenery");
        T->SetWorldLocationAndRotation(At,FRotator(0,180,0));
        T->SetHorizontalAlignment(EHTA_Center);
        T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(Size);
        T->SetText(FText::FromString(Text));
        T->RegisterComponent();
    };
    Block({850,0,-10},{2300,1950,20},Steel,true);
    Block({850,0,540},{2300,1950,20},Dark);
    // Close the view behind the firing line without introducing a new
    // candidate for the AI cover search. Movement enforces the rear limit.
    Block({-307,0,260},{14,1950,540},Dark,bShared);
    Block({-299,0,151},{2,1900,7},Orange);
    for(int Y=-900;Y<=900;Y+=150)
        Block({-298,double(Y),257},{4,6,510},Steel);
    Block({1930,0,260},{40,1950,540},Dark,true);
    for(int Side:{-1,1})
    {
        Block({850,Side*950.,260},{2300,30,540},Dark,true);
        Block({850,Side*932.,150},{2300,4,12},Orange);
    }
    for(int I=0;I<10;++I)
    {
        Block({I*200.,0,508},{15,1900,44},Steel);
        Block({I*200.,0,.25},{2,1900,.5},Dark);
    }
    for(int Y=-900;Y<=900;Y+=75) Block({1904.,double(Y),250},{10,69,500},Steel);
    for(int Y:{-700,-260,260,700}) Block({950.,double(Y),.6},{1900,5,1},White);
    // Additional scenery only. The coordinator discovers all surfaces from collision.
    if(RoomBay==8 || RoomBay==7) for(FVector Panel:{FVector(238,-556,0),FVector(805,724,0)})
    {
        const FRotator Facing=Panel.Rotation();
        auto Part=[&](FVector Offset,FVector Size,FLinearColor Tint,bool Solid=false){
            Block(Panel+Facing.RotateVector(Offset),Size,Tint,Solid,Facing);
        };
        Part({0,0,95},{29,108,190},Dark,true);
        Part({-15,0,92},{2,97,170},Steel);
        Part({-17,0,157},{2,97,7},Orange);
    }
    for(FVector Pos:{FVector(60,0,300),FVector(330,-300,310),FVector(760,80,330),FVector(1230,470,340),FVector(1590,-390,320)})
    {
        auto* L=NewObject<UPointLightComponent>(OwnerActor);
        L->ComponentTags.Add("BayScenery");
        L->SetWorldLocation(Pos);
        L->SetIntensity(5400);
        L->SetAttenuationRadius(930);
        L->SetCastShadows(true);
        L->RegisterComponent();
    }
    if (RoomBay == 10) return; // Unobstructed co-op physics benchmark.
    if(RoomBay<=5 || RoomBay==9)
    {
        const FVector Home=RoomBay==5?FVector(450.76,-216.36,0):FVector(RoomBay==2?720.:510.,0,0);
        const double Span=RoomBay==2?810.:235.;
        // Physical screens only. The escape planner has no knowledge of their positions.
        if(RoomBay==3) for(double Side:{-1.,1.})
        {
            const FVector Center(545.,Side*372.,0.);
            const FRotator Face=Center.Rotation();
            Block(Center+FVector(0,0,110),{26,174,220},Dark,true)->SetWorldRotation(Face);
            Block(Center+Face.RotateVector(FVector(-14,0,108)),{2,162,202},Steel)->SetWorldRotation(Face);
            Block(Center+Face.RotateVector(FVector(-16,0,183)),{2,162,7},Orange)->SetWorldRotation(Face);
        }
        Block(Home+FVector(208,0,160),{14,Span+90,320},Dark,true);
        Block(Home+FVector(199,0,233),{3,Span+90,5},Orange);
        Label(Home+FVector(196,0,265),FString::Printf(TEXT("0%d    /    %s"),RoomBay,BayName(RoomBay)),22);
        for(int N=-int(Span/100);N<=int(Span/100);++N)
        {
            Block(Home+FVector(199,N*50.,116),{2,1,216},Steel);
            Block(Home+FVector(0,N*50.,1.1),{165,1,1},Steel);
        }
        Block(Home+FVector(0,0,.6),{175,Span,.6},Dark);
        for(int Sign:{-1,1}) Block(Home+FVector(0,Sign*(RoomBay==2?330.:96.),1.3),{175,4,.6},Orange);
        Block(Home+FVector(-87,0,1.3),{4,Span,.6},Orange);
        return;
    }
    for(int I=0;I<(RoomBay==8?3:1);++I)
    {
        const double X=500.*(I+1)/(I==1?1.:1.109234),Y=(I-1)*X*.48;
        Block({X+100,Y+(I-1)*42,141},{12,218,282},Dark,true);
        Block({X+92,Y+(I-1)*42,238},{6,218,6},Orange);
        Block({X+93,Y+(I-1)*42,111},{4,158,211},Steel);
        for(int Sign:{-1,1}) Block({X+90,Y+(I-1)*42+Sign*86,110},{4,2,216},White);
        Label({X+88,Y+(I-1)*42,261},FString::Printf(TEXT("0%d    /    %02d M"),I+1,5*(I+1)),26);
        const double Angle=I==0?-10.0:I==1?11.0:34.0;
        const FVector Radial=FRotator(0,Angle,0).Vector();


        const FVector Center=Radial*(I==0?267.:I==1?757.:1257.);
        const double Height=I==0?65.:I==1?52.:47.;
        auto Barrier=[&](FVector Offset,FVector Size,FLinearColor Tint,bool Solid=false){
            Block(Center+Radial.Rotation().RotateVector(Offset),Size,Tint,Solid,Radial.Rotation());
        };
        Barrier({0,0,Height*.5},{22,92,Height},Dark,true);
        Barrier({-12,0,Height*.5},{2,84,Height-9},Steel);
        Barrier({-13.5,0,Height-8},{1,84,3},Orange);
        for(double Edge:{-43.,43.}) Barrier({-13,Edge,Height*.5},{4,5,Height},Dark);
        // Freestanding baffles. The AI sees only collision, like any other prop.
        const FVector Panel=I==0?FVector(316,-305,0):I==1?FVector(792,-158,0):FVector(1100,354,0);
        Block(Panel+FVector(0,0,95),{29,102,190},Dark,true);
        Block(Panel+FVector(-15,0,92),{2,91,170},Steel);
        Block(Panel+FVector(-17,0,157),{2,91,7},Orange);
        Block({X,Y,.9},{95,190,1},Dark);
        Block({X-48,Y,1},{4,190,1},Orange);
    }
}

void ARangeShooter::ResetTargets()
{
    Zoom=false;
    SinceShot=1;
    Flash->SetIntensity(0);
    ReloadAge=-1;
    Sight=SightRate=0;
    Ammo[0]=15;
    Ammo[1]=Ammo[2]=30;
    PoseWeapon(0);
    ClearPlan(0);
    for(ARangeDummy* Target:Targets) if(IsValid(Target)) Target->Destroy();
    Targets.Empty();
    auto* Manny=TargetMesh.Get();
    auto* Idle=TargetIdle.Get();
    if(!Manny || !Idle){Result=TEXT("MISSING MANNY OR IDLE");return;}
    Focus.Reset();
    for(int I=0;I<(Bay==8?3:1);++I)
    {
        const double X=500.*(I+1)/(I==1?1.:1.109234);
        const FVector Loc=(Bay<=4 || Bay==9)?FVector(Bay==2?720.:510.,0,2):FVector(X,(I-1)*X*.48,2);
        FTransform Pose(FRotator(0,Bay==9 && ShowBack?180.:Loc.Rotation().Yaw,0),Loc);
        auto* T=GetWorld()->SpawnActorDeferred<ARangeDummy>(ARangeDummy::StaticClass(),Pose);
        T->Bay=Bay;
        T->Body->SetSkeletalMeshAsset(Manny);
        T->Idle=Idle;
        T->PistolPose=TargetAim;
        T->Report=Shot;
        T->AimPoint=View->GetComponentLocation();
        T->Jog=TargetJog;
        T->Sidearm->SetStaticMesh(TargetWeapon);
        T->StepLeft=TargetLeft;
        T->StepRight=TargetRight;
        T->FinishSpawning(Pose);
        if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
            UE_LOG(LogTemp,Display,TEXT("Pose controller: %s"),*GetNameSafe(T->Body->GetAnimInstance()));
        
        T->Reaction->OnFallback.AddDynamic(T,&ARangeDummy::Fallback);
        T->Reaction->OnStumble.AddDynamic(T,&ARangeDummy::Stumble);
        if(Bay==6)
        {
            T->Function.LeftLeg=T->Function.RightLeg=0;
            T->LegImpact(true);
            T->SinceImpact=0;
            T->Stance.Grounded=true;
            T->Stance.Age=0;
            T->Stance.Settle=1.4f;
            T->NeedCover=true;
            T->Engaged=Duel;
            Focus=T;
        }
        Targets.Add(T);
    }
    Hits=Shots=0;

    LastHit=false;
    Result=TEXT("READY");
}

void ARangeShooter::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocationAndRotation({0,0,163},FRotator::ZeroRotator);
    View->SetRelativeRotation(Aim);
    View->PostProcessSettings.bOverride_AutoExposureBias=true;
    View->PostProcessSettings.AutoExposureBias=-.85f;
    View->PostProcessSettings.bOverride_MotionBlurAmount=true;
    View->PostProcessSettings.MotionBlurAmount=.15f;
    auto* Data=NewObject<UCombatCalibers>(this);
    Data->Profiles=GetDefault<UCombatCalibers>()->Profiles;
    Recoil->Calibers=Data;
    Shot=LoadObject<USoundBase>(nullptr,TEXT("/Game/XRFramework/Audio/Fire01.Fire01"));
    TargetMesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    TargetIdle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    TargetAim=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"));
    TargetJog=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
    TargetLeft=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Left.MF_Unarmed_Walk_Left"));
    TargetRight=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Right.MF_Unarmed_Walk_Right"));
    TargetWeapon=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol"));
    SetupHands();
    SetupBodyClips();
    Select(1);
    int32 Start=FParse::Param(FCommandLine::Get(),TEXT("RangeCheck"))?8:1;
    FParse::Value(FCommandLine::Get(),TEXT("RangeBay="),Start);
    EnterBay(Start);
    if(FParse::Param(FCommandLine::Get(),TEXT("RangePistol"))) Select(0);
    if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck"))) TestStage=1;
    UE_LOG(LogTemp,Display,TEXT("Range ready: %d dummies, weapon %s, audio %s"),Targets.Num(),*GetNameSafe(Weapon->GetStaticMesh()),*GetNameSafe(Shot));
}

FHitResult ARangeShooter::CrosshairTrace() const
{
    FHitResult Hit;
    const FVector Start=View->GetComponentLocation();
    GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+View->GetForwardVector()*3000,ECC_Visibility,FCollisionQueryParams(NAME_None,false));
    return Hit;
}

void ARangeShooter::Fire()
{
    if(!TestStage || FParse::Param(FCommandLine::Get(),TEXT("WeaponCheck")))
    {
        if(ReloadAge>=0 || !Ammo[Caliber]) return;
        --Ammo[Caliber];
    }
    SinceShot=0;
    ++Shots;
    Recoil->PredictShot(Caliber);
    if(Shot) UGameplayStatics::PlaySound2D(this,Shot,.32f,Caliber==0?1.3f:(Caliber==1?1.f:.8f));
    const FVector Start=View->GetComponentLocation();
    const FHitResult Hit=CrosshairTrace();
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("HipLineCheck")))
    {
        const FVector Muzzle=Weapon->GetComponentTransform().TransformPosition(FVector(44,0,Caliber==1?2.:4.24));
        const double Gap=FVector::CrossProduct(Hit.ImpactPoint-Muzzle,Weapon->GetForwardVector()).Size();
        const FVector Local=View->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
        UE_LOG(LogTemp,Display,TEXT("Hip impact slot=%d drop=%.1f xyz=%.2f %.3f %.3f barrelGap=%.3f bone=%s"),
            Caliber,Locomotion.Depth,Local.X,Local.Y,Local.Z,Gap,*Hit.BoneName.ToString());
        ensureAlways(Hit.bBlockingHit && Gap<.1 && FMath::Abs(Local.Y)<.1 && FMath::Abs(Local.Z)<.1);
    }
    auto* Target=Cast<ARangeDummy>(Hit.GetActor());
    double ClosestPass=BIG_NUMBER;
    const FVector End=Hit.bBlockingHit?FVector(Hit.ImpactPoint):Start+View->GetForwardVector()*3000;
    for(ARangeDummy* D:Targets)
    {
        if(!IsValid(D)) continue;
        const FVector Center=D->Body->GetSocketLocation("spine_03");
        const FVector Close=FMath::ClosestPointOnSegment(Center,Start,End);
        const bool Nearby=FVector::Distance(Close,Center)<105 ||
            (D->AtCover() && FVector::Distance(End,Center)<210);
        if(Target==D || Nearby)
        {
            D->NoticeShot(Start);
            D->Engaged=Duel && !D->Motion.Drop;
            const double Pass=FVector::DistSquared(Close,Center);
            if(!Target && Pass<ClosestPass){Focus=D;ClosestPass=Pass;}
        }
    }
    // Share contact only when a shot actually threatened a squad member.
    if(Duel && (Target || ClosestPass<BIG_NUMBER))
        for(ARangeDummy* Mate:Targets)
            if(IsValid(Mate) && !Mate->NeedCover && Mate->ReportIn<0 && !Mate->Motion.Drop)
            {
                Mate->ReportIn=FMath::FRandRange(1.05f,2.05f);
                Mate->ReportPoint=Start+FVector(0,FMath::FRandRange(-42.f,42.f),0);


            }
    LastHit=false;
    Result=TEXT("MISS");
    if(Target)
    {
        Target->Reaction->Calibers=Recoil->Calibers;
        const ERangePart Part=Target->RegionAt(Hit);
        const auto& Region=FRegionProfile::Get(Part);
        if(Target->Reaction->State==ECombatReaction::Collapsed)
        {
            LastHit=Target->HitRagdoll(Hit,Caliber,Armor,AutoReact || Collapse);
            if(LastHit)
            {
                Focus=Target;
                ++Hits;
                Result=FString::Printf(TEXT("%s / DOWN"),Region.Name);
            }
            return;
        }
        LastHit=Target->Reaction->ApplyServerHit(Hit,Caliber,Armor && Region.Protected(),false,false,Region.Kick)>0;
        if(LastHit)
        {
            ++Hits;

            Focus=Target;
            Target->Engaged=Duel && !Target->Motion.Drop;
            Result=Target->Respond(Hit,Caliber,Armor,Collapse,AutoReact,Part);
            if(Target->Dead) Result+=TEXT(" / DEAD");
            else if(Region.Critical!=ERangeCritical::None && Target->Motion.Critical==Region.Critical)
                Result+=Region.Critical==ERangeCritical::Heart?TEXT(" / FADING"):TEXT(" / DOWN");
            else Result+=FString::Printf(TEXT(" / %d%% INJURY"),FMath::RoundToInt(100*Target->Injuries.At(Part)));
        }
    }
    if(TestStage) UE_LOG(LogTemp,Display,TEXT("Range shot %d: %s state=%d"),Caliber,*Result,Target?int(Target->Reaction->State):-1);
}























