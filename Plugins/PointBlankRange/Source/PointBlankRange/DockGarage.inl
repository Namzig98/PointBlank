bool ADock04State::IsGarage() const { return IsA<ADockGarageState>(); }
bool ADock04State::IsExpedition() const { return IsA<ADockExpeditionState>(); }

// Static map anchors are resolved independently on the host and each client.
// Once the map supplies any anchors, missing stations stay unavailable.
void ADockGarageState::ResolveStations()
{
    static const FName TagsByStation[]={TEXT("Garage.Armory"),TEXT("Garage.Supplies"),
        TEXT("Garage.Planning"),TEXT("Garage.Deploy")};
    for (auto& Points:StationPoints) Points.Reset();
    bool Tagged=false;
    for (TActorIterator<AActor> It(GetWorld());It;++It)
        for (int I=0;I<4;++I)
            if (It->ActorHasTag(TagsByStation[I]))
            {
                StationPoints[I].Add(It->GetActorLocation());
                Tagged=true;
            }
    if (Tagged) return;
    StationPoints[0].Add(DockGarage::Armory);
    StationPoints[1].Add(DockGarage::Supplies);
    StationPoints[2].Add(DockGarage::Plan);
    StationPoints[3].Add(DockGarage::Deploy);
}

int ADockGarageState::NearbyStation(FVector Position) const
{
    double Best=185;
    int Result=0;
    for (int I=0;I<4;++I)
        for (const FVector& Point:StationPoints[I])
        {
            if (FMath::Abs(Position.Z-Point.Z)>140) continue;
            const double Distance=FVector::Dist2D(Position,Point);
            if (Distance<Best) { Best=Distance; Result=I+1; }
        }
    return Result;
}

int ADock04Controller::HQStation() const
{
    const auto* Garage=GetWorld()->GetGameState<ADockGarageState>();
    return Garage && GetPawn()?Garage->NearbyStation(GetPawn()->GetActorLocation()):0;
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
constexpr float RowPitch(int Panel) { return Panel==HQ::LoadoutPanel?39.f:Panel==2?42.f:54.f; }
constexpr float RowH(int Panel) { return Panel==HQ::LoadoutPanel?35.f:Panel==2?38.f:46.f; }
constexpr float ActionX=56,ActionY=154,ActionW=498,ActionH=46;
constexpr float CloseW=152,CloseH=40;
// Entry routes under the job list, and the two loadout drop targets.
constexpr float RouteX=ListX,RouteY=32,RouteW=RowW,RouteH=56,RoutePitch=60;
constexpr float DropX=60,DropY=-326,DropW=262,DropH=74,DropPitch=268;
int DropTarget(FVector2D Offset)
{
    const double X=Offset.X-DropX,Y=Offset.Y-DropY;
    if (X<0 || X>=DropPitch+DropW || Y<0 || Y>=DropH) return INDEX_NONE;
    return X<DropW?0:X>=DropPitch?1:INDEX_NONE;
}
void ReleaseGear(ADock04Controller& PC,FVector2D Offset)
{
    const int Item=PC.GearDrag;
    PC.GearDrag=INDEX_NONE;
    const int Target=DropTarget(Offset);
    if (PC.HQPanel==HQ::LoadoutPanel && Item!=INDEX_NONE && Target!=INDEX_NONE)
        PC.ServerGear(Target?EDockGearAction::Stash:EDockGearAction::Equip,Item);
}
int Rows(int Panel) { return Panel==HQ::LoadoutPanel?HQ::ItemCount-1:Panel==1?3:Panel==2?HQ::SupplyRows:Panel==3?HQ::JobCount():2; }
}

void ADock04Controller::SetGaragePanel(int Panel)
{
    GearDrag=INDEX_NONE;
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
    GearPointer=Point-FVector2D(CX,CY);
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
    if (Click && HQPanel==3 && HQSelection==1)
        for (int I=0;I<3;++I)
            if (Inside(CX+RouteX,CY+RouteY+I*RoutePitch,RouteW,RouteH)) { PlanRoute=I; HQNote.Reset(); return; }
    if (!Click || HQHover==INDEX_NONE) return;
    HQNote.Reset();
    if (HQHover==Close) SetGaragePanel(0);
    else if (HQHover==Confirm) ConfirmGarageSelection((GarageModifiers&12)!=0);
    else
    {
        HQSelection=HQHover;
        if (HQPanel==HQ::LoadoutPanel && (Stock&HQ::ItemBit(HQSelection+1)))
            GearDrag=HQSelection+1;
    }
}

