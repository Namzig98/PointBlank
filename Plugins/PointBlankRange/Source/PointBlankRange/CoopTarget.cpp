#include "CoopRange.h"
#include "PointBlankRange.h"
#include "RangeImpact.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "DynamicRHI.h"
#include "Net/UnrealNetwork.h"

ACoopBodyFrame::ACoopBodyFrame()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    SetNetUpdateFrequency(30);
}

void ACoopBodyFrame::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACoopBodyFrame, Packet);
}

void ACoopBodyFrame::ReceiveFrame()
{
    auto* State = GetWorld()->GetGameState<ACoopRangeState>();
    if (!State || Packet.Num() < 4) return;
    const int32 N = Packet.Num()-4;
    TArray<uint16> Data(Packet.GetData(), N);
    State->Pose(Packet[N], Packet[N+1], Packet[N+2] | (int32(Packet[N+3]) << 16), Data);
}

namespace
{
    constexpr int32 WordsPerPoseTransform = 6;
    void Pack(TArray<uint16>& Data, const FTransform& T)
    {
        const FVector P = T.GetLocation();
        const FRotator R = T.Rotator();
        for (double Value : {P.X,P.Y,P.Z}) Data.Add(uint16(FMath::RoundToInt(Value*10)));
        for (double Value : {R.Pitch,R.Yaw,R.Roll}) Data.Add(FRotator::CompressAxisToShort(Value));
    }

    FTransform Unpack(const uint16* V)
    {
        return FTransform(FRotator(FRotator::DecompressAxisFromShort(V[3]),
            FRotator::DecompressAxisFromShort(V[4]), FRotator::DecompressAxisFromShort(V[5])),
            FVector(int16(V[0])*.1, int16(V[1])*.1, int16(V[2])*.1));
    }

    // Parent first. Send absolute component-space transforms so a lost frame heals on the next one.
    const FName Joints[] = {"pelvis","spine_01","spine_02","spine_03","spine_04","spine_05",
        "neck_01","neck_02","head","clavicle_l","upperarm_l","lowerarm_l","hand_l",
        "clavicle_r","upperarm_r","lowerarm_r","hand_r","thigh_l","calf_l","foot_l","thigh_r","calf_r","foot_r"};
}

ACoopRangeState::ACoopRangeState()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    SetNetUpdateFrequency(30);
    Generation = 1;
}

void ACoopRangeState::ResetDummy()
{
    BuildTargets(1);
    ++Generation;
}

