// Included with the shared objective list. Derive contents from replicated
// ownership, so picking up a case and packing it are one server operation.
namespace
{
constexpr int Columns=4,BasePackRows=3;
int PackRows(const ACoopOperator& Player) { return BasePackRows+((Player.GearMask() & 128)?1:0); }
int PackCapacity(const ACoopOperator& Player) { return Columns*PackRows(Player); }
// Keep the quest tiles and cell pitch fixed. Use the space above the
// divider and carried value for the extra row.
int PackTop(int Height) { return Height>BasePackRows?288:330; }
constexpr int BagX=343,NearbyX=1029,PackWidth=1440,PackHeight=810;
constexpr int GridX=BagX+17,PackCellPitch=77;
constexpr uint8 Rotated=16,AutoCell=255;
constexpr float RummageSeconds=2.2f;
bool UnknownCase(const ADock04Controller& PC,EJob Kind)
{
    return IsFind(Kind) && !PC.Identified.Contains(uint8(Kind));
}
bool UsesGrid(EJob Item)
{
    return Item==EJob::Cash || IsFind(Item);
}
// Low four bits index the top left cell. Bit four turns the footprint.
FIntPoint ShapeOf(const ADock04State& State,EJob Item,bool Turn=false)
{
    FIntPoint Size=Item==EJob::Cash?FIntPoint(3,2):FIntPoint(1,1);
    const int Index=uint8(Item)-FirstFind;
    if (IsFind(Item) && State.Finds.IsValidIndex(Index) && State.Finds[Index].Type)
    {
        const auto& Spec=Catalog[State.Finds[Index].Type-1];
        Size={Spec.Width,Spec.Height};
    }
    if (Turn) Swap(Size.X,Size.Y);
    return Size;
}
FIntPoint Anchor(uint8 Cell) { return {(Cell&15)%Columns,(Cell&15)/Columns}; }
uint8 PositionOf(const ADock04State& State,EJob Item)
{
    if (IsFind(Item)) return State.Finds[uint8(Item)-FirstFind].Cell;
    return State.CashCell;
}
int MaskOf(const ADock04State& State,EJob Item,uint8 Cell,int Height)
{
    const FIntPoint P=Anchor(Cell),D=ShapeOf(State,Item,Cell&Rotated);
    if (Cell>=32 || P.X+D.X>Columns || P.Y+D.Y>Height) return 0;
    int Mask=0;
    for (int Y=0;Y<D.Y;++Y) Mask|=((1<<D.X)-1)<<((Y+P.Y)*Columns+P.X);
    return Mask;
}
template<class F> void EachCargo(const ADock04State& State,const ACoopOperator& Player,F Visit)
{
    if (State.Carrier==&Player) Visit(EJob::Cash);
    for (int I=0;I<State.Finds.Num();++I)
        if (State.Finds[I].Holder==&Player) Visit(EJob(FirstFind+I));
}
int LootValue(const ADock04State& State,EJob Kind)
{
    if (IsFind(Kind))
    {
        const int Index=uint8(Kind)-FirstFind;
        if (!State.Finds.IsValidIndex(Index)) return 0;
        const int Type=State.Finds[Index].Type;
        return Type>0 && Type<=int(UE_ARRAY_COUNT(Catalog))?FMath::RoundToInt(Catalog[Type-1].Value*DockDev::For(State).Loot):0;
    }
    return Kind==EJob::Cash?State.PayrollValue():0;
}
int StashValue(const ADock04State& State,const ACoopOperator& Player)
{
    int Total=0;
    EachCargo(State,Player,[&](EJob Kind){ Total+=LootValue(State,Kind); });
    return Total;
}
int OccupiedCells(const ADock04State& State,const ACoopOperator& Player,EJob Ignore=EJob::None)
{
    int Mask=0;
    EachCargo(State,Player,[&](EJob K){ if (K!=Ignore) Mask|=MaskOf(State,K,PositionOf(State,K),PackRows(Player)); });
    return Mask;
}
int PackLoad(const ADock04State& State,const ACoopOperator& Player)
{
    return FMath::CountBits64(uint64(OccupiedCells(State,Player)));
}
bool PlaceCargo(ADock04State& State,const ACoopOperator& Player,EJob Item,uint8 Cell)
{
    const int Used=OccupiedCells(State,Player,Item);
    auto Fits=[&](uint8 C){ const int Mask=MaskOf(State,Item,C,PackRows(Player)); return Mask && !(Mask&Used); };
    if (Cell==AutoCell)
    {
        // Prefer the displayed orientation, then try a quarter turn without repacking.
        for (uint8 I=0;I<PackCapacity(Player);++I) if (Fits(I)) { Cell=I; break; }
        if (Cell==AutoCell)
            for (uint8 I=0;I<PackCapacity(Player);++I) if (Fits(I|Rotated)) { Cell=I|Rotated; break; }
    }
    if (!Fits(Cell)) return false;
    if (IsFind(Item)) State.Finds[uint8(Item)-FirstFind].Cell=Cell;
    else if (Item==EJob::Cash) State.CashCell=Cell;
    return true;
}
FIntPoint GridPoint(FVector2D P,int Height=BasePackRows)
{
    return {FMath::FloorToInt32((P.X-GridX)/PackCellPitch),FMath::FloorToInt32((P.Y-PackTop(Height))/PackCellPitch)};
}
bool OnGrid(FIntPoint P,int Height) { return P.X>=0 && P.Y>=0 && P.X<Columns && P.Y<Height; }
uint8 TargetCell(const ADock04Controller& PC,FVector2D Point,int Height)
{
    const FIntPoint P=GridPoint(Point,Height)-PC.GrabCell;
    return OnGrid(P,Height)?uint8(P.X+P.Y*Columns+(PC.bRotateItem?Rotated:0)):AutoCell;
}
constexpr int BoxX=NearbyX+25,BoxY=198,BoxRows=4;
int BoxOccupied(const ADock04State& State,int BoxId)
{
    int Mask=0;
    for (int I=0;I<State.Finds.Num();++I)
    {
        const auto& F=State.Finds[I];
        if (F.Type && F.BoxId==BoxId && !F.Holder && !F.Stowed && F.Drop.IsZero())
            Mask|=MaskOf(State,EJob(FirstFind+I),F.BoxCell,BoxRows);
    }
    return Mask;
}
bool FitsBox(const ADock04State& State,EJob K,int BoxId,uint8 Target)
{
    const int Mask=MaskOf(State,K,Target,BoxRows);
    return IsFind(K) && Mask && BoxId>=0 && BoxId<ActiveBoxes(State) && BoxUnlocked(State,BoxId) && !(Mask&BoxOccupied(State,BoxId));
}
// A failed floor drop can no longer assume the original space is still free.
void RecoverFind(ADock04State& State,int I)
{
    auto& F=State.Finds[I];
    const auto K=EJob(FirstFind+I);
    if (FitsBox(State,K,F.BoxId,F.BoxCell)) return;
    for (int N=0;N<ActiveBoxes(State);++N)
    {
        const int Id=(F.BoxId+N)%ActiveBoxes(State);
        if (!BoxUnlocked(State,Id)) continue;
        const int Used=BoxOccupied(State,Id);
        for (uint8 Cell=0;Cell<32;++Cell)
        {
            const int Mask=MaskOf(State,K,Cell,BoxRows);
            if (Mask && !(Mask&Used)) { F.BoxId=Id; F.BoxCell=Cell; return; }
        }
    }
    // Fragmented free cells can strand a 3x3 case. Leave it loose above its
    // original box so the recovery path never produces overlapping items.
    F.Drop=BoxLocation(State,F.BoxId)+FVector(0,0,28);
}
FIntPoint BoxPoint(FVector2D P)
{
    return {FMath::FloorToInt32((P.X-BoxX)/PackCellPitch),FMath::FloorToInt32((P.Y-BoxY)/PackCellPitch)};
}
bool OnBox(FIntPoint P) { return P.X>=0 && P.X<Columns && P.Y>=0 && P.Y<BoxRows; }
uint8 BoxTarget(const ADock04Controller& PC,FVector2D Point)
{
    const auto P=BoxPoint(Point);
    const auto Origin=P-PC.GrabCell;
    return OnBox(P) && OnBox(Origin)?uint8(Origin.X+Columns*Origin.Y+(PC.bRotateItem?Rotated:0)):AutoCell;
}
struct FPackView
{
    TArray<EJob,TInlineAllocator<4>> Nearby,Contents;
    const ADock04State& RaidState;
    const int BagRows;
    int BoxIndex=INDEX_NONE,BoxCount=0;
    FPackView(const ADock04State& State,const ACoopOperator& Player) : RaidState(State),BagRows(PackRows(Player))
    {
        for (const auto& Task : Tasks(State,Player))
            if (Task.Kind==EJob::Cash && InReach(Player,Task)) Nearby.Add(Task.Kind);
        const auto Finds=NearbyFinds(State,Player);
        for (auto K : Finds)
        {
            const int I=uint8(K)-FirstFind;
            if (State.Finds[I].Drop.IsZero())
            {
                BoxIndex=State.Finds[I].BoxId;
                Nearby.Insert(K,BoxCount++);
            }
            else Nearby.Add(K);
        }
        // Leave the empty grid visible after taking the last item.
        if (BoxIndex==INDEX_NONE) BoxIndex=ReachableBox(State,Player);
        EachCargo(State,Player,[&](EJob K){Contents.Add(K);});
    }
    static bool Inside(FVector2D P,float X,float Y,float Width,float Height)
    {
        return P.X>=X && P.X<X+Width && P.Y>=Y && P.Y<Y+Height;
    }
    static float Scale(float W,float H)
    {
        const float Fit=FMath::Min(W/PackWidth,H/PackHeight);
        // Keep the compact layout readable on smaller windows without cropping.
        return FMath::Min(Fit,FMath::Max(.76f,Fit*.88f)*DockUI()[FDockUI::Pack]);
    }
    static FVector2D FromScreen(float X,float Y,float W,float H)
    {
        const float S=Scale(W,H);
        return {(X-W*.5f)/S+PackWidth/2,(Y-H*.5f)/S+PackHeight/2};
    }
    // The footer is bottom-aligned, while the grid and pointer are centered.
    static bool CloseButton(FVector2D P,float Margin)
    { return P.X>=1310 && P.X<1440 && P.Y>=736+Margin; }
    static int WeaponAt(FVector2D P)
    {
        if (Inside(P,225,398,101,118)) return 0;
        if (Inside(P,33,398,184,118)) return 1;
        if (Inside(P,33,528,184,112)) return 2;
        return INDEX_NONE;
    }
    static int Column(FVector2D P)
    {
        return Inside(P,NearbyX,130,391,550)?0:Inside(P,BagX,130,341,580)?1:-1;
    }
    // The same hit test drives both the drop cue and the release action.
    // Protect the rails and the entire gear/pack area, including the grid margins.
    static bool DropZone(FVector2D P)
    {
        if (P.Y<74 || P.Y>=736) return false;
        return !Inside(P,0,130,BagX+341,580);
    }
    bool BoxPage(int Page) const { return BoxIndex!=INDEX_NONE && Page==0; }
    int Pages() const { return FMath::Max(1,(BoxIndex!=INDEX_NONE?1:0)+(Nearby.Num()-BoxCount+3)/4); }
    int PageOf(int I) const { return I<BoxCount?0:(BoxIndex!=INDEX_NONE?1:0)+(I-BoxCount)/4; }
    FIntRect ItemRect(int I,const ADock04Controller& PC) const
    {
        if (I<BoxCount)
        {
            const EJob K=Nearby[I];
            const uint8 Cell=RaidState.Finds[uint8(K)-FirstFind].BoxCell;
            const auto P=Anchor(Cell);
            const FIntPoint D=UnknownCase(PC,K)?FIntPoint(1,1):ShapeOf(RaidState,K,Cell&Rotated);
            const int X=BoxX+P.X*PackCellPitch,Y=BoxY+P.Y*PackCellPitch;
            return {X,Y,X+D.X*PackCellPitch-3,Y+D.Y*PackCellPitch-3};
        }
        const int Step=Nearby.Num()-BoxCount>2 || Nearby.ContainsByPredicate(IsFind)?86:172;
        const int X=BoxX+((I-BoxCount)%4)*Step;
        return {X,BoxY,X+Step-4,BoxY+169};
    }
    EJob Hit(FVector2D P,int Page,const ADock04Controller& PC) const
    {
        const int Side=Column(P);
        if (Side<0) return EJob::None;
        if (Side)
        {
            const auto Pos=GridPoint(P,BagRows);
            if (OnGrid(Pos,BagRows))
                for (auto K : Contents)
                    if (MaskOf(RaidState,K,PositionOf(RaidState,K),BagRows) & (1<<(Pos.Y*Columns+Pos.X))) return K;
            return EJob::None;
        }
        Page=FMath::Clamp(Page,0,Pages()-1);
        for (int I=0;I<Nearby.Num();++I)
        {
            if (PageOf(I)!=Page) continue;
            const auto R=ItemRect(I,PC);
            if (Inside(P,R.Min.X,R.Min.Y,R.Width(),R.Height())) return Nearby[I];
        }
        return EJob::None;
    }
};
}