void ADock04Controller::ConfirmGarageSelection(bool StashPurchase)
{
    if (HQPanel==4 && HQSelection==0)
    {
        if (const auto* Garage=GetWorld()->GetGameState<ADockGarageState>())
            ServerReady(Garage->PlanRevision,Kit,!bReady);
        return;
    }
    if (HQPanel==3 || HQPanel==4) { ServerStation(HQPanel,HQSelection); return; }
    if (HQPanel!=1 && HQPanel!=2 && HQPanel!=HQ::LoadoutPanel) return;
    const int Index=HQSelection+(HQPanel==2?3:HQPanel==HQ::LoadoutPanel?1:0);
    if (Index<=0 || Index>=HQ::ItemCount) return;
    const int Bit=HQ::ItemBit(Index);
    if (Stock&Bit) ServerGear((Kit&Bit)?EDockGearAction::Stash:EDockGearAction::Equip,Index);
    else if (HQPanel!=HQ::LoadoutPanel)
        ServerGear(StashPurchase?EDockGearAction::BuyStash:EDockGearAction::BuyEquip,Index);
}

bool ADock04Controller::GarageInput(const FInputKeyEventArgs& Params)
{
    // Never open an invisible station or consume the profile retry key.
    if (bLocalProfileError || bBankError)
    {
        if (HQPanel) SetGaragePanel(0);
        return false;
    }
    const auto Key=Params.Key;
#include "DockGearDrag.inl"
    if (HQPanel && Params.Event==IE_DoubleClick && Key==EKeys::LeftMouseButton) return true;
    // Refresh held state every frame (including after focus loss), then apply
    // events in order so fast Ctrl-release + recall cannot overwrite a preset.
    const FKey Modifiers[]={EKeys::LeftControl,EKeys::RightControl,EKeys::LeftShift,EKeys::RightShift};
    if (GarageModifierFrame!=GFrameCounter)
    {
        GarageModifierFrame=GFrameCounter;
        GarageModifiers=0;
        for (int I=0;I<4;++I)
            if (IsInputKeyDown(Modifiers[I])) GarageModifiers|=1<<I;
    }
    if (Key.IsModifierKey())
    {
        for (int I=0;I<4;++I)
            if (Key==Modifiers[I])
            {
                if (Params.Event==IE_Released) GarageModifiers&=~(1<<I);
                if (Params.Event==IE_Pressed) GarageModifiers|=1<<I;
            }
        return false;
    }
    if (Params.Event!=IE_Pressed) return false;
    if (HQPanel==3 && HQSelection==1 && (Key==EKeys::Q || Key==EKeys::R))
    {
        PlanRoute=(PlanRoute+(Key==EKeys::R?1:2))%3;
        HQNote.Reset();
        return true;
    }
    if ((HQPanel==1 || HQPanel==2) && (GarageModifiers&12) && (Key==EKeys::One || Key==EKeys::Two))
    {
        ServerGear(EDockGearAction::RestockPreset,Key==EKeys::One?0:1);
        return true;
    }
    if (Key==EKeys::L)
    {
        SetGaragePanel(HQPanel==HQ::LoadoutPanel?0:HQ::LoadoutPanel);
        return true;
    }
    if (HQPanel==HQ::LoadoutPanel)
    {
        if (Key==EKeys::One || Key==EKeys::Two)
        {
            const bool Save=(GarageModifiers&3)!=0;
            ServerGear(Save?EDockGearAction::SavePreset:EDockGearAction::ApplyPreset,Key==EKeys::One?0:1);
            return true;
        }
        if (Key==EKeys::BackSpace) { ServerGear(EDockGearAction::Strip,0); return true; }
    }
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
        ConfirmGarageSelection((GarageModifiers&12)!=0);
    }
    return true;
}
