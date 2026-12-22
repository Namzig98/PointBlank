#include "DockBank.h"

// Development-only regression fixture. One disposable profile per process.
// Travel destroys this GameState, so count completed trips at process scope.
void ADock04State::CheckSlice()
{
    if (!GetWorld()->NextURL.IsEmpty()) return;
    auto* Host=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    if (!Host || !Host->GetPawn()) return;
    if (!HasAuthority())
    {
        if (IsGarage()) return;
        if (IsTraining())
        {
            static bool SawLock=false;
            if (!SawLock && ClosedRoutes && Safes::Running(*this,0))
            {
                ensureAlways(RouteShutters[0]->IsCollisionEnabled() && !EscapeDoor->IsCollisionEnabled());
                UE_LOG(LogTemp,Display,TEXT("Guest verified drill and reroute"));
                SawLock=true;
            }
            if (TrainingDoor>ReviewIndex && TrainingDoor>0)
            {
                ReviewIndex=TrainingDoor;
                ensureAlways(!TrainingDoors[TrainingDoor-1]->IsCollisionEnabled());
                UE_LOG(LogTemp,Display,TEXT("Training guest opened %d"),TrainingDoor);
            }
            return;
        }
        auto* Local=Cast<ACoopOperator>(Host->GetPawn());
        if (Local && CanInspect(*Local) && ReviewIndex<0)
        {
            Host->ServerUse();
            ReviewIndex=0;
            UE_LOG(LogTemp,Display,TEXT("Slice guest inspected artifact"));
        }
        if (ReleasedAt>0 && bDoorApplied && !bLeaving && ReviewIndex<1)
        {
            ReviewIndex=1;
            UE_LOG(LogTemp,Display,TEXT("Slice guest unlocked deadline=%.2f"),Deadline);
        }
        return;
    }
    const int Count=GetNetMode()==NM_Standalone?1:4;
    TArray<ADock04Controller*> Crew{Host};
    for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        if (*It!=Host) Crew.Add(*It);
    if (Crew.Num()!=Count || PlayerArray.Num()!=Count) return;
    for (auto* Member:Crew)
        if (!Member->GetPawn() || !Member->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
    static int Trip=0;
    static int StepIndex=0;
    static int StepFrames=0;
    if (++StepFrames<20) return;
    StepFrames=0;
    auto* Op=CastChecked<ACoopOperator>(Host->GetPawn());
    auto* Peer=CastChecked<ACoopOperator>(Crew.Last()->GetPawn());
    auto Move=[](ADock04Controller* PC,FVector P)
    {
        ensureAlways(PC->GetPawn()->TeleportTo(P,FRotator::ZeroRotator));
    };
    auto Down=[](ADock04Controller* Victim)
    {
        for (int I=0;I<9;++I) Victim->GuardHit();
        ensureAlways(CastChecked<ACoopOperator>(Victim->GetPawn())->Life==1);
    };
    const bool Tutorial=FParse::Param(FCommandLine::Get(),TEXT("TutorialCheck"));
    if (IsGarage())
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceReload")))
        {
            if (StepIndex!=0) return;
            for (auto* Member:Crew)
            {
                auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Member->AccountSlot,0));
                const int UnusedPick=Member==Host?0:HQ::PickKit;
                if (Tutorial)
                {
                    if (!ensureAlways(Bank && Bank->bTrained && Bank->Receipts.Num()==2 &&
                        Member->Balance==TrainingAward-600 && Member->Stock==(3|UnusedPick) && Member->Kit==(3|UnusedPick))) return;
                    continue;
                }
                if (!ensureAlways(Bank && Bank->Receipts.Num()==6 && Member->Balance==94000/Count-4100 &&
                    Member->Stock==(137|UnusedPick) && Member->Kit==(9|UnusedPick))) return;
            }
            UE_LOG(LogTemp,Display,TEXT("Slice restart verified players=%d receipts=%d cash=%lld"),Count,Tutorial?2:6,Host->Balance);
            StepIndex=9;
            return;
        }
        if (StepIndex!=0) return;
        const int ExpectedCash=Tutorial?(Trip==2?TrainingAward-600:Trip?TrainingAward:0):Trip==0?0:Trip==1?18000/Count:(Trip==6?94000:Trip==5?70000:52000)/Count-2600-(Trip>=3?600:0);
        for (int I=0;I<Count;++I)
        {
            auto* Member=Crew[I];
            if (!ensureAlways(Member->Balance==ExpectedCash && !Member->bBankError)) return;
            if (Tutorial && Trip==1)
            {
                Move(Member,{-285,-395,92});
                Member->ServerStation(2,6);
                ensureAlways(Member->Balance==TrainingAward-600 && (Member->Kit&HQ::PickKit));
            }
            if (!Tutorial && (Trip==1 || Trip==2 || Trip==6))
            {
                Move(Member,{-285,-395,92});
                Member->ServerStation(2,Trip==6?0:4);
                ensureAlways(Member->Kit==(Trip==1?131:Trip==2?3:(9|(Member==Host?0:HQ::PickKit))));
                if (Trip==2)
                {
                    Member->ServerStation(2,6);
                    ensureAlways((Member->Kit&HQ::PickKit)==HQ::PickKit);
                    Member->ServerStation(2,6); // Stash the pick before the missed extraction.
                    ensureAlways(!(Member->Kit&HQ::PickKit) && Member->Balance==ExpectedCash-600);
                }
            }
            if (!Tutorial && Trip==4)
            {
                ensureAlways((Member->Stock&HQ::PickKit)==HQ::PickKit);
                Move(Member,{-285,-395,92});
                Member->ServerStation(2,6);
                ensureAlways((Member->Kit&HQ::PickKit)==HQ::PickKit);
            }
            Move(Member,{-620.,-225.+150*I,92});
        }
        if (Trip==(Tutorial?2:6))
        {
            UE_LOG(LogTemp,Display,TEXT("Slice loop verified players=%d cash=%lld"),Count,Host->Balance);
            StepIndex=9;
            return;
        }
        Move(Host,{-380,225,92});
        if (Tutorial && !Trip && Count==1)
        {
            Host->SetGaragePanel(3);
            FScreenshotRequest::RequestScreenshot(TEXT("KillhousePlan.png"),true,false);
        }
        Host->ServerStation(3,Tutorial?0:Trip>=4?Trip-2:Trip%2);
        for (int I=0;I<Count;++I)
        {
            Move(Crew[I],{16,-210,92});
            Crew[I]->ServerStation(4,0);
            Move(Crew[I],{-620.,-225.+150*I,92});
        }
        ensureAlways(ReadyCount==Count);
        Move(Host,{16,-210,92});
        StepIndex=1;
        Host->ServerStation(4,1);
        return;
    }
    if (Tutorial && StepIndex==1)
    {
        if (!ensureAlways(IsTraining() && Op->WeaponSlot==1 && TrainingDoors.Num()==3)) return;
        ensureAlways(!ActiveBoxes(*this));
        Host->ServerDepart();
        ensureAlways(!bLeaving);
        StepIndex=10;
        return;
    }
    if (Tutorial && StepIndex>=10 && StepIndex<=12)
    {
        const int I=StepIndex-10;
        const auto P=Killhouse::Door(I);
        const bool Closed=GetWorld()->LineTraceTestByChannel(P-FVector(60,0,0),P+FVector(60,0,0),ECC_Visibility);
        if (TrainingDoor==I && LessonUntil>0)
        {
            ensureAlways(Closed && ActiveBoxes(*this)==0);
            if (I==1 && Trip && !bSecurityOff)
            {
                Move(Host,{-2110,-2160,92});
                Host->ServerUse();
                ensureAlways(bSecurityOff);
            }
            if (!Trip && Count==1 && LessonUntil-GetServerWorldTimeSeconds()>6 && LessonUntil-GetServerWorldTimeSeconds()<6.72)
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("TrainingBrief%d.png"),I),true,false);
            return;
        }
        if (TrainingDoor==I)
        {
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            {
                if (It->bDown) continue;
                const auto Head=It->Body->GetSocketLocation(TEXT("head"));
                Host->SetControlRotation((Head-Op->EyePosition()).Rotation());
                if (!Trip && Count==1 && !Op->Shots)
                    FScreenshotRequest::RequestScreenshot(TEXT("TrainingGuard.png"),true,false);
                Op->ServerTrigger(true);
                Op->ServerTrigger(false);
                if (Op->Shots>5 && !It->bDown)
                {
                    const auto Offset=(Op->GetActorLocation()-It->GetActorLocation()).GetSafeNormal2D()*180;
                    auto Point=It->GetActorLocation()+Offset;
                    Point.Z=92;
                    Move(Host,Point);
                }
                return;
            }
            return;
        }
        if (!ensureAlways(!Closed && TrainingDoor==I+1)) return;
        if (I<2)
        {
            Move(Host,{P.X+220,P.Y,92});
            Host->SetControlRotation(FRotator::ZeroRotator);
        }
        else
        {
            // Isolate the camera from earlier gunfire in the loud exercise.
            if (!Trip) { SecurityLevel=0; EscalateAt=0; Host->WatchedSince=-1; }
            Move(Host,{-350,-1900,92});
            Host->SetControlRotation({-17,0,0});
        }
        ++StepIndex;
        return;
    }
    if (Tutorial && StepIndex==13)
    {
        if (!ensureAlways(Op->ConfirmedHits>=2 && !BoxUnlocked(*this,0) && NearbyFinds(*this,*Op).IsEmpty() &&
            bool(Host->Kit&HQ::PickKit)==bool(Trip))) return;
        Host->ServerPack(FirstFind+2,false);
        ensureAlways(!Finds[2].Holder);
        if (Trip)
        {
            Host->ServerUse();
            Host->ServerUse(); // Deliberately miss at phase zero.
            ensureAlways(!OpenSafes && (Host->Kit&Host->Stock&HQ::PickKit));
        }
        else
        {
            if (SecurityLevel<2)
            {
                if (Count==1 && Host->WatchedSince>=0)
                    FScreenshotRequest::RequestScreenshot(TEXT("TrainingCamera.png"),true,false);
                return;
            }
            ensureAlways(Host->WatchedSince<0 || GetServerWorldTimeSeconds()-Host->WatchedSince>=Safes::Detection);
            UE_LOG(LogTemp,Display,TEXT("Training camera alarm verified"));
            SecurityLevel=0;
            EscalateAt=0;
            Host->ServerUse();
            ensureAlways(Host->DialBox<0 && !OpenSafes);
            Host->ServerDrill();
            ensureAlways(SecurityLevel==2 && !OpenSafes && DrillEnds[0]>GetServerWorldTimeSeconds()+21);
            const float End=DrillEnds[0];
            Host->ServerUse();
            Host->ServerDrill();
            ensureAlways(!OpenSafes && DrillEnds[0]==End && Host->DialBox<0);
            Host->SetControlRotation({-15,180,0});
            if (Count==1) FScreenshotRequest::RequestScreenshot(TEXT("TrainingDefense.png"),true,false);
        }
        ++StepIndex;
        return;
    }
    if (Tutorial && StepIndex==17)
    {
        if (!Host->Identified.Contains(FirstFind+3)) return;
        StepIndex=14;
    }
    if (Tutorial && StepIndex==14)
    {
        if (!Trip && Safes::Running(*this,0))
        {
            ensureAlways(!OpenSafes && NearbyFinds(*this,*Op).IsEmpty());
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            {
                if (It->bDown || !It->Reports) continue;
                const auto Head=It->Body->GetSocketLocation(TEXT("head"));
                if (!It->Clear(Head,Op->EyePosition(),Op)) continue;
                Host->SetControlRotation((Head-Op->EyePosition()).Rotation());
                if (Count==1) FScreenshotRequest::RequestScreenshot(TEXT("TrainingAttack.png"),true,false);
                Op->ServerTrigger(true);
                Op->ServerTrigger(false);
                break;
            }
            if (ClosedRoutes && Count==1 && DrillEnds[0]-GetServerWorldTimeSeconds()>8)
                FScreenshotRequest::RequestScreenshot(TEXT("TrainingReroute.png"),true,false);
            return;
        }
        if (!Trip && !Host->Identified.Contains(FirstFind+3))
        {
            if (!ClosedRoutes || !bBackupSent) return;
            if (!Host->Identified.Contains(FirstFind) && StepIndex==14)
            {
                const auto Clear=[&](FVector P)
                {
                    P.Z=96;
                    // Measure the shutter and surrounding geometry independently of
                    // responders crossing the opening during the drill.
                    FCollisionQueryParams Geometry(NAME_None,false,Op);
                    for (TActorIterator<ADockGuard> It(GetWorld());It;++It) Geometry.AddIgnoredActor(*It);
                    return !GetWorld()->SweepTestByChannel(P-FVector(165,0,0),P+FVector(165,0,0),
                        FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeCapsule(39,89),
                        Geometry);
                };
                ensureAlways(!Clear(Killhouse::Door(2)) && Clear(Killhouse::Bypass));
                int RespondersFiring=0;
                for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
                {
                    if (It->Post<14) continue;
                    RespondersFiring+=It->Reports>0;
                    UE_LOG(LogTemp,Display,TEXT("Responder post=%d shots=%d location=%s"),It->Post,It->Reports,*It->GetActorLocation().ToCompactString());
                }
                UE_LOG(LogTemp,Display,TEXT("Training exit verified responders=%d fired=%d"),DrillPushes[0],RespondersFiring);
                ensureAlways(DrillPushes[0]==3 && RespondersFiring>=2);
                Host->ServerUse();
                StepIndex=17;
            }
            return;
        }
        if (Trip && !BoxUnlocked(*this,0))
        {
            if (!ensureAlways(Host->DialBox==0)) return;
            if (Count==1 && GetServerWorldTimeSeconds()-Host->DialStart<1) FScreenshotRequest::RequestScreenshot(TEXT("TrainingDial.png"),true,false);
            if (FMath::Abs(Safes::Phase(GetServerWorldTimeSeconds(),Host->DialStart)-.5f)<.17)
                Host->ServerUse();
            return;
        }
        if (!ensureAlways(ReachableBox(*this,*Op)==0 && NearbyFinds(*this,*Op).Num()==4)) return;
        if (!Host->Identified.Contains(FirstFind+3)) return;
        if (!Trip && Count==1) FScreenshotRequest::RequestScreenshot(TEXT("TrainingBox.png"),true,false);
        ++StepIndex;
        return;
    }
    if (Tutorial && StepIndex==15)
    {
        Host->ServerPack(FirstFind,false);
        Host->ServerPack(FirstFind+1,false);
        Host->ServerPack(FirstFind+2,false);
        Host->ServerPack(FirstFind+3,false);
        Host->SetPacking(false);
        if (!ensureAlways(Finds[2].Type==Killhouse::Bills && Finds[2].Holder==Op &&
            Finds[0].Holder==Op && !Finds[1].Holder && PackLoad(*this,*Op)==11)) return;
        if (Trip)
        {
            ensureAlways(!SecurityLevel && bSecurityOff && !((Host->Kit|Host->Stock)&HQ::PickKit));
            for (auto* Member:Crew)
                if (Member!=Host) ensureAlways(Member->Kit&Member->Stock&HQ::PickKit);
        }
        else
        {
            ensureAlways(SecurityLevel>=2);
            if (!bBackupSent) { StepIndex=16; return; }
        }
        UE_LOG(LogTemp,Display,TEXT("Safe verified drill=%d security=%d pack=11"),!Trip,SecurityLevel);
        StepIndex=3;
        return;
    }
    if (Tutorial && StepIndex==16)
    {
        if (!bBackupSent) return;
        ensureAlways(SecurityLevel==3);
        UE_LOG(LogTemp,Display,TEXT("Safe verified drill=1 security=3 pack=11"));
        StepIndex=3;
        return;
    }
    if (StepIndex==1)
    {
        TickEscape();
        auto Use=[&](FVector P){ Move(Host,P); Host->CheckUse(); };
        if (Trip==0 || Trip==2 || Trip==4)
        {
            const int Index=Trip==4?9:2;
            const auto Position=BoxLocation(*this,Index);
            Move(Host,Position+FVector(Index==2?155:-155,0,6));
            if (Trip==2 && Safes::Running(*this,Index)) return;
            if (!BoxUnlocked(*this,Index))
            {
                ensureAlways(Safes::Nearby(*this,*Op)==Index && ReachableBox(*this,*Op)==INDEX_NONE);
                if (Trip!=4)
                {
                    Host->ServerUse();
                    ensureAlways(Host->DialBox<0 && !OpenSafes);
                }
                if (Trip==2)
                {
                    Host->ServerDrill();
                    ensureAlways(Safes::Running(*this,Index));
                    return;
                }
            }
            if (Trip==0 || Trip==4)
            {
                SecurityLevel=3;
                UpdateShutters();
                auto Blocked=[&](double X,double Y)
                {
                    return GetWorld()->SweepTestByChannel({X-96,Y,96},{X+96,Y,96},FQuat::Identity,
                        ECC_Visibility,FCollisionShape::MakeCapsule(39,89));
                };
                ensureAlways(ClosedRoutes==3 && Blocked(0,0) && Blocked(6000,-6400) &&
                    !Blocked(0,1200) && !Blocked(11000,-6400));
                SecurityLevel=0;
                UpdateShutters();
                ensureAlways(!ClosedRoutes && !Blocked(0,0) && !Blocked(6000,-6400));
                UE_LOG(LogTemp,Display,TEXT("Contract reroute verified trip=%d"),Trip);
            }
            if (Trip==4)
            {
                ensureAlways(!BoxUnlocked(*this,Index));
                Host->ServerUse();
                ensureAlways(Host->DialBox==Index);
                Host->DialStart=GetServerWorldTimeSeconds()-Safes::Cycle*.5f;
                Host->ServerUse();
                ensureAlways(!((Host->Kit|Host->Stock)&HQ::PickKit));
                Host->SetPacking(false);
                Move(Host,BoxLocation(*this,2)+FVector(155,0,6));
                Host->ServerUse();
                ensureAlways(!BoxUnlocked(*this,2) && Host->DialBox==INDEX_NONE);
                Move(Host,Position+FVector(-155,0,6));
            }
            if (Trip) ensureAlways(BoxUnlocked(*this,Index) && ReachableBox(*this,*Op)==Index);
            Host->SetPacking(false);
            UE_LOG(LogTemp,Display,TEXT("Live safe verified trip=%d box=%d tools=%d"),Trip,Index,Host->Kit&HQ::PickKit);
        }
        if (Trip>=4)
        {
            const bool Depot=Trip==4;
            if (!ensureAlways(Contract==Trip-1 && Route==(Depot?1:2) && !Shipment->IsVisible())) return;
            auto Closed=[&](double X,double Y)
            {
                return GetWorld()->LineTraceTestByChannel({X,Y-75,120},{X,Y+75,120},ECC_Visibility);
            };
            ensureAlways(Closed(-1000,-3290)==Depot && Closed(-1000,2490)!=Depot &&
                Closed(8700,-4400)==Depot && !Closed(4300,Depot?-3290:2490));
            Use({9850,-6400,92});
            ensureAlways(!Carrier && !Progress);
            Use({3550,-1180,92});
            Use(Depot?FVector(4450,-7450,92):FVector(7850,6450,92));
            if (!ensureAlways(Progress==(ManifestRead|CodeFound))) return;
            if (Depot)
            {
                Use({9850,-6400,92});
                if (!ensureAlways(Carrier==Op)) return;
                Move(Host,Dock04::LoadingPoint());
                Host->ServerDepart();
                ensureAlways(!bLeaving);
                StepIndex=3;
            }
            else
            {
                Move(Host,{6460,570,342});
                TickUplink();
                ensureAlways(UploadStart>=0);
                Move(Host,Dock04::LoadingPoint());
                TickUplink();
                Host->ServerDepart();
                ensureAlways(UploadStart<0 && !bLeaving && !CargoValue());
                Move(Host,{6460,570,342});
                StepIndex=6;
            }
            return;
        }
        Use({3550,-1180,92});
        Use({5250.+1300*Bay,-2240,92});
        Use({6860,2160,92});
        Use(Route==1?FVector(4450,-7450,92):FVector(7850,6450,92));
        ensureAlways(Progress==23);
        Use({12410,0,92});
        ensureAlways(Carrier==Op && CargoValue()==0);
        if (!Trip) { StepIndex=3; return; }
        Host->ServerPack(uint8(EJob::Cash),false,Rotated,true);
        Host->GuardHit();
        Op->Magazines[0]=6;
        Op->Reserve[0]=12;
        Op->ForceNetUpdate();
        if (Count==4 && Trip>=2)
        {
            Move(Crew.Last(),{720,0,92});
            Down(Crew.Last());
            Peer->BleedEnd=GetServerWorldTimeSeconds()-.01;
            TickSurvival(0);
            ensureAlways(Peer->Life==2);
        }
        Move(Host,{6460,570,342});
        if (Count==4) Move(Crew[1],{12425,350,92});
        else
        {
            Move(Host,{12425,350,92});
            Host->ServerUse();
            Move(Host,{6460,570,342});
        }
        StepIndex=2;
        return;
    }
    if (StepIndex==2)
    {
        if (!InRift() || ExitLocked() || RiftAge()<14) return;
        if (!ensureAlways(bSealed && Host->Health==88 && Op->Magazines[0]==6 && Op->Reserve[0]==12 &&
            Carrier==Op && (Count==1 || Trip<2 || Peer->Life==2))) return;
        Move(Host,{935,235,92});
        Host->ServerPack(uint8(EJob::Specimen),false);
        if (!ensureAlways(HasBonus(Op) && PackLoad(*this,*Op)==12)) return;
        UE_LOG(LogTemp,Display,TEXT("Slice carry verified trip=%d hp=%d ammo=%d reserve=%d dead=%d"),Trip,Host->Health,Op->Magazines[0],Op->Reserve[0],Peer->Life==2);
        StepIndex=3;
        return;
    }
    if (StepIndex==6)
    {
        if (!(Progress&Delivered)) return;
        StepIndex=3;
    }
    if (StepIndex==3)
    {
        for (int I=1;I<Count;++I)
        {
            if (CastChecked<ACoopOperator>(Crew[I]->GetPawn())->Life) continue;
            Move(Crew[I],Dock04::VanRear+FVector(330.,(I-2)*150.,92));
        }
        Move(Host,Dock04::LoadingPoint());
        Host->ServerUse();
        if (!Tutorial && Trip>0 && Trip<4) Host->ServerUse();
        ensureAlways(CargoValue()==(Tutorial?TrainingAward:Trip==5?24000:Trip==4 || !Trip?18000:34000));
        Host->ServerDepart();
        if (!ensureAlways(bLeaving)) return;
        StepIndex=4;
        return;
    }
    if (StepIndex==4)
    {
        if (Trip==2 || Trip==3)
            for (int I=0;I<Count;++I)
            {
                if (CastChecked<ACoopOperator>(Crew[I]->GetPawn())->Life) continue;
                Move(Crew[I],{720.+I*190,0,92});
                if (Trip==3) Down(Crew[I]);
            }
        Deadline=GetServerWorldTimeSeconds()-.01f;
        TickEscape();
        if (!ensureAlways(Outcome==(Trip==3?2:Trip==2?3:1))) return;
        for (auto* Member:Crew)
        {
            const int64 After=Member->Balance;
            Member->SettleRaid(*this);
            if (!ensureAlways(!Member->bBankError && Member->Balance==After &&
                Member->Payout==(Tutorial?(Trip?0:TrainingAward):(Trip==2 || Trip==3)?0:CargoValue()/Count))) return;
        }
        UE_LOG(LogTemp,Display,TEXT("Slice settlement verified trip=%d outcome=%d cargo=%d award=%d"),Trip,Outcome,CargoValue(),Host->Payout);
        StepIndex=5;
        return;
    }
    if (StepIndex==5)
    {
        ++Trip;
        StepIndex=0;
        GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"))+
            (Count==4?TEXT("?listen"):TEXT("")),true);
    }
}
