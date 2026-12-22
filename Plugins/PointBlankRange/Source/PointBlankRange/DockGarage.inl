bool ADock04State::IsGarage() const { return IsA<ADockGarageState>(); }
bool ADock04State::IsExpedition() const { return IsA<ADockExpeditionState>() || IsA<ADockNightState>(); }

int ADock04Controller::HQStation() const
{
    if (!GetPawn()) return 0;
    const FVector Targets[]={DockGarage::Armory,DockGarage::Supplies,DockGarage::Plan,DockGarage::Deploy};
    double Best=185;
    int Result=0;
    for (int I=0;I<4;++I)
    {
        const double Distance=FVector::Dist2D(GetPawn()->GetActorLocation(),Targets[I]);
        if (Distance<Best) { Best=Distance; Result=I+1; }
    }
    return Result;
}

void ADock04State::RefreshCrew(AController* Leaving)
{
    ReadyCount=0;
    for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        if (*It!=Leaving && It->bReady) ++ReadyCount;
    ForceNetUpdate();
}

void ADock04Controller::ClientNotice_Implementation(const FString& Note)
{
    HQNote=Note;
    NoteUntil=GetWorld()->TimeSeconds+3;
}

namespace DockStationUI
{
constexpr int Confirm=10, Close=11;
constexpr float ListX=-584,ListY=-110,RowW=475;
constexpr float RowPitch(int Panel) { return Panel==2?42.f:54.f; }
constexpr float RowH(int Panel) { return Panel==2?38.f:46.f; }
constexpr float ActionX=56,ActionY=154,ActionW=498,ActionH=46;
constexpr float CloseW=152,CloseH=40;
int Rows(int Panel) { return Panel==1?3:Panel==2?HQ::SupplyRows:Panel==3?HQ::JobCount():2; }
}

void ADock04Controller::SetGaragePanel(int Panel)
{
    HQPanel=Panel;
    HQSelection=0;
    HQHover=INDEX_NONE;
    HQNote.Reset();
    bShowMouseCursor=Panel!=0;
    if (!Panel)
    {
        SetInputMode(FInputModeGameOnly());
        return;
    }
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    int W,H;
    GetViewportSize(W,H);
    if (W>0 && H>0) SetMouseLocation(W/2,H/2);
}

void ADock04Controller::GaragePointer(bool Click)
{
    float X,Y;
    int W,H;
    GetViewportSize(W,H);
    HQHover=INDEX_NONE;
    if (W<=0 || H<=0 || !GetMousePosition(X,Y)) return;
    const float Scale=FMath::Min(W/1280.f,H/720.f);
    GarageHit({X/Scale,Y/Scale},W/Scale,H/Scale,Click);
}

void ADock04Controller::GarageHit(FVector2D Point,float Width,float Height,bool Click)
{
    using namespace DockStationUI;
    const float CX=Width*.5f,CY=Height*.5f;
    auto Inside=[&](float X,float Y,float W,float H)
    {
        return Point.X>=X && Point.X<X+W && Point.Y>=Y && Point.Y<Y+H;
    };
    HQHover=INDEX_NONE;
    if (!HQPanel) return;
    for (int I=0;I<Rows(HQPanel);++I)
        if (Inside(CX+ListX,CY+ListY+I*RowPitch(HQPanel),RowW,RowH(HQPanel))) HQHover=I;
    if (Inside(CX+ActionX,CY+ActionY,ActionW,ActionH)) HQHover=Confirm;
    if (Inside(Width-52-CloseW,Height-66,CloseW,CloseH)) HQHover=Close;
    if (!Click || HQHover==INDEX_NONE) return;
    HQNote.Reset();
    if (HQHover==Close) SetGaragePanel(0);
    else if (HQHover==Confirm) ServerStation(HQPanel,HQSelection);
    else HQSelection=HQHover;
}