void ADock04Controller::StartRummage(uint8 Item)
{
    if (Searching || !UnknownCase(*this,EJob(Item))) return;
    Searching=Item;
    SearchStart=GetWorld()->GetTimeSeconds();
    ServerRummage(Item);
}

void ADock04Controller::ServerRummage_Implementation(uint8 Item)
{
    if (!CanPlay()) return;
    GetWorldTimerManager().ClearTimer(RummageTimer);
    PendingSearch=0;
    if (!Item) return;
    if (AccountSlot.IsEmpty()) { ClientRummaged(Item,false); return; }
    if (!UnknownCase(*this,EJob(Item)))
    {
        ClientRummaged(Item,Identified.Contains(Item));
        return;
    }
    PendingSearch=Item;
    ServerStart=GetWorld()->GetTimeSeconds();
    GetWorldTimerManager().SetTimer(RummageTimer,this,&ADock04Controller::AdvanceRummage,.1f,true);
    AdvanceRummage();
}

void ADock04Controller::AdvanceRummage()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    const bool Valid=State && Op && !Op->Life && !State->Outcome &&
        (State->Deadline<=0 || State->Deadline>State->GetServerWorldTimeSeconds()) &&
        FPackView(*State,*Op).Nearby.Contains(EJob(PendingSearch));
    if (Valid && GetWorld()->GetTimeSeconds()-ServerStart<(IsFind(EJob(PendingSearch))?1.4f:RummageSeconds)) return;
    GetWorldTimerManager().ClearTimer(RummageTimer);
    if (Valid) Identified.Add(PendingSearch);
    ClientRummaged(PendingSearch,Valid);
    PendingSearch=0;
}