void ACoopRangeState::BuildTargets(int32 Count)
{
    for (ARangeDummy* D : Bodies) D->Destroy();
    for (UPoseableMeshComponent* M : Mirrors) M->DestroyComponent();
    for (ACoopBodyFrame* Channel : Channels) Channel->Destroy();
    if (MirrorGun) MirrorGun->DestroyComponent();
    MirrorGun = nullptr;
    DisplayPose.Reset();
    GoalPose.Reset();
    Channels.Reset();
    Bodies.Reset();
    Mirrors.Reset();
    Fallen.Reset();
    Received.Init(0, Count);
    Timers.Init(0, Count);
    Sequences.Init(0, Count);
    Age = -1;
    bDropped = false;
    for (int32 I=0; I<Count; ++I)
    {
        const double Y = (I - (Count-1)*.5) * (Count == 20 ? 86. : 130.);
        const FVector Location = bBench ? FVector(1280,Y,2) : FVector(450.76,-216.36,2);
        const FTransform Start(FRotator(0,bBench ? 0 : -25,0), Location);
        Timers[I] = -I*.002f;
        auto* Pistol = bBench ? nullptr : LoadObject<UStaticMesh>(nullptr,
            TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol"));
        if (!HasAuthority())
        {
            auto* Mirror = NewObject<UPoseableMeshComponent>(this);
            Mirror->SetSkinnedAssetAndUpdate(LoadObject<USkeletalMesh>(nullptr,
                TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
            Mirror->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mirror->SetWorldLocationAndRotation(Location, FRotator(0,bBench ? 90 : 65,0));
            Mirror->ComponentTags.Add(TEXT("PB07Dummy"));
            Mirror->SetVisibility(false);
            Mirror->RegisterComponent();
            Mirrors.Add(Mirror);
            if (!bBench)
            {
                MirrorGun = NewObject<UStaticMeshComponent>(this);
                MirrorGun->SetStaticMesh(Pistol);
                MirrorGun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                MirrorGun->SetVisibility(false);
                MirrorGun->RegisterComponent();
            }
            continue;
        }
        auto* Dummy = GetWorld()->SpawnActorDeferred<ARangeDummy>(ARangeDummy::StaticClass(), Start);
        Dummy->Bay = 7;
        Dummy->Body->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
        Dummy->Idle = LoadObject<UAnimSequence>(nullptr,
            TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
        if (!bBench)
        {
            Dummy->PistolPose = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"));
            Dummy->Jog = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
            Dummy->StepLeft = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Left.MF_Unarmed_Walk_Left"));
            Dummy->StepRight = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Right.MF_Unarmed_Walk_Right"));
            Dummy->Sidearm->SetStaticMesh(Pistol);
        }
        Dummy->FinishSpawning(Start);
        if (!bBench)
        {
            Dummy->Reaction->OnFallback.AddDynamic(Dummy, &ARangeDummy::Fallback);
            Dummy->Reaction->OnStumble.AddDynamic(Dummy, &ARangeDummy::Stumble);
        }
        Bodies.Add(Dummy);
        Channels.Add(GetWorld()->SpawnActor<ACoopBodyFrame>());
    }
}

bool ACoopRangeState::Strike(const FHitResult& Hit, int32 Shooter, uint8 Slot)
{
    auto* Dummy = Cast<ARangeDummy>(Hit.GetActor());
    if (!HasAuthority() || !Dummy || !Bodies.Contains(Dummy) || Hit.GetComponent() != Dummy->Body || Hit.BoneName.IsNone()) return false;
    const double Start = FPlatformTime::Seconds();
    FString Response;
    if (bBench)
    {
        // The load test explicitly requires every body to simulate at once.
        if (!Dummy->Dead)
        {
            Dummy->Dead = true;
            Dummy->ReleaseFall();
        }
        if (!Dummy->HitRagdoll(Hit, Slot, false, false)) return false;
    }
    else
    {
        Dummy->NoticeShot(Hit.TraceStart);
        if (!RangeImpact::Apply(*Dummy, Hit, Slot, false, false, true, Response)) return false;
        Timers[0] = 0;
        UE_LOG(LogTemp, Display, TEXT("PB07 response target=%d slot=%d %s drop=%d physics=%d"),
            Generation, Slot, *Response, Dummy->Motion.Drop, Dummy->Reaction->State==ECombatReaction::Collapsed);
    }
    Age = 0;
    Impact(Generation, Shooter, Hit.BoneName, FMath::RoundToInt((FPlatformTime::Seconds()-Start)*1.e6), Response);
    return true;
}

void ACoopRangeState::Impact_Implementation(int32 Number, int32 Shooter, FName Bone, int32 CostUs, const FString& Response)
{
    if (Number != Generation) { Generation = Number; bDropped = false; Fallen.Reset(); DisplayPose.Reset(); GoalPose.Reset(); }
    if (VolleyGeneration != Number) { VolleyGeneration = Number; Volley = 0; }
    ActiveUntil = FPlatformTime::Seconds() + 2;
    ++Volley;
    ++Impacts;
    PeakUs = FMath::Max(PeakUs, CostUs);
    Last = FString::Printf(TEXT("P%d   %s   %d us"), Shooter, *Bone.ToString(), CostUs);
    if (!Response.IsEmpty()) Last = FString::Printf(TEXT("P%d   %s   %d us"), Shooter, *Response, CostUs);
    UE_LOG(LogTemp, Display, TEXT("PB07 impact body=%d index=%d shooter=%d bone=%s us=%d"),
        Number, Volley, Shooter, *Bone.ToString(), CostUs);
}

void ACoopRangeState::Pose(int32 Number, int32 Slot, int32 Sequence, const TArray<uint16>& Data)
{
    constexpr int32 Count = UE_ARRAY_COUNT(Joints);
    const int32 Expected = bBench ? Count*WordsPerPoseTransform : (Count+2)*WordsPerPoseTransform+1;
    if (!Sequences.IsValidIndex(Slot) || (bBench && Number != Stage) || Sequence <= Sequences[Slot] ||
        Number < Generation || Data.Num() != Expected) return;
    Sequences[Slot] = Sequence;
    if (Number != Generation) { Generation = Number; bDropped = false; Fallen.Reset(); DisplayPose.Reset(); GoalPose.Reset(); }
    ++Received[Slot];
    ++Poses;
    if (Mirrors.IsValidIndex(Slot))
    {
        auto* Replica = Mirrors[Slot].Get();
        if (bBench)
        {
            for (int32 I=0; I<Count; ++I)
                Replica->SetBoneTransformByName(Joints[I], Unpack(Data.GetData()+I*WordsPerPoseTransform), EBoneSpaces::ComponentSpace);
        }
        else
        {
            GoalPose.SetNum(Count+2);
            for (int32 I=0; I<GoalPose.Num(); ++I) GoalPose[I] = Unpack(Data.GetData()+I*WordsPerPoseTransform);
            const bool Snap = DisplayPose.IsEmpty();
            if (Snap) DisplayPose = GoalPose;
            BlendRemaining = Snap ? 0.f : 1.f/30.f;
            MirrorGun->SetVisibility((Data.Last() & 2) != 0);
            if (Snap) UpdateMirror(0);
        }
        Replica->SetVisibility(true);
    }
    // A low pelvis can also mean kneeling or crawling. Only count an
    // actual physics handoff, including nonlethal collapses.
    const double Pelvis = int16(Data[2])*.1;
    if ((bBench || (Data.Last() & 1)) && !Fallen.Contains(Slot) && Pelvis < 50)
    {
        Fallen.Add(Slot);
        bDropped = true;
        ++Drops;
        UE_LOG(LogTemp, Display, TEXT("PB07 fall body=%d pelvis=%.1f"), Number, Pelvis);
    }
}

void ACoopRangeState::UpdateMirror(float Dt)
{
    if (GoalPose.IsEmpty()) return;
    const float Alpha = BlendRemaining > Dt ? Dt/BlendRemaining : 1.f;
    BlendRemaining = FMath::Max(0.f, BlendRemaining-Dt);
    for (int32 I=0; I<GoalPose.Num(); ++I)
        DisplayPose[I].BlendWith(GoalPose[I], Alpha);
    constexpr int32 Count = UE_ARRAY_COUNT(Joints);
    auto* Replica = Mirrors[0].Get();
    Replica->SetWorldTransform(DisplayPose[Count]);
    for (int32 I=0; I<Count; ++I)
        Replica->SetBoneTransformByName(Joints[I], DisplayPose[I], EBoneSpaces::ComponentSpace);
    if (MirrorGun->IsVisible()) MirrorGun->SetWorldTransform(DisplayPose[Count+1]);
}

void ACoopRangeState::Tick(float Dt)
{
    Super::Tick(Dt);
    if (BlendRemaining>0) UpdateMirror(Dt);
    if (bBench) Benchmark(Dt, FPlatformTime::Seconds());
    if (!bBench && HasAuthority() && Age >= 0)
    {
        Age += FMath::Min(.033f, Dt);
        if ((Age >= 2.1f && bDropped) || Age > 8) ResetDummy();
    }
    TArray<FVector,TInlineAllocator<4>> Players;
    if (Bodies.Num())
        for (TActorIterator<ACoopOperator> Player(GetWorld()); Player; ++Player)
            Players.Add(Player->GetActorLocation());
    int32 Awake = 0;
    for (int32 Slot=0; Slot<Bodies.Num(); ++Slot)
    {
        auto* Dummy = Bodies[Slot].Get();
        const bool Collapsed = Dummy->Reaction->State == ECombatReaction::Collapsed;
        const bool Moving = Collapsed && Dummy->Body->IsAnyRigidBodyAwake();
        if (Moving) ++Awake;
        double Nearest = TNumericLimits<double>::Max();
        for (const FVector& Location : Players)
            Nearest = FMath::Min(Nearest, FVector::DistSquared2D(Location, Dummy->GetActorLocation()));
        const bool Far = Nearest > FMath::Square(1450.);
        const bool Active = !bBench && Age>=0 && (!Collapsed || Moving || Dummy->FallAge<1.f);
        const float Period = Active ? 1.f/30.f : Moving ? (Far ? .10f : .05f) : (Collapsed ? .5f : .2f);
        Timers[Slot] += Dt;
        if (Timers[Slot] >= Period || (!Sequences[Slot] && Timers[Slot]>=0))
        {
            Timers[Slot] = FMath::Fmod(Timers[Slot],Period);
            TArray<uint16> Data;
            Data.Reserve((UE_ARRAY_COUNT(Joints)+2)*WordsPerPoseTransform+5);
            for (FName Bone : Joints) Pack(Data, Dummy->Body->GetSocketTransform(Bone, RTS_Component));
            if (!bBench)
            {
                // Stagger travel and planted turns move the mesh itself.
                Pack(Data, Dummy->Body->GetComponentTransform());
                Pack(Data, Dummy->Sidearm->GetComponentTransform());
                Data.Add((Collapsed ? 1 : 0) | (Dummy->Sidearm->IsVisible() ? 2 : 0));
            }
            Pose(Generation, Slot, ++Sent, Data);
            Data.Add(uint16(Generation));
            Data.Add(uint16(Slot));
            Data.Add(uint16(Sent));
            Data.Add(uint16(Sent >> 16));
            Channels[Slot]->Packet = MoveTemp(Data);
            Channels[Slot]->ForceNetUpdate();
        }
    }
    PeakAwake = FMath::Max(PeakAwake, Awake);
    const double Now = FPlatformTime::Seconds();
    if (LastFrame && PlayerArray.Num()==4)
    {
        const float Ms = (Now-LastFrame)*1000;
        if (Samples.Num()<100000) Samples.Add(Ms);
        if (Now <= ActiveUntil && ActiveSamples.Num()<100000) ActiveSamples.Add(Ms);
        Worst = FMath::Max(Worst,Ms);
        Window += Ms;
        ++Frames;
        if (Window >= 1000)
        {
            Perf = FString::Printf(TEXT("%.0f FPS   %.1f ms avg   %.1f ms max   %.1f poses/s   server hit peak %d us"),
                Frames*1000.f/Window, Window/Frames, Worst, Poses*1000.f/Window, PeakUs);
            Poses = Frames = 0;
            Window = Worst = 0;
        }
    }
    else Poses = 0;
    LastFrame = Now;
}

void ACoopRangeState::Report() const
{
    if (!Samples.Num()) return;
    auto Sorted = Samples;
    Sorted.Sort();
    auto Active = ActiveSamples;
    if (Active.IsEmpty()) return;
    Active.Sort();
    double Sum = 0;
    for (float Ms : Sorted) Sum += Ms;
    UE_LOG(LogTemp, Display, TEXT("PB07 perf frames=%d fps=%.1f avgMs=%.2f p95Ms=%.2f maxMs=%.2f peakHitUs=%d impacts=%d falls=%d activeFrames=%d activeP95Ms=%.2f activeMaxMs=%.2f"),
        Sorted.Num(), 1000.*Sorted.Num()/Sum, Sum/Sorted.Num(), Sorted[FMath::FloorToInt(.95*Sorted.Num())],
        Sorted.Last(), PeakUs, Impacts, Drops, Active.Num(), Active[FMath::FloorToInt(.95*Active.Num())], Active.Last());
}


void ACoopRangeState::Wave_Implementation(int32 Index, int32 Count)
{
    Stage = Generation = Index;
    StageTime = 0;
    Fired.Reset();
    BuildTargets(Count);
    PeakAwake = Volley = GpuSamples = 0;
    Intervals.Reset();
    Cpu = Gpu = Measured = 0;
    if (Index == 10 && HasAuthority())
        IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))->Set(3.f, ECVF_SetByConsole);
}

// Only the opt-in load fixture can bypass pistol cadence. Each owner requests
// one partition. The server chooses the rays and validates real body contacts.
void ACoopRangeState::Burst(ACoopOperator* Player, int32 Index)
{
    if (!bBench || Index != Stage || Index < 1 || Index > 10 || Fired.Contains(Player->GetUniqueID())) return;
    const int32 Lane = Fired.Num();
    if (Lane >= 4 || !Player->GetPlayerState()) return;
    Fired.Add(Player->GetUniqueID());
    const FVector Start = Player->GetActorLocation() + FVector(0,0,74);
    for (int32 I=Lane; I<Bodies.Num(); I+=4)
    {
        const FVector Aim = Bodies[I]->Body->GetSocketLocation("spine_04");
        FHitResult Hit;
        GetWorld()->LineTraceSingleByChannel(Hit, Start, Start+(Aim-Start)*1.2,
            ECC_Visibility, FCollisionQueryParams(NAME_None,false,Player));
        if (Hit.GetActor()==Bodies[I] && Strike(Hit, Player->GetPlayerState()->GetPlayerId())) ++Hits;
        else UE_LOG(LogTemp, Warning, TEXT("PB06 miss stage=%d slot=%d obstacle=%s"), Index,I,*GetNameSafe(Hit.GetComponent()));
    }
}

void ACoopRangeState::Benchmark(float Dt, double Now)
{
    if (Stage > 10 || PlayerArray.Num()!=4) return;
    if (!Stage)
    {
        if (!bCrewReady) return;
        Warmup += Dt;
        if (HasAuthority() && Warmup > 3) Wave(1,5);
        return;
    }
    StageTime += Dt;
    if (Age >= 0) Age += FMath::Min(.033f,Dt);
    auto* Net = GetWorld()->GetNetDriver();
    if (Volley && Net && LastFrame)
    {
        if (!Measured)
        {
            InStart = Net->InTotalBytes;
            OutStart = Net->OutTotalBytes;
            Measured = LastFrame;
        }
        Intervals.Add((Now-LastFrame)*1000.);
        Cpu += FPlatformTime::GetCPUTime().CPUTimePct;
        if (!FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
        {
            const uint32 Cycles = RHIGetGPUFrameCycles();
            if (Cycles) { Gpu += FPlatformTime::ToMilliseconds(Cycles); ++GpuSamples; }
        }
    }
    if (!HasAuthority()) return;
    const bool Ready = Fallen.Num()==Bodies.Num() && Age >= (Stage==10 ? 2.1f : 3.6f);
    if (!Ready && StageTime < (Stage==10 ? 30.f : 10.f)) return;
    const int32 Next = Stage+1;
    FinishWave();
    if (Next<=10) Wave(Next, Next<=3 || Next==10 ? 5 : Next<=6 ? 10 : 20);
}

void ACoopRangeState::FinishWave_Implementation()
{
    auto* Net = GetWorld()->GetNetDriver();
    if (Net && Intervals.Num())
    {
        const double Seconds = FPlatformTime::Seconds()-Measured;
        Intervals.Sort();
        const int32 N = Intervals.Num();
        int32 Fewest = MAX_int32;
        for (int32 Updates : Received) Fewest = FMath::Min(Fewest, Updates);
        UE_LOG(LogTemp,Display,TEXT("PB06 result stage=%d count=%d hits=%d falls=%d awake=%d frames=%d fps=%.2f p95=%.2f worst=%.2f cpuPct=%.2f gpuMs=%.2f inKBs=%.2f outKBs=%.2f minUpdates=%d"),
            Stage, Sequences.Num(), Volley, Fallen.Num(), PeakAwake, N, N/Seconds, Intervals[FMath::CeilToInt(.95*N)-1],
            Intervals.Last(), Cpu/N, GpuSamples ? Gpu/GpuSamples : -1.,
            (Net->InTotalBytes-InStart)/Seconds/1000., (Net->OutTotalBytes-OutStart)/Seconds/1000., Fewest);
    }
    if (Stage==10)
    {
        Stage = 11;
        UE_LOG(LogTemp,Display,TEXT("PB06 complete"));
    }
}
