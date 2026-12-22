// Separate live patrol smoke. Leave combat, player damage and security running.
static void NightContactCheck(UWorld& World)
{
    auto* PC=Cast<ADock04Controller>(World.GetFirstPlayerController());
    if (!PC || !PC->GetPawn() || !PC->AccountSlot.StartsWith(TEXT("PB_Dock04_NS01_"))) return;
    static int Point=-1;
    if (Point==99 || World.GetTimeSeconds()<3) return;
    int Guards=0,Shots=0,UpperPatrols=0;
    for (TActorIterator<ADockGuard> It(&World);It;++It)
    {
        ++Guards;
        Shots+=It->Reports;
        if (It->GetActorLocation().Z>370 && FMath::Abs(It->GetActorLocation().Y-(It->Post==8?-1380.:-735.))>75) ++UpperPatrols;
    }
    static int SeenMoving=0;
    if (UpperPatrols>SeenMoving)
    {
        SeenMoving=UpperPatrols;
        UE_LOG(LogTemp,Display,TEXT("NS01 moving upper patrols=%d"),SeenMoving);
    }
    if (Point<0)
    {
        UE_LOG(LogTemp,Display,TEXT("NS01 contact spawn guards=%d shots=%d"),Guards,Shots);
        ensureAlways(Guards==7 && !Shots);
        // The enlarged slab must not expose its outer edge behind loading.
        for (double X:{-3000.,-2700.,-2350.})
            ensureAlways(World.LineTraceTestByChannel({X,-2250,130},{X,-2630,130},ECC_Visibility));
        Point=0;
    }
    APawn* Pawn=PC->GetPawn();
    if (Shots)
    {
        UE_LOG(LogTemp,Display,TEXT("NS01 contact fire at %s"),*Pawn->GetActorLocation().ToString());
        FScreenshotRequest::RequestScreenshot(TEXT("NS01_Contact.png"),true,false);
        Point=99;
        return;
    }
    const FVector Path[]={{-5580,-2900,0},{-5580,-1130,0},{-4660,-1130,0},{-4660,-1780,0},{-3610,-1780,0},{-3610,-1000,0},{-2870,-1090,0},{-1470,-1150,0}};
    if (Point>=int(UE_ARRAY_COUNT(Path))) return;
    const FVector To=Path[Point]-Pawn->GetActorLocation();
    PC->SetControlRotation(To.GetSafeNormal2D().Rotation());
    if (To.Size2D()<34) ++Point;
    else Pawn->AddMovementInput(To.GetSafeNormal2D(),FMath::Min(1.,To.Size2D()/85.));
}