void ADock04Controller::ClientRummaged_Implementation(uint8 Item,bool Success)
{
    if (Success) Identified.Add(Item);
    if (Searching!=Item) return;
    Searching=0;
    if (bPacking) ClientPackNotice_Implementation(Success?TEXT("Identified. Drag or Ctrl-click to pack."):TEXT("Search interrupted. Case unavailable."));
}

void ADock04Controller::ServerStoreFind_Implementation(uint8 Item,uint8 BoxId,uint8 Target)
{
    if (!CanPlay()) return;
    if (AccountSlot.IsEmpty()) return;
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !Op || Op->Life || State->Outcome ||
        (State->Deadline>0 && State->Deadline<=State->GetServerWorldTimeSeconds()) ||
        !IsFind(EJob(Item)) || !State->Finds.IsValidIndex(Item-FirstFind) || BoxId>=ActiveBoxes(*State) ||
        (State->IsNightShift() && BoxId==NightShift::SafeBox)) return;
    auto& F=State->Finds[Item-FirstFind];
    if (!F.Type || F.Stowed || F.Holder!=Op) return;
    if (!InReach(*Op,{EJob::Cash,BoxLocation(*State,BoxId),FString()}) || !FitsBox(*State,EJob(Item),BoxId,Target))
    {
        ClientPackNotice(TEXT("Cannot place here. Item kept in backpack."));
        return;
    }
    F.BoxId=BoxId;
    F.BoxCell=Target;
    F.Drop=FVector::ZeroVector;
    F.Holder=nullptr;
    State->ApplyProgress();
    State->ForceNetUpdate();
    ClientPackNotice(TEXT("Stored in lockbox."));
}