bool ADock04Controller::GarageInput(const FInputKeyEventArgs& Params)
{
    const auto Key=Params.Key;
    if (HQPanel && Params.Event==IE_DoubleClick && Key==EKeys::LeftMouseButton) return true;
    if (Params.Event!=IE_Pressed) return false;
    if (Key==EKeys::E || (HQPanel && (Key==EKeys::Escape || Key==EKeys::RightMouseButton)))
    {
        SetGaragePanel(HQPanel?0:HQStation());
        return true;
    }
    if (!HQPanel) return false;
    const int Count=DockStationUI::Rows(HQPanel);
    if (Key==EKeys::LeftMouseButton) GaragePointer(true);
    if (Key==EKeys::Up || Key==EKeys::MouseScrollUp) HQSelection=(HQSelection+Count-1)%Count;
    if (Key==EKeys::Down || Key==EKeys::MouseScrollDown) HQSelection=(HQSelection+1)%Count;
    if (Key==EKeys::Enter)
    {
        HQNote.Reset();
        ServerStation(HQPanel,HQSelection);
    }
    return true;
}

void ADock04Controller::CheckGarage(ADock04State& State)
{
    if (GetNetMode()!=NM_Standalone)
    {
        if (!HasAuthority() || GetNetMode()!=NM_ListenServer || !GetWorld()->NextURL.IsEmpty()) return;
        int Expected=4;
        FParse::Value(FCommandLine::Get(),TEXT("GarageCrew="),Expected);
        TArray<ADock04Controller*> Crew;
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        {
            if (It->AccountSlot.IsEmpty() || !It->GetPawn()) return;
            Crew.Add(*It);
        }
        if (Crew.Num()!=Expected || State.PlayerArray.Num()!=Expected) return;
        static int Phase=0,Frame=0;
        if (++Frame<40) return;
        Frame=0;
        if (Phase==0 && State.IsGarage())
        {
            GetPawn()->SetActorLocation(FVector(-380,225,92));
            ServerStation(3,0);
            for (auto* Member:Crew)
            {
                Member->GetPawn()->SetActorLocation(FVector(16,-210,92));
                Member->ServerStation(4,0);
                Member->GetPawn()->SetActorLocation(FVector(-620,-225+Crew.IndexOfByKey(Member)*150,92));
            }
            ensureAlways(State.ReadyCount==Expected);
            GetPawn()->SetActorLocation(FVector(16,-210,92));
            ServerStation(4,1);
            ++Phase;
        }
        else if (Phase==1 && State.IsExpedition())
        {
            if (!State.ExitLocked())
                for (int I=0;I<Crew.Num();++I)
                    Crew[I]->GetPawn()->SetActorLocation(Dock04::LoadingPoint()+FVector(100*I,0,0));
            State.TickEscape();
            State.Progress|=8;
            if (FParse::Param(FCommandLine::Get(),TEXT("RiftCheck")))
            {
                if (!State.InRift())
                {
                    State.Progress=23;
                    State.ApplyProgress();
                    Health=61;
                    GetPawn()->SetActorLocation({12425,350,92});
                    ServerUse();
                    ensureAlways(State.InRift());
                    GetPawn()->SetActorLocation({6460,570,342});
                    return;
                }
                if (State.ExitLocked())
                {
                    GetPawn()->SetActorLocation({6460,570,342});
                    return;
                }
                if (!State.bSealed || State.RiftAge()<14) return;
                ensureAlways(Health==61 && State.CargoValue()==18000 && State.bDoorApplied);
            }
            State.Deadline=.01f;
            State.TickEscape();
            ensureAlways(State.Outcome==1 && State.Passengers==Expected);
            ++Phase;
        }
        else if (Phase==2 && State.Outcome)
        {
            GetWorld()->ServerTravel(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage?listen"),true);
            ++Phase;
        }
        else if (Phase==3 && State.IsGarage())
        {
            for (auto* Member:Crew) if (!ensureAlways(Member->Balance>0 && Member->Kit==3)) return;
            UE_LOG(LogTemp,Display,TEXT("Garage crew verified players=%d bank=%lld"),Expected,Balance);
            ++Phase;
        }
        return;
    }
    if (!HasAuthority() || AccountSlot.IsEmpty() || !GetPawn() || GetNetMode()!=NM_Standalone) return;
    static int Trip=0;
    static int Step=0;
    auto* Op=CastChecked<ACoopOperator>(GetPawn());
    auto Press=[&](FKey Key)
    {
        FInputKeyEventArgs Event;
        Event.Key=Key;
        Event.Event=IE_Pressed;
        ensureAlways(InputKey(Event));
        Event.Event=IE_Released;
        InputKey(Event);
    };
    auto Shot=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Name,true,false); };
    if (!GetWorld()->NextURL.IsEmpty()) return;
    ++Step;
    if (State.IsGarage())
    {
        if (Step==26)
        {
            if (Trip==2)
            {
                if (ensureAlways(Kit==1 && Stock==3 && Balance>0))
                    UE_LOG(LogTemp,Display,TEXT("Garage loop verified bank=%lld stash=%d"),Balance,Stock);
                ConsoleCommand(TEXT("quit"));
                return;
            }
            Shot(TEXT("GarageRoom.png"));
        }
        if (Step==38)
        {
            Op->SetActorLocation(FVector(250,407,92));
            SetControlRotation(FRotator(0,90,0));
            Press(EKeys::E);
            ensureAlways(HQPanel==1 && (Kit&2));
            ensureAlways(bShowMouseCursor);
            GarageHit({220,420},1280,800,true);
            ensureAlways(HQSelection==2 && Kit==3);
            GarageHit({754,567},1280,800,true);
            if (!Trip) ensureAlways(Kit==3 && !Balance);
            else ensureAlways(Kit==5 && Stock==7);
        }
        if (Step==47) Shot(TEXT("GarageWall.png"));
        if (Step==55)
        {
            GarageHit({1140,754},1280,800,true);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            Op->SetActorLocation(FVector(-106,-365,92));
            ensureAlways(HQStation()==0);
            Op->SetActorLocation(FVector(DockGarage::Supplies.X,-390,92));
            SetControlRotation(FRotator(0,-90,0));
            Press(EKeys::E);
            ensureAlways(HQPanel==2 && HQSelection==0);
            if (Trip)
            {
                GarageHit({220,476},1280,800,true);
                ensureAlways(HQSelection==4 && !(Stock&128));
                GarageHit({754,567},1280,800,true);
                // Wrap from field pack through the charge and tools to spare ammo.
                for (int Index=4;Index<HQ::SupplyRows;++Index) Press(EKeys::MouseScrollDown);
                ensureAlways(HQSelection==0);
                Press(EKeys::Enter);
                ensureAlways((Kit&136)==136);
            }
        }
        if (Step==65) Shot(TEXT("GarageSupply.png"));
        if (Step==72)
        {
            Op->SetActorLocation(FVector(-380,225,92));
            Press(EKeys::RightMouseButton);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            Press(EKeys::E);
            if (Trip) Press(EKeys::Down);
            Press(EKeys::Enter);
            ensureAlways(State.Contract==Trip+1);
        }
        if (Step==75) Shot(TEXT("GaragePlan.png"));
        if (Step==77)
        {
            Press(EKeys::Escape);
            Op->SetActorLocation(FVector(16,-210,92));
            Press(EKeys::E);
            Press(EKeys::Down);
            Press(EKeys::Enter);
            ensureAlways(GetWorld()->NextURL.IsEmpty());
            Press(EKeys::Up);
            Press(EKeys::Enter);
            Press(EKeys::Down);
            ensureAlways(State.ReadyCount==1);
        }
        if (Step==81) Shot(TEXT("GarageVan.png"));
        if (Step==90)
        {
            Step=0;
            Press(EKeys::Enter);
        }
        return;
    }
    if (Step==1)
    {
        State.TickEscape();
        ensureAlways(State.IsA<ADockNightState>()==!!Trip && Op->Reserve[Trip+1]==(Trip?150:60));
        Op->SetActorLocation(FVector(1090,0,92));
        SetControlRotation(FRotator(14,180,0));
    }
    if (Step==37) Shot(Trip?TEXT("BayNight.png"):TEXT("BayDay.png"));
    if (Step==45 && Trip) SetPacking(true);
    if (Step==53 && Trip) Shot(TEXT("GarageBag.png"));
    if (Step==60)
    {
        SetPacking(false);
        Op->SetActorLocation(Dock04::LoadingPoint());
        State.Progress|=8;
        State.Deadline=.01f;
        if (Trip) Op->Life=2;
        State.TickEscape();
        const auto Paid=Balance;
        SettleRaid(State);
        ensureAlways(State.Outcome==(Trip?2:1) && !bBankError && Balance==Paid && Paid>0);
    }
    if (Step==72) Shot(Trip?TEXT("GarageFailed.png"):TEXT("GarageWon.png"));
    if (Step==80)
    {
        ++Trip;
        Step=0;
        GetWorld()->ServerTravel(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"),true);
    }
}
