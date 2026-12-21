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
    if (!Canvas || Canvas->SizeX<=0 || Canvas->SizeY<=0 || !State || !PC || PC->Proof ||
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
    const float LayoutScale=Packing?FPackView::Scale(W,H):State->Outcome?ViewScale:CombatHudScale;
    Redline->BeginLayout(LayoutScale,!Packing && !State->Outcome);
    ON_SCOPE_EXIT { Redline->FinishLayout(); };

    #include "DockRedline.inl"
    #include "DockTunePanel.inl"
    if (State->Outcome)
    {
        const bool Won=State->Outcome==1;
        const float X=(W/LayoutScale-458)*.5f,Y=(H/LayoutScale-258)*.5f;
        Redline->Image(nullptr,0,0,W/LayoutScale,H/LayoutScale,FLinearColor(0,0,0,.54f));
        Redline->Blur(X,Y,458,258);
        Redline->Image(GearIcons[uint8(EArt::GlassPanel)],X,Y,458,258);
        Redline->Image(nullptr,X,Y,458,4,Won?Mint:Red);
        Redline->Label(X+26,Y+22,TEXT("THE COMPOUND     /     AFTER ACTION"),Muted,16);
        Redline->Label(X+26,Y+46,Won?TEXT("CREW EXTRACTED"):State->Outcome==2?TEXT("CREW WIPED"):TEXT("DEPARTURE MISSED"),
            Won?Mint:Red,31,true);
        Redline->Label(X+26,Y+99,FString::Printf(TEXT("VAN    $%d      /      %d ABOARD"),Won?State->CargoValue():0,State->Passengers),White,18);
        const TCHAR* Status=PC->ExitResult==1?TEXT("ON BOARD"):PC->ExitResult==2?TEXT("LEFT BEHIND"):
            PC->ExitResult==3?TEXT("KILLED"):PC->ExitResult==4?TEXT("JOB FAILED"):TEXT("SETTLING");
        Redline->Label(X+26,Y+129,FString::Printf(TEXT("%s     +$%d"),Status,PC->Payout),Gold,20);
        Redline->Label(X+26,Y+163,PC->bBankError?FString(TEXT("SAVE FAILED  /  Award not banked")):
            FString::Printf(TEXT("BANK    $%lld"),PC->Balance),PC->bBankError?Red:White,17);
        Redline->Image(nullptr,X+26,Y+198,406,1,Muted.CopyWithNewOpacity(.3f));
        Redline->Label(X+26,Y+215,PC->HasAuthority()?TEXT("[F5]   New robbery"):TEXT("Waiting for host to start another robbery"),White,17);
        return;
    }
    const double Now=State->GetServerWorldTimeSeconds();
    const int Seconds=FMath::Clamp(FMath::CeilToInt32(State->Deadline-Now),0,State->bLeaving?15:1200);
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
    // A single clock for combat, open inventory and rummaging.
    const float ClockScale=CombatHudScale/LayoutScale;
    const float ClockX=CombatRight/LayoutScale,ClockY=CombatTop/LayoutScale;
    Redline->Label(ClockX,ClockY,State->bLeaving?TEXT("DEPARTURE"):TEXT("EXTRACTION"),
        CombatCream,18,false,true,false,false,55,ClockScale);
    Redline->Label(ClockX,ClockY+22*ClockScale,FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60),
        Seconds<=60?Red:CombatCream,36,false,true,false,true,0,ClockScale);
    #include "DockPackHUD.inl"

    auto Banner=[&](const FString& Message,FLinearColor Color,float Y)
    {
        const float Size=FMath::Clamp(20*Scale,14.f,24.f);
        RWash(W*.5f,Y+Size*.55f,Size*FMath::Max(18,Message.Len()+8),Size*5,FLinearColor(0,0,0,.8f));
        Redline->Label(Wide*.5f,Y/Scale,Message,Color,Size/Scale,false,false,true,true);
    };
    const bool Aboard=State->AtVan(*Op) && !Op->Life;
    const bool Loaded=(State->Progress&Delivered)!=0;
    RText(CombatRight,CombatTop+66*CombatHudScale,FString(TEXT("VAN    "))+Money(State->CargoValue()),
        CombatAmber,18*CombatHudScale,false,true);
    float CombatInfoY=CombatTop+90*CombatHudScale;
    auto CombatDetail=[&](const FString& Message,FLinearColor Color)
    {
        RText(CombatRight,CombatInfoY+2*CombatHudScale,Message,Color,15*CombatHudScale,false,true);
        CombatInfoY+=22*CombatHudScale;
    };
    // No shopping prompts during play. Confirm the cost only while a purchase is in progress.
    if (PC->BuyHold>0 && !State->bHasCharge && Aboard && PC->HasAuthority())
    {
        CombatDetail(FString(TEXT("-"))+Money(State->ChargePrice),Gold);
        ScreenRect(CombatAmber,CombatRight-84*Scale,CombatInfoY+2*Scale,84*Scale*FMath::Min(PC->BuyHold,1.f),2*Scale);
        CombatInfoY+=6*Scale;
    }
    if (State->Transit==1 && !Loaded && SecurityOpen(*State))
        CombatDetail(TEXT("CASH IN TRANSIT"),Gold);
    if (Loaded || State->bLeaving)
    {
        CombatDetail(Aboard?(State->bLeaving?TEXT("ON BOARD   /   Stay here"):TEXT("[V]   Depart in 15s")):
            TEXT("Return to the van"),Aboard?Mint:Gold);
        if (State->PlayerArray.Num()>1)
            CombatDetail(FString::Printf(TEXT("ABOARD    %d / %d"),State->Passengers,State->PlayerArray.Num()),White);
    }
    int Up=0;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It) if (!It->Life) ++Up;
    // Keep mission navigation off the combat HUD. Only crew rescues get bearings.
    const float CombatLeft=CombatMargin+14*Scale;
    const EArt Phase=State->bLeaving?(Aboard?EArt::Stay:EArt::Board):Loaded?EArt::Extract:
        State->Carrier==Op?EArt::Load:IsValid(State->Carrier.Get())?EArt::Escort:EArt::Secure;
    static constexpr int Widths[]={248,224,236,210,172,168};
    static_assert(UE_ARRAY_COUNT(Widths)==uint8(EArt::Stay)-uint8(EArt::Secure)+1);
    const int Underline=Widths[uint8(Phase)-uint8(EArt::Secure)];
    const float TitleX=CombatLeft/Scale;
    Redline->Image(GearIcons[uint8(EArt::Plate)],TitleX-17,TopEdge-4,Underline+94,106);
    Redline->Label(TitleX,TopEdge+6,State->IsA<ADock04LockdownState>()?TEXT("DOCK 04   /   LOCKDOWN"):TEXT("DOCK 04   /   THE COMPOUND"),
        CombatAmber,17,false,false,false,false,60);
    Redline->Image(GearIcons[uint8(Phase)],TitleX-2,TopEdge+31,264,32);
    Redline->Image(GearIcons[uint8(EArt::Swash)],TitleX,TopEdge+62,Underline,13);
    Redline->Label(TitleX,TopEdge+79,FString::Printf(TEXT("CREW UP   %d / %d"),Up,State->PlayerArray.Num()),CombatCream,14);
    float Row=CombatTop+106*CombatHudScale;
    auto CombatObjectiveRow=[&](const FString& Message,FLinearColor Color)
    {
        RText(CombatLeft,Row+2*CombatHudScale,Message,Color,16*CombatHudScale);
        Row+=22*CombatHudScale;
    };
    bool Prompt=false;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
    {
        if (It->Life!=1 || *It==Op || Op->Life) continue;
        const FVector To=It->GetActorLocation()-Op->GetActorLocation();
        const float D=FRotator::NormalizeAxis(To.Rotation().Yaw-Op->GetControlRotation().Yaw);
        CombatObjectiveRow(FString::Printf(TEXT("%s   Crew down   %.0fm     %ds left"),FMath::Abs(D)<14?TEXT("^"):D<0?TEXT("<"):TEXT(">"),
            To.Size2D()/100.,FMath::Clamp(FMath::CeilToInt32(It->BleedEnd-Now),0,25)),Red);
        if (!Prompt && To.Size()<=220 && PC->LineOfSightTo(*It))
        {
            Banner(TEXT("[E]   Revive teammate"),Mint,.68f*H);
            Prompt=true;
        }
    }
    if (!Prompt && View==Op && !Op->Life)
    {
        for (const auto& Task : Tasks(*State,*Op))
        {
            if (!InReach(*Op,Task)) continue;
            FString Action=Task.Label;
            // Task labels also contain route names for the raid driver.
            int Separator;
            if (Action.FindChar('/',Separator)) Action=Action.Mid(Separator+1).TrimStart();
            if (Task.Kind==EJob::Seal) Action=TEXT("Inspect freight seal");
            else if (Task.Kind==EJob::Badge) Action=TEXT("Inspect manager card");
            else if (Task.Kind==EJob::Goods || Task.Kind==EJob::Jewels)
                Action=UnknownCase(*PC,Task.Kind)?TEXT("Search case"):
                    Task.Kind==EJob::Goods?TEXT("Inspect goods"):TEXT("Inspect jewels");
            else if (Task.Kind==EJob::Cash) Action=TEXT("Inspect shipment");
            Banner(FString(TEXT("[E]   "))+Action,Mint,H*.68f);
            Prompt=true;
            break;
        }
    }
    if (State->Carrier==Op || State->HasBonus(Op))
    {
        CombatObjectiveRow(State->Carrier==Op?(State->HasBonus(Op)?TEXT("SHIPMENT + BONUS    [G] Drop shipment"):TEXT("SHIPMENT    [G] Drop")):
            TEXT("BONUS CARGO    [G] Drop"),Mint);
    }
    if (!Prompt && !Op->Life)
    {
        if (Aboard && PocketCount(*State,*Op))
            Banner(TEXT("[E]   Stow valuables"),Mint,H*.68f);
        else
        {
            const auto Nearby=NearbyFinds(*State,*Op);
            if (Nearby.IsEmpty() && ReachableBox(*State,*Op)!=INDEX_NONE)
                Banner(TEXT("[E]   Open empty lockbox"),Mint,H*.68f);
            else if (Nearby.Num())
            {
                const int I=uint8(Nearby[0])-FirstFind;
                Banner(State->Finds[I].Drop.IsZero()?FString::Printf(TEXT("[E]   Search lockbox   /   %02d"),State->Finds[I].BoxId+1):
                    FString(TEXT("[E]   Search dropped items")),Mint,H*.68f);
            }
        }
    }
    #include "DockBreachHUD.inl"
    const float Age=GetWorld()->GetTimeSeconds()-PC->LastDamage;
    if (Age<.36f) ScreenRect(FLinearColor(1,0,0,.38f*(.36f-Age)),0,0,W,H);
    if (Op->Life==1)
    {
        ScreenRect(FLinearColor(.16f,0,0,.32f),0,0,W,H);
        if (GetNetMode()!=NM_Standalone)
            Banner(FString::Printf(TEXT("DOWN    %ds     Waiting for rescue"),
                FMath::Clamp(FMath::CeilToInt32(Op->BleedEnd-Now),0,25)),Red,H*.63f);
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
    for (int I=0;I<10;++I)
    {
        const float Fill=FMath::Clamp(PC->Health*.1f-I,0.f,1.f);
        const float X=HealthX+I*Step;
        auto* TickArt=GearIcons[uint8(EArt::Tick)].Get();
        Redline->Image(TickArt,X+1,Base+35,Step,12,FLinearColor(0,0,0,.68f));
        Redline->Image(TickArt,X,Base+34,Step,12,FLinearColor(.08f,.085f,.09f,.82f));
        if (Fill>0) Redline->Image(TickArt,X,Base+34,Step*Fill,12,HealthColor);
    }
    Redline->Label(HealthX,Base+55,FString::Printf(TEXT("[I]   STASH   %d / %d"),PackLoad(*State,*Op),PackLimit),CombatCream,16);
    Redline->Label(HealthX+FMath::Max(200.f,Step*10),Base+53,Money(StashValue(*State,*Op)),CombatAmber,18,false,true);
    const TCHAR* CombatWeaponName=View->bReloading?TEXT("RELOADING"):View->WeaponSlot==0?TEXT("PISTOL"):
        View->WeaponSlot==1?TEXT("5.56   /   CARBINE"):TEXT("7.62   /   RIFLE");
    Redline->Label(RightEdge,Base-7,CombatWeaponName,CombatAmber,18,false,true,false,false,55);
    Redline->Label(RightEdge-60,Base+17,FString::FromInt(View->Ammo()),View->Ammo()?CombatCream:Red,49,false,true,false,true);
    Redline->Label(RightEdge,Base+43,FString::Printf(TEXT("/  %d"),View->Spec().Capacity),CombatCream,23,false,true);
    // Aim feedback uses physical pixels, independent of the four scalable corner groups.
    if (View->HitTime>0)
        for (int X : {-1,1}) for (int Y : {-1,1})
            Redline->Image(nullptr,(W*.5f+X*7.5f-3.5f)/Scale,(H*.5f+Y*7.5f-1)/Scale,
                7/Scale,2/Scale,CombatAmber,X*Y*45.f);
    if (View->Sight()<.65f && !View->bReloading)
    {
        ScreenRect(FLinearColor(0,0,0,.5f),W*.5f-3,H*.5f-3,6,6);
        ScreenRect(White,W*.5f-2,H*.5f-2,4,4);
    }
    DrawTunePanel();
}