void ADock04Controller::ServerPack_Implementation(uint8 Item,bool Drop,uint8 Place,bool Move)
{
    if (!CanPlay()) return;
    if (AccountSlot.IsEmpty()) return;
    const auto Kind=EJob(Item);
    if (Move)
    {
        auto* Raid=GetWorld()->GetGameState<ADock04State>();
        auto* PawnOp=Cast<ACoopOperator>(GetPawn());
        if (!Raid || !PawnOp || PawnOp->Life || Raid->Outcome || Drop || Place==AutoCell ||
            (Raid->Deadline>0 && Raid->Deadline<=Raid->GetServerWorldTimeSeconds())) return;
        if (!FPackView(*Raid,*PawnOp).Contents.Contains(Kind)) return;
        if (!PlaceCargo(*Raid,*PawnOp,Kind,Place)) ClientPackNotice(TEXT("Blocked. Item stayed in place."));
        else Raid->ForceNetUpdate();
        return;
    }
    if (IsFind(Kind))
    {
        auto* RaidState=GetWorld()->GetGameState<ADock04State>();
        auto* PlayerOp=Cast<ACoopOperator>(GetPawn());
        const int I=Item-FirstFind;
        if (!RaidState || !RaidState->Finds.IsValidIndex(I) || !PlayerOp || PlayerOp->Life || RaidState->Outcome ||
            (RaidState->Deadline>0 && RaidState->Deadline<=RaidState->GetServerWorldTimeSeconds())) return;
        auto& F=RaidState->Finds[I];
        if (Drop)
        {
            if (F.Holder!=PlayerOp) return;
            RaidState->DropShipment(PlayerOp,true,I);
            ClientPackNotice(F.Drop.IsZero()?TEXT("Returned to lockbox."):TEXT("Dropped from backpack."));
            return;
        }
        if (UnknownCase(*this,Kind) || !NearbyFinds(*RaidState,*PlayerOp).Contains(Kind))
        {
            ClientPackNotice(TEXT("Unsearched or no longer available."));
            return;
        }
        OffBooks::Update(*RaidState);
        if (!PlaceCargo(*RaidState,*PlayerOp,Kind,Place))
        {
            ClientPackNotice(TEXT("No fit. Rearrange or rotate with R."));
            return;
        }
        const bool Disarmed=F.Type==OffBooks::Live;
        if (Disarmed)
        {
            F.Type=OffBooks::Clean;
            RaidState->DyeAt=0;
        }
        PlayerOp->PlayInteraction(F.Drop.IsZero()?BoxLocation(*RaidState,F.BoxId):FVector(F.Drop),EOperatorGesture::Pull);
        F.DroppedBy.Reset();
        F.Holder=PlayerOp;
        F.Drop=FVector::ZeroVector;
        const bool Tripped=TraceParcel::Pickup(*RaidState,I);
        RaidState->ApplyProgress();
        RaidState->ForceNetUpdate();
        ClientPackNotice(Tripped?TEXT("Tracker tripped. Security alerted."):
            Disarmed?TEXT("Dye pack removed. Unload at the van."):
            F.Type==OffBooks::Stained?TEXT("Ink-stained. Salvage value only."):TEXT("Packed. Unload at the van."));
        return;
    }
    if (Kind!=EJob::Cash) return;
    if (!Drop) { UseNearby(Item,Place); return; }
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!State || !Op || Op->Life || State->Outcome || (State->Deadline>0 && State->Deadline<=State->GetServerWorldTimeSeconds())) return;
    if (State->Carrier!=Op) return;
    State->DropShipment(Op,true);
    ClientPackNotice(TEXT("Dropped from backpack."));
}

