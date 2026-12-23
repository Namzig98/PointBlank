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
        if (It->GetActorLocation().Z>370 && FVector::Dist2D(It->GetActorLocation(),It->A)>75) ++UpperPatrols;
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
        for (double X:{-3450.,-3800.,-4200.})
            ensureAlways(World.LineTraceTestByChannel({X,2270,40},{X,1400,40},ECC_Visibility));
        Point=0;
    }
    APawn* Pawn=PC->GetPawn();
    if (Shots)
    {
        UE_LOG(LogTemp,Display,TEXT("NS01 contact fire at %s"),*Pawn->GetActorLocation().ToString());
        SliceFrame(TEXT("NS01_Contact.png"),true,false);
        Point=99;
        return;
    }
    const FVector Path[]={{-3720,2340,0},{-4350,2350,0},{-4800,2280,0},{-4840,2030,0},{-4830,1770,0},{-4760,1660,0},{-4840,1510,0},{-4860,1160,0},{-4570,435,0},{-4200,180,0},{-3810,-160,0},{-3000,-200,0},{-2540,-200,0},{-2030,-200,0}};
    if (Point>=int(UE_ARRAY_COUNT(Path))) return;
    const FVector To=Path[Point]-Pawn->GetActorLocation();
    PC->SetControlRotation(To.GetSafeNormal2D().Rotation());
    if (To.Size2D()<34) ++Point;
    else Pawn->AddMovementInput(To.GetSafeNormal2D(),FMath::Min(1.,To.Size2D()/85.));
}

