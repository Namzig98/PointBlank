// Opt-in development observations. No input injection, profile IDs, camera
// recordings, time dilation or writes to progression. One collector per world.
struct FDockSessionReview
{
    double WorldStart=0, LastFrame=0, LastSample=0, WindowStart=0;
    bool bInside=false, bFirst=true,bStartFrame=false,bSettledFrame=false;
    FString LastState;
    TArray<float> FrameMs,GpuMs;
    bool bCheckedMaterials=false;

    // Once per review world. Inspect the *assigned* materials after the level
    // and first-person rig have registered, independent of the cook manifest.
    static void InspectSurfaces(const ADock04State& S,const TCHAR* Stage)
    {
        TMap<FString,int32> Slots;
        for (TActorIterator<AActor> It(S.GetWorld());It;++It)
        {
            if (It->IsHidden()) continue;
            TInlineComponentArray<UMeshComponent*> Meshes(*It);
            for (auto* Mesh:Meshes)
            {
                if (!Mesh->IsVisible() || (!Mesh->IsA<UStaticMeshComponent>() && !Mesh->IsA<USkinnedMeshComponent>())) continue;
                for (int I=0;I<Mesh->GetNumMaterials();++I)
                {
                    auto* Mat=Mesh->GetMaterial(I);
                    ++Slots.FindOrAdd(Mat?GetNameSafe(Mat->GetMaterial()):FString(TEXT("Unassigned")));
                }
            }
        }
        Slots.KeySort([](const FString& A,const FString& B){return A<B;});
        FString Names;
        for (const auto& Pair:Slots) Names+=FString::Printf(TEXT(" %s=%d"),*Pair.Key,Pair.Value);
        UE_LOG(LogTemp,Display,TEXT("SliceRender stage=%s assigned%s"),Stage,*Names);
    }