void ADock04Controller::ClientPackNotice_Implementation(const FString& Message)
{
    PackMessage=Message;
    MessageUntil=GetWorld()->GetTimeSeconds()+2.4f;
}

void ADock04Controller::ClientInspect_Implementation()
{
    if (!bPacking) SetPacking(true);
}

void ADock04Controller::SetPacking(bool Open)
{
    if (!IsLocalController() || Open==bPacking) return;
    LootPage=0;
    bPacking=Open;
    bShowMouseCursor=Open;
    DragItem=0;
    MessageUntil=0;
    if (Open)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
        int32 W,H;
        GetViewportSize(W,H);
        SetMouseLocation(W/2,H/2);
        PackCursor={PackWidth/2,PackHeight/2};
        auto* State=GetWorld()->GetGameState<ADock04State>();
        auto* Op=Cast<ACoopOperator>(GetPawn());
        if (State && Op)
        {
            const FPackView View(*State,*Op);
            for (auto Item : View.Nearby)
                if (UnknownCase(*this,Item)) { StartRummage(uint8(Item)); break; }
        }
    }
    else
    {
        if (Searching) { Searching=0; ServerRummage(0); }
        bSuppressShot=IsInputKeyDown(EKeys::LeftMouseButton);
        SetInputMode(FInputModeGameOnly());
    }
}