// Disposable garage profiles. Drive the host with real character movement.
// Guests normally wait at the van. -StaffCrew adds a client-controlled
// approach, rear guard and return during the quiet replay.
void ADock04State::CheckNightShift()
{
#if !UE_BUILD_SHIPPING
    auto* Host=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    if (!Host || !Host->GetPawn() || !GetWorld()->NextURL.IsEmpty()) return;
    const bool Stairs=FParse::Param(FCommandLine::Get(),TEXT("NightStairs"));
    const bool CrewVitals=FParse::Param(FCommandLine::Get(),TEXT("NightCrewVitals"));
    int Count=CrewVitals?2:GetNetMode()==NM_Standalone?1:4;
    if (Stairs) FParse::Value(FCommandLine::Get(),TEXT("NightCrew="),Count);
    if (Count<1 || Count>4) return;
#include "DockMarkCheck.inl"
#include "DockCrewVitalsCheck.inl"
#include "DockSplitOrderCheck.inl"
    if (!HasAuthority())
    {
        if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightBoltCheck")))
        {
            // Only the guest the host moved to the lane can throw. Start aiming
            // at an adjacent wall and flick on the press to catch stale aim RPCs.
            auto* Local=CastChecked<ACoopOperator>(Host->GetPawn());
            if (!Host->CanPlay() || FVector::Dist2D(Local->GetActorLocation(),FVector(-1625,90,92))>65.) return;
            const double Time=GetServerWorldTimeSeconds();
            const FRotator Aim=(FVector(-800,190,170)-Local->EyePosition()).Rotation();
            if (ReviewIndex==INDEX_NONE)
            {
                Host->SetControlRotation(Aim+FRotator(0,32,0));
                ReviewTime=float(Time);
                ReviewIndex=0;
            }
            if (!ReviewIndex && Time-ReviewTime>1.45)
            {
                Host->SetControlRotation(Aim);
                Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                    EKeys::Q,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                ReviewIndex=1;
                ReviewTime=float(Time);
            }
            if (ReviewIndex==1 && Time-ReviewTime>.08)
            {
                Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                    EKeys::Q,IE_Released,0.f,false,FPlatformTime::Cycles64()));
                ReviewIndex=2;
            }
            if (ReviewIndex==2 && Host->bBoltSpent)
            {
                Host->ServerTossBolt(Local->SightDirection()); // Remote duplicate.
                if (Bolts && !Bolts->Moving.IsEmpty())
                {
                    SliceFrame(TEXT("VS01_GuestBolt.png"),true,false);
                    UE_LOG(LogTemp,Display,TEXT("VS01 guest bolt in flight"));
                }
                UE_LOG(LogTemp,Display,TEXT("VS01 guest bolt spent"));
                ReviewIndex=3;
            }
            if (ReviewIndex==3 && Host->GuardLineUntil>GetWorld()->GetTimeSeconds() &&
                (Host->GuardLine==TEXT("What was that?") || Host->GuardLine==TEXT("Hold on. I heard something.")))
            {
                SliceFrame(TEXT("VS01_GuestBoltReply.png"),true,false);
                UE_LOG(LogTemp,Display,TEXT("VS01 guest bolt reply"));
                ReviewIndex=4;
            }
            return;
        }
        if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightDrillCheck")))
        {
            // The guest at the safe sees their teammate working, holds F, and
            // automatically takes over only once the host has let go.
            auto* Local=CastChecked<ACoopOperator>(Host->GetPawn());
            const FVector Motor=BoxLocation(*this,NightShift::SafeBox)+FVector(0,0,19);
            if (!Host->CanPlay() || FVector::Dist2D(Local->GetActorLocation(),Motor)>240.) return;
            Host->SetControlRotation((Motor-Local->EyePosition()).Rotation());
            if (ReviewIndex==INDEX_NONE && Driller && Driller!=Local && BraceSince>0 &&
                GetServerWorldTimeSeconds()-BraceSince>1.)
            {
                SliceFrame(TEXT("VS01_WatchingDrill.png"),true,false);
                Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                    EKeys::F,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                ReviewIndex=0;
            }
            if (ReviewIndex==0 && Driller==Local && Host->NextBraceInput>0 && BraceSince>0 &&
                GetServerWorldTimeSeconds()-BraceSince>1.)
            {
                ensureAlways(Safes::WorkLeft(*this,0,GetServerWorldTimeSeconds())>0.);
                SliceFrame(TEXT("VS01_TakingOver.png"),true,false);
                UE_LOG(LogTemp,Display,TEXT("VS01 guest bracing after host release"));
                ReviewIndex=1;
            }
            if (ReviewIndex==1 && OpenSafes && !Driller)
            {
                Host->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                    EKeys::F,IE_Released,0.f,false,FPlatformTime::Cycles64()));
                UE_LOG(LogTemp,Display,TEXT("VS01 guest drill opened"));
                ReviewIndex=2;
            }
            return;
        }
        if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightDeparture")))
        {
            // No delivery diversion is staged here. Check the ending each
            // passenger receives, after both replicated actors have caught up.
            if (!Outcome || !Host->ExitResult || ReviewIndex==84) return;
            const int Round=Host->SettledRuns-1;
            if (Round<0 || Round>=5) return;
            constexpr int Money[]={4500,9000,14100,14100,14100};
            constexpr int Award[]={4500,4500,5100,0,0};
            if (Host->Balance!=Money[Round] || Host->Payout!=Award[Round] ||
                Host->ExitResult!=(Round<3?1:4) || Host->StyleBonus!=(Round==2?600:0) ||
                Outcome!=(Round<3?1:Round==3?2:3) || CrewPaid!=Count*Award[Round] ||
                (AlarmSeconds>=0)!=(Round<2) || ClosedRoutes || DeliveryUntil>0) return;
            if (Round!=3 && (!bSecurityOff || LoadingBeams.IsEmpty() || LoadingBeams[0]->IsVisible())) return;
            UE_LOG(LogTemp,Display,TEXT("VS02 guest departure round=%d payout=%d cash=%lld"),Round,Host->Payout,Host->Balance);
            ReviewIndex=84;
            return;
        }
        if (IsNightShift()) MoveStaffCrew(*this,*Host,*CastChecked<ACoopOperator>(Host->GetPawn()));
        if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightFailures")))
        {
            static bool SawDown=false, SawRescue=false, SawTreatment=false, SawRecovery=false;
            const auto* Patient=CastChecked<ACoopOperator>(Host->GetPawn());
            if (Patient->Life==1 && Host->Health==0 && Patient->RescueEnd>0) SawDown=true;
            if (SawDown && !SawRescue && Patient->Life==0 && Host->Health==48)
            {
                SawRescue=true;
                UE_LOG(LogTemp,Display,TEXT("NS10 guest received rescue"));
                Host->ServerHeal();
            }
            if (SawRescue && Host->HealEnd>0 && (Host->Kit&32)) SawTreatment=true;
            if (SawTreatment && !SawRecovery && !Host->HealEnd && !(Host->Kit&32) && Host->Health==98)
            {
                SawRecovery=true;
                UE_LOG(LogTemp,Display,TEXT("NS10 guest verified treatment"));
            }
        }
        if (IsNightShift() && Outcome==1 && Host->ExitResult==1 && CrewPaid>0)
        {
            static int ReportedRuns=0;
            const bool Quiet=AlarmSeconds<0;
            const bool Freight=!Quiet && FParse::Param(FCommandLine::Get(),TEXT("NightCut"));
            const int ExpectedBonus=Quiet || Freight?600:0;
            const int Expected=4500+(Freight?4200/Count:0)+ExpectedBonus;
            if (Host->SettledRuns>ReportedRuns && Host->StyleBonus==ExpectedBonus &&
                Host->Payout==Expected && CrewPaid==Count*Expected && Host->LastRaidNet==Expected)
            {
                ReportedRuns=Host->SettledRuns;
                UE_LOG(LogTemp,Display,TEXT("NS08 guest verified run=%d cut=%d crew=%d"),ReportedRuns,Expected,CrewPaid);
            }
        }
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
        if (IsNightShift() && FParse::Param(FCommandLine::Get(),TEXT("NightYard")))
        {
            if (ReviewIndex!=74)
            {
                int Arrivals=0,Shots=0;
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                    if (G->YardPost() && FDockNavigation::InCourt(G->GetActorLocation()))
                    {
                        ++Arrivals;
                        Shots+=G->Reports;
                    }
                if (Arrivals==2 && Shots>0)
                {
                    UE_LOG(LogTemp,Display,TEXT("NS12 guest yard verified"));
                    ReviewIndex=74;
                }
            }
            return;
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
        if (IsNightShift() && SecurityLevel==2 && bSecurityOff && OpenSafes && !ClosedRoutes && ReviewIndex!=72)
        {
            ensureAlways(!EscalateAt && !RouteShutters[0]->IsCollisionEnabled() && !RouteShutters[1]->IsCollisionEnabled());
            UE_LOG(LogTemp,Display,TEXT("NS12 guest alert without lockdown verified"));
            ReviewIndex=72;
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
        if (!Member->CanPlay() || !Member->GetPawn() || !Member->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
    auto* Op=CastChecked<ACoopOperator>(Host->GetPawn());
    const bool CheckCut=FParse::Param(FCommandLine::Get(),TEXT("NightCut"));
    const bool Session=FParse::Param(FCommandLine::Get(),TEXT("SliceSession"));
    const int Bonus=CheckCut?4200:0;
    const int LoudCut=4500+Bonus/Count+(CheckCut?600:0);
    constexpr int QuietCut=5100;
    int& Trip=NightReviewTrips;
    static int Step=0;
    static int Way=0;
    static double Until=0,SegmentStart=0;
    const double Now=GetServerWorldTimeSeconds();
    const bool Failures=FParse::Param(FCommandLine::Get(),TEXT("NightFailures"));
#include "DockDepartureCheck.inl"
    if (IsGarage())
    {
        if (Step!=0 || Now<.8) return;
        if (Trip==2 && Count==1 && !Failures)
            SliceFrame(TEXT("NS08_Garage.png"),true,false);
        Step=1;
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceReload")) || Trip==2)
        {
            for (auto* Member:Crew)
            {
                const auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Member->AccountSlot,0));
                if (Failures)
                    ensureAlways(Bank && Bank->Receipts.Num()==2 && !Member->Balance && Member->Stock==1 && Member->Kit==1);
                else
                {
                    const int Total=LoudCut+QuietCut+(Session?TrainingAward:0);
                    const int Purchases=Member==Host?600+(Session?3420:0):0;
                    ensureAlways(Bank && Bank->Receipts.Num()==(Session?3:2) && Member->Balance==Total-Purchases && !(Member->Kit&HQ::PickKit));
                    if (Session)
                    {
                        const int ExpectedGear=Member==Host?19:3;
                        ensureAlways(Bank && Bank->bTrained && Member->bTrained && Bank->Cash==Member->Balance);
                        ensureAlways(Member->Stock==ExpectedGear && Member->Kit==ExpectedGear);
                    }
                }
                const int ExpectedBest=Failures?0:FMath::Max(LoudCut,QuietCut);
                const int ExpectedNet=Failures?0:QuietCut-(Member==Host?HQ::Value(HQ::PickKit):0);
                ensureAlways(Bank && Bank->Extractions==(Failures?0:2) && Member->Extractions==Bank->Extractions);
                ensureAlways(Bank && Bank->SettledRuns==2 && Member->SettledRuns==2 && Bank->BestRaidCut==ExpectedBest && Bank->LastRaidNet==ExpectedNet);
                ensureAlways(Member->BestRaidCut==ExpectedBest && Member->LastRaidNet==ExpectedNet);
            }
            if (Session) UE_LOG(LogTemp,Display,TEXT("VS01 continuous verified crew=%d receipts=3 extracts=2 host=%lld"),Count,Host->Balance);
            UE_LOG(LogTemp,Display,TEXT("NS01 bank verified players=%d cash=%lld"),Count,Host->Balance);
            return;
        }
        if (Session && !Trip)
        {
            for (auto* Member:Crew)
                ensureAlways(Member->bTrained && Member->Balance==TrainingAward && !Member->Extractions && Member->Kit==3);
            // Buy the pick using only the first-clear award. Save it for the
            // second trip so the first run still exercises the drill.
            ensureAlways(Op->TeleportTo({-285,-395,92},FRotator::ZeroRotator));
            Host->ServerStation(2,5);
            ensureAlways(Host->Balance==900 && (Host->Kit&HQ::PickKit));
            Host->ServerStation(2,5);
            ensureAlways(Host->Balance==900 && !(Host->Kit&HQ::PickKit) && (Host->Stock&HQ::PickKit));
            UE_LOG(LogTemp,Display,TEXT("VS01 first purchase pick stashed cash=900"));
        }
        if (Trip && !Failures)
        {
            Op->TeleportTo({-285,-395,92},FRotator::ZeroRotator);
            Host->ServerStation(2,5);
            ensureAlways(Host->Kit&HQ::PickKit);
            if (Session)
            {
                ensureAlways(Host->Balance==900+LoudCut && Host->Extractions==1);
                Host->ServerStation(2,1);
                ensureAlways((Host->Kit&16) && Host->Balance==900+LoudCut-3420);
                UE_LOG(LogTemp,Display,TEXT("VS01 replay equipped pick and armor price=3420"));
            }
        }
        Op->TeleportTo({-380,225,92},FRotator::ZeroRotator);
        Host->ServerStation(3,1);
        ensureAlways(Contract==6);
        for (int I=0;I<Count;++I)
        {
            Crew[I]->GetPawn()->TeleportTo({16,-210,92},FRotator::ZeroRotator);
            Crew[I]->ServerReady(PlanRevision,Crew[I]->Kit,true);
            Crew[I]->GetPawn()->TeleportTo({-620.,-225.+150*I,92},FRotator::ZeroRotator);
        }
        Op->TeleportTo({16,-210,92},FRotator::ZeroRotator);
        if (CrewVitals) return; // Inspect the all-ready state before the host launches.
        Host->ServerStation(4,1);
        return;
    }
    if (!IsNightShift()) return;
#include "DockDrillCheck.inl"
#include "DockDistractionCheck.inl"
    // Leave the settled frame on screen for replication and matched captures.
    if (Step==88)
    {
        if (Count==1 && !Failures && !Trip && Host->ReportAge>.18f && Host->ReportAge<.6f && Way!=98)
        {
            SliceFrame(TEXT("NS08_Reveal.png"),true,false);
            Way=98;
        }
        if (Now<Until) return;
        if (Count==1 && Way!=99)
        {
            SliceFrame(FString::Printf(TEXT("NS08_%s_%d.png"),Failures?TEXT("Loss"):TEXT("Return"),Trip),true,false);
            Way=99;
            Until=Now+.4;
            return;
        }
        ++Trip;
        Step=Way=0;
        Host->ReturnToGarage();
        return;
    }
    if (Failures)
    {
        // Exercise real authority settlement with a disposable crew. Force
        // only the objective and clock to avoid repeating the route driver.
        if (Now<1 || !RaidId.IsValid()) return;
        if (!Trip && Count==4)
        {
            // Test a real guest before the scripted wipe and settlement.
            auto* Guest=Crew[1];
            auto* Patient=CastChecked<ACoopOperator>(Guest->GetPawn());
            if (Way==0)
            {
                bDevFreeze=true;
                ensureAlways(Host->GetViewTarget()==Op);
                Op->DebugCycleView(Host);
                ensureAlways(Host->GetViewTarget()==Op);
                Op->Life=2;
                Op->DebugCycleView(Host);
                auto* First=Cast<ACoopOperator>(Host->GetViewTarget());
                ensureAlways(First && First!=Op && !First->Life);
                Op->DebugCycleView(Host);
                auto* Second=Cast<ACoopOperator>(Host->GetViewTarget());
                ensureAlways(Second && Second!=First && Second!=Op && !Second->Life);
                Op->Life=0;
                Host->SetViewTarget(Op);
                UE_LOG(LogTemp,Display,TEXT("NS17 view verified living owner retained and dead teammate cycle"));
                ensureAlways(Patient->TeleportTo({-4840,1710,-28},FRotator::ZeroRotator));
                ensureAlways(Op->TeleportTo({-4840,1575,-28},FRotator::ZeroRotator));
                Guest->Kit|=32;
                Guest->Health=12;
                Guest->GuardHit(Patient->EyePosition()+FVector(400,0,0));
                Guest->ServerUse();
                ensureAlways(Patient->Life==1 && Guest->Health==0 && Patient->RescueEnd>Now+24);
                Way=1;
                Until=Now+.65;
                return;
            }
            if (Now<Until) return;
            if (Way==1)
            {
                Host->ServerUse();
                ensureAlways(!Patient->Life && Guest->Health==48 && !Patient->RescueEnd);
                Way=2;
                Until=Now+3.5;
                return;
            }
            ensureAlways(Guest->Health==98 && !(Guest->Kit&32) && !Guest->HealEnd);
            Guest->Kit&=~32;
            // Force just the deadline to test rejection without a 25-second wait.
            Patient->Life=1;
            Guest->Health=0;
            Patient->RescueEnd=Now-.1;
            ensureAlways(!Host->TryRevive());
            TickSurvival(0);
            ensureAlways(Patient->Life==2);
            UE_LOG(LogTemp,Display,TEXT("NS10 rescue by teammate verified"));
            bDevFreeze=false;
        }
        for (int I=0;I<Count;++I)
        {
            auto* Member=Crew[I];
            auto* Pawn=CastChecked<ACoopOperator>(Member->GetPawn());
            ensureAlways(Member->Kit==(Trip?1:3));
            ensureAlways(Pawn->TeleportTo(Dock04::NightSpawn(I)+FVector(-510,0,0),FRotator::ZeroRotator));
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
            ensureAlways(!Member->Extractions && !Member->OrderBonus && !Member->Payout && !Member->Balance && !Member->bBankError);
            ensureAlways(Member->LostKit==(Trip?0:2));
            ensureAlways(!Member->StyleBonus && !Member->BestRaidCut && Member->LastRaidNet==-HQ::Value(Trip?0:2));
        }
        UE_LOG(LogTemp,Display,TEXT("Night failure verified outcome=%d crew=%d"),Outcome,Count);
        Step=88;
        Until=Now+1.;
        return;
    }
    if (Stairs)
    {
        // Isolate one defender. The operator stays in the alley until the
        // defender reaches a window, then exposes a real firing target.
        if (Now<1.3) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("NightYard")))
        {
            int Outside=0,ReadyPosts=0,Shots=0;
            for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
            {
                if (!G->YardPost())
                {
                    if (ReviewIndex<0) G->SetActorTickEnabled(false);
                    continue;
                }
                ++Outside;
                Shots+=G->Reports;
                const FVector Position=G->GetActorLocation();
                ensureAlways(FDockNavigation::InCourt(Position) && FVector::Dist2D(Position,FruitCo::VanLoading)>=1745);
                if (G->bAiming && FVector::Dist(Position,G->DrillGoal)<65) ++ReadyPosts;
            }
            if (ReviewIndex<0)
            {
                ensureAlways(!Outside && !bYardCalled);
                // A crew at the stack vetoes the whole call, including retries.
                const FVector Home=Op->GetActorLocation();
                ensureAlways(Op->TeleportTo({-4860,-650,-28},FRotator::ZeroRotator));
                SecurityLevel=2;
                CallYardGuards();
                ensureAlways(bYardCalled);
                ensureAlways(Op->TeleportTo(Home,FRotator::ZeroRotator));
                CallYardGuards();
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G) ensureAlways(!G->YardPost());
                // Independent loud run with the panel already cut.
                bYardCalled=false;
                SecurityLevel=0;
                bSecurityOff=true;
                RaiseSecurity(NightShift::Payroll,true);
                TickSecurity(.25f);
                ReviewIndex=0;
                Until=Now+22;
            }
            else if (!ReviewIndex)
            {
                if (!ensureAlways(Outside==2 && Now<Until && Shots==0)) return;
                if (ReadyPosts<2) return;
                ensureAlways(Op->TeleportTo({-3330,800,-28},FRotator(0,180,0)));
                Host->SetControlRotation(FRotator(0,195,0));
                ReviewIndex=1;
                Until=Now+6;
            }
            else if (ReviewIndex==1)
            {
                if (!ensureAlways(Now<Until && Outside==2)) return;
                if (!Shots) return;
                if (Count==1) SliceFrame(TEXT("NS12_Court.png"),true,false);
                ReviewIndex=2;
                Until=Now+.3;
            }
            else if (ReviewIndex==2 && Now>Until)
            {
                ensureAlways(Op->TeleportTo(FruitCo::VanLoading+FVector(-122,0,96),FRotator::ZeroRotator));
                ReviewTime=Shots;
                ReviewIndex=3;
                Until=Now+4;
            }
            else if (ReviewIndex==3 && Now>Until)
            {
                ensureAlways(Outside==2 && Shots==ReviewTime && !ClosedRoutes);
                UE_LOG(LogTemp,Display,TEXT("NS12 yard verified guards=%d shots=%d van clear"),Outside,Shots);
                ReviewIndex=4;
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("NightOrder")))
        {
            if (!ensureAlways(OrderTypes.Num()==2 && OrderTypes[0]!=OrderTypes[1])) return;
            if (ReviewIndex<0)
            {
                ensureAlways(Op->TeleportTo(FruitCo::VanLoading+FVector(-145,0,96),FRotator::ZeroRotator));
                ReviewIndex=0;
            }
            if (Now<Until) return;
            if (ReviewIndex<4)
            {
                const uint8 Type=OrderTypes[ReviewIndex/2];
                const int I=Finds.IndexOfByPredicate([Type](const FDockFind& F){return F.Type==Type;});
                if (!ensureAlways(I>=0)) return;
                if (!(ReviewIndex%2))
                {
                    Finds[I].Drop=Op->GetActorLocation();
                    Host->ServerRummage(FirstFind+I);
                    Until=Now+1.7;
                }
                else
                {
                    Host->ServerPack(FirstFind+I,false);
                    ensureAlways(Finds[I].Holder==Op && !OrderFilled() && !Host->OrderBonus);
                    if (ReviewIndex==1)
                    {
                        Host->ServerUse();
                        ensureAlways(Finds[I].Stowed && !OrderFilled());
                    }
                    else Host->SetPacking(true);
                    Until=Now+.55;
                }
                ++ReviewIndex;
            }
            else if (ReviewIndex==4)
            {
                SliceFrame(TEXT("NS13_Order.png"),true,false);
                Until=Now+.5;
                ++ReviewIndex;
            }
            else if (ReviewIndex==5)
            {
                Host->SetPacking(false);
                Host->SetControlRotation(FRotator(-20,0,0));
                Host->ServerUse();
                ensureAlways(OrderFilled());
                OpenSafes|=NightShift::Unlocked;
                DropPoint=Op->GetActorLocation();
                Host->ServerPack(uint8(EJob::Cash),false);
                ensureAlways(Carrier==Op);
                Host->ServerUse();
                Host->ServerDepart();
                ensureAlways(bLeaving);
                ++ReviewIndex;
            }
            else if (ReviewIndex==6 && LoadPhase>.26f)
            {
                ensureAlways(Shipment && Shipment->IsVisible());
                SliceFrame(TEXT("NS14_Load.png"),true,false);
                ++ReviewIndex;
            }
            else if (ReviewIndex==7 && Outcome)
            {
                const int64 Old=Host->Balance;
                Host->SettleRaid(*this);
                ensureAlways(Outcome==1 && Host->OrderBonus==750 && Host->Payout==CargoValue()+Host->StyleBonus+750);
                ensureAlways(Host->Extractions==1 && Host->Balance==Old && CrewPaid==Host->Payout);
                UE_LOG(LogTemp,Display,TEXT("NS13 order verified bonus=%d payout=%d"),Host->OrderBonus,Host->Payout);
                ++ReviewIndex;
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("NightRisk")))
        {
            if (ReviewIndex<0)
            {
                ensureAlways(FMath::IsNearlyEqual(Deadline-RaidStartedAt,600.f,.01f));
                const int Index=Finds.IndexOfByPredicate([](const FDockFind& F){return F.Type==TraceParcel::Type;});
                if (!ensureAlways(Index>=0 && TraceParcel::Source(*this)!=Freight::SpecialBox(*this))) return;
                // Exercise transfer validation in the safe alley using the real rolled parcel.
                const uint8 Item=FirstFind+Index;
                auto& Package=Finds[Index];
                Package.Drop=Op->GetActorLocation();
                Host->ServerPack(Item,false);
                ensureAlways(!Package.Holder && !SecurityLevel);
                Host->ServerRummage(Item);
                Until=Now+1.7;
                ReviewIndex=0;
            }
            else if (!ReviewIndex && Now>Until)
            {
                const int Index=Finds.IndexOfByPredicate([](const FDockFind& F){return F.Type==TraceParcel::Type;});
                if (!ensureAlways(Index>=0)) return;
                ensureAlways(!SecurityLevel);
                Host->ServerPack(FirstFind+Index,false,3); // A 2x2 cannot start in column four.
                ensureAlways(!Finds[Index].Holder && !SecurityLevel);
                Host->ServerPack(FirstFind+Index,false);
                ensureAlways(Finds[Index].Holder==Op && SecurityLevel==2 && PackLoad(*this,*Op)==4);
                // Fit rotated payroll next to the parcel. The outer boarding lane
                // accepts extras, but the payroll still needs the rear doors.
                ensureAlways(Op->TeleportTo(FruitCo::VanLoading+FVector(-385,0,96),FRotator::ZeroRotator));
                Host->SetControlRotation(FRotator(-8,0,0));
                OpenSafes|=NightShift::Unlocked;
                DropPoint=Op->GetActorLocation();
                Host->ServerPack(uint8(EJob::Cash),false);
                if (!ensureAlways(AtVan(*Op) && Carrier==Op && (CashCell&Rotated) &&
                    PackLoad(*this,*Op)==10 && !CargoValue())) return;
                // Before the first post-theft tick assigns responders, clear
                // the lower floor. The two loft guards must
                // use stairs, never warp to the exit or replace the fallen.
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                    if (G->GetActorLocation().Z<400)
                    {
                        G->bDown=true;
                        G->SetActorTickEnabled(false);
                        G->SetActorEnableCollision(false);
                    }
                TickSecurity(.25f);
                ensureAlways(bWestOrdered);
                SliceFrame(TEXT("UI02_OuterVan.png"),true,false);
                Until=Now+.45;
                ReviewIndex=7;
            }
            else if (ReviewIndex==7 && Now>Until)
            {
                Host->ServerUse();
                if (!ensureAlways(Carrier==Op && CargoValue()==3000 && !LoadedCount())) return;
                SliceFrame(TEXT("UI02_StillCarrying.png"),true,false);
                Until=Now+.45;
                ReviewIndex=8;
            }
            else if (ReviewIndex==8 && Now>Until)
            {
                ensureAlways(Op->TeleportTo(FruitCo::VanLoading+FVector(-145,0,96),FRotator::ZeroRotator));
                SliceFrame(TEXT("UI02_AtDoors.png"),true,false);
                Until=Now+48;
                ReviewIndex=1;
            }
            else if (ReviewIndex==1)
            {
                if (!ensureAlways(Now<Until)) return;
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                    if (G->bCoverExit && G->bAiming && G->DrillGoal.X< -2000 &&
                        FVector::Dist(G->GetActorLocation(),G->DrillGoal)<65)
                    {
                        UE_LOG(LogTemp,Display,TEXT("NS12 west arrival post=%d"),G->Post);
                        Deadline=Now+59;
                        Until=Now+.6;
                        ReviewIndex=2;
                        break;
                    }
            }
            else if (ReviewIndex==2 && Now>Until)
            {
                ensureAlways(DriverEvents&128);
                Host->ServerUse();
                ensureAlways(CargoValue()==7500 && LoadedCount());
                ensureAlways(Op->TeleportTo(FruitCo::VanLoading+FVector(-385,0,96),FRotator::ZeroRotator));
                Until=Now+.6;
                ReviewIndex=3;
            }
            else if (ReviewIndex==3 && Now>Until)
            {
                SliceFrame(TEXT("NS12_Load.png"),true,false);
                Until=Now+.4;
                ReviewIndex=4;
            }
            else if (ReviewIndex==4 && Now>Until)
            {
                Deadline=Now+9;
                Host->ServerDepart();
                ensureAlways(bLeaving && Deadline<=Now+9.01);
                Until=Now+.55;
                ReviewIndex=5;
            }
            else if (ReviewIndex==5 && Now>Until)
            {
                SliceFrame(TEXT("NS12_Depart.png"),true,false);
                ReviewIndex=6;
            }
            else if (ReviewIndex==6 && Outcome)
            {
                ensureAlways(Outcome==1 && Host->Payout==8100 && Host->StyleBonus==600);
                UE_LOG(LogTemp,Display,TEXT("NS12 risk verified 600s parcel alarm west arrival payout=%d"),Host->Payout);
                ReviewIndex=9;
            }
            return;
        }
