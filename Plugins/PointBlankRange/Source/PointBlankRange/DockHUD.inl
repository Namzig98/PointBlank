// Included after the shared server/HUD objective list in Dock04.cpp.
void ADock04HUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Redline) Redline->RemoveFromParent();
    Super::EndPlay(Reason);
}

void ADock04HUD::DrawHUD()
{
    AHUD::DrawHUD();
    auto* PC=Cast<ADock04Controller>(GetOwningPlayerController());
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    auto* View=PC?Cast<ACoopOperator>(PC->GetViewTarget()):nullptr;
    if (!Canvas || (PC && !PC->CanPlay()) || Canvas->SizeX<=0 || Canvas->SizeY<=0 || !State || !PC ||
        (!State->Outcome && (!Op || !View)))
    {
        if (Redline) Redline->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    if (!Redline)
    {
        Redline=CreateWidget<UDockRedlineWidget>(PC,UDockRedlineWidget::StaticClass());
        if (!ensure(Redline)) return;
        Redline->AddToViewport(10);
    }
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    auto& Tune=DockUI();
    if (!PC->DragItem) Tune.Refresh();
    const FLinearColor Ink(.009f,.016f,.022f,.87f),Gold(1,.66f,.17f),Mint(.28f,.95f,.74f),
        White(.95f,.97f,1.f),Muted(.62f,.72f,.81f),Red(1,.23f,.16f);
    // Scale only the four corner groups. Keep small-window labels legible
    // while allowing the scene to take up more of a high-resolution viewport.
    const float ViewScale=FMath::Min(W/1280.f,H/720.f);
    const float CombatHudScale=FMath::Min(ViewScale*1.1f,FMath::Min(ViewScale,FMath::Max(.84f,ViewScale*.68f))*Tune[FDockUI::Hud]);
    const bool Packing=!State->Outcome && PC->bPacking && !Op->Life;
    const float LayoutScale=Packing?FPackView::Scale(W,H):(State->IsGarage() || State->Outcome)?ViewScale:CombatHudScale;
    Redline->BeginLayout(LayoutScale,!Packing && !State->Outcome && !State->IsGarage());
    ON_SCOPE_EXIT { Redline->FinishLayout(); };

    #include "DockRedline.inl"
    if (!State->Outcome && (PC->bLocalProfileError || PC->bBankError))
    {
        const float X=W/(2*LayoutScale)-207,Y=H/(2*LayoutScale)-52;
        Redline->Image(nullptr,X,Y,414,104,Ink);
        Redline->Label(X+20,Y+20,TEXT("PROFILE UNAVAILABLE"),Red,22,true);
        Redline->Label(X+20,Y+59,TEXT("Check save access.  [ F6 ]   Retry"),White,18);
        return;
    }
    if (State->IsGarage())
    {
        #include "DockGarageHUD.inl"
        return;
    }
    #include "DockTunePanel.inl"
    if (State->Outcome)
    {
        const bool Won=State->Outcome==1;
        if (State->IsNightShift())
        {
            #include "DockResults.inl"
            return;
        }
        const float X=(W/LayoutScale-458)*.5f,Y=(H/LayoutScale-258)*.5f;
        Redline->Image(nullptr,0,0,W/LayoutScale,H/LayoutScale,FLinearColor(0,0,0,.54f));
        Redline->Blur(X,Y,458,258);
        Redline->Image(GearIcons[uint8(EArt::GlassPanel)],X,Y,458,258);
        Redline->Image(nullptr,X,Y,458,4,Won?Mint:Red);
        Redline->Label(X+26,Y+22,TEXT("TUTORIAL   /   TRAINING REPORT"),Muted,16);
        const bool Stowed=(State->Progress&Delivered)!=0;
        Redline->Label(X+26,Y+46,Won?TEXT("CREW EXTRACTED"):State->Outcome==2?TEXT("CREW WIPED"):
            Stowed?TEXT("DEPARTURE MISSED"):TEXT("BILLS NOT LOADED"),
            Won?Mint:Red,31,true);
        Redline->Label(X+26,Y+89,(PC->SpentKit&HQ::PickKit)?TEXT("Loaners returned. Personal pick spent."):
            TEXT("Loaner gear returned."),White,17);
        const TCHAR* Status=PC->ExitResult==1?TEXT("ON BOARD"):PC->ExitResult==2?TEXT("LEFT BEHIND"):
            PC->ExitResult==3?TEXT("KILLED"):PC->ExitResult==4?TEXT("JOB FAILED"):TEXT("SETTLING");
        const bool Settled=PC->ExitResult && !PC->bBankError;
        const bool Practice=Settled && PC->ExitResult==1 && !PC->Payout;
        const FString Award=Practice?FString(TEXT("PRACTICE   /   +$0")):
            PC->Payout?TEXT("FIRST CLEAR    +$")+FText::AsNumber(PC->Payout).ToString():FString(Status);
        Redline->Label(X+26,Y+116,Settled?Award:FString(Status),Gold,18);
        if (Settled)
            Redline->Label(X+432,Y+116,TEXT("BANK   $")+FText::AsNumber(PC->Balance).ToString(),White,17,false,true);
        const TCHAR* Tip=State->bSettlementPending && PC->HasAuthority()?TEXT("Save pending. Left Shift + F5 leaves unsaved."):
            PC->bBankError?TEXT("Save failed. Waiting for host retry.") :
            !Settled?TEXT("Waiting for your result."):
            PC->ExitResult==1?(Practice?TEXT("First clear already paid. Try Night Shift."):TEXT("Buy a quiet pick at Supplies or drill for free.")):
            State->Outcome==2?TEXT("Try cover between shots. R reloads."):
            Stowed?TEXT("Stay at the van's rear until the clock ends."):TEXT("Press E at the van to stow marked bills.");
        Redline->Label(X+26,Y+156,Tip,PC->bBankError?Red:White,17);
        Redline->Image(nullptr,X+26,Y+198,406,1,Muted.CopyWithNewOpacity(.3f));
        Redline->Label(X+26,Y+215,State->bSettlementPending && PC->HasAuthority()?TEXT("[F5]   Retry saves and return"):PC->HasAuthority()?(DockDev::Enabled(*State)?TEXT("[F5]   Fresh test"):TEXT("[F5]   Return to garage")):TEXT("Waiting for host to start another robbery"),White,17);
        return;
    }
    const double Now=State->GetServerWorldTimeSeconds();
    const auto* Bills=State->IsTraining()?State->Finds.FindByPredicate([](const FDockFind& F){return F.Type==Killhouse::Bills;}):nullptr;
    const bool Loaded=(State->Progress&Delivered)!=0;
    ON_SCOPE_EXIT
    {
        if (State->IsTraining() && !Packing && !Op->Life && State->TrainingDoor<Killhouse::DoorCount && State->LessonUntil>Now)
        {
            const auto& Cue=Killhouse::Lessons[State->TrainingDoor];
            const float X=W/(2*LayoutScale)-305,Y=35;
            const float Remaining=FMath::Clamp(float(State->LessonUntil-Now),0.f,Killhouse::ReadTime);
            Redline->Image(nullptr,X,Y,610,112,FLinearColor(.009f,.015f,.022f,.93f));
            Redline->Image(nullptr,X,Y,4,112,Gold);
            Redline->Label(X+20,Y+12,Cue.Title,Gold,18,true);
            Redline->Label(X+590,Y+13,FString::Printf(TEXT("DOOR OPENS IN  %02ds"),FMath::CeilToInt32(Remaining)),Gold,16,false,true);
            Redline->Label(X+20,Y+42,Cue.First,White,18);
            Redline->Label(X+20,Y+69,State->TrainingDoor==1 && State->bSecurityOff?
                TEXT("Security is off. Watch the next doorway for a guard."):Cue.Second,White,18);
            Redline->Image(nullptr,X+4,Y+109,606*Remaining/Killhouse::ReadTime,3,Gold);
        }
    };
    // Under the interface, including when looting. Keep the reticle readable.
    if (View==Op && !Op->Life)
        Redline->Suppression(W/LayoutScale,H/LayoutScale,PC->NearMissBlink(GetWorld()->GetTimeSeconds()));
    const int Seconds=FMath::Clamp(FMath::CeilToInt32(State->Deadline-Now),0,State->bLeaving?15:ADock04State::NightSeconds);
    const float Edge=Tune[FDockUI::Inset];
    const float CombatBase=H-(80+42*Edge)*CombatHudScale;
    const float CombatMargin=48*CombatHudScale*Edge,CombatRight=W-CombatMargin,CombatTop=42*CombatHudScale*Edge;
    const FLinearColor CombatCream=FLinearColor::FromSRGBColor(FColor(255,240,215)),
        CombatAmber=FLinearColor::FromSRGBColor(FColor(255,182,71)),
        CombatVermilion=FLinearColor::FromSRGBColor(FColor(255,96,55));
    auto Money=[](int Amount)
    { return FString(TEXT("$"))+FText::AsNumber(Amount).ToString(); };

    const float Scale=CombatHudScale;
    const float Wide=W/Scale,High=H/Scale;
    const float Fade=Tune[FDockUI::Shade]/1.5f;
    if (!Packing && Fade>0)
    {
        for (int I=0;I<4;++I)
        {
            const bool Right=I&1,Bottom=I&2;
            Redline->Image(GearIcons[uint8(EArt::Corner)],Right?Wide-490:0,Bottom?High-300:0,490,300,
                FLinearColor(1,1,1,Fade),0,FVector2D(Right?-1:1,Bottom?-1:1));
        }
    }
    const float RightEdge=CombatRight/Scale,TopEdge=CombatTop/Scale;
    auto Banner=[&](const FString& Message,FLinearColor Color,float Y)
    {
        const float Size=FMath::Clamp(20*Scale,14.f,24.f);
        RWash(W*.5f,Y+Size*.55f,Size*FMath::Max(18,Message.Len()+8),Size*5,FLinearColor(0,0,0,.8f));
        Redline->Label(Wide*.5f,Y/Scale,Message,Color,Size/Scale,false,false,true,true);
    };
    const bool LabMode=CombatLab::Active(GetWorld());
    if (!LabMode)
    {
    const bool TrainingBypass=State->IsTraining() && (State->ClosedRoutes&1);
    const bool MissingCrew=State->PlayerArray.Num()>1 && State->Passengers<State->PlayerArray.Num();
    // A single clock for combat, open inventory and rummaging.
    // Match the objective title's backing against the bright training walls.
    if (State->IsTraining() && !Packing)
        Redline->Image(GearIcons[uint8(EArt::Plate)],RightEdge-320,TopEdge-4,337,
            Loaded && State->PlayerArray.Num()>1?176:154,White,0,{-1,1});
    const float ClockScale=CombatHudScale/LayoutScale;
    const float ClockX=CombatRight/LayoutScale,ClockY=CombatTop/LayoutScale;
    Redline->Label(ClockX,ClockY,State->bLeaving?TEXT("DEPARTURE"):TEXT("EXTRACTION"),
        CombatCream,18,false,true,false,false,55,ClockScale);
    Redline->Label(ClockX,ClockY+22*ClockScale,FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60),
        Seconds<=60?Red:CombatCream,36,false,true,false,true,0,ClockScale);
    // Stay readable while rummaging. Timing always follows the replicated clock.
    if (State->IsExpedition() && !State->bLeaving)
    {
        // The lockbox can reach the top-right status line on compact screens.
        // Keep security and drill cues in the space above the open grids.
        const float CX=W*(Packing?.35f:.5f)/LayoutScale;
        const float InfoX=ClockX-(Packing?118.f:0.f)*ClockScale;
        const auto Status=
            State->SecurityLevel==3?FString((State->IsNightShift()?TEXT("LOCKDOWN   /   STAFF EXIT"):TrainingBypass?TEXT("LOCKDOWN   /   SIDE EXIT"):TEXT("LOCKDOWN"))):
            State->SecurityLevel==2 && State->bSecurityOff?FString(TEXT("ALERT   /   LOCKDOWN DISABLED")):
            State->SecurityLevel==2?FString::Printf(TEXT("ALARM   /   LOCKDOWN %ds"),FMath::Max(0,FMath::CeilToInt32(State->EscalateAt-Now))):
            State->SecurityLevel==1?FString(TEXT("SUSPICIOUS   /   GO QUIET")):
            State->bSecurityOff?FString(State->IsNightShift()?TEXT("SENSORS OFFLINE"):TEXT("SECURITY OFFLINE")):FString();
        const float StatusY=(Loaded && State->PlayerArray.Num()>1)?144.f:126.f;
        if (!Status.IsEmpty())
            Redline->Label(InfoX,ClockY+(Packing?29.f:StatusY)*ClockScale,Status,State->SecurityLevel>1?Red:State->SecurityLevel?Gold:Mint,16,false,true,false,true,0,ClockScale);
        if (State->IsNightShift() && State->DeliveryUntil>Now && State->SecurityLevel<2)
            Redline->Label(InfoX,ClockY+(Packing?6.f:StatusY+25.f)*ClockScale,FString::Printf(TEXT("DELIVERY CALL   /   %ds"),FMath::CeilToInt32(State->DeliveryUntil-Now)),Mint,16,false,true,false,true,0,ClockScale);
        for (int I=0;I<State->DrillEnds.Num();++I)
        {
            if (State->DrillEnds[I]<=0) continue;
            const float Y=Packing?46.f:137.f+I*44.f;
            const float Left=FMath::Max(0.f,State->DrillEnds[I]-float(Now));
            const TCHAR* Name=State->IsNightShift()?TEXT("PAYROLL"):State->IsTraining()?TEXT("SAFE"):I?TEXT("MOTOR POOL"):TEXT("DISPATCH");
            Redline->Image(nullptr,CX-180,Y,360,39,Ink);
            Redline->Label(CX,Y+6,FString::Printf(TEXT("DEFEND   /   %s DRILL   %ds"),Name,FMath::CeilToInt(Left)),Gold,17,false,false,true,true);
            Redline->Image(nullptr,CX-180,Y+35,360*(1-Left/State->DevDrillSeconds),4,Gold);
        }
        if (PC->WatchedSince>=0 && !State->bSecurityOff && State->SecurityLevel<2)
        {
            Redline->Image(nullptr,CX-167,92,334,35,Ink);
            Redline->Label(CX,99,FString::Printf(TEXT("CAMERA   /   MOVE OUT   %.1fs"),FMath::Max(0.,DockDev::For(*State).Camera+PC->WatchedSince-Now)),Gold,17,false,false,true,true);
        }
    }
    if (State->IsNightShift() && State->DriverUntil>Now && !State->Outcome && !Packing)
    {
        const float Alpha=FMath::Clamp(float(State->DriverUntil-Now)*3.f,0.f,1.f);
        const float Y=High*.87f;
        Redline->Image(nullptr,Wide*.5f-258,Y,516,34,FLinearColor(.008f,.011f,.014f,.8f*Alpha));
        Redline->Label(Wide*.5f-244,Y+6,TEXT("DRIVER"),CombatAmber.CopyWithNewOpacity(Alpha),16,true);
        Redline->Label(Wide*.5f-160,Y+5,State->DriverLine,CombatCream.CopyWithNewOpacity(Alpha),17);
    }
    #include "DockPackHUD.inl"

    const bool Aboard=State->AtVan(*Op) && !Op->Life;
    RText(CombatRight,CombatTop+66*CombatHudScale,State->IsTraining()?
        FString(Loaded?TEXT("VAN   /   BILLS LOADED"):TEXT("VAN   /   NO BILLS")):FString(TEXT("VAN    "))+Money(State->CargoValue()),
        CombatAmber,18*CombatHudScale,false,true);
    float CombatInfoY=CombatTop+90*CombatHudScale;
    auto CombatDetail=[&](const FString& Message,FLinearColor Color)
    {
        RText(CombatRight,CombatInfoY+2*CombatHudScale,Message,Color,15*CombatHudScale,false,true);
        CombatInfoY+=22*CombatHudScale;
    };
    if (Loaded || State->bLeaving)
    {
        CombatDetail(Aboard?(State->bLeaving?FString(TEXT("ON BOARD   /   Stay here")):
            FString::Printf(TEXT("[V]   Depart in %ds%s"),FMath::Min(State->IsTraining()?5:15,Seconds),
                MissingCrew?TEXT("   /   Crew missing"):TEXT(""))):
            FString(TEXT("Return to the van")),Aboard && (!MissingCrew || State->bLeaving)?Mint:Gold);
        if (State->PlayerArray.Num()>1)
            CombatDetail(FString::Printf(TEXT("ABOARD    %d / %d"),State->Passengers,State->PlayerArray.Num()),White);
    }
    int Up=0;
    int DownCount=0;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
    {
        if (!It->Life) ++Up;
        if (It->Life==1) ++DownCount;
    }
    const bool Rescue=DownCount>0;
    // Keep mission navigation off the combat HUD. Only crew rescues get bearings.
    const float CombatLeft=CombatMargin+14*Scale;
    const EArt Phase=State->bLeaving?(Aboard?EArt::Stay:EArt::Board):Loaded?EArt::Extract:
        State->Carrier==Op?EArt::Load:IsValid(State->Carrier.Get())?EArt::Escort:EArt::Secure;
    static constexpr int Widths[]={248,224,236,210,172,168};
    static_assert(UE_ARRAY_COUNT(Widths)==uint8(EArt::Stay)-uint8(EArt::Secure)+1);
    const int Underline=Widths[uint8(Phase)-uint8(EArt::Secure)];
    const float TitleX=CombatLeft/Scale;
    const int ExtraRows=Op->Life?0:DownCount+int(State->IsTraining());
    Redline->Image(GearIcons[uint8(EArt::Plate)],TitleX-17,TopEdge-4,
        ExtraRows?415:Underline+94,106+ExtraRows*22);
    Redline->Label(TitleX,TopEdge+6,State->IsNightShift()?TEXT("DOCK 04   /   NIGHT SHIFT"):TEXT("00   /   TUTORIAL"),
        CombatAmber,17,false,false,false,false,60);
    if (State->IsNightShift() && !Loaded && !State->Carrier)
    {
        const auto* Goal=!State->DropPoint.IsZero()?TEXT("RECOVER PAYROLL"):
            BoxUnlocked(*State,NightShift::SafeBox)?TEXT("PACK THE PAYROLL"):
            Safes::Running(*State,NightShift::SafeBox)?TEXT("DEFEND THE SAFE"):TEXT("STEAL THE PAYROLL");
        Redline->Label(TitleX,TopEdge+31,Goal,CombatCream,22,true,false,false,true);
    }
    else if (State->IsTraining() && !Loaded)
    {
        const TCHAR* Goal=State->TrainingDoor<Killhouse::DoorCount?
            (State->LessonUntil>Now || !State->TrainingDoor?TEXT("STAND BY"):TEXT("CLEAR THE ROOM")):
            Bills && Bills->Holder?TEXT("RETURN TO THE VAN"):
            Bills && !Bills->Drop.IsZero()?TEXT("RECOVER BILLS"):
            BoxUnlocked(*State,0)?TEXT("TAKE MARKED BILLS"):
            Safes::Running(*State,0)?TEXT("DEFEND THE SAFE"):TEXT("OPEN THE SAFE");
        Redline->Label(TitleX,TopEdge+31,Goal,CombatCream,22,true,false,false,true);
    }
    else Redline->Image(GearIcons[uint8(Phase)],TitleX-2,TopEdge+31,264,32);
    Redline->Image(GearIcons[uint8(EArt::Swash)],TitleX,TopEdge+62,Underline,13);
    Redline->Label(TitleX,TopEdge+79,FString::Printf(TEXT("CREW UP   %d / %d"),Up,State->PlayerArray.Num()),CombatCream,14);
    float Row=CombatTop+106*CombatHudScale;
    auto CombatObjectiveRow=[&](const FString& Message,FLinearColor Color)
    {
        RText(CombatLeft,Row+2*CombatHudScale,Message,Color,16*CombatHudScale);
        Row+=22*CombatHudScale;
    };
    if (State->IsTraining() && !Op->Life)
    {
        if (Loaded) CombatObjectiveRow(!Aboard?TEXT("Board between the rear stripes"):
            State->bLeaving?TEXT("Stay between the rear stripes"):
            Rescue?TEXT("Revive your teammate before departure"):
            MissingCrew?TEXT("V can leave teammates behind"):TEXT("Crew aboard   /   V to extract"),Rescue?Red:Gold);
        else if (Bills && Bills->Holder)
            CombatObjectiveRow(Bills->Holder==Op?TEXT("Rear of van   /   E to stow marked bills"):TEXT("Escort the carrier to the van"),Gold);
        else if (State->TrainingDoor==Killhouse::DoorCount)
            CombatObjectiveRow(Bills && !Bills->Drop.IsZero()?TEXT("E   Search dropped items"):BoxUnlocked(*State,0)?TEXT("E   Search   /   Ctrl + click to pack"):
                Safes::Running(*State,0)?(TrainingBypass?TEXT("Use SIDE EXIT on the way back"):TEXT("E   Search when the drill stops")):
                (PC->Kit&HQ::PickKit)?TEXT("E   Pick    /    F   Drill"):TEXT("F   Drill    /    Defend 22s"),Gold);
        else if (State->LessonUntil<=Now && State->TrainingDoor)
            CombatObjectiveRow(State->TrainingDoor==2 && !State->bSecurityOff?TEXT("Optional   /   E at the CUT panel"):TEXT("Use cover   /   R to reload"),Gold);
    }
    bool Prompt=false;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
    {
        if (It->Life!=1 || *It==Op || Op->Life) continue;
        const FVector To=It->GetActorLocation()-Op->GetActorLocation();
        const float D=FRotator::NormalizeAxis(To.Rotation().Yaw-Op->GetControlRotation().Yaw);
        CombatObjectiveRow(FString::Printf(TEXT("%s   Crew down   %.0fm     %ds left"),FMath::Abs(D)<14?TEXT("^"):D<0?TEXT("<"):TEXT(">"),
            To.Size2D()/100.,FMath::Clamp(FMath::CeilToInt32(It->RescueEnd-Now),0,25)),Red);
        if (!Prompt && To.Size()<=220 && PC->LineOfSightTo(*It))
        {
            Banner(TEXT("[E]   Revive teammate"),Mint,.68f*H);
            Prompt=true;
        }
    }
    if (!Prompt && View==Op && !Op->Life && !State->bLeaving)
    {
        const int SafeIndex=Safes::Nearby(*State,*Op);
        if (Safes::AtIntercom(*State,*Op))
        {
            Banner(TEXT("[E]   Fake delivery   /   Draw staff away once"),Mint,H*.68f);
            Prompt=true;
        }
        else if (Safes::AtPanel(*State,*Op))
        {
            const TCHAR* PanelText=!State->IsNightShift()?TEXT("[E]   Cut cameras and alarm"):
                State->SecurityLevel<2?TEXT("[E]   Disable sensors, dye and lockdown"):
                State->DyeAt>Now?TEXT("[E]   Disable lockdown and dye   /   Guards stay alert"):
                TEXT("[E]   Disable lockdown   /   Guards stay alert");
            Banner(PanelText,Mint,H*.68f);
            Prompt=true;
        }
        else if (State->IsNightShift() && State->bSecurityOff &&
            InReach(*Op,{EJob::Power,FruitCo::SecurityPanel,{}}))
        {
            Banner(State->SecurityLevel>=2?TEXT("Lockdown disabled   /   Guards on alert"):TEXT("Sensors offline"),Mint,H*.68f);
            Prompt=true;
        }
        else if (Freight::AtBoard(*State,*Op))
        {
            const int Box=Freight::SpecialBox(*State);
            if (Box!=INDEX_NONE)
            {
                const bool Read=(State->Progress&Freight::Clearance)!=0;
                Banner(Read?FString::Printf(TEXT("Priority  /  %s     +     Traced parcel  /  %s"),Freight::Room(Box),TraceParcel::Room(*State)):
                    FString(TEXT("[E]   Read manifest and claim crew pass")),Mint,H*.68f);
                Prompt=true;
            }
        }
        else if (SafeIndex>=0 && Safes::Running(*State,SafeIndex)) Prompt=true;
        else if (SafeIndex>=0)
        {
            const bool Pick=(PC->Kit&HQ::PickKit)!=0;
            const bool Turning=PC->DialBox==SafeIndex;
            const float CX=W/(2*LayoutScale),Y=H*.65f/LayoutScale;
            const FString Tool=Pick?TEXT("PICK  /  1 USE"):TEXT("POWERED DRILL");
            Redline->Image(nullptr,CX-236,Y,472,Turning?98:70,Ink);
            Redline->Label(CX,Y+10,Tool+(Turning?TEXT("   /   [E] Stop between marks"):Pick?TEXT("   /   [E] Start"):TEXT("   /   [F] Start")),Gold,19,false,false,true,true);
            if (Turning)
            {
                const float Half=Safes::Window*400;
                Redline->Image(nullptr,CX-200,Y+45,400,9,Muted);
                Redline->Image(nullptr,CX-Half,Y+45,Half*2,9,Mint);
                for (float Boundary : {CX-Half,CX+Half})
                    Redline->Image(nullptr,Boundary-1,Y+41,2,17,Gold);
                Redline->Image(nullptr,CX-202+400*Safes::Phase(Now,PC->DialStart),Y+39,4,21,White);
            }
            const bool Wired=State->IsNightShift() && !State->bSecurityOff && State->SecurityLevel<2;
            Redline->Label(CX,Y+(Turning?68:39),DockDev::Enabled(*State) && !Wired?FString::Printf(TEXT("[F]   Drill   /   %gs   /   Loud"),DockDev::Values().Drill):Wired?TEXT("Live contact   /   Opening triggers alarm"):Pick?TEXT("[F]   Drill   /   22s   /   Loud"):TEXT("Defend 22s   /   Buy slim picks at HQ"),White,16,false,false,true);
            Prompt=true;
        }
    }
    if (!Prompt && View==Op && !Op->Life)
    {
        for (const auto& Task : Tasks(*State,*Op))
        {
            if (!InReach(*Op,Task)) continue;
            FString Action=Task.Label;
            if (Task.Kind==EJob::Cash) Action=TEXT("Pack payroll   /   3 x 2");
            Banner(FString(TEXT("[E]   "))+Action,Mint,H*.68f);
            Prompt=true;
            break;
        }
    }
    if (State->Carrier==Op) CombatObjectiveRow(TEXT("PAYROLL    [G] Drop"),Mint);
    if (!Prompt && !Op->Life)
    {
        if (Aboard && PocketCount(*State,*Op))
            Banner(TEXT("[E]   Stow valuables"),Mint,H*.68f);
        else
        {
            const auto Nearby=NearbyFinds(*State,*Op);
            const int Priority=Freight::SpecialBox(*State);
            if (Nearby.IsEmpty() && Freight::Sealed(*State,Priority) &&
                InReach(*Op,{EJob::Cash,BoxLocation(*State,Priority),{}}))
                Banner(TEXT("Sealed   /   Get a Dispatch pass or cut security"),Gold,H*.68f);
            else if (Nearby.IsEmpty() && ReachableBox(*State,*Op)!=INDEX_NONE)
                Banner(TEXT("[E]   Open empty lockbox"),Mint,H*.68f);
            else if (Nearby.Num())
            {
                const int I=uint8(Nearby[0])-FirstFind;
                Banner(State->Finds[I].Drop.IsZero()?FString::Printf(TEXT("[E]   Search lockbox   /   %02d"),State->Finds[I].BoxId+1):
                    FString(TEXT("[E]   Search dropped items")),Mint,H*.68f);
            }
        }
    }
    }
#if !UE_BUILD_SHIPPING
    else
    {
#include "CombatLabPanel.inl"
    }
#endif
#include "DockIncoming.inl"
    if (Op->Life==1)
    {
        if (GetNetMode()!=NM_Standalone)
        {
            const float Left=FMath::Clamp(float(Op->RescueEnd-Now),0.f,25.f);
            Banner(FString::Printf(TEXT("DOWN    %ds     Waiting for rescue"),FMath::CeilToInt32(Left)),Red,H*.63f);
            ScreenRect(Ink,W*.39f,H*.68f,W*.22f,4*Scale);
            if (Left>0) ScreenRect(Red,W*.39f,H*.68f,W*.22f*(Left/25),4*Scale);
        }
        return;
    }
    if (Op->Life==2)
    {
        Banner(TEXT("KILLED    /    [TAB]  Spectate crew"),Muted,H-65);
        return;
    }
    const float HealthX=CombatMargin/Scale,Base=CombatBase/Scale;
    Redline->Label(HealthX,Base,FString::Printf(TEXT("%d HP"),PC->Health),PC->Health<=30?Red:CombatCream,22,false,false,false,false,45);
    const float Step=20*Tune[FDockUI::HealthWidth];
    const auto HealthColor=PC->Health<=36?Red:CombatVermilion;
    const float VitalWidth=FMath::Max(200.f,Step*10);
    if (PC->Kit&16)
    {
        const bool Broken=PC->PlateHitsLeft<=0;
        const float VitalRight=HealthX+VitalWidth;
        if (Broken)
        {
            const bool JustBroke=PC->bPlateHit && GetWorld()->GetTimeSeconds()-PC->LastStrike<.9;
            Redline->Label(VitalRight,Base+4,TEXT("ARMOR OUT"),JustBroke?White:CombatAmber,17,false,true);
        }
        else
        {
            Redline->Label(VitalRight-60,Base+4,TEXT("ARMOR"),CombatCream,16,false,true);
            for (int I=0;I<4;++I)
            {
                const float ArmorX=VitalRight-52+I*14;
                Redline->Image(nullptr,ArmorX,Base+9,10,12,FLinearColor(.04f,.04f,.04f,.9f));
                if (I<PC->PlateHitsLeft) Redline->Image(nullptr,ArmorX+1,Base+10,8,10,CombatAmber);
            }
        }
    }
    if ((PC->Kit&32) && PC->Health<100)
    {
        const bool Treating=PC->HealEnd>0;
        const FString AidText=Treating?FString(TEXT("TREATING")):
            FString::Printf(TEXT("[H]  HEAL   +%d HP"),FMath::Min(50,100-PC->Health));
        Redline->Label(HealthX,Base-28,AidText,Mint,18);
        if (Treating)
        {
            const float Fraction=FMath::Clamp(1.f-float(PC->HealEnd-Now)/2.f,0.f,1.f);
            Redline->Image(nullptr,HealthX+96,Base-20,VitalWidth-96,6,FLinearColor(0,0,0,.8f));
            if (Fraction>0) Redline->Image(nullptr,HealthX+96,Base-20,(VitalWidth-96)*Fraction,6,Mint);
        }
    }
    for (int I=0;I<10;++I)
    {
        const float Fill=FMath::Clamp(PC->Health*.1f-I,0.f,1.f);
        const float X=HealthX+I*Step;
        auto* TickArt=GearIcons[uint8(EArt::Tick)].Get();
        Redline->Image(TickArt,X+1,Base+35,Step,12,FLinearColor(0,0,0,.68f));
        Redline->Image(TickArt,X,Base+34,Step,12,FLinearColor(.08f,.085f,.09f,.82f));
        if (Fill>0) Redline->Image(TickArt,X,Base+34,Step*Fill,12,HealthColor);
    }
    if (!LabMode)
    {
        const auto PackStatus=State->IsTraining()?
            FString(Loaded?TEXT("LOADED"):Bills && Bills->Holder==Op?TEXT("BILLS"):TEXT("PRACTICE")):
            Money(StashValue(*State,*Op));
        Redline->Label(HealthX,Base+55,FString::Printf(TEXT("[I]   %s   %d / %d"),State->IsTraining()?TEXT("PACK"):TEXT("STASH"),
            PackLoad(*State,*Op),PackCapacity(*Op)),CombatCream,16);
        Redline->Label(HealthX+FMath::Max(200.f,Step*10),Base+53,PackStatus,CombatAmber,18,false,true);
    }
    if (State->IsNightShift() && View==Op && !Packing && Op->bIsCrouched && !State->Outcome)
    {
        const uint8 Level=PC->Exposure;
        const bool Visible=Level>0 && Level<=100;
        const FLinearColor InkColor=Level==100 || Level==102 ? CombatVermilion : Level?CombatAmber:Mint;
        const TCHAR* Status=Level==102?TEXT("SUPPRESSING"):Level==101?TEXT("SEARCHING"):
            Level==100?TEXT("SPOTTED"):Visible?TEXT("IN VIEW"):TEXT("HIDDEN");
        // Keep the meter clear of the aim point and the lockpick band at 65%.
        const float Y=High*.58f;
        RWash(W*.5f,(Y+12)*Scale,220*Scale,65*Scale,FLinearColor(0,0,0,.72f));
        Redline->Label(Wide*.5f,Y,Status,InkColor,16,true,false,true);
        for (int I=0;I<10;++I)
            ScreenRect(Visible && Level>I*10?InkColor:CombatCream.CopyWithNewOpacity(.28f),
                W*.5f+(I*12-59)*Scale,(Y+23)*Scale,10*Scale,3*Scale);
    }
    if (View==Op && !Packing && PC->GuardLineUntil>GetWorld()->GetTimeSeconds())
    {
        const float Y=H*.80f;
        RWash(W*.5f,Y+11*Scale,420*Scale,70*Scale,FLinearColor(0,0,0,.84f));
        Redline->Label(Wide*.5f,Y/Scale,PC->GuardLine,CombatCream,20,true,false,true);
    }
    const TCHAR* CombatWeaponName=View->bReloading?TEXT("RELOADING"):View->WeaponSlot==0?TEXT("PISTOL"):
        View->WeaponSlot==1?TEXT("5.56   /   CARBINE"):TEXT("7.62   /   RIFLE");
    Redline->Label(RightEdge,Base-7,CombatWeaponName,CombatAmber,18,false,true,false,false,55);
    Redline->Label(RightEdge-60,Base+17,FString::FromInt(View->Ammo()),View->Ammo()?CombatCream:Red,49,false,true,false,true);
    Redline->Label(RightEdge,Base+43,FString::Printf(TEXT("/  %d"),View->GearMask()?View->ReserveRounds():View->Spec().Capacity),CombatCream,23,false,true);
    // Aim feedback uses physical pixels, independent of the four scalable corner groups.
    if (View->HitTime>0)
    {
        const float Flash=FMath::Clamp(View->HitTime/.18f,0.f,1.f);
        const float Gap=(7+4*Flash*Flash)*ViewScale;
        const float Arm=(6+4*Flash)*ViewScale;
        const FLinearColor Mark=FLinearColor::LerpUsingHSV(CombatAmber,White,Flash*Flash).CopyWithNewOpacity(FMath::Min(1.f,Flash*3));
        for (int X : {-1,1}) for (int Y : {-1,1})
            Redline->Image(nullptr,(W*.5f+X*Gap-Arm*.5f)/Scale,(H*.5f+Y*Gap-ViewScale)/Scale,
                Arm/Scale,2*ViewScale/Scale,Mark,X*Y*45.f);
    }
    if (View->Sight()<.65f && !View->bReloading)
    {
        ScreenRect(FLinearColor(0,0,0,.5f),W*.5f-3,H*.5f-3,6,6);
        ScreenRect(White,W*.5f-2,H*.5f-2,4,4);
    }
    DrawTunePanel();
#if !UE_BUILD_SHIPPING
    if (!LabMode)
#include "DockDevPanel.inl"
#endif
}
