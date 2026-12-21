// Included after the shared server/HUD objective list in Dock04.cpp.
void ADock04HUD::DrawHUD()
{
    AHUD::DrawHUD();
    auto* PC=Cast<ADock04Controller>(GetOwningPlayerController());
    auto* State=GetWorld()->GetGameState<ADock04State>();
    if (!Canvas || !State || !PC) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    auto& Tune=DockUI();
    if (!PC->DragItem) Tune.Refresh();
    const FLinearColor Ink(.009f,.016f,.022f,.87f),Gold(1,.66f,.17f),Mint(.28f,.95f,.74f),
        White(.95f,.97f,1.f),Muted(.62f,.72f,.81f),Red(1,.23f,.16f);
    #include "DockRedline.inl"
    #include "DockTunePanel.inl"
    auto Banner=[&](const FString& Message,FLinearColor Color,float Y,float Scale=1.2f)
    {
        float Width,Height;
        GetTextSize(Message,Width,Height,nullptr,Scale);
        RWash(W*.5f,Y+Height*.5f,Width*2.3f+90,Height+84,FLinearColor(0,0,0,.65f));
        DrawText(Message,Color,(W-Width)*.5f,Y,nullptr,Scale);
    };
    if (State->Outcome)
    {
        DrawRect(FLinearColor(0,0,0,.54f),0,0,W,H);
        const bool Won=State->Outcome==1;
        const float X=W*.5f-210,Y=H*.5f-115;
        DrawRect(Ink,X,Y,420,230);
        DrawRect(Won?Mint:Red,X,Y,420,4);
        DrawText(TEXT("THE COMPOUND     /     AFTER ACTION"),Muted,X+24,Y+20);
        DrawText(Won?TEXT("CREW EXTRACTED"):State->Outcome==2?TEXT("CREW WIPED"):TEXT("DEPARTURE MISSED"),
            Won?Mint:Red,X+24,Y+43,nullptr,1.65f);
        DrawText(FString::Printf(TEXT("VAN    $%d      /      %d ABOARD"),Won?State->CargoValue():0,State->Passengers),White,X+24,Y+87);
        const TCHAR* Status=PC->ExitResult==1?TEXT("ON BOARD"):PC->ExitResult==2?TEXT("LEFT BEHIND"):
            PC->ExitResult==3?TEXT("KILLED"):PC->ExitResult==4?TEXT("JOB FAILED"):TEXT("SETTLING");
        DrawText(FString::Printf(TEXT("%s     +$%d"),Status,PC->Payout),Gold,X+24,Y+114,nullptr,1.2f);
        DrawText(PC->bBankError?FString(TEXT("SAVE FAILED  /  Award not banked")):
            FString::Printf(TEXT("BANK    $%lld"),PC->Balance),PC->bBankError?Red:White,X+24,Y+144);
        DrawRect(Muted,X+24,Y+177,372,1);
        DrawText(PC->HasAuthority()?TEXT("[F5]   New robbery"):TEXT("Waiting for host to start another robbery"),White,X+24,Y+192);
        return;
    }
    auto* Op=Cast<ACoopOperator>(PC->GetPawn());
    auto* View=Cast<ACoopOperator>(PC->GetViewTarget());
    if (!Op || !View) return;
    const double Now=State->GetServerWorldTimeSeconds();
    const int Seconds=FMath::Clamp(FMath::CeilToInt32(State->Deadline-Now),0,State->bLeaving?15:1200);
    // Scale only the four corner groups. Keep small-window labels legible
    // while allowing the scene to take up more of a high-resolution viewport.
    const float ViewScale=FMath::Min(W/1280.f,H/720.f);
    const float CombatHudScale=FMath::Min(ViewScale*1.1f,FMath::Min(ViewScale,FMath::Max(.84f,ViewScale*.68f))*Tune[FDockUI::Hud]);
    const float Edge=Tune[FDockUI::Inset];
    const float CombatBase=H-(80+42*Edge)*CombatHudScale;
    const float CombatMargin=48*CombatHudScale*Edge,CombatRight=W-CombatMargin,CombatTop=42*CombatHudScale*Edge;
    const FLinearColor CombatCream(1,.87f,.69f),CombatAmber(1,.48f,.065f),CombatVermilion(1,.12f,.035f),
        CombatShade(.003f,.005f,.007f,.64f*Tune[FDockUI::Shade]);
    auto DrawExtractionClock=[&]()
    {
        RWash(CombatRight-34*CombatHudScale,CombatTop+(PC->bPacking?30:48)*CombatHudScale,
            (PC->bPacking?350:545)*CombatHudScale,(PC->bPacking?230:380)*CombatHudScale,CombatShade);
        RText(CombatRight,CombatTop,State->bLeaving?TEXT("DEPARTURE"):TEXT("EXTRACTION"),CombatCream,18*CombatHudScale,false,true);
        RText(CombatRight,CombatTop+26*CombatHudScale,FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60),
            Seconds<=60?Red:CombatCream,34*CombatHudScale,false,true);
    };
    // Keep the same extraction clock visible when the inventory replaces the combat HUD.
    #include "DockPackHUD.inl"
    DrawExtractionClock();
    const bool Aboard=State->AtVan(*Op) && !Op->Life;
    const bool Loaded=(State->Progress&Delivered)!=0;
    RWash(CombatMargin+75*CombatHudScale,CombatTop+24*CombatHudScale,922*CombatHudScale,660*CombatHudScale,CombatShade);
    RText(CombatRight,CombatTop+66*CombatHudScale,FString::Printf(TEXT("VAN   %d / %d    $%d"),State->LoadedCount(),State->Capacity,State->CargoValue()),
        CombatAmber,15*CombatHudScale,false,true);
    float CombatInfoY=CombatTop+90*CombatHudScale;
    auto CombatDetail=[&](const FString& Message,FLinearColor Color)
    {
        RWash(CombatRight-68*CombatHudScale,CombatInfoY+11*CombatHudScale,466*CombatHudScale,67*CombatHudScale,CombatShade);
        RText(CombatRight,CombatInfoY+2*CombatHudScale,Message,Color,15*CombatHudScale,false,true);
        CombatInfoY+=22*CombatHudScale;
    };
    if (Aboard && State->Route && !SecurityOpen(*State) && !Op->Life)
    {
        if (State->bHasCharge) CombatDetail(TEXT("CREW KIT    /    C4   x1"),Gold);
        else if (PC->HasAuthority())
        {
            CombatDetail(PC->bBankError?FString(TEXT("BANK UNAVAILABLE")):FString::Printf(TEXT("BANK    $%lld"),PC->Balance),
                PC->bBankError?Red:White);
            CombatDetail(FString::Printf(TEXT("Hold B   /   Team C4   $%d"),State->ChargePrice),
                PC->Balance>=State->ChargePrice?Gold:Muted);
            if (PC->BuyHold>0)
                DrawRect(CombatAmber,CombatRight-212*CombatHudScale,CombatInfoY-2*CombatHudScale,226*CombatHudScale*FMath::Min(PC->BuyHold,1.f),2*CombatHudScale);
        }
        else CombatDetail(TEXT("Host can buy team C4"),White);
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
    const float CombatLeft=CombatMargin+14*CombatHudScale;
    const TCHAR* CombatPhase=State->bLeaving?(Aboard?TEXT("STAY ON BOARD"):TEXT("BOARD THE VAN")):Loaded?TEXT("EXTRACT THE CREW"):
        State->Carrier==Op?TEXT("LOAD THE SHIPMENT"):IsValid(State->Carrier.Get())?TEXT("ESCORT THE CARRIER"):
        TEXT("SECURE THE SHIPMENT");

    RText(CombatLeft,CombatTop+6*CombatHudScale,State->IsA<ADock04LockdownState>()?TEXT("DOCK 04   /   LOCKDOWN"):TEXT("DOCK 04   /   THE COMPOUND"),CombatAmber,17*CombatHudScale);
    RText(CombatLeft,CombatTop+32*CombatHudScale,CombatPhase,CombatCream,26*CombatHudScale,true);
    RBrush(CombatLeft,CombatTop+65*CombatHudScale,245*CombatHudScale,12*CombatHudScale,CombatVermilion);
    RText(CombatLeft,CombatTop+80*CombatHudScale,FString::Printf(TEXT("CREW UP   %d / %d     MAIN SCORE   $18,000"),Up,State->PlayerArray.Num()),CombatCream,14*CombatHudScale);
    float Row=CombatTop+106*CombatHudScale;
    auto CombatObjectiveRow=[&](const FString& Message,FLinearColor Color)
    {
        RWash(CombatLeft+98*CombatHudScale,Row+10*CombatHudScale,615*CombatHudScale,72*CombatHudScale,CombatShade.CopyWithNewOpacity(.21f*Tune[FDockUI::Shade]));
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
    if (Age<.36f) DrawRect(FLinearColor(1,0,0,.38f*(.36f-Age)),0,0,W,H);
    if (Op->Life==1)
    {
        DrawRect(FLinearColor(.16f,0,0,.32f),0,0,W,H);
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
    RWash(CombatMargin+10*CombatHudScale,H,870*CombatHudScale,500*CombatHudScale,CombatShade);
    RText(CombatMargin,CombatBase,FString::Printf(TEXT("%d HP"),PC->Health),PC->Health<=30?Red:CombatCream,22*CombatHudScale);
    RHealth(CombatMargin,CombatBase+34*CombatHudScale,202*CombatHudScale*Tune[FDockUI::HealthWidth],12*CombatHudScale,PC->Health);
    RText(CombatMargin,CombatBase+55*CombatHudScale,FString::Printf(TEXT("[I]   BACKPACK    %d / %d"),PackLoad(*State,*Op),PackLimit),CombatCream,16*CombatHudScale);
    RWash(CombatRight,H,730*CombatHudScale,500*CombatHudScale,CombatShade);
    const TCHAR* CombatWeaponName=View->bReloading?TEXT("RELOADING"):View->WeaponSlot==0?TEXT("PISTOL"):
        View->WeaponSlot==1?TEXT("5.56   /   CARBINE"):TEXT("7.62   /   RIFLE");
    RText(CombatRight,CombatBase-7*CombatHudScale,CombatWeaponName,CombatAmber,17*CombatHudScale,false,true);
    RText(CombatRight-68*CombatHudScale,CombatBase+21*CombatHudScale,FString::FromInt(View->Ammo()),View->Ammo()?CombatCream:Red,45*CombatHudScale,false,true);
    RText(CombatRight,CombatBase+43*CombatHudScale,FString::Printf(TEXT("/  %d"),View->Spec().Capacity),CombatCream,22*CombatHudScale,false,true);
    if (View->HitTime>0)
        for (int X : {-1,1}) for (int Y : {-1,1})
            DrawLine(W*.5f+X*5,H*.5f+Y*5,W*.5f+X*10,H*.5f+Y*10,FLinearColor(1,.55f,.15f),2);
    if (View->Sight()<.65f && !View->bReloading)
        DrawRect(White,W*.5f-2,H*.5f-2,4,4);
    DrawTunePanel();
}