// Disposable garage profiles. Drive the host with real character movement.
// Remote operators wait at the van while the host enters and tests the reroute.
void ADock04State::CheckNightShift()
{
#if !UE_BUILD_SHIPPING
    auto* Host=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    if (!Host || !Host->GetPawn() || !GetWorld()->NextURL.IsEmpty()) return;
    const bool Stairs=FParse::Param(FCommandLine::Get(),TEXT("NightStairs"));
    int Count=GetNetMode()==NM_Standalone?1:4;
    if (Stairs) FParse::Value(FCommandLine::Get(),TEXT("NightCrew="),Count);
    if (Count<1 || Count>4) return;
    if (!HasAuthority())
    {
        if (IsNightShift() && Stairs)
        {
            static uint8 Observed=0;
            for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
            {
                if ((G->Post!=2 && G->Post!=3) || G->Reports<=0 || G->GetActorLocation().Z<370) continue;
                const uint8 Bit=1<<(G->Post-2);
                if (!(Observed&Bit)) UE_LOG(LogTemp,Display,TEXT("NS01 guest upper fire post=%d"),G->Post);
                Observed|=Bit;
            }
        }
        if (IsNightShift() && Stairs && ReviewIndex!=72)
        {
            int Seen=0;
            for (TActorIterator<ADockGuard> G(GetWorld());G;++G) ++Seen;
            if (Seen==7+2*(Count-1))
            {
                UE_LOG(LogTemp,Display,TEXT("NS01 replicated patrols=%d"),Seen);
                ReviewIndex=72;
            }
        }
        if (IsNightShift() && bSecurityOff && OpenSafes && !ClosedRoutes && SecurityLevel<2 && ReviewIndex!=73)
        {
            ensureAlways(DeliveryUntil>0 && !LoadingBeams.IsEmpty() && !LoadingBeams[0]->IsVisible());
            UE_LOG(LogTemp,Display,TEXT("NS02 guest quiet verified"));
            ReviewIndex=73;
        }
        if (IsNightShift() && ClosedRoutes==3 && ReviewIndex!=71)
        {
            ensureAlways(RouteShutters.Num()==2 && RouteShutters[0]->IsCollisionEnabled() && RouteShutters[1]->IsCollisionEnabled());
            UE_LOG(LogTemp,Display,TEXT("NS01 guest shutters verified"));
            ReviewIndex=71;
        }
        return;
    }
    TArray<ADock04Controller*> Crew{Host};
    for (TActorIterator<ADock04Controller> It(GetWorld());It;++It) if (*It!=Host) Crew.Add(*It);
    if (Crew.Num()!=Count || PlayerArray.Num()!=Count) return;
    for (auto* Member:Crew)
        if (!Member->GetPawn() || !Member->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
    auto* Op=CastChecked<ACoopOperator>(Host->GetPawn());
    static int Trip=0;
    static int Step=0;
    static int Way=0;
    static double Until=0,SegmentStart=0;
    const double Now=GetServerWorldTimeSeconds();
    const bool Failures=FParse::Param(FCommandLine::Get(),TEXT("NightFailures"));
    if (IsGarage())
    {
        if (Step!=0 || Now<.8) return;
        Step=1;
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceReload")) || Trip==2)
        {
            for (auto* Member:Crew)
            {
                const auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Member->AccountSlot,0));
                if (Failures)
                    ensureAlways(Bank && Bank->Receipts.Num()==2 && !Member->Balance && Member->Stock==1 && Member->Kit==1);
                else
                    ensureAlways(Bank && Bank->Receipts.Num()==2 && Member->Balance==36000/Count-(Member==Host?600:0) && !(Member->Kit&HQ::PickKit));
            }
            UE_LOG(LogTemp,Display,TEXT("NS01 bank verified players=%d cash=%lld"),Count,Host->Balance);
            return;
        }
        if (Trip && !Failures)
        {
            Op->TeleportTo({-285,-395,92},FRotator::ZeroRotator);
            Host->ServerStation(2,5);
            ensureAlways(Host->Kit&HQ::PickKit);
        }
        Op->TeleportTo({-380,225,92},FRotator::ZeroRotator);
        Host->ServerStation(3,1);
        ensureAlways(Contract==6);
        for (int I=0;I<Count;++I)
        {
            Crew[I]->GetPawn()->TeleportTo({16,-210,92},FRotator::ZeroRotator);
            Crew[I]->ServerStation(4,0);
            Crew[I]->GetPawn()->TeleportTo({-620.,-225.+150*I,92},FRotator::ZeroRotator);
        }
        Op->TeleportTo({16,-210,92},FRotator::ZeroRotator);
        Host->ServerStation(4,1);
        return;
    }
    if (!IsNightShift()) return;
    if (Failures)
    {
        // Exercise real authority settlement with a disposable crew. Force
        // only the objective and clock to avoid repeating the route driver.
        if (Now<1 || !RaidId.IsValid()) return;
        for (int I=0;I<Count;++I)
        {
            auto* Member=Crew[I];
            auto* Pawn=CastChecked<ACoopOperator>(Member->GetPawn());
            ensureAlways(Member->Kit==(Trip?1:3));
            ensureAlways(Pawn->TeleportTo(Dock04::Spawn(I)+Dock04::NightOffset+FVector(820,0,0),FRotator::ZeroRotator));
            ensureAlways(!AtVan(*Pawn));
            if (!Trip)
            {
                Pawn->Life=1;
                Pawn->ApplyLife();
            }
        }
        if (Trip)
        {
            Progress|=Delivered;
            bLeaving=true;
            Deadline=Now-.01;
        }
        TickEscape();
        ensureAlways(Outcome==(Trip?3:2));
        for (auto* Member:Crew)
        {
            Member->SettleRaid(*this);
            ensureAlways(!Member->Payout && !Member->Balance && !Member->bBankError);
        }
        UE_LOG(LogTemp,Display,TEXT("Night failure verified outcome=%d crew=%d"),Outcome,Count);
        ++Trip;
        Step=0;
        GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"))+
            (Count==4?TEXT("?listen"):TEXT("")),true);
        return;
    }
    if (Stairs)
    {
        // Isolate one defender. The operator stays in the alley until the
        // defender reaches a window, then exposes a real firing target.
        if (Now<1.3) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("NightPressure")))
        {
            if (ReviewIndex<0)
            {
                const FVector Home=Op->GetActorLocation();
                ensureAlways(Op->TeleportTo({-1160,-1580,96},FRotator::ZeroRotator));
                Host->ServerUse();
                ensureAlways(bSecurityOff && !SecurityLevel);
                ensureAlways(Op->TeleportTo({1810,50,96},FRotator::ZeroRotator));
                Host->ServerDrill();
                ensureAlways(SecurityLevel==2 && DrillEnds[0]>Now+21);
                ensureAlways(Op->TeleportTo(Home,FRotator::ZeroRotator));
                ReviewIndex=0;
            }
            else if (!ReviewIndex && OpenSafes)
            {
                ensureAlways(SecurityLevel==3 && ClosedRoutes==3 && bBackupSent && bServiceOpen && DrillPushes[0]==2);
                UE_LOG(LogTemp,Display,TEXT("NS02 pressure verified cameras cut, drill, lockdown, two responders and dispatch"));
                ReviewIndex=1;
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("NightAwareness")))
        {
            if (ReviewIndex==5) return;
            if (Now<Until && ReviewIndex!=1) return;
            ADockGuard* Team[5]={};
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            {
                if (It->Post<5) Team[It->Post]=*It;
                if (ReviewIndex<0)
                {
                    It->SetActorTickEnabled(false);
                    It->SetActorEnableCollision(false);
                }
            }
            if (!ensureAlways(Team[0] && Team[1] && Team[2] && Team[4])) return;
            auto& Victim=*Team[0];
            auto& Scout=*Team[1];
            const FVector Door(-975,-1330,140);
            static FVector PreviousScout;
            static double LastSample=0,PeakSpeed=0,DistanceMoved=0;
            static int Captures=0;
            if (ReviewIndex==1 && Now>LastSample)
            {
                const FVector Current=Scout.GetActorLocation();
                const double Moved=FVector::Dist2D(Current,PreviousScout);
                if (Moved>0)
                {
                    PeakSpeed=FMath::Max(PeakSpeed,Moved/(Now-LastSample));
                    DistanceMoved+=Moved;
                    const FVector FootL=Scout.Body->GetSocketLocation(TEXT("foot_l"));
                    const FVector FootR=Scout.Body->GetSocketLocation(TEXT("foot_r"));
                    UE_LOG(LogTemp,Display,TEXT("NS01 stride dt=%.4f pos=%s pace=%.1f feet=%s %s"),Now-LastSample,
                        *Current.ToCompactString(),Scout.Pace.Size2D(),*FootL.ToCompactString(),*FootR.ToCompactString());
                    if (Captures<3 && DistanceMoved>45+Captures*96)
                    {
                        ++Captures;
                        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("NS01_Stride%d.png"),Captures),true,false);
                    }
                }
                PreviousScout=Current;
                LastSample=Now;
                if (Now<Until) return;
                UE_LOG(LogTemp,Display,TEXT("NS01 stride verified peak=%.1f travel=%.1f"),PeakSpeed,DistanceMoved);
                ensureAlways(Scout.NightCycles.Num()==16 && PeakSpeed>270 && DistanceMoved>120);
            }
            if (ReviewIndex<0)
            {
                Victim.SetActorLocationAndRotation({-1380,-970,2},FRotator::ZeroRotator);
                Victim.SetActorEnableCollision(true);
                Scout.SetActorLocationAndRotation({-530,-940,2},FRotator(0,180,0));
                Team[2]->SetActorLocationAndRotation({-180,-1130,2},FRotator(0,180,0));
                ensureAlways(Op->TeleportTo({-1770,-970,96},FRotator::ZeroRotator));
                Until=Now+.6;
            }
            else if (ReviewIndex==0)
            {
                auto* Move=Op->GetCharacterMovement();
                Move->Velocity={285,0,0};
                Scout.Sense();
                ensureAlways(!Scout.Alerted());
                Move->Velocity={430,0,0};
                Scout.Sense();
                Move->Velocity=FVector::ZeroVector;
                ensureAlways(Scout.Vigilance>7 && !Scout.bSaw && FVector::Dist2D(Scout.Focus,Door)<5);
                Scout.Transition(EDockAlert::Patrol);
                Scout.Memory=0;
                const FVector Head=Victim.Body->GetSocketLocation(TEXT("head"));
                Host->SetControlRotation((Head-Op->EyePosition()).Rotation());
                Op->ServerTrigger(true);
                Op->ServerTrigger(false);
                ensureAlways(Victim.bDown);
                // Take cover behind the solid end of the divider. A defender
                // checking the doorway can see the original firing position.
                ensureAlways(Op->TeleportTo({-1130,-875,96},FRotator::ZeroRotator));
                for (auto* G:{Team[1],Team[2]})
                {
                    ensureAlways(G->Vigilance>23 && FVector::Dist2D(G->Focus,Door)<5);
                    G->SetActorEnableCollision(true);
                    G->SetActorTickEnabled(true);
                }
                PreviousScout=Scout.GetActorLocation();
                LastSample=Now;
                auto* Observer=GetWorld()->SpawnActor<ACameraActor>(FVector(-170,-1550,135),FRotator(-5,137,0));
                // The operator normally restores its own view every tick.
                Op->SetActorTickEnabled(false);
                Host->SetViewTarget(Observer);
                Until=Now+1.45;
            }
            else if (ReviewIndex<=2)
            {
                for (auto* G:{Team[1],Team[2]})
                {
                    const double Facing=(-G->GetActorForwardVector()).Dot((Door-G->GetActorLocation()).GetSafeNormal2D());
                    UE_LOG(LogTemp,Display,TEXT("NS01 attention phase=%d post=%d facing=%.2f raised=%d shots=%d location=%s"),
                        ReviewIndex,G->Post,Facing,G->bAiming,G->Reports,*G->GetActorLocation().ToCompactString());
                    ensureAlways(Facing>.75 && G->bAiming && !G->Threat.IsValid() && !G->Reports);
                }
                if (ReviewIndex==1) Until=Now+7;
                else
                {
                    Host->SetViewTarget(Op);
                    Op->SetActorTickEnabled(true);
                    Team[2]->InspectFallen();
                    ensureAlways(!Team[2]->KnownBodies.Contains(&Victim));
                    ensureAlways(Op->TeleportTo({-1160,-1330,96},FRotator::ZeroRotator));
                    Host->SetControlRotation(FRotator(-7,5,0));
                    Until=Now+.12;
                }
            }
            else if (ReviewIndex==3)
            {
                FScreenshotRequest::RequestScreenshot(TEXT("NS01_Attention.png"),true,false);
                // Offscreen screenshot readback can stall for several scans.
                // Wait for actual contact and return fire, with a deadline.
                Until=Now+.45;
                SegmentStart=Now;
            }
            else
            {
                if (!Scout.Reports && !Team[2]->Reports && Now-SegmentStart<3.) return;
                ensureAlways(Scout.Reports+Team[2]->Reports>0);
                UE_LOG(LogTemp,Display,TEXT("NS01 attention after exposure shots=%d"),Scout.Reports+Team[2]->Reports);
                auto& Witness=*Team[4];
                Witness.SetActorLocationAndRotation({-1910,-1100,2},FRotator(0,180,0));
                Witness.Transition(EDockAlert::Patrol);
                Witness.Vigilance=0;
                Witness.BodyScan=0;
                Witness.Sense();
                ensureAlways(Witness.KnownBodies.Contains(&Victim) && Witness.Vigilance>23 && !Witness.bSaw);
                Witness.Vigilance=0;
                Witness.InspectFallen();
                ensureAlways(Witness.Vigilance==0);
                UE_LOG(LogTemp,Display,TEXT("NS01 awareness verified walk sprint casualty doorway delayed-entry"));
            }
            ++ReviewIndex;
            return;
        }
        if (ReviewIndex>=8)
        {
            const int Roster=7+2*(Count-1);
            int Live=0,Entered=0;
            for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
            {
                ++Live;
                if (G->Post>=13 && G->GetActorLocation().Y<1710) ++Entered;
            }
            if (ReviewIndex==8)
            {
                ensureAlways(Live==Roster && !bServiceOpen && ServiceDoor->IsCollisionEnabled());
                DrillEnds[0]=Now+10;
                SendDrillGuard(0);
                ensureAlways(DrillPushes[0]==1);
                DrillEnds[0]=0;
                SecurityLevel=3;
                ensureAlways(Op->TeleportTo({-370,1490,96},FRotator::ZeroRotator));
                CallNightBackup();
                ensureAlways(bBackupSent && !bServiceOpen);
                ensureAlways(Op->TeleportTo(Dock04::VanRear+Dock04::NightOffset+FVector(300,0,96),FRotator::ZeroRotator));
                CallNightBackup();
                ensureAlways(!bServiceOpen);
                ++ReviewIndex;
            }
            else if (ReviewIndex==9)
            {
                ensureAlways(Live==Roster);
                // Separate clean dispatch scenario. No production reset.
                bBackupSent=false;
                CallNightBackup();
                ensureAlways(bServiceOpen && !ServiceDoor->IsCollisionEnabled());
                CallNightBackup();
                ReviewTime=Now;
                ++ReviewIndex;
            }
            else if (ReviewIndex==10)
            {
                ensureAlways(Live==Roster+2);
                if (Entered==2)
                {
                    UE_LOG(LogTemp,Display,TEXT("NS01 dispatch verified fixed=%d entered=%d"),Roster,Entered);
                    UE_LOG(LogTemp,Display,TEXT("NS01 stairs verified players=%d"),Count);
                    ++ReviewIndex;
                }
                else if (Now-ReviewTime>28)
                {
                    for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
                        if (It->Post>=13) UE_LOG(LogTemp,Error,TEXT("NS01 responder %d stuck at %s"),It->Post,*It->GetActorLocation().ToString());
                }
            }
            return;
        }
        ADockGuard* Posts[13]={};
        int Total=0;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
        {
            if (!ensureAlways(It->Post<13 && !Posts[It->Post])) return;
            Posts[It->Post]=*It;
            ++Total;
        }
        if (!ensureAlways(Total==7+2*(Count-1) && Posts[2] && Posts[3])) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("NightRoster")))
        {
            if (Now>6 && ReviewIndex<0)
            {
                UE_LOG(LogTemp,Display,TEXT("NS01 roster verified players=%d guards=%d"),Count,Total);
                ReviewIndex=1;
            }
            return;
        }
        if (ReviewIndex<0)
        {
            UE_LOG(LogTemp,Display,TEXT("NS01 crew verified operators=%d guards=%d"),Count,Total);
            for (auto* G:Posts) if (G)
            {
                G->SetActorTickEnabled(false);
                G->SetActorEnableCollision(false);
            }
            // Test independent cues on a quiet post. All actors are frozen
            // here so no outside sound or vision can promote suspicion.
            auto& Probe=*Posts[0];
            Probe.SetActorLocationAndRotation({-1600,80,2},FRotator(0,180,0));
            const FVector Eye=Probe.GetActorLocation()+FVector(0,0,154);
            const FVector Front=Eye+FVector(275,0,0);
            const FVector Far=Eye+FVector(0,1200,0);
            Probe.React(FDockStimulus::Shot(Far,0,true));
            ensureAlways(!Probe.Alerted());
            Probe.React(FDockStimulus::Shot(Far,0,false));
            ensureAlways(Probe.Alert==EDockAlert::Investigate && !Probe.bSaw);
            Probe.Transition(EDockAlert::Patrol);
            Probe.React({EDockCue::Footstep,Front,450,100});
            ensureAlways(Probe.Alert==EDockAlert::Suspicious && !Probe.Threat.IsValid());
            Probe.React({EDockCue::Impact,Front,650,150});
            ensureAlways(Probe.Alert==EDockAlert::Investigate && !Probe.bSaw);
            Probe.React({EDockCue::Flash,Eye+FVector(0,-920,0),1600,0,3});
            ensureAlways(Probe.Blind==0);
            Probe.React({EDockCue::Flash,Eye-FVector(275,0,0),900,0,3});
            const float Rear=Probe.Blind;
            Probe.React({EDockCue::Flash,Front,900,0,3});
            ensureAlways(Rear>0 && Probe.Blind>Rear && !Probe.Recognize(Op,Front,false));
            Probe.Blind=Probe.Deaf=0;
            ensureAlways(Probe.Clear(Eye,Front));
            EmitStimulus({EDockCue::Smoke,Eye+FVector(140,0,0),75,0,2});
            ensureAlways(!Probe.Clear(Eye,Front) && !Obscured(Eye,Eye+FVector(0,500,0)));
            ensureAlways(!Smoke.IsEmpty() && !Smoke.Last().Blocks(Eye,Front,Now+3));
            Smoke.Reset();
            ensureAlways(!Probe.Recognize(Op,Front,false));
            Probe.bSaw=true;
            Probe.Threat=Op;
            for (int I=0;I<18;++I) Probe.Recognize(Op,Front,false);
            ensureAlways(Probe.SeenTime>=2.f);
            Probe.bSaw=false;
            Probe.Threat.Reset();
            Probe.Recognize(nullptr,Front,false);
            ensureAlways(Probe.SeenTime==0);
            UE_LOG(LogTemp,Display,TEXT("NS01 cues verified sound impact flash smoke recognition"));
            ReviewIndex=0;
        }
        const bool East=ReviewIndex>=4;
        const int StairPhase=ReviewIndex%4;
        auto& G=*Posts[East?3:2];
        const FVector Home(East?-156.:-887.,-390,2);
        const FVector PlayerSpot(East?60.:-1450.,East?955.:701.,96);
        const FVector At=G.GetActorLocation();
        if (StairPhase==0)
        {
            G.SetActorLocation(Home);
            G.SetActorEnableCollision(true);
            G.SetActorTickEnabled(true);
            G.A=G.B=G.Goal=Home;
            G.Route.Reset();
            G.NextClimb=G.Hold=0;
            G.bSaw=false;
            G.LastVisual=G.ContactAge=100;
            Posts[East?2:3]->ReportContact(PlayerSpot+FVector(0,0,22));
            ensureAlways(G.ContactAge==0 && !G.bSaw);
            ReviewTime=Now;
            ++ReviewIndex;
        }
        else if (Now-ReviewTime>70)
        {
            UE_LOG(LogTemp,Error,TEXT("NS01 stair timeout phase=%d at %s goal=%s alert=%d shots=%d"),ReviewIndex,
                *At.ToString(),*G.Goal.ToString(),int(G.Alert),G.Reports);
            ReviewIndex=8;
        }
        else if (StairPhase==1 && At.Z>130)
        {
            ensureAlways(G.Travel==EDockMove::Overwatch && At.Z<165 && (At.X<-1100)==!East);
            UE_LOG(LogTemp,Display,TEXT("NS01 ascending east=%d z=%.1f"),East,At.Z);
            ++ReviewIndex;
        }
        else if (StairPhase==2)
        {
            if (At.Z>377 && At.Y<-635 && At.X>-1000 && At.X<600 && AtVan(*Op))
            {
                ensureAlways(Op->TeleportTo(PlayerSpot,FRotator::ZeroRotator));
                Until=Now;
                Host->SetControlRotation((At+FVector(0,0,50)-PlayerSpot).Rotation());
            }
            if (At.Z>377 && G.Reports>0)
            {
                UE_LOG(LogTemp,Display,TEXT("NS01 upper fire east=%d at %s"),East,*At.ToString());
                if (Count==1) FScreenshotRequest::RequestScreenshot(East?TEXT("NS01_EastFire.png"):TEXT("NS01_WestFire.png"),true,false);
                ensureAlways(Now-Until>.45);
                Until=Now+.25;
                ++ReviewIndex;
            }
        }
        else if (StairPhase==3 && Now>=Until && !AtVan(*Op))
        {
            ensureAlways(Op->TeleportTo(Dock04::VanRear+Dock04::NightOffset+FVector(300,0,96),FRotator::ZeroRotator));
        }
        else if (StairPhase==3 && At.Z<3 && FVector::Dist2D(At,Home)<12)
        {
            G.SetActorTickEnabled(false);
            G.SetActorEnableCollision(false);
            ++ReviewIndex;
            UE_LOG(LogTemp,Display,TEXT("NS01 descended east=%d at %s"),East,*At.ToString());
        }
        return;
    }
    const int PatrolScale=Count==1 && FParse::Param(FCommandLine::Get(),TEXT("NightFullRoster"))?4:Count;
    static FString Pending;
    static double CaptureAt=0;
    if (!Pending.IsEmpty() && Now>=CaptureAt)
    {
        FScreenshotRequest::RequestScreenshot(Pending,true,false);
        Pending.Reset();
    }
    auto Shot=[&](const TCHAR* Name,float Yaw,float ViewPitch=0)
    {
        Host->SetControlRotation({ViewPitch,Yaw,0});
        if (Count==1)
        {
            Pending=FString::Printf(TEXT("NS01_%d_%s.png"),Trip,Name);
            CaptureAt=Now+.12;
        }
    };
    if (Step==1)
    {
        if (Now<1.0) return;
        for (int I=0;I<4;++I)
            ensureAlways(GetWorld()->LineTraceTestByChannel(Dock04::Spawn(I)+Dock04::NightOffset+FVector(0,0,60),NightShift::Payroll,ECC_Visibility));
        ensureAlways(!Shipment->IsVisible() && !ClosedRoutes);
        // First run isolates physical lockdown and settlement. Second run
        // leaves the full roster active to verify the actual stealth route.
        if (Trip) NightShift::Deploy(*GetWorld(),PatrolScale);
        for (double Y:{-1150.,100.})
            ensureAlways(GetWorld()->LineTraceTestByChannel({-5810,-2900,155},{-2200,Y,155},ECC_Visibility));
        Shot(TEXT("Van"),0);
        Step=2;
        Way=0;
        Until=Now+.45;
        SegmentStart=Now;
        return;
    }
    if (Now<Until) return;
    if (Step==2 || Step==8 || Step==6)
    {
        const FVector2D Alley[]={{-5580,-2900},{-5580,-1130},{-4660,-1130},{-4660,-1780},{-3610,-1780},{-3400,-1580},{-3610,-1000}};
        const FVector2D Loading[]={{-2890,-1000},{-2890,100},{-2450,100},{-1350,100},{-1350,-125},{-790,-125},
            {-790,-390},{-2020,-390},{-2020,-1400},{-765,-1460},{-765,-930},{-70,-930},{-70,-1390},
            {940,-1390},{940,-390},{-160,-390},{-160,472},{790,472},{790,100},{940,100},{940,1340},{1635,1340},{1635,640},{1440,615},{1440,130},{1635,100},{1810,50}};
        const FVector2D Staff[]={{-2880,-1000},{-2880,-1150},{-1640,-1150},{-1640,-1330},{-1160,-1580},
            {-1180,-1330},{-300,-1330},{-300,-950},{700,-950},{700,-1220},{1560,-1220},{1560,50},{1810,50}};
        const FVector2D Exit[]={{1560,50},{1560,-1220},{700,-1220},{700,-950},{-300,-950},{-300,-1330},
            {-1640,-1330},{-1640,-1150},{-2880,-1150},{-2880,-1010},{-3610,-1010},{-3610,-1780},{-4660,-1780},
            {-4660,-1130},{-5580,-1130},{-5580,-2900},{-6895,-2900}};
        const auto Path=Step==6?TConstArrayView<FVector2D>(Exit):Step==2?TConstArrayView<FVector2D>(Alley):
            Trip?TConstArrayView<FVector2D>(Staff):TConstArrayView<FVector2D>(Loading);
        const FVector Offset=FVector(Path[Way],0)-Op->GetActorLocation();
        if (Offset.Size2D()>34)
        {
            if (Now-SegmentStart>12)
            {
                UE_LOG(LogTemp,Error,TEXT("NS01 blocked trip=%d step=%d way=%d at %s"),Trip,Step,Way,*Op->GetActorLocation().ToString());
                Step=90;
                return;
            }
            Host->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
            Op->AddMovementInput(Offset.GetSafeNormal2D(),FMath::Min(1.,Offset.Size2D()/85.));
            return;
        }
        SegmentStart=Now;
        Until=Now+.32;
        if (Step==2)
        {
            if (Way==0) Shot(TEXT("Boiler"),90);
            if (Way==1) Shot(TEXT("Bend"),0);
            if (Way==4) Shot(TEXT("Court"),90);
            if (Way==5)
            {
                Shot(TEXT("Intercom"),0);
                if (Trip)
                {
                    Host->ServerUse();
                    const float Original=DeliveryUntil;
                    Host->ServerUse();
                    ensureAlways(Original>Now && Original==DeliveryUntil);
                    Op->Crouch();
                    SegmentStart=Until=Now+15;
                }
                else Until=Now+.6;
            }
            if (++Way==Path.Num()) { Way=0; Step=8; }
            return;
        }
        if (Step==8)
        {
            if (Way==0) Shot(TEXT("StaffDoor"),-8);
            if (!Trip && Way==1) Shot(TEXT("LoadingApproach"),0);
            if (!Trip && Way==2) Shot(TEXT("Loading"),0);
            if (!Trip && Way==3)
            {
                ensureAlways(SecurityLevel==2);
                const FVector Back=Op->GetActorLocation();
                ensureAlways(Op->TeleportTo({-1160,-1580,96},FRotator::ZeroRotator));
                Host->ServerUse();
                ensureAlways(SecurityLevel==2 && !bSecurityOff);
                ensureAlways(Op->TeleportTo(Back,FRotator::ZeroRotator));
            }
            if (!Trip && Way==6) Shot(TEXT("Stairs"),180,15);
            if (!Trip && Way==7) Shot(TEXT("Landing"),-90);
            if (!Trip && Way==8) Shot(TEXT("West"),0);
            if (!Trip && Way==9)
            {
                ensureAlways(Op->GetActorLocation().Z>450);
                ensureAlways(InReach(*Op,{EJob::Cash,NightShift::Boxes[4],{}}));
                Shot(TEXT("Records"),90);
            }
            if (!Trip && Way==10) Shot(TEXT("Control"),0);
            if (!Trip && Way==13) Shot(TEXT("Dispatch"),60);
            if (!Trip && Way==14) Shot(TEXT("Down"),180,-24);
            if (!Trip && Way==16)
            {
                ensureAlways(Op->GetActorLocation().Z<120);
                Shot(TEXT("Floor"),-22);
            }
            if (!Trip && Way==18) Shot(TEXT("Counting"),0);
            if (Trip && Way==2) Shot(TEXT("Security"),-28);
            if (Trip && Way==4)
            {
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                    if (G->Post==0 || G->Post==1 || G->Post==6 || G->Post==12)
                        UE_LOG(LogTemp,Display,TEXT("NS02 paged post=%d at=%s"),G->Post,*G->GetActorLocation().ToCompactString());
                ensureAlways(!SecurityLevel && !bSecurityOff && Op->bIsCrouched);
                Host->ServerUse();
                ensureAlways(bSecurityOff && !LoadingBeams[0]->IsVisible());
            }
            if (Trip && Way==7) Shot(TEXT("Staff"),0);
        }
        else if (Way==0) Shot(TEXT("StaffExit"),-90);
        else if (Way==1) Shot(TEXT("Office"),180);
        else if (Trip && Way==8) Op->UnCrouch();
        if (++Way<Path.Num()) return;
        Way=0;
        UE_LOG(LogTemp,Display,TEXT("NS01 walked trip=%d step=%d time=%.2f"),Trip,Step,Now);
        if (Step==6)
        {
            ensureAlways(AtVan(*Op));
            if (Trip)
            {
                int Guards=0;
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                {
                    ++Guards;
                    ensureAlways(!G->Reports && !G->bDown);
                }
                ensureAlways(Guards==7+2*(PatrolScale-1) && !SecurityLevel && !ClosedRoutes);
                UE_LOG(LogTemp,Display,TEXT("NS02 quiet verified patrols=%d shots=0"),Guards);
            }
            else UE_LOG(LogTemp,Display,TEXT("NS02 loud verified lockdown drill"));
            Host->ServerUse();
            ensureAlways(CargoValue()==18000 && !Carrier);
            Host->ServerDepart();
            ensureAlways(bLeaving);
            Step=7;
            Until=Now+1;
            return;
        }
        ensureAlways(Safes::Nearby(*this,*Op)==NightShift::SafeBox && !OpenSafes);
        Host->ServerPack(uint8(EJob::Cash),false);
        ensureAlways(!Carrier);
        Shot(TEXT("Safe"),0,-17);
        Step=3;
        Until=Now+.6;
        return;
    }
    if (Step==3)
    {
        if (Trip)
        {
            ensureAlways(!SecurityLevel && bSecurityOff && (Host->Kit&HQ::PickKit));
            Host->ServerUse();
            ensureAlways(Host->DialBox==NightShift::SafeBox);
        }
        else
        {
            Host->ServerDrill();
            ensureAlways(SecurityLevel==3 && Safes::Running(*this,NightShift::SafeBox));
        }
        Shot(TEXT("Before"),180);
        Until=Now+(Trip?1.2:1.);
        Step=4;
        return;
    }
    if (Step==4)
    {
        if (Trip) Host->ServerUse();
        if (!OpenSafes)
        {
            if (ClosedRoutes==3 && ReviewIndex!=88) { Shot(TEXT("After"),180); ReviewIndex=88; }
            return;
        }
        ensureAlways(Shipment->IsVisible() && ClosedRoutes==(Trip?0:3));
        ensureAlways(Trip?(!SecurityLevel && bSecurityOff && !(Host->Kit&HQ::PickKit)):SecurityLevel==3);
        for (const FVector& Door : {FVector(-2200,100,160),FVector(1100,100,160),FVector(-2200,-1150,160)})
        {
            const FVector Span(85,0,0);
            ensureAlways(GetWorld()->LineTraceTestByChannel(Door-Span,Door+Span,ECC_Visibility)==(!Trip && Door.Y>0));
        }
        if (!Trip) Host->ServerUse();
        ensureAlways(Host->bPacking && FPackView(*this,*Op).Nearby.Contains(EJob::Cash));
        Shot(TEXT("Pack"),0,-15);
        Step=5;
        Until=Now+.7;
        return;
    }
    if (Step==5)
    {
        Host->ServerPack(uint8(EJob::Cash),false);
        Host->SetPacking(false);
        ensureAlways(Carrier==Op && !Shipment->IsVisible() && !(Host->Kit&HQ::PickKit));
        Step=6;
        SegmentStart=Now;
        return;
    }
    if (Step==7)
    {
        Deadline=Now-.01;
        TickEscape();
        ensureAlways(Outcome==1);
        for (auto* Member:Crew)
        {
            const int64 Old=Member->Balance;
            Member->SettleRaid(*this);
            ensureAlways(Member->Payout==18000/Count && Member->Balance==Old && !Member->bBankError);
        }
        UE_LOG(LogTemp,Display,TEXT("NS01 paid trip=%d crew=%d total=%d"),Trip,Count,CargoValue());
        ++Trip;
        Step=0;
        GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"))+
            (Count==4?TEXT("?listen"):TEXT("")),true);
    }
#endif
}