    void Observe(const ADock04State& S)
    {
        const double Wall=FPlatformTime::Seconds();
        static const double SessionStart=Wall; // Same process through map travel.
        const double Elapsed=Wall-SessionStart;
        const TCHAR* Stage=S.IsGarage()?TEXT("garage"):S.IsTraining()?TEXT("tutorial"):TEXT("night");
        const bool Script=FParse::Param(FCommandLine::Get(),TEXT("Dock04Check"));
        if (bFirst)
        {
            UE_LOG(LogTemp,Display,TEXT("SliceReview t=%.2f stage=%s event=begin scripted=%d fixed=%d host=%d"),
                Elapsed,Stage,Script,FApp::UseFixedTimeStep(),S.HasAuthority());
            if (FApp::CanEverRender())
            {
                auto CVar=[](const TCHAR* Key)
                {
                    auto* Value=IConsoleManager::Get().FindConsoleVariable(Key);
                    return Value?Value->GetInt():-1;
                };
                UE_LOG(LogTemp,Display,TEXT("SliceRender stage=%s active=%d aa=%d velocity=%d motion=%d shadow=%d vsm=%d contact=%d volumetric=%d gi=%d reflection=%d"),
                    Stage,SceneFinish::Active(),CVar(TEXT("r.AntiAliasingMethod")),CVar(TEXT("r.VelocityOutputPass")),
                    CVar(TEXT("r.MotionBlurQuality")),CVar(TEXT("r.ShadowQuality")),CVar(TEXT("r.Shadow.Virtual.Enable")),CVar(TEXT("r.ContactShadows")),
                    CVar(TEXT("r.VolumetricFog")),CVar(TEXT("r.DynamicGlobalIlluminationMethod")),CVar(TEXT("r.ReflectionMethod")));
            }
            WorldStart=WindowStart=Wall;
            bFirst=false;
        }
        // Wall frame intervals include hitches and deliberate frame caps.
        // Never label a fixed-step or a headless run as a rendering benchmark.
        static const bool SampleFrames=!FApp::UseFixedTimeStep() && FApp::CanEverRender();
        if (SampleFrames && LastFrame>0)
        {
            FrameMs.Add(float((Wall-LastFrame)*1000.));
            const uint32 Cycles=RHIGetGPUFrameCycles();
            if (Cycles) GpuMs.Add(float(FPlatformTime::ToMilliseconds(Cycles)));
            if (Wall-WindowStart>=10. || FrameMs.Num()>=4096)
            {
                FrameMs.Sort();
                const int32 N=FrameMs.Num();
                UE_LOG(LogTemp,Display,TEXT("SliceReview t=%.2f stage=%s event=frames n=%d fps=%.1f median_ms=%.2f p95_ms=%.2f max_ms=%.2f"),
                    Elapsed,Stage,N,N/(Wall-WindowStart),FrameMs[N/2],FrameMs[(N-1)*95/100],FrameMs.Last());
                if (!GpuMs.IsEmpty())
                {
                    GpuMs.Sort();
                    const int32 Count=GpuMs.Num();
                    FTextureMemoryStats Stats;
                    RHIGetTextureMemoryStats(Stats);
                    UE_LOG(LogTemp,Display,TEXT("SliceRender stage=%s n=%d gpu_ms=%.2f p95=%.2f peak=%.2f stream_mib=%.1f nonstream_mib=%.1f"),
                        Stage,Count,GpuMs[Count/2],GpuMs[(Count-1)*95/100],GpuMs.Last(),
                        Stats.StreamingMemorySize/1048576.,Stats.NonStreamingMemorySize/1048576.);
                    GpuMs.Reset();
                }
                WindowStart=Wall;
                FrameMs.Reset();
            }
        }
        LastFrame=Wall;
        static bool StartupTaken=false;
        if (S.IsGarage() && !StartupTaken && Wall-WorldStart>.65 && FParse::Param(FCommandLine::Get(),TEXT("SliceStartupImage")))
        {
            StartupTaken=true;
            bStartFrame=true;
            FScreenshotRequest::RequestScreenshot(TEXT("VS01_Startup.png"),true,false);
        }
        else if (bStartFrame && !bSettledFrame && Wall-WorldStart>5.0)
        {
            bSettledFrame=true;
            FScreenshotRequest::RequestScreenshot(TEXT("VS01_Settled.png"),true,false);
        }
        if (LastSample>0 && Wall-LastSample<.10 && !S.Outcome && !Script) return;
        LastSample=Wall;
        const auto* PC=Cast<ADock04Controller>(S.GetWorld()->GetFirstPlayerController());
        const auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
        // bRegistered marks the local request. Wait for the server's kit and
        // account snapshot before recording a guest's first observation.
        if (!Op || !PC->bAccountReady) return;

        if (!bCheckedMaterials && FApp::CanEverRender() && S.GetWorld()->TimeSeconds>(S.IsGarage()?.42f:S.IsTraining()?12.f:2.f))
        {
            bCheckedMaterials=true;
            InspectSurfaces(S,Stage);
        }

        // A crossing is evidence of position. The pre-raid route is a plan.
        if (S.IsNightShift())
        {
            const FVector P=Op->GetActorLocation();
            const bool Inside=P.X> -2700 && P.X<2700 && FMath::Abs(P.Y)<2000;
            if (Inside!=bInside)
            {
                bInside=Inside;
                UE_LOG(LogTemp,Display,TEXT("SliceReview t=%.2f stage=night event=perimeter inside=%d x=%.0f y=%.0f z=%.0f"),
                    Elapsed,Inside,P.X,P.Y,P.Z);
            }
        }
        const bool Drilling=!S.DrillEnds.IsEmpty() && S.DrillEnds[0]>S.GetServerWorldTimeSeconds();
        const FString State=FString::Printf(TEXT("crew=%d contract=%d plan=%d station=%d ready=%d kit=%d stock=%d cash=%lld ")
            TEXT("lesson=%d hp=%d pack=%d security=%d alarm=%d cut=%d shutter=%d drill=%d open=%d carrying=%d ")
            TEXT("loaded=%d order=%d van=%d aboard=%d leaving=%d outcome=%d result=%d payout=%d left=%d pending=%d"),
            S.PlayerArray.Num(),S.Contract,S.BriefRoute,PC->HQPanel,PC->bReady,PC->Kit,PC->Stock,PC->Balance,
            S.TrainingDoor,PC->Health,PC->bPacking,S.SecurityLevel,S.AlarmSeconds,S.bSecurityOff,S.ClosedRoutes,Drilling,
            S.OpenSafes,!!S.Carrier,S.LoadedCount(),S.OrderFilled(),S.CargoValue(),S.Passengers,S.bLeaving,S.Outcome,
            PC->ExitResult,PC->Payout,PC->LostLoot,S.bSettlementPending);
        if (State!=LastState)
        {
            LastState=State;
            UE_LOG(LogTemp,Display,TEXT("SliceReview t=%.2f stage=%s event=state clock=%.2f %s"),
                Elapsed,Stage,FMath::Max(0.,S.Deadline-S.GetServerWorldTimeSeconds()),*State);
        }
    }
};