void ADock04Controller::PackPointer(FVector2D Point,bool Pressed,bool Released,bool QuickTake)
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!bPacking || !State || !Op || Op->Life || State->Outcome) return;
    PackCursor=Point;
    const int Side=FPackView::Column(Point);
    if (Pressed)
    {
        DragItem=0;
        int32 W,H;
        GetViewportSize(W,H);
        const float Margin=W>0 && H>0 ? (H/FPackView::Scale(W,H)-PackHeight)*.5f : 0;
        if (FPackView::CloseButton(Point,Margin)) { SetPacking(false); return; }
        const int Weapon=FPackView::WeaponAt(Point);
        if (Weapon!=INDEX_NONE) { Op->SelectWeapon(Weapon); return; }
        const FPackView View(*State,*Op);
        if (View.Pages()>1 && FPackView::Inside(Point,NearbyX+192,130,199,68))
        {
            LootPage=(LootPage+1)%View.Pages();
            return;
        }
        DragItem=uint8(View.Hit(Point,LootPage,*this));
        if (UnknownCase(*this,EJob(DragItem)))
        {
            StartRummage(DragItem);
            DragItem=0;
        }
        if (QuickTake && Side==0 && DragItem)
        {
            const uint8 Item=DragItem;
            DragItem=0;
            MessageUntil=0;
            ServerPack(Item,false);
            return;
        }
        bDragOut=Side==1;
        DragBox=View.BoxPage(LootPage)?View.BoxIndex:INDEX_NONE;
        const uint8 Origin=bDragOut && DragItem?PositionOf(*State,EJob(DragItem)):
            DragBox!=INDEX_NONE && IsFind(EJob(DragItem))?State->Finds[DragItem-FirstFind].BoxCell:0;
        bRotateItem=(Origin&Rotated)!=0;
        GrabCell=bDragOut?GridPoint(Point,View.BagRows)-Anchor(Origin):FIntPoint::ZeroValue;
        if (DragItem && !bDragOut && View.BoxPage(LootPage))
        {
            const auto R=View.ItemRect(View.Nearby.IndexOfByKey(EJob(DragItem)),*this);
            GrabCell={int(Point.X-R.Min.X)/PackCellPitch,int(Point.Y-R.Min.Y)/PackCellPitch};
        }
        MessageUntil=0;
    }
    if (Released && DragItem)
    {
        const uint8 Item=DragItem;
        DragItem=0;
        if (bDragOut && Side==0 && DragBox!=INDEX_NONE)
        {
            const uint8 Target=BoxTarget(*this,Point);
            if (!IsFind(EJob(Item))) ClientPackNotice_Implementation(TEXT("Mission cargo cannot go in a lockbox."));
            else if (Target==AutoCell) ClientPackNotice_Implementation(TEXT("Place inside the lockbox grid."));
            else ServerStoreFind(Item,DragBox,Target);
        }
        else if (bDragOut && FPackView::DropZone(Point)) ServerPack(Item,true);
        else if (Side==1)
        {
            const int Height=PackRows(*Op);
            const uint8 Target=TargetCell(*this,Point,Height);
            if (Target!=AutoCell && OnGrid(GridPoint(Point,Height),Height)) ServerPack(Item,false,Target,bDragOut);
            else ClientPackNotice_Implementation(TEXT("Drop inside the backpack grid."));
        }
    }
}

