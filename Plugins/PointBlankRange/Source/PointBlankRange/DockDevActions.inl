// Included only in the non-shipping translation unit. No RPC or persistent
// gear writes. Every action also requires the isolated standalone sandbox.
void ADock04State::DevAction(ADock04Controller& PC,int32 Action)
{
    if (!DockDev::Enabled(*this)) return;
    auto* Op=Cast<ACoopOperator>(PC.GetPawn());
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !IsNightShift() || !Op ||
        Op->Life || Outcome || bLeaving || Action<0 || Action>15) return;

    auto Tell=[](const TCHAR* Message)
    {
        UE_LOG(LogTemp,Display,TEXT("Night dev: %s"),Message);
        if (GEngine) GEngine->AddOnScreenDebugMessage(72401,2.f,FColor::Cyan,Message);
    };
    if (PC.bPacking) PC.SetPacking(false);
    if (Action<=7)
    {
        // Return to the safe alley before rebuilding posts and re-arming
        // sensors. Otherwise a reset can immediately set off another alarm.
        struct FStop { FVector Point; double Yaw; const TCHAR* Label; };
        const FStop Stops[]={
            {Dock04::VanRear+Dock04::NightOffset+FVector(300,0,96),0,TEXT("Van")},
            {{-3400,-1580,96},0,TEXT("Receiving call")},
            {{-2590,-1150,96},0,TEXT("Staff entrance")},
            {{-2590,100,96},0,TEXT("Loading entrance")},
            {{-1160,-1580,96},-15,TEXT("Security panel")},
            {{1810,50,96},0,TEXT("Payroll")},
            {{-765,-1460,472},90,TEXT("Upper records")}
        };
        const auto& Stop=Stops[Action==7?0:Action];
        const FRotator Facing(0,Stop.Yaw,0);
        if (!Op->TeleportTo(Stop.Point,Facing))
        {
            Tell(TEXT("Destination occupied"));
            return;
        }
        Op->GetCharacterMovement()->StopMovementImmediately();
        PC.SetControlRotation(Facing);
        PC.DialBox=INDEX_NONE;
        PC.WatchedSince=-1;
        if (Action!=7) { Tell(Stop.Label); return; }
    }

    if (Action==7 || Action==15)
    {
        if (Action==15 && (Carrier || (Progress&Delivered)))
        {
            Tell(TEXT("Payroll already carried or delivered"));
            return;
        }
        PC.DialBox=INDEX_NONE;
        PC.DialStart=0;
        PC.WatchedSince=-1;
        if (DrillEnds.IsValidIndex(0)) DrillEnds[0]=0;
        DrillPushes[0]=0;
        PushRetry[0]=0;
        if (Action==7)
        {
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It) It->Destroy();
            SecurityLevel=ClosedRoutes=0;
            DeliveryUntil=EscalateAt=SecurityPoll=CameraPoll=0;
            SecurityPoint=FVector::ZeroVector;
            bSecurityOff=bBackupSent=bServiceOpen=false;
            Smoke.Reset();
            ApplyProgress();
            NightShift::Deploy(*GetWorld(),1);
            Tell(TEXT("Security reset / seven fresh guards / van"));
        }
        else
        {
            // The safe can be tested again without cancelling lockdown or
            // the separate service-entry response.
            OpenSafes&=~NightShift::Unlocked;
            DropPoint=FVector::ZeroVector;
            for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            {
                if (!It->bAnsweredDrill) continue;
                It->bAnsweredDrill=false;
                if (It->DrillOrderUntil<=0) continue;
                It->DrillOrderUntil=0;
                It->Route.Reset();
                It->Goal=It->GetActorLocation();
                It->Decision=0;
            }
            ApplyProgress();
            Tell(TEXT("Payroll relocked / security unchanged"));
        }
        ForceNetUpdate();
        return;
    }
    if (Action==8)
    {
        // Use an actual incident point even when testing from the alley.
        RaiseSecurity(NightShift::Payroll,true);
        Tell(SecurityLevel>=2?TEXT("Alarm active"):TEXT("Alarm unavailable"));
        return;
    }
    if (Action==9)
    {
        int NextPost=15;
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            NextPost=FMath::Max(NextPost,int(It->Post)+1);
        if (NextPost>=23) { Tell(TEXT("Extra guard limit / reset security")); return; }

        const FVector Origin=Op->GetActorLocation();
        const FVector Eye=Op->GetPawnViewLocation();
        const FCollisionQueryParams Query(NAME_None,false,Op);
        // Restrict to a flat, visible landing in the player's part of the
        // warehouse. Never create a post inside cover or on moving shutters.
        for (double Radius:{620.,410.,300.})
            for (double Angle:{0.,-30.,30.,-60.,60.})
            {
                const FVector At=Origin+FRotator(0,PC.GetControlRotation().Yaw+Angle,0).Vector()*Radius;
                if (FMath::Abs(At.X)>2130 || FMath::Abs(At.Y)>1730 ||
                    (FMath::Abs(At.X-1100)<85 && FMath::Abs(At.Y-100)<240)) continue;
                FHitResult Ground;
                if (!GetWorld()->LineTraceSingleByChannel(Ground,At+FVector(0,0,35),At-FVector(0,0,135),ECC_Visibility,Query) ||
                    Ground.ImpactNormal.Z<.98) continue;
                const double Floor=Origin.Z>390?376.:0.;
                if (FMath::Abs(Ground.ImpactPoint.Z-Floor)>3) continue;
                const FVector Location(At.X,At.Y,Floor+2.);
                if (GetWorld()->OverlapBlockingTestByChannel(Location+FVector(0,0,95),FQuat::Identity,
                        ECC_Visibility,FCollisionShape::MakeCapsule(43,93),Query) ||
                    GetWorld()->LineTraceTestByChannel(Eye,Location+FVector(0,0,135),ECC_Visibility,Query)) continue;
                ADockGuard::SpawnPost(*GetWorld(),NextPost,Location,Location,(Origin-Location).Rotation().Yaw);
                Tell(TEXT("Guard added"));
                return;
            }
        Tell(TEXT("Look into open warehouse floor"));
        return;
    }
    if (Action==10)
    {
        bDevFreeze=!bDevFreeze;
        Tell(bDevFreeze?TEXT("Guards frozen"):TEXT("Guards active"));
        return;
    }
    if (Action==11)
    {
        const uint8 PreviousSlot=Op->WeaponSlot;
        GetWorld()->GetTimerManager().ClearTimer(Op->ReloadTimer);
        Op->bReloading=false;
        PC.Health=100;
        PC.Kit|=7|HQ::PickKit;
        Op->IssueGear(PC.Kit|8);
        Op->SelectWeapon(PreviousSlot);
        Tell(TEXT("Restocked / health, weapons, ammo and pick"));
        return;
    }
    const uint8 DesiredSlot=uint8(Action-12);
    const int32 WeaponBit=1<<DesiredSlot;
    if (!(Op->Issued&WeaponBit))
    {
        PC.Kit|=WeaponBit;
        Op->Issued|=WeaponBit;
        Op->Magazines[DesiredSlot]=RangeWeapons::Slots[DesiredSlot].Capacity;
        Op->Reserve[DesiredSlot]=Op->Magazines[DesiredSlot]*5;
    }
    Op->SelectWeapon(DesiredSlot);
    Tell(DesiredSlot==0?TEXT("Pistol"):DesiredSlot==1?TEXT("5.56 carbine"):TEXT("7.62 rifle"));
}
