bool ADock04State::IsGarage() const { return IsA<ADockGarageState>(); }
bool ADock04State::IsExpedition() const { return IsA<ADockExpeditionState>(); }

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
    if (!State.IsGarage() || !AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
    if (!HasAuthority() || !GetPawn()) return;
    if (GetNetMode()==NM_ListenServer)
    {
        static bool Done=false;
        if (Done || State.PlayerArray.Num()!=4) return;
        TArray<ADock04Controller*> Crew;
        for (TActorIterator<ADock04Controller> It(GetWorld());It;++It)
        {
            if (!It->GetPawn() || !It->AccountSlot.StartsWith(TEXT("PB_Dock04_Test_"))) return;
            Crew.Add(*It);
        }
        if (Crew.Num()!=4) return;
        Done=true;
        auto Station=[](ADock04Controller* Member,FVector Point,int Id,int Row)
        {
            Member->GetPawn()->SetActorLocation(Point);
            Member->ServerStation(Id,Row);
        };
        const FVector Planning(-380,225,92),VanDesk(16,-210,92);
        Station(this,Planning,3,0);
        ensureAlways(State.Contract==5);
        for (int I=0;I<4;++I)
        {
            Station(Crew[I],VanDesk,4,0);
            Crew[I]->GetPawn()->SetActorLocation(FVector(-620,-225+I*150,92));
        }
        ensureAlways(State.ReadyCount==4);
        for (auto* Member:Crew)
            if (Member!=this) Station(Member,Planning,3,1);
        ensureAlways(State.Contract==5);
        Station(this,Planning,3,1);
        ensureAlways(State.Contract==6 && State.ReadyCount==0);
        Station(this,VanDesk,4,1);
        ensureAlways(GetWorld()->NextURL.IsEmpty());
        UE_LOG(LogTemp,Display,TEXT("Garage crew verified players=4"));
        return;
    }
    if (GetNetMode()!=NM_Standalone) return;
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
            Shot(TEXT("GarageRoom.png"));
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
            ensureAlways(Kit==3 && !Balance);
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
        }
        if (Step==65) Shot(TEXT("GarageSupply.png"));
        if (Step==72)
        {
            Op->SetActorLocation(FVector(-380,225,92));
            Press(EKeys::RightMouseButton);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            Press(EKeys::E);
            Press(EKeys::Enter);
            ensureAlways(State.Contract==5 && HQ::JobCount()==2);
            Press(EKeys::Down);
            Press(EKeys::Enter);
            ensureAlways(State.Contract==6);
            ServerStation(3,2);
            ensureAlways(State.Contract==6);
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
            Press(EKeys::Escape);
            ensureAlways(!HQPanel && !bShowMouseCursor);
            UE_LOG(LogTemp,Display,TEXT("Garage dispatch verified tutorial=5 night=6 ready=1"));
        }
    }
}