#include "DockPressureCheck.inl"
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
            if (!ensureAlways(Team[0] && Team[1] && Team[2] && Team[3] && Team[4])) return;
            auto& Victim=*Team[0];
            auto& Scout=*Team[1];
            const FVector Door(-2080,500,140);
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
                        SliceFrame(FString::Printf(TEXT("NS01_Stride%d.png"),Captures),true,false);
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
                TSet<FString> Types;
                for (int I=0;I<4;++I)
                {
                    auto Sample=Team[I]->Temperament;
                    Types.Add(Sample.Name());
                    const int CalmBurst=Sample.Burst();
                    const float CalmThreshold=Sample.ShelterThreshold();
                    for (int J=0;J<120;++J) Sample.Tick(1.f/60,1.f);
                    ensureAlways(Sample.Shaken() && Sample.Burst()<CalmBurst && Sample.FlankChance()==0 &&
                        Sample.ShelterThreshold()<CalmThreshold);
                    Sample.Tick(10.f,0.f);
                    ensureAlways(!Sample.Shaken() && Sample.Burst()==CalmBurst);
                }
                ensureAlways(Types.Num()==4);
                // This stride fixture needs a willing investigator and a second watcher.
                // The roster above and normal contacts use the actual randomized draw.
                for (int I=0;I<4;++I)
                    if (Team[I]->Temperament.Protective()) { Scout.Temperament=Team[I]->Temperament; break; }
                for (auto* Member:{Team[1],Team[2]})
                {
                    Member->Route.Reset();
                    Member->Hold=Member->Decision=0;
                    Member->Checks=0;
                }
                Victim.SetActorLocationAndRotation({-2280,650,2},FRotator::ZeroRotator);
                Victim.SetActorEnableCollision(true);
                Scout.SetActorLocationAndRotation({-2200,-530,2},FRotator(0,180,0));
                Team[2]->SetActorLocationAndRotation({-2340,-230,2},FRotator(0,180,0));
                ensureAlways(Op->TeleportTo({-2590,650,96},FRotator::ZeroRotator));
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
                Op->DebugFireOnce();
                ensureAlways(Victim.bDown);
                // Take cover behind the solid end of the divider. A defender
                // checking the doorway can see the original firing position.
                ensureAlways(Op->TeleportTo({-2530,765,96},FRotator::ZeroRotator));
                for (auto* G:{Team[1],Team[2]})
                {
                    ensureAlways(G->Vigilance>23 && FVector::Dist2D(G->Focus,Door)<5);
                    G->SetActorEnableCollision(true);
                    G->SetActorTickEnabled(true);
                }
                // Let the scout take the single investigation slot before the second sentry.
                Team[2]->Decision=1.6f;
                PreviousScout=Scout.GetActorLocation();
                LastSample=Now;
                auto* Observer=GetWorld()->SpawnActor<ACameraActor>(FVector(-1750,-635,135),FRotator(-5,110,0));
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
                    ensureAlways(Op->TeleportTo({-2080,605,96},FRotator::ZeroRotator));
                    Host->SetControlRotation(FRotator(-7,5,0));
                    Until=Now+.12;
                }
            }
            else if (ReviewIndex==3)
            {
                SliceFrame(TEXT("NS01_Attention.png"),true,false);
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
                Witness.SetActorLocationAndRotation({-2590,650,2},FRotator(0,180,0));
                Witness.Transition(EDockAlert::Patrol);
                Witness.Vigilance=0;
                Witness.BodyScan=0;
                Witness.Sense();
                ensureAlways(Witness.KnownBodies.Contains(&Victim) && Witness.Vigilance>23 && !Witness.bSaw);
                ensureAlways(Witness.Temperament.Shaken() && !Witness.WantsFlank());
                const float ShakenNerve=Witness.Temperament.Nerve;
                Witness.Vigilance=0;
                Witness.InspectFallen();
                ensureAlways(Witness.Vigilance==0 && Witness.Temperament.Nerve==ShakenNerve);
                Witness.Temperament.Tick(10.f,0);
                ensureAlways(!Witness.Temperament.Shaken() && Witness.Temperament.Nerve>ShakenNerve);
                // Close the fixture with a dark panel and a call for help in Security.
                // Only a facing guard should notice. Neither cue grants a target.
                const auto PriorSecurity=SecurityLevel;
                bSecurityOff=true;
                Witness.Transition(EDockAlert::Patrol);
                Witness.SetActorLocationAndRotation({-1880,960,2},FRotator::ZeroRotator);
                Witness.CheckPanel();
                ensureAlways(!Witness.bNoticedPanel);
                Witness.SetActorRotation(FRotator(0,180,0));
                Witness.CheckPanel();
                ensureAlways(Witness.bNoticedPanel && Witness.Alert==EDockAlert::Suspicious &&
                    !Witness.bSaw && SecurityLevel==PriorSecurity);
                for (TActorIterator<ADockGuard> Guard(GetWorld());Guard;++Guard) Guard->Deaf=1;
                auto& Helper=*Team[3];
                Helper.SetActorLocation({-2110,960,2});
                Helper.Temperament=Scout.Temperament;
                Helper.Temperament.Tick(15,0);
                Helper.Vigilance=0;
                Helper.ContactAge=100;
                Witness.AskForHelp();
                ensureAlways(Helper.Vigilance==0);
                Helper.Deaf=0;
                Witness.AskForHelp();
                ensureAlways(Helper.Vigilance>23 && !Helper.bSaw && Helper.Alert==EDockAlert::Investigate);
                UE_LOG(LogTemp,Display,TEXT("NS11 four personalities, witnessed loss, recovery, panel and help verified"));
                // Fire past a guard's back through the open upper railing. Use the
                // actual level collision, hearing, turn rate and recognition checks.
                for (int Side=0;Side<2;++Side)
                {
                    const FVector Ledge=Side?FVector(525,1075,402):FVector(-750,1080,402);
                    const FVector Below(Side?310.:-490.,515,96);
                    ensureAlways(Op->TeleportTo(Below,FRotator::ZeroRotator));
                    const FVector From=Op->GetPawnViewLocation();
                    const FVector HeadAt=Ledge+FVector(0,0,154);
                    const FVector Towards=(From-HeadAt).GetSafeNormal2D();
                    auto& Upper=*Team[3];
                    Upper.Transition(EDockAlert::Patrol);
                    Upper.SetActorLocationAndRotation(Ledge,Towards.Rotation());
                    Upper.Goal=Ledge;
                    Upper.ContactAge=Upper.LastVisual=100;
                    Upper.Memory=Upper.Hide=0;
                    Upper.bSaw=false;
                    Upper.Threat.Reset();
                    Upper.Recognize(nullptr,From,false);
                    FHitResult Pass;
                    const FVector Past=HeadAt+FVector(Side?55.:-55.,0,45);
                    GetWorld()->LineTraceSingleByChannel(Pass,From,From+(Past-From)*1.5,ECC_Visibility,
                        FCollisionQueryParams(NAME_None,false,Op));
                    const double Miss=FVector::Distance(HeadAt,FMath::ClosestPointOnSegment(HeadAt,From,Pass.bBlockingHit?Pass.ImpactPoint:Pass.TraceEnd));
                    Upper.Hear(Pass,1,false);
                    const FVector Heard=Upper.Focus;
                    Upper.React(FDockStimulus::Shot({-2000,100,145},1,false));
                    ensureAlways(Miss<100 && Upper.IncomingLook>0 && Heard.Equals(Upper.Focus));
                    ensureAlways(!Upper.bSaw && !Upper.Threat.IsValid() && Upper.Reports==0);
                    for (int Frame=0;Frame<30;++Frame) Upper.Advance(1.f/30);
                    const double Facing=(-Upper.GetActorForwardVector()).Dot(Towards);
                    for (int Sample=0;Sample<12;++Sample) Upper.Sense();
                    UE_LOG(LogTemp,Display,TEXT("NS11 rear floor=%d miss=%.1f bearing=%s facing=%.2f acquired=%d"),Side,Miss,*Heard.ToString(),Facing,Upper.bSaw);
                    // The 515 cm approach can put the camera directly behind
                    // the rail even though a round cleared it. Turning is mandatory.
                    ensureAlways(Facing>.94);
                    if (!Upper.bSaw)
                    {
                        ensureAlways(!Upper.SeesEyes(Upper.SightOrigin(),*Op) && !Upper.Threat.IsValid() && Upper.Reports==0);
                        // Align the camera with the centre of the physical gap
                        // between the horizontal bars at z=453 and z=506.
                        const FVector Eye=Upper.SightOrigin();
                        const FVector Gap(Side?490.:-690.,1000,479);
                        const FVector ClearSpot=Eye+(Gap-Eye)*((Eye.Z-Op->EyePosition().Z)/(Eye.Z-Gap.Z));
                        ensureAlways(Op->TeleportTo({ClearSpot.X,ClearSpot.Y,96},FRotator::ZeroRotator));
                        UE_LOG(LogTemp,Display,TEXT("NS11 rail gap eye=%s camera=%s open=%d"),
                            *Eye.ToString(),*Op->EyePosition().ToString(),Upper.SeesEyes(Eye,*Op));
                        for (int Sample=0;Sample<12;++Sample) Upper.Sense();
                    }
                    ensureAlways(Upper.bSaw && Upper.Threat.Get()==Op);
                    SecurityLevel=0;
                    TickSecurity(.25f);
                    ensureAlways(bSecurityOff && SecurityLevel==2 && !EscalateAt && !ClosedRoutes);
                    UE_LOG(LogTemp,Display,TEXT("NS11 clear rail contact side=%d sight=%d"),Side,Upper.bSaw);
                }
                // Replay the lane from the Loading fight. Losing and regaining
                // sight must not cancel a committed move to the same cover.
                auto& Defender=*Team[3];
                const FVector StartCover(-1775,-1075,2);
                Defender.SetActorLocation(StartCover);
                Defender.A=Defender.B=StartCover;
                Defender.Focus=FVector(-2049,599,112);
                Defender.Transition(EDockAlert::Combat);
                Defender.bSaw=false;
                Defender.Threat.Reset();
                Defender.Hold=Defender.Hide=0;
                Defender.LastVisual=.85f;
                if (!ensureAlways(Defender.TakeCover())) return;
                const FVector Shelter=Defender.Route.Last();
                Defender.Transition(EDockAlert::Search);
                Defender.Transition(EDockAlert::Combat);
                Defender.Transition(EDockAlert::Search);
                ensureAlways(Defender.SeekingCover() && Defender.Route.Last().Equals(Shelter));
                for (int Frame=0;Frame<150 && Defender.FollowPath(1.f/30);++Frame)
                    Defender.Advance(1.f/30);
                ensureAlways(Defender.bAtCover && Defender.CoverWait>.35f &&
                    Defender.GetActorLocation().Equals(Shelter,5.) && Defender.ResumeFromCover() && Defender.Route.IsEmpty());
                const float Rest=Defender.CoverWait;
                Defender.CoverWait=Defender.Hide=0;
                Defender.ShotPressure=0;
                Defender.Temperament.Tick(15,0);
                ensureAlways(Defender.ResumeFromCover() && Defender.Travel==EDockMove::Fire &&
                    Defender.Route.Num()==1 && FVector::Dist2D(Shelter,Defender.Goal)<=250 && !Defender.Threat.IsValid());
                UE_LOG(LogTemp,Display,TEXT("NS11 cover verified travel=%.1f rest=%.2f peek=%.1f"),
                    FVector::Dist2D(StartCover,Shelter),Rest,FVector::Dist2D(Shelter,Defender.Goal));
                // Same remembered contact, opposite decisions. Freeze new sensory
                // samples while replaying the route, then inject a fresh bearing.
                Defender.Transition(EDockAlert::Combat);
                Defender.Transition(EDockAlert::Search);
                Defender.SetActorLocation(StartCover);
                Defender.LastOpponent=Op;
                Defender.LastVisualPoint=Defender.Focus;
                Defender.LastVisual=1.f;
                Defender.Memory=15.f;
                Defender.SinceImpact=1.f;
                Defender.IncomingLook=Defender.Blind=Defender.Hide=0;
                Defender.Scan=20.f;
                // Exercise both controlled scripted rolls before testing the raid model.
                const bool LearnedSearch=Defender.bRaidSearch;
                Defender.bRaidSearch=false;
                Defender.ChooseSearchPost(.99f);
                ensureAlways(Defender.PostSeconds==0 && !Defender.SeekingCover());
                Defender.ChooseSearchPost(0.f);
                if (!ensureAlways(Defender.SeekingCover() && Defender.PostSeconds>0)) return;
                const int32 BeforePost=Defender.Reports;
                const float Duration=Defender.PostSeconds;
                for (int Frame=0;Frame<240 && Defender.PostSeconds>=Duration;++Frame)
                    Defender.Engage(1.f/30);
                const FVector AtEdge=Defender.GetActorLocation();
                for (int Frame=0;Frame<60;++Frame) Defender.Engage(1.f/30);
                const double Alignment=(-Defender.GetActorForwardVector()).Dot((Defender.LastVisualPoint-AtEdge).GetSafeNormal2D());
                ensureAlways(Defender.PostSeconds>0 && Defender.bAiming && Alignment>.98 &&
                    Defender.Route.IsEmpty() && Defender.GetActorLocation().Equals(AtEdge,1.) &&
                    FVector::Dist2D(AtEdge,Shelter)<250 && Defender.Reports==BeforePost &&
                    !Defender.Threat.IsValid() && Defender.Focus.Equals(Defender.LastVisualPoint,1.));
                Defender.Focus=AtEdge+FVector(600,0,110);
                ensureAlways(!Defender.WatchSearchPost(.03f) && Defender.PostSeconds==0);
                UE_LOG(LogTemp,Display,TEXT("NS11C angle verified hold=2 facing=%.2f edge=%.1f interrupted=1"),
                    Alignment,FVector::Dist2D(AtEdge,Shelter));
                Defender.bRaidSearch=LearnedSearch;
                if (!FParse::Param(FCommandLine::Get(),TEXT("GuardBaseline")))
                {
                    ensureAlways(LearnedSearch);
                    Defender.Focus=Defender.LastVisualPoint;
                    Defender.LastVisual=1.f;
                    Defender.ChooseSearchPost(.99f);
                    ensureAlways(Defender.bReconsiderSearch);
                }
                // A long open lane used by the loading route. Freeze the delayed
                // report at delivery and vary only the guard's current evidence.
                const FVector Voice(-1710,-1770,2);
                ensureAlways(Op->TeleportTo({584,-1770,96},FRotator(0,180,0)));
                Defender.SetActorLocationAndRotation(Voice,FRotator(0,180,0));
                const FVector EyesNow=Defender.SightOrigin(),CameraNow=Op->EyePosition();
                if (!ensureAlways(FVector::Distance(EyesNow,CameraNow)>1950. &&
                    Defender.SeesEyes(EyesNow,*Op) && !Defender.bDown)) return;
                Defender.Threat=Op;
                Defender.bSaw=true;
                const auto Delivery=[&](bool Targeted)
                {
                    Host->NextGuardLine=Defender.CallRest=0;
                    Host->GuardLine.Reset();
                    const bool Sent=Defender.CallOut(Defender.Temperament.ContactLine(),Targeted?Op:nullptr);
                    ensureAlways(Sent==!Host->GuardLine.IsEmpty() && Sent==(Defender.CallRest>0));
                    return Sent;
                };
                ensureAlways(!Delivery(false));
                Smoke.Add({(EyesNow+CameraNow)*.5,165.f,Now+5.});
                ensureAlways(!Delivery(true));
                Smoke.Pop();
                Defender.bSaw=false;
                ensureAlways(!Delivery(true));
                Defender.bSaw=true;
                Defender.Threat.Reset();
                ensureAlways(!Delivery(true));
                Defender.Threat=Op;
                Host->NextMurmur=Now+1.6;
                ensureAlways(Delivery(true));
                UE_LOG(LogTemp,Display,TEXT("VS01 distant warning verified cm=%.0f smoke=blocked lost=blocked bystander=blocked"),
                    FVector::Distance(EyesNow,CameraNow));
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
                if (G->Post>=13 && G->GetActorLocation().Y<1420) ++Entered;
            }
            if (ReviewIndex==8)
            {
                ensureAlways(Live==Roster && !bServiceOpen && ServiceDoor->IsCollisionEnabled());
                DrillEnds[0]=Now+10;
                SendDrillGuard(0);
                ensureAlways(DrillPushes[0]==1);
                DrillEnds[0]=0;
                SecurityLevel=3;
                ensureAlways(Op->TeleportTo({2260,1320,96},FRotator::ZeroRotator));
                CallNightBackup();
                ensureAlways(bBackupSent && !bServiceOpen);
                ensureAlways(Op->TeleportTo(Dock04::NightSpawn(0),FRotator::ZeroRotator));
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
            Probe.SetActorLocationAndRotation({-1100,30,2},FRotator(0,180,0));
            const FVector Eye=Probe.GetActorLocation()+FVector(0,0,154);
            const FVector Front=Eye+FVector(275,0,0);
            const FVector Far=Eye+FVector(0,1200,0);
            Probe.React(FDockStimulus::Shot(Far,0,true));
            ensureAlways(!Probe.Alerted());
            // A footstep within 380 cm in open space merits investigation.
            // Check a quieter bearing separately, before the loud report sets
            // vigilance and blocks lower-priority evidence.
            FVector Distant=Eye;
            for (const FVector Offset : {FVector(410,0,0),FVector(-410,0,0),FVector(0,410,0),FVector(0,-410,0)})
                if (Probe.Clear(Eye,Eye+Offset)) { Distant=Eye+Offset; break; }
            if (!ensureAlways(Distant!=Eye)) return;
            Probe.React({EDockCue::Footstep,Distant,450,100});
            ensureAlways(Probe.Alert==EDockAlert::Suspicious && !Probe.Threat.IsValid());
            Probe.React({EDockCue::Impact,Front,650,150});
            ensureAlways(Probe.Alert==EDockAlert::Investigate && !Probe.bSaw);
            Probe.Transition(EDockAlert::Patrol);
            Probe.React({EDockCue::Footstep,Front,450,100});
            ensureAlways(Probe.Alert==EDockAlert::Investigate && !Probe.Threat.IsValid());
            Probe.Transition(EDockAlert::Patrol);
            Probe.React(FDockStimulus::Shot(Far,0,false));
            ensureAlways(Probe.Alert==EDockAlert::Investigate && !Probe.bSaw);
            Probe.React({EDockCue::Flash,Eye+FVector(0,920,0),1600,0,3});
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
        const FVector Home(East?990.:-1610.,1720,2);
        const FVector PlayerSpot(East?310.:-490.,515,96);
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
            static double InspectAt=0;
            if (At.Z>=401 && At.Y<1190 && G.Route.IsEmpty() && AtVan(*Op))
            {
                ensureAlways(Op->TeleportTo(PlayerSpot,FRotator::ZeroRotator));
                Until=Now;
                InspectAt=Now+1.;
                Host->SetControlRotation((At+FVector(0,0,50)-PlayerSpot).Rotation());
            }
            if (!AtVan(*Op) && Now>=InspectAt && !G.Reports)
            {
                InspectAt=Now+2.;
                const FVector Eye=G.SightOrigin(),Barrel=G.Muzzle->GetComponentLocation();
                UE_LOG(LogTemp,Display,TEXT("NS01 stair aim east=%d t=%.2f state=%d saw=%d clearCamera=%d clearArm=%d clearSight=%d clearShot=%d windup=%.2f moving=%d at %s"),
                    East,Now-Until,int(G.Alert),G.bSaw,G.SeesEyes(Eye,*Op),G.Clear(Eye,Barrel),
                    G.Clear(Eye,G.AimPoint,Op),G.Clear(Barrel,G.AimPoint,Op),G.Windup,!G.Route.IsEmpty(),*At.ToString());
            }
            if (At.Z>=401 && G.Reports>0)
            {
                UE_LOG(LogTemp,Display,TEXT("NS01 upper fire east=%d at %s exposed=%.2fs direct=%d eye=%s muzzle=%s target=%s"),
                    East,*At.ToString(),Now-Until,G.bSaw,*G.SightOrigin().ToString(),
                    *G.Muzzle->GetComponentLocation().ToString(),*G.AimPoint.ToString());
                if (Count==1) SliceFrame(East?TEXT("NS01_EastFire.png"):TEXT("NS01_WestFire.png"),true,false);
                ensureAlways(Now-Until>.45);
                Until=Now+.25;
                ++ReviewIndex;
            }
        }
        else if (StairPhase==3 && Now>=Until && !AtVan(*Op))
        {
            ensureAlways(Op->TeleportTo(Dock04::NightSpawn(0),FRotator::ZeroRotator));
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
    const bool Live=Session && FParse::Param(FCommandLine::Get(),TEXT("NightLive"));
    const int PatrolScale=Count==1 && FParse::Param(FCommandLine::Get(),TEXT("NightFullRoster"))?4:Count;
    static FString Pending;
    static double CaptureAt=0;
    if (!Pending.IsEmpty() && Now>=CaptureAt)
    {
        SliceFrame(Pending,true,false);
        Pending.Reset();
    }
    auto Shot=[&](const TCHAR* Name,float Yaw,float ViewPitch=0)
    {
        Host->SetControlRotation({ViewPitch,Yaw,0});
        if (Count==1)
        {
            Pending=FString::Printf(TEXT("NS01_%d_%s.png"),Trip,Name);
            const bool Contact=FCString::Strcmp(Name,TEXT("PanelOffline"))==0 || FCString::Strcmp(Name,TEXT("Before"))==0;
            CaptureAt=Now+(Contact?.28:FCString::Strcmp(Name,TEXT("Manager"))==0?.4:.12);
        }
    };
    if (FParse::Param(FCommandLine::Get(),TEXT("NightPanel")))
    {
        if (Now<1 || !RaidId.IsValid() || Now<Until || Step==90) return;
        if (Step==1)
        {
            Host->ServerUse();
            ensureAlways(!bSecurityOff && !Safes::AtPanel(*this,*Op));
            ensureAlways(Op->TeleportTo({-1880,960,96},FRotator::ZeroRotator));
            ensureAlways(Safes::AtPanel(*this,*Op));
            RaiseSecurity(Op->GetActorLocation(),true);
            ensureAlways(SecurityLevel==2 && DyeAt>Now && Safes::AtPanel(*this,*Op));
            Shot(TEXT("PanelAlarm"),0,-6);
            Until=EscalateAt+.35;
            Step=2;
        }
        else if (Step==2)
        {
            ensureAlways(SecurityLevel==3 && ClosedRoutes==3 && Safes::AtPanel(*this,*Op));
            ensureAlways(!bSecurityOff && LoadingBeams[0]->IsVisible());
            Host->ServerUse();
            ensureAlways(bSecurityOff && !LoadingBeams[0]->IsVisible() && !Safes::AtPanel(*this,*Op));
            ensureAlways(!DyeAt && Finds[OffBooks::Index].Type==OffBooks::Clean);
            Host->ServerUse();
            Shot(TEXT("PanelOffline"),0,-6);
            Until=Now+.8;
            Step=3;
        }
        else
        {
            ensureAlways(bSecurityOff && SecurityLevel==2 && !EscalateAt && !ClosedRoutes && !LoadingBeams[0]->IsVisible());
            ensureAlways(SwitchPhase>=.33f && DisconnectHandle->GetComponentLocation().Z<FruitCo::SecurityPanel.Z-23.);
            // Simulate another run starting with the panel already cut.
            SecurityLevel=0;
            AlarmSeconds=-1;
            FHitResult Round;
            Round.TraceStart=Op->EyePosition();
            Round.TraceEnd=Round.TraceStart+FVector(250,0,0);
            ResolveShot(Round,1,false);
            ensureAlways(SecurityLevel==2 && !EscalateAt && !ClosedRoutes && AlarmSeconds>=0);
            UE_LOG(LogTemp,Display,TEXT("NS04 panel verified active lockdown released and loud shot alerted without shutters"));
            Step=90;
        }
        return;
    }
    if (Outcome && Step!=7)
    {
        UE_LOG(LogTemp,Error,TEXT("NS01 unexpected outcome=%d trip=%d step=%d way=%d"),Outcome,Trip,Step,Way);
        return;
    }
    if (Step==1)
    {
        if (Now<1.0) return;
        if (!Trip && CheckCut)
        {
            // Isolate the optional pickup before walking the normal alarm route.
            constexpr uint8 Item=FirstFind+OffBooks::Index;
            auto& Cut=Finds[OffBooks::Index];
            if (!Way)
            {
                ensureAlways(Cut.Type==OffBooks::Live);
                const int Priority=Freight::SpecialBox(*this);
                ensureAlways(Priority!=INDEX_NONE && Priority!=OffBooks::Office);
                ensureAlways(BoxUnlocked(*this,Priority)==(Priority==1 || Priority==3));
                ensureAlways(Op->TeleportTo({-100,1280,96},FRotator(0,90,0)));
                ensureAlways(Freight::AtBoard(*this,*Op));
                Host->ServerUse();
                ensureAlways((Progress&Freight::Clearance) && BoxUnlocked(*this,Priority) && !bSecurityOff);
                ensureAlways(!BoxUnlocked(*this,NightShift::SafeBox));
                Shot(TEXT("Manifest"),90,0);
                Way=2;
                Until=Now+.85;
                return;
            }
            if (Now<Until) return;
            if (Way==2)
            {
                ensureAlways(Op->TeleportTo({-40,1620,496},FRotator(0,90,0)));
                Shot(TEXT("Manager"),90,-23);
                Host->ServerUse();
                Host->SetPacking(false);
                ensureAlways(InspectedCases&(1u<<OffBooks::Office));
                Host->ServerRummage(Item);
                Way=1;
                Until=Now+1.75;
                return;
            }
            if (Now<Until) return;
            ensureAlways(HatchPhase[OffBooks::Office]>=.54f);
            Host->ServerPack(Item,false,11);
            ensureAlways(!Cut.Holder && Cut.Type==OffBooks::Live);
            Host->ServerPack(Item,false);
            ensureAlways(Cut.Holder==Op && Cut.Type==OffBooks::Clean && PackLoad(*this,*Op)==4);
            ensureAlways(Op->TeleportTo(Dock04::NightSpawn(0),FRotator(0,180,0)));
            UE_LOG(LogTemp,Display,TEXT("NS04 manager pickup verified"));
        }
        for (int I=0;I<4;++I)
            ensureAlways(GetWorld()->LineTraceTestByChannel(Dock04::NightSpawn(I)+FVector(0,0,60),NightShift::Payroll,ECC_Visibility));
        ensureAlways(!Shipment->IsVisible() && !ClosedRoutes);
        // Roster preparation must finish before release, including on replay.
        ensureAlways(InitialGuards==((Trip || Live)?7+2*(PatrolScale-1):0));
        for (double Y:{850.,-200.})
            ensureAlways(GetWorld()->LineTraceTestByChannel({-3350,2370,35},{-2700,Y,155},ECC_Visibility));
        Shot(TEXT("Van"),0);
        Step=2;
        Way=0;
        Until=Now+.45;
        SegmentStart=Now;
        return;
    }
    if (Live && !Trip && !Outcome && (Step==8 || Step==4 || Step==6) && CheckRaidContact(*Host,*Op,Now)) return;
    if (Now<Until) return;
    if (Step==2 || Step==8 || Step==6)
    {
        const FVector2D Alley[]={{-3720,2340},{-4350,2350},{-4800,2280},{-4840,2030},{-4830,1770},{-4760,1660},{-4840,1510},{-4860,1160}};
        const FVector2D Loading[]={{-4570,435},{-4200,180},{-3810,-160},{-3000,-200},{-2540,-200},{-2030,-200},{-1750,-280},{-1750,-1285},{-1710,-1770},{584,-1770},{673,-1920},{800,-1920},{800,-1160},{1110,-1160},{2330,-1190},{2330,-650},{2190,-510},{2140,450},{2010,450},{2010,210},{2010,20},{2340,0},{2410,-90},{2470,-240}};
        const FVector2D Trailer[]={{-4500,435},{-4200,180},{-3775,-310},{-3775,-825},{-3775,-1270},{-2140,-1285},{-1810,-1285},{-1710,-1770},{584,-1770},{673,-1920},{800,-1920},{800,-1160},{1110,-1160},{2330,-1190},{2330,-650},{2190,-510},{2140,450},{2010,450},{2010,210},{2010,20},{2340,0},{2410,-90},{2470,-240}};
        const FVector2D Staff[]={{-4590,825},{-3200,850},{-2800,850},{-2430,850},{-2430,1110},{-2050,1110},{-1870,980},{-2020,1100},{-2450,1136},{-2466,1180},{-2475,1320},{-2080,1320},{-2040,1595},{-1580,1610},{-1260,1660},{-1260,1370},{-760,1330},{-350,1290},{400,1270},{950,1330},{1380,1355},{1500,1300},{1940,1290},{1940,1100},{2210,1090},{2380,990},{2410,755},{2540,615},{2540,395},{2340,406},{2345,0},{2410,-90},{2470,-240}};
        const FVector2D Exit[]={{2410,-90},{2345,0},{2340,406},{2540,395},{2540,615},{2410,755},{2380,990},{2210,1090},{1940,1100},{1940,1290},{1500,1300},{1380,1355},{950,1330},{400,1270},{-350,1290},{-760,1330},{-1260,1370},{-1260,1660},{-1580,1610},{-2040,1595},{-2080,1320},{-2475,1320},{-2466,1180},{-2450,1136},{-2020,1100},{-1870,980},{-2050,1110},{-2430,1110},{-2430,850},{-2800,850},{-3200,850},{-3900,850},{-4590,825},{-4860,1160},{-4840,1510},{-4760,1660},{-4830,1770},{-4840,2030},{-4800,2280},{-4350,2350},{-3720,2340},{-3530,2370},{-3210,2370}};
        static const TArray<FVector2D> QuietExit=[&]()
        {
            TArray<FVector2D> Route;
            Route.Append(Exit,30); // Through the Staff door.
            Route.Append({{-3100,850},{-3110,1120},{-3540,1120},{-3620,1280},{-4560,1280}});
            Route.Append(Exit+33,UE_ARRAY_COUNT(Exit)-33); // Rejoin at the alley.
            return Route;
        }();
        const bool High=FParse::Param(FCommandLine::Get(),TEXT("NightHigh"));
        const auto Path=Step==6?(Trip?TConstArrayView<FVector2D>(QuietExit):TConstArrayView<FVector2D>(Exit)):Step==2?TConstArrayView<FVector2D>(Alley):
            Trip?TConstArrayView<FVector2D>(Staff):High?TConstArrayView<FVector2D>(Trailer):TConstArrayView<FVector2D>(Loading);
        const FVector Offset=FVector(Path[Way],0)-Op->GetActorLocation();
        if (Offset.Size2D()>10)
        {
            if (Now-SegmentStart>12)
            {
                UE_LOG(LogTemp,Error,TEXT("NS01 route stopped trip=%d step=%d way=%d life=%d security=%d at %s"),Trip,Step,Way,int(Op->Life),int(SecurityLevel),*Op->GetActorLocation().ToString());
                Step=90;
                return;
            }
            Host->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
            Op->AddMovementInput(Offset.GetSafeNormal2D(),FMath::Min(1.,Offset.Size2D()/49.));
            return;
        }
        SegmentStart=Now;
        Until=Now+.18;
        if (Step==2)
        {
            if (Way==0) Shot(TEXT("Lane"),170);
            if (Way==1) Shot(TEXT("Bend"),-115);
            if (Way==4) Shot(TEXT("Court"),-78);
            if (Way==5)
            {
                Shot(TEXT("Intercom"),0);
                if (Trip)
                {
                    Host->ServerUse();
                    const float Original=DeliveryUntil;
                    Host->ServerUse();
                    ensureAlways(Original>Now && Original==DeliveryUntil);
                    SegmentStart=Until=Now+6;
                }
                else Until=Now+.6;
            }
            if (++Way==Path.Num()) { Way=0; Step=8; }
            return;
        }
        if (Step==8)
        {
            if (Way==1) Shot(TEXT("Approach"),0);
            if (!Trip && Way==5)
            {
                Shot(TEXT("Receiving"),0);
                if (!High)
                {
                    ensureAlways(SecurityLevel==2);
                    // The panel remains usable after alarm. Leave it alone on
                    // standard runs so they still exercise the dye deadline.
                    if (CheckCut)
                    {
                        const FVector Back=Op->GetActorLocation();
                        ensureAlways(Op->TeleportTo({-1870,950,96},FRotator::ZeroRotator));
                        Host->ServerUse();
                        ensureAlways(SecurityLevel==2 && bSecurityOff && !LoadingBeams[0]->IsVisible());
                        ensureAlways(Op->TeleportTo(Back,FRotator::ZeroRotator));
                    }
                }
                else ensureAlways(!SecurityLevel);
            }
            if (!Trip && Way==Path.Num()-12)
            {
                ensureAlways(Op->GetActorLocation().Z>450);
                Shot(TEXT("Landing"),0);
            }
            if (!Trip && Way==Path.Num()-8) Shot(TEXT("Roof"),152,-8);
            if (!Trip && Way==Path.Num()-6) Shot(TEXT("Hatch"),-90,-44);
            if (!Trip && Way==Path.Num()-4)
            {
                ensureAlways(Op->GetActorLocation().Z<120);
                Shot(TEXT("Counting"),0);
            }
            if (Trip && Way==1) Op->Crouch();
            if (Trip && Way==3) Shot(TEXT("Security"),-28);
            if (Trip && Way==6)
            {
                ensureAlways(!SecurityLevel && !bSecurityOff && Op->bIsCrouched);
                Host->ServerUse();
                ensureAlways(bSecurityOff && !LoadingBeams[0]->IsVisible());
            }
            if (Trip && Way==17) Shot(TEXT("Staff"),0);
        }
        else if (Way==0) Shot(TEXT("StaffExit"),96);
        // Stay low to the back of the yard container. Standing directly
        // across the loading aperture exposes the operator to a returning patrol.
        else if (Trip && Way==34) Op->UnCrouch();
        // The hatch run can reach the van about 1.5s before the pack fires.
        // Observe both sides of that deadline instead of assuming travel time.
        if (!Trip && !CheckCut && Step==6 && Way==Path.Num()-1 && DyeAt>Now)
        {
            ensureAlways(Finds[OffBooks::Index].Type==OffBooks::Live);
            Until=DyeAt+.12;
            return;
        }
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
            else UE_LOG(LogTemp,Display,TEXT("NS02 loud verified drill"));
            Host->ServerUse();
            const auto& Cut=Finds[OffBooks::Index];
            ensureAlways(Cut.Type==((Trip || CheckCut)?OffBooks::Clean:OffBooks::Stained));
            ensureAlways(!DyeAt && CargoValue()==4500*Count+(Trip?0:Bonus) && !Carrier);
            UE_LOG(LogTemp,Display,TEXT("NS04 manager return type=%d stowed=%d"),Cut.Type,Cut.Stowed);
            Host->ServerDepart();
            ensureAlways(bLeaving);
            Step=7;
            Until=Now+1;
            return;
        }
        ensureAlways(Safes::Nearby(*this,*Op)==NightShift::SafeBox && !OpenSafes);
        Host->ServerPack(uint8(EJob::Cash),false);
        ensureAlways(!Carrier);
        Shot(TEXT("Safe"),-74,-22);
        Step=3;
        Until=Now+.6;
        return;
    }
    if (Step==3)
    {
        if (Trip)
        {
            // A silent run can otherwise pass because the paged canteen guard
            // blocks the scale patrol for the entire diversion. Check the
            // physical arrival and completed patrol stops, not just nav plans.
            if (PatrolScale>=3)
            {
                ADockGuard* Scale=nullptr;
                ADockGuard* Canteen=nullptr;
                for (TActorIterator<ADockGuard> G(GetWorld());G;++G)
                {
                    if (G->Post==2) Scale=*G;
                    if (G->Post==6) Canteen=*G;
                }
                if (ensureAlways(Scale && Canteen))
                {
                    const FVector Parked=Canteen->GetActorLocation();
                    const double Gap=FVector::Dist2D(Parked,FMath::ClosestPointOnSegment(Parked,Scale->A,Scale->B));
                    UE_LOG(LogTemp,Display,TEXT("VS01 receiving visits=%d clearance=%.0f at %s"),
                        Scale->StationVisits,Gap,*Parked.ToCompactString());
                    ensureAlways(!Canteen->PageGoal.IsZero() && FVector::Dist(Parked,Canteen->PageGoal)<45.);
                    ensureAlways(Scale->StationVisits>=3 && Gap>=90.);
                }
            }
            ensureAlways(!SecurityLevel && bSecurityOff && (Host->Kit&HQ::PickKit));
            Host->ServerUse();
            ensureAlways(Host->DialBox==NightShift::SafeBox);
        }
        else
        {
            Host->ServerDrill();
            ensureAlways(SecurityLevel>=2 && Safes::Running(*this,NightShift::SafeBox));
        }
        Shot(TEXT("Before"),-74,-28);
        Until=Now+(Trip?1.2:1.);
        Step=4;
        return;
    }
    if (Step==4)
    {
        if (Trip) Host->ServerUse();
        if (!OpenSafes)
        {
            if (ClosedRoutes==3 && ReviewIndex!=88) { Shot(TEXT("After"),-74,-28); ReviewIndex=88; }
            return;
        }
        ensureAlways(Shipment->IsVisible() && ClosedRoutes==(Trip || bSecurityOff?0:3));
        ensureAlways(Trip?(!SecurityLevel && bSecurityOff && !(Host->Kit&HQ::PickKit)):SecurityLevel==(bSecurityOff?2:3));
        for (const FVector& Door : {NightShift::Loading,NightShift::Counting,FVector(-2700,850,160)})
        {
            const FVector Span=Door==NightShift::Counting?FVector(0,85,0):FVector(85,0,0);
            ensureAlways(GetWorld()->LineTraceTestByChannel(Door-Span,Door+Span,ECC_Visibility)==(!Trip && !bSecurityOff && Door.Y<0));
        }
        if (!Trip) Host->ServerUse();
        ensureAlways(Host->bPacking && FPackView(*this,*Op).Nearby.Contains(EJob::Cash));
        Shot(TEXT("Pack"),-74,-15);
        Step=5;
        Until=Now+.7;
        return;
    }
    if (Step==5)
    {
        if (Trip && FParse::Param(FCommandLine::Get(),TEXT("StaffCrew")))
        {
            int Posted=0;
            for (auto* Member:Crew)
            {
                if (Member==Host) continue;
                const auto* Pawn=CastChecked<ACoopOperator>(Member->GetPawn());
                const FVector At=Pawn->GetActorLocation();
                if (Pawn->bIsCrouched && !Pawn->Life && At.X> -2700 && At.X< -2275 && At.Y>700 && At.Y<1250)
                    ++Posted;
            }
            if (Posted!=3)
            {
                UE_LOG(LogTemp,Error,TEXT("VS02 only %d guests inside Staff at payroll"),Posted);
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("VS02 host verified three crew inside Staff"));
        }
        Host->ServerPack(uint8(EJob::Cash),false);
        Host->SetPacking(false);
        ensureAlways(Carrier==Op && !Shipment->IsVisible() && !(Host->Kit&HQ::PickKit));
        Step=6;
        SegmentStart=Now;
        return;
    }
    if (Step==7)
    {
        if (Live)
        {
            if (!Outcome || bSettlementPending) return;
            if (!Trip)
            {
                int Roster=0,Returns=0;
                for (TActorIterator<ADockGuard> Guard(GetWorld());Guard;++Guard)
                {
                    ++Roster;
                    Returns+=Guard->Reports;
                }
                ensureAlways(Roster>=7+2*(Count-1) && Op->Shots>0 && Op->ConfirmedHits>0 && Returns>0 && !Op->Life && bYardCalled);
                UE_LOG(LogTemp,Display,TEXT("VS02 live raid roster=%d shots=%d hits=%d returnFire=%d hp=%d seconds=%d"),
                    Roster,Op->Shots,Op->ConfirmedHits,Returns,Host->Health,ElapsedSeconds);
            }
        }
        else { Deadline=Now-.01; TickEscape(); }
        ensureAlways(Outcome==1 && ElapsedSeconds>0 && (Trip?AlarmSeconds<0:AlarmSeconds>=0));
        if (bSettlementPending) return;
        ensureAlways(PayrollValue()==4500*Count);
        ensureAlways(!Trip || (Host->SpentKit&HQ::PickKit));
        for (auto* Member:Crew)
        {
            const int64 Old=Member->Balance;
            Member->SettleRaid(*this);
            const int ExpectedCut=Trip?QuietCut:LoudCut;
            ensureAlways(CrewPaid==Count*ExpectedCut && Member->SettledRuns==Trip+1 && Member->Extractions==Trip+1);
            ensureAlways(Member->bNewBest==(!Trip || QuietCut>LoudCut));
            ensureAlways(Member->StyleBonus==((Trip || CheckCut)?600:0));
            ensureAlways(Member->Payout==ExpectedCut && Member->Balance==Old && !Member->bBankError);
            ensureAlways(Member->BestRaidCut==FMath::Max(LoudCut,ExpectedCut));
            ensureAlways(Member->LastRaidNet==ExpectedCut-HQ::Value(Member->SpentKit|Member->LostKit));
        }
        UE_LOG(LogTemp,Display,TEXT("NS01 paid trip=%d crew=%d total=%d"),Trip,Count,CargoValue());
        Step=88;
        Until=Now+1.;
    }
#endif
}
