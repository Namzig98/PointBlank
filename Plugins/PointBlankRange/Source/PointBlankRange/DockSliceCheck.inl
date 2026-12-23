#include "DockBank.h"

// Keep the same script, movements and HUD during a capture-free pacing pass.
static void SliceFrame(const FString& Name,bool UI,bool Suffix)
{
    static const bool Skip=FParse::Param(FCommandLine::Get(),TEXT("SliceNoCaptures"));
    if (!Skip) FScreenshotRequest::RequestScreenshot(Name,UI,Suffix);
}

// Only used by -Dock04Check -NightCheck -SliceSession in a disposable process.
// Test the real return to the Garage between contracts without changing profiles.
namespace SliceSession { static bool AfterTraining=false; }

// Use the same sight traces and trigger input as the live warehouse driver.
static bool CheckRaidContact(ADock04Controller& PC,ACoopOperator& Op,double Now,bool ReturnFire=false);

#if WITH_EDITOR
// Replay the solo Tutorial's bag controls on a searched lockbox. The rifle
// case spans four cells. Return it to its original slot for the capacity test.
static bool CheckTrainingBag(ADock04State& State,ADock04Controller& PC,ACoopOperator& Op)
{
    if (!ensureAlways(PC.bPacking && State.Finds.IsValidIndex(1) && PackRows(Op)==3)) return false;
    const auto& Item=State.Finds[1];
    const FVector2D Case(BoxX+PackCellPitch/2,BoxY+3*PackCellPitch+PackCellPitch/2);
    const FVector2D Bag(GridX+PackCellPitch/2,PackTop(PackRows(Op))+PackCellPitch/2);
    const FVector2D Across(PackCellPitch,0),Down(0,PackCellPitch);
    auto Drag=[&](FVector2D From,FVector2D To)
    {
        PC.PackPointer(From,true,false);
        PC.PackPointer(To,false,true);
    };
    // Grip the second cell. Turning swaps that offset and the tall case no
    // longer fits. Releasing must leave the item available in the box.
    PC.PackPointer(Case+Across,true,false);
    FInputKeyEventArgs Key;
    Key.Key=EKeys::R;
    Key.Event=IE_Pressed;
    const bool RotatedByKey=PC.InputKey(Key);
    if (!ensureAlways(PC.DragItem==FirstFind+1 && RotatedByKey && PC.bRotateItem &&
        PC.GrabCell==FIntPoint(0,1))) return false;
    PC.PackPointer(Bag+Down,false,true);
    if (!ensureAlways(!PC.DragItem && !Item.Holder && Item.Drop.IsZero() && Item.BoxCell==12)) return false;

    Drag(Case+Across,Bag+Across);
    if (!ensureAlways(Item.Holder==&Op && Item.Cell==0 && PackLoad(State,Op)==4)) return false;
    Drag(Bag,Bag+Down);
    if (!ensureAlways(Item.Holder==&Op && Item.Cell==4)) return false;
    Drag(Bag+Down,Case);
    if (!ensureAlways(!Item.Holder && Item.Drop.IsZero() && Item.BoxId==0 && Item.BoxCell==12)) return false;

    PC.PackPointer(Case,true,false,true); // Ctrl-click
    if (!ensureAlways(!PC.DragItem && Item.Holder==&Op && Item.Cell==0)) return false;
    Drag(Bag,FVector2D(810,420)); // Open space between the bag and the box
    if (!ensureAlways(!Item.Holder && !Item.Drop.IsZero() && PackLoad(State,Op)==0)) return false;
    PC.PackPointer({NearbyX+260,160},true,false); // Next page, ground loot
    if (!ensureAlways(PC.LootPage==1)) return false;
    Drag({BoxX+30,BoxY+30},Bag);
    PC.PackInput(); // Refresh the page after picking up the last loose item.
    if (!ensureAlways(Item.Holder==&Op && Item.Drop.IsZero() && PC.LootPage==0)) return false;
    Drag(Bag,Case);
    if (!ensureAlways(!Item.Holder && Item.Drop.IsZero() && Item.BoxCell==12 && PackLoad(State,Op)==0)) return false;
    UE_LOG(LogTemp,Display,TEXT("Tutorial bag verified rotation, move, return, quick take, floor and recovery"));
    return true;
}
#endif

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
        return;
    }
    const int Count=GetNetMode()==NM_Standalone?1:4;
    TArray<ADock04Controller*> Crew{Host};
    for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        if (*It!=Host) Crew.Add(*It);
    if (Crew.Num()!=Count || PlayerArray.Num()!=Count) return;
    for (auto* Member:Crew)
        if (!Member->CanPlay() || !Member->GetPawn() || !Member->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
    static int Trip=0;
    static int StepIndex=0;
    static int StepFrames=0;
    // Hold presentation steps for the existing captures. Feed the walk every tick.
    if (StepIndex!=3 && ++StepFrames<20) return;
    StepFrames=0;
    auto* Op=CastChecked<ACoopOperator>(Host->GetPawn());
    if (IsTraining() && (Outcome>1 || (Op->Life && StepIndex!=4 && StepIndex!=5)))
    {
        UE_LOG(LogTemp,Error,TEXT("Tutorial driver stopped trip=%d step=%d hp=%d life=%d outcome=%d shots=%d hits=%d"),
            Trip,StepIndex,Host->Health,Op->Life,Outcome,Op->Shots,Op->ConfirmedHits);
        return;
    }
    auto Move=[](ADock04Controller* PC,FVector P)
    {
        ensureAlways(PC->GetPawn()->TeleportTo(P,FRotator::ZeroRotator));
    };
    if (IsGarage())
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("SliceReload")))
        {
            if (StepIndex!=0) return;
            for (auto* Member:Crew)
            {
                auto* Bank=Cast<UDockBank>(UGameplayStatics::LoadGameFromSlot(Member->AccountSlot,0));
                const int UnusedPick=Member==Host?0:HQ::PickKit;
                if (!ensureAlways(Member->Presets[0]==3 && Member->Presets[1]==(3|HQ::PickKit))) return;
                // A template must not create another copy of a consumed pick.
                Member->ServerGear(EDockGearAction::ApplyPreset,1);
                if (!ensureAlways(Bank && Bank->bTrained && Bank->Receipts.Num()==2 &&
                    Member->Balance==TrainingAward-600 && Member->Stock==(3|UnusedPick) && Member->Kit==(3|UnusedPick))) return;
            }
            UE_LOG(LogTemp,Display,TEXT("Slice restart verified players=%d receipts=%d cash=%lld"),Count,2,Host->Balance);
            StepIndex=9;
            return;
        }
        if (StepIndex!=0) return;
        if (!Trip && Count==1)
        {
            // Keep the planning board open through presentation. Issuing the
            // travel request on the capture frame used to record a blank sky.
            static int Planning=0;
            if (!Planning)
            {
                Move(Host,{-380,225,92});
                Host->SetGaragePanel(3);
                ++Planning;
                return;
            }
            if (Planning==1)
            {
                SliceFrame(TEXT("KillhousePlan.png"),true,false);
                ++Planning;
                return;
            }
            Host->SetGaragePanel(0);
        }
        const int ExpectedCash=Trip==2?TrainingAward-600:Trip?TrainingAward:0;
        for (int I=0;I<Count;++I)
        {
            auto* Member=Crew[I];
            if (!ensureAlways(Member->Balance==ExpectedCash && !Member->bBankError)) return;
            if (!Trip) Member->ServerGear(EDockGearAction::SavePreset,0);
            if (Trip==1)
            {
                Move(Member,{-285,-395,92});
                Member->ServerStation(2,5);
                Member->ServerGear(EDockGearAction::SavePreset,1);
                ensureAlways(Member->Balance==TrainingAward-600 && (Member->Kit&HQ::PickKit));
            }
            Move(Member,{-620.,-225.+150*I,92});
        }
        if (Trip==2)
        {
            UE_LOG(LogTemp,Display,TEXT("Slice loop verified players=%d cash=%lld"),Count,Host->Balance);
            StepIndex=9;
            return;
        }
        Move(Host,{-380,225,92});
        Host->ServerStation(3,0);
        ensureAlways(Contract==5);
        for (int I=0;I<Count;++I)
        {
            Move(Crew[I],{16,-210,92});
            Crew[I]->ServerReady(PlanRevision,Crew[I]->Kit,true);
            Move(Crew[I],{-620.,-225.+150*I,92});
        }
        ensureAlways(ReadyCount==Count);
        Move(Host,{16,-210,92});
        StepIndex=1;
        Host->ServerStation(4,1);
        return;
    }
    if (StepIndex==1)
    {
        if (!ensureAlways(IsTraining() && Op->WeaponSlot==1 && TrainingDoors.Num()==3)) return;
        ensureAlways(!ActiveBoxes(*this));
        Host->ServerDepart();
        ensureAlways(!bLeaving);
        StepIndex=10;
        return;
    }
    if (StepIndex>=10 && StepIndex<=12)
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
                SliceFrame(FString::Printf(TEXT("TrainingBrief%d.png"),I),true,false);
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
                    SliceFrame(TEXT("TrainingGuard.png"),true,false);
                Op->DebugFireOnce();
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
    if (StepIndex==13)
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
                    SliceFrame(TEXT("TrainingCamera.png"),true,false);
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
            if (Count==1) SliceFrame(TEXT("TrainingDefense.png"),true,false);
        }
        ++StepIndex;
        return;
    }
    if (StepIndex==17)
    {
        if (!Host->Identified.Contains(FirstFind+3)) return;
        StepIndex=14;
    }
    if (StepIndex==14)
    {
        if (!Trip && Safes::Running(*this,0))
        {
            ensureAlways(!OpenSafes && NearbyFinds(*this,*Op).IsEmpty());
            // A responder can lean round the door jamb with the head joint
            // still behind cover. Aim from the shooter's eye and require the
            // actual shot trace to reach an exposed part of that responder.
            const FVector Eye=Op->EyePosition();
            const FCollisionQueryParams Query(NAME_None,false,Op);
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            {
                if (It->bDown || !It->Reports) continue;
                const FVector Head=It->Body->GetSocketLocation(TEXT("head"));
                FVector Aim=FVector::ZeroVector;
                for (const FVector& Target : {Head+FVector(0,0,5),Head,
                    It->Body->GetSocketLocation(TEXT("neck_01")), It->Body->GetSocketLocation(TEXT("spine_05")),
                    It->Body->GetSocketLocation(TEXT("clavicle_l")), It->Body->GetSocketLocation(TEXT("clavicle_r")),
                    It->Body->GetSocketLocation(TEXT("spine_03"))})
                {
                    FHitResult Hit;
                    GetWorld()->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility,Query);
                    if (Hit.GetComponent()!=It->Body || Hit.BoneName.IsNone()) continue;
                    Aim=Target-Eye;
                    break;
                }
                if (Aim.IsNearlyZero()) continue;
                Host->SetControlRotation(Aim.Rotation());
                if (Count==1) SliceFrame(TEXT("TrainingAttack.png"),true,false);
                if (!Op->Ammo() && Op->WeaponSlot) Op->SelectWeapon(0);
                else Op->DebugFireOnce();
                break;
            }
            if (ClosedRoutes && Count==1 && DrillEnds[0]-GetServerWorldTimeSeconds()>8)
                SliceFrame(TEXT("TrainingReroute.png"),true,false);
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
            if (Count==1 && GetServerWorldTimeSeconds()-Host->DialStart<1) SliceFrame(TEXT("TrainingDial.png"),true,false);
            if (FMath::Abs(Safes::Phase(GetServerWorldTimeSeconds(),Host->DialStart)-.5f)<.17)
                Host->ServerUse();
            return;
        }
        if (!ensureAlways(ReachableBox(*this,*Op)==0 && NearbyFinds(*this,*Op).Num()==4)) return;
        if (!Host->Identified.Contains(FirstFind+3)) return;
        if (!Trip && Count==1) SliceFrame(TEXT("TrainingBox.png"),true,false);
        ++StepIndex;
        return;
    }
    if (StepIndex==15)
    {
#if WITH_EDITOR
        if (!Trip && Count==1 && FParse::Param(FCommandLine::Get(),TEXT("SliceCheck")) &&
            !CheckTrainingBag(*this,*Host,*Op)) return;
#endif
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
    if (StepIndex==16)
    {
        if (!bBackupSent) return;
        ensureAlways(SecurityLevel==3);
        UE_LOG(LogTemp,Display,TEXT("Safe verified drill=1 security=3 pack=11"));
        StepIndex=3;
        return;
    }
    if (StepIndex==3)
    {
        // A sweep at the shutter alone misses blocked approaches, corners and
        // the final walk between the original crew starts at the van.
        const FVector Gate=Trip?Killhouse::Door(2):Killhouse::Bypass;
        const FVector2D Route[]={
            {Gate.X+190,Gate.Y},{Gate.X-190,Gate.Y},{-1120,-1600},
            {-2480,-1600},{-2480,-2200},{-3310,-2200},{-3500,-1900},
            FVector2D(Dock04::LoadingPoint())
        };
        static int Way=0;
        static double Started=0,Since=0;
        static FVector Previous;
        static bool Crossed=false;
        const double Now=GetServerWorldTimeSeconds();
        const FVector Here=Op->GetActorLocation();
        if (!Started)
        {
            if (!ensureAlways(Here.X>Gate.X && ReachableBox(*this,*Op)==0 && !Host->bPacking)) return;
            Previous=Here;
            Started=Since=Now;
        }
        if (!ensureAlways(Finds[2].Holder==Op && !LoadedCount() && Op->GetCapsuleComponent()->IsCollisionEnabled())) return;
        if (Previous.X>Gate.X && Here.X<=Gate.X)
        {
            if (!ensureAlways(FMath::Abs(Here.Y-Gate.Y)<65. && bool(ClosedRoutes)==!Trip &&
                EscapeDoor->IsCollisionEnabled()==bool(Trip) && RouteShutters[0]->IsCollisionEnabled()==!Trip)) return;
            Crossed=true;
        }
        Previous=Here;
        const FVector Delta=FVector(Route[Way],0)-Here;
        if (Now-Since>12.)
        {
            UE_LOG(LogTemp,Error,TEXT("Tutorial walk blocked trip=%d way=%d at %s toward %s hp=%d"),
                Trip,Way,*Here.ToString(),*Route[Way].ToString(),Host->Health);
            StepIndex=90;
            return;
        }
        if (Delta.Size2D()>10.)
        {
            const FVector Direction=Delta.GetSafeNormal2D();
            if (!CheckRaidContact(*Host,*Op,Now)) Host->SetControlRotation(Direction.Rotation());
            Op->AddMovementInput(Direction,FMath::Min(1.,Delta.Size2D()/49.));
            return;
        }
        Since=Now;
        if (++Way<UE_ARRAY_COUNT(Route)) return;
        Way=0;
        if (!ensureAlways(Crossed && AtVan(*Op) && (!Trip || (!SecurityLevel && bSecurityOff)))) return;
        // Move only the guests, after the host has cleared the loading lane.
        for (int I=1;I<Count;++I)
        {
            if (CastChecked<ACoopOperator>(Crew[I]->GetPawn())->Life) continue;
            Move(Crew[I],Dock04::VanRear+FVector(330.,(I-2)*150.,92));
        }
        Host->ServerUse();
        if (!ensureAlways(Finds[2].Stowed && !Finds[2].Holder && CargoValue()==TrainingAward)) return;
        UE_LOG(LogTemp,Display,TEXT("Tutorial walked trip=%d exit=%s bills=1 seconds=%.2f hp=%d at %s"),
            Trip,Trip?TEXT("main"):TEXT("side"),Now-Started,Host->Health,*Here.ToString());
        Started=0;
        Crossed=false;
        if (!Trip && Count==4 && FParse::Param(FCommandLine::Get(),TEXT("TutorialView")))
        {
            // From the middle guest, the side guest is 150 cm away and the host about 190.
            // Restore both before replication so the capture still has one real rescue.
            auto* SideGuest=CastChecked<ACoopOperator>(Crew[1]->GetPawn());
            if (!ensureAlways(!SideGuest->Life && !SideGuest->RescueEnd && !Op->RescueEnd)) return;
            Op->Life=SideGuest->Life=1;
            Op->RescueEnd=SideGuest->RescueEnd=Now+25.f;
            const bool PickedNearest=Crew[2]->FindReviveTarget()==SideGuest;
            SideGuest->RescueEnd=Now-.1;
            const bool SkippedExpired=Crew[2]->FindReviveTarget()==Op;
            Op->Life=SideGuest->Life=0;
            Op->RescueEnd=SideGuest->RescueEnd=0;
            if (!ensureAlways(PickedNearest && SkippedExpired)) return;

            // Stage one downed passenger for the render check. TickEscape
            // recomputes the count. Use normal revive and departure actions.
            auto* Patient=CastChecked<ACoopOperator>(Crew[2]->GetPawn());
            Patient->Life=1;
            Patient->RescueEnd=GetServerWorldTimeSeconds()+25.f;
            Patient->ApplyLife();
            Patient->ForceNetUpdate();
            Crew[2]->Health=0;
            Host->SetControlRotation({-16,0,0});
            StepIndex=18;
            return;
        }
        Host->ServerDepart();
        if (!ensureAlways(bLeaving)) return;
        StepIndex=4;
        return;
    }
    if (StepIndex==18)
    {
        if (!ensureAlways(!bLeaving && Passengers==3)) return;
        SliceFrame(TEXT("TrainingRescue.png"),true,false);
        StepIndex=19;
        return;
    }
    if (StepIndex==19)
    {
        Host->ServerUse();
        if (!ensureAlways(Crew[2]->Health==48 && !Host->TryRevive())) return;
        StepIndex=20;
        return;
    }
    if (StepIndex==20)
    {
        if (!ensureAlways(!bLeaving && Passengers==4)) return;
        SliceFrame(TEXT("TrainingAllAboard.png"),true,false);
        StepIndex=21;
        return;
    }
    if (StepIndex==21)
    {
        UE_LOG(LogTemp,Display,TEXT("Tutorial rescue verified 3 to 4 before departure"));
        Host->ServerDepart();
        if (!ensureAlways(bLeaving)) return;
        StepIndex=4;
        return;
    }
    if (StepIndex==4)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("NightLive")))
        {
            if (!Outcome) return;
        }
        else
        {
            Deadline=GetServerWorldTimeSeconds()-.01f;
            TickEscape();
        }
        if (!ensureAlways(Outcome==1)) return;
        if (bSettlementPending) return; // Wait for the normal write retry.
        for (auto* Member:Crew)
        {
            const int64 After=Member->Balance;
            Member->SettleRaid(*this);
            if (!ensureAlways(!Member->bBankError && Member->Balance==After &&
                Member->Payout==(Trip?0:TrainingAward))) return;
        }
        UE_LOG(LogTemp,Display,TEXT("Slice settlement verified trip=%d outcome=%d cargo=%d award=%d"),Trip,Outcome,CargoValue(),Host->Payout);
        StepIndex=5;
        return;
    }
    if (StepIndex==5)
    {
        ++Trip;
        SliceSession::AfterTraining=true;
        StepIndex=0;
        Host->ReturnToGarage();
    }
}