bool ADock04Controller::PackInput()
{
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=Cast<ACoopOperator>(GetPawn());
    if (!Op || !State || State->Outcome || Op->Life || Op!=GetViewTarget())
    {
        SetPacking(false);
        return false;
    }
    if (!bPacking)
    {
        if (!WasInputKeyJustPressed(EKeys::I)) return false;
        SetPacking(true);
        return true;
    }
    if (WasInputKeyJustPressed(EKeys::I) || WasInputKeyJustPressed(EKeys::E) ||
        WasInputKeyJustPressed(EKeys::RightMouseButton) || WasInputKeyJustPressed(EKeys::Escape))
    {
        SetPacking(false);
        return true;
    }
    if (!Searching)
    {
        const FPackView View(*State,*Op);
        LootPage=FMath::Min(LootPage,View.Pages()-1);
        for (auto Kind : View.Nearby)
            if (UnknownCase(*this,Kind)) { StartRummage(uint8(Kind)); break; }
    }
    UpdatePackPointer(false,false);
    return true;
}

// Sample the viewport at each button event. A fast drag can start and
// finish between ticks, in which case polling sees only its end point.
bool ADock04Controller::InputKey(const FInputKeyEventArgs& Params)
{
    if (!CanPlay()) return Super::InputKey(Params); // F6 still reaches profile recovery.
    if (GetWorld() && GetWorld()->GetGameState<ADockGarageState>())
        return GarageInput(Params) || Super::InputKey(Params);
#if !UE_BUILD_SHIPPING
    if (!bPacking && !DragItem && GetWorld())
        if (auto* DevState=GetWorld()->GetGameState<ADock04State>(); DevState && DockDev::Enabled(*DevState) &&
            DockDev::Handle(*this,*DevState,Params)) return true;
    if (!DragItem && DockUI().Handle(Params)) return true;
#endif
    if (bPacking && !DragItem && Params.Event==IE_Pressed &&
        (Params.Key==EKeys::One || Params.Key==EKeys::Two || Params.Key==EKeys::Three))
    {
        if (auto* Op=Cast<ACoopOperator>(GetPawn()))
            Op->SelectWeapon(Params.Key==EKeys::One?0:Params.Key==EKeys::Two?1:2);
        return true;
    }
    if (bPacking && Params.Key==EKeys::R && Params.Event==IE_Pressed)
    {
        auto* State=GetWorld()->GetGameState<ADock04State>();
        if (DragItem && State)
        {
            const auto D=ShapeOf(*State,EJob(DragItem),bRotateItem);
            if (D.X!=D.Y)
            {
                GrabCell={GrabCell.Y,GrabCell.X};
                bRotateItem=!bRotateItem;
            }
        }
        return true;
    }
    if (bPacking && Params.Key==EKeys::LeftMouseButton)
    {
        const bool Pressed=Params.Event==IE_Pressed || Params.Event==IE_DoubleClick;
        UpdatePackPointer(Pressed,Params.Event==IE_Released);
        if (Pressed) return true;
    }
    return Super::InputKey(Params);
}

void ADock04Controller::UpdatePackPointer(bool Pressed,bool Released)
{
    float X,Y;
    int32 W,H;
    GetViewportSize(W,H);
    if (W>0 && H>0 && GetMousePosition(X,Y) && X>=0 && Y>=0 && X<W && Y<H)
    {
        const bool QuickTake=Pressed && (IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl));
        PackPointer(FPackView::FromScreen(X,Y,W,H),Pressed,Released,QuickTake);
    }
    else DragItem=0;
}
