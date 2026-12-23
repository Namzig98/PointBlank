if (PC->bPacking && !Op->Life)
{
    const float S=LayoutScale;
    const float X0=(W/S-PackWidth)*.5f,CenterY=(H/S-PackHeight)*.5f;
    float Y0=CenterY;
    const FPackView Pack(*State,*Op);
    const int Load=PackLoad(*State,*Op),Capacity=PackCapacity(*Op);
    const bool Expanded=Pack.BagRows>BasePackRows;
    const int GridY=PackTop(Pack.BagRows);
    const int Occupied=OccupiedCells(*State,*Op);
    const int Page=FMath::Min(PC->LootPage,Pack.Pages()-1);
    const auto Drag=EJob(PC->DragItem), Hover=Pack.Hit(PC->PackCursor,Page,*PC);
    const bool Held=PC->DragItem && (PC->bDragOut?Pack.Contents.Contains(Drag):Pack.Nearby.Contains(Drag));
    const bool Dragging=Held && UsesGrid(Drag);
    const bool BoxPanel=Held && PC->bDragOut && PC->DragBox!=INDEX_NONE && FPackView::Column(PC->PackCursor)==0;
    const bool Store=BoxPanel && Pack.BoxPage(Page) && Pack.BoxIndex==PC->DragBox && OnBox(BoxPoint(PC->PackCursor));
    const bool Dropping=Held && PC->bDragOut && !BoxPanel && FPackView::DropZone(PC->PackCursor);
    const bool TakingKey=Held && !Dragging && FPackView::Column(PC->PackCursor)==1;
    const bool Preview=Dragging && OnGrid(GridPoint(PC->PackCursor,Pack.BagRows),Pack.BagRows);
    const uint8 Target=TargetCell(*PC,PC->PackCursor,Pack.BagRows);
    const int PreviewMask=Preview?MaskOf(*State,Drag,Target,Pack.BagRows):0;
    const bool Full=BoxPanel?(!Store || !FitsBox(*State,Drag,Pack.BoxIndex,BoxTarget(*PC,PC->PackCursor))):
        Preview && (!PreviewMask || (PreviewMask&OccupiedCells(*State,*Op,Drag)));
    // Your gear is laid out in front of you: a kit roll, the open duffel, and the case you are robbing.
    Dim(W/S*.5f,H/S*.5f,W/S*2.2f,H/S*2.2f,FMath::Min(1.f,.62f+Tune[FDockUI::Veil]*.5f));
    auto Layer=[&](EArt Id,float X,float Y,float DX,float DY,FLinearColor Color=FLinearColor::White)
    {
        if (auto* Tex=GearIcons[uint8(Id)].Get()) Redline->Image(Tex,X0+X,Y0+Y,DX,DY,Color);
    };
    // The van does not wait while you pack. Drawn over the shade so it stays readable.
#include "DockHudClock.inl"
    // Soft light on the lining under an item. No outline.
    auto Lit=[&](float X,float Y,float DX,float DY,FLinearColor Color)
    { Layer(EArt::Glow,X-DX*.22f,Y-DY*.22f,DX*1.44f,DY*1.44f,Color); };
    auto Print=[&](float X,float Y,const FString& Label,FLinearColor Color,float Size,bool Italic=false,bool Right=false)
    { Redline->Label(X0+X,Y0+Y,Label,Color,Size*Tune[FDockUI::Labels]/.85f,Italic,Right); };
    auto Prop=[&](EArt Id,float X,float Y,float DX,float DY,bool Shadow=true)
    {
        UTexture2D* Tex=GearIcons[uint8(Id)];
        if (!Tex) return;
        const float Fit=FMath::Min(DX/Tex->GetSizeX(),DY/Tex->GetSizeY());
        const float TW=Fit*Tex->GetSizeX(),TH=Fit*Tex->GetSizeY();
        const float A=X+(DX-TW)*.5f,B=Y+(DY-TH)*.5f;
        if (Shadow) Layer(Id,A+2,B+4,TW,TH,FLinearColor(0,0,0,.55f));
        Layer(Id,A,B,TW,TH,Id<=EArt::Rifle?FLinearColor(1.45f,1.45f,1.45f):FLinearColor::White);
    };
    const float LocalTimeSeconds=GetWorld()->GetTimeSeconds();
    // Can the 3 x 2 payroll still go in without moving anything?
    bool PayrollFits=false;
    for (uint8 Cell=0;Cell<Capacity && !PayrollFits;++Cell)
        for (uint8 Turn:{uint8(0),Rotated})
        {
            const int Mask=MaskOf(*State,EJob::Cash,Cell|Turn,Pack.BagRows);
            PayrollFits|=Mask && !(Mask&Occupied);
        }
    auto ItemName=[&](EJob Kind)->FString
    {
        if (IsFind(Kind)) return Catalog[State->Finds[uint8(Kind)-FirstFind].Type-1].Name;
        return TEXT("Payroll");
    };
    auto ValueOf=[&](EJob Kind){ return LootValue(*State,Kind); };
    auto LootArt=[&](EJob K,int X,int Y,int DX,int DY,bool Shadow=true)
    {
        static constexpr EArt FindArt[]={EArt::Phone,EArt::Passport,EArt::Ledger,EArt::Watch,EArt::Drive,
            EArt::Ingot,EArt::Cash,EArt::Cigars,EArt::Sapphire,EArt::Chip,EArt::GoldBars,EArt::LongCase,
            EArt::Manager,EArt::OffBooksCash,EArt::Stained,
            EArt::CustomsSeal,EArt::CashTips,EArt::ColdShipment,EArt::Manifest,EArt::Relay,
            EArt::SilverBars,EArt::StolenJewels,EArt::SealedKilo,EArt::Bonds,EArt::CipherKit,EArt::Freight};
        static_assert(UE_ARRAY_COUNT(FindArt)==UE_ARRAY_COUNT(Catalog));
        EArt Icon=EArt::Cash;
        if (IsFind(K))
        {
            const int Index=State->Finds[uint8(K)-FirstFind].Type-1;
            if (Index<0 || Index>=int(UE_ARRAY_COUNT(FindArt))) return;
            Icon=FindArt[Index];
        }
        const float IW=(DX-10)*Tune[FDockUI::Icons],IH=(DY-32)*Tune[FDockUI::Icons];
        Prop(Icon,X+(DX-IW)*.5f,Y+(DY-IH)*.5f,IW,IH,Shadow);
    };
    auto LabelFor=[&](EJob K,int DX)->FString
    {
        if (DX>=125) return ItemName(K);
        if (IsFind(K)) return Catalog[State->Finds[uint8(K)-FirstFind].Type-1].Short;
        return TEXT("Cash");
    };
    auto Card=[&](EJob K,int X,int Y,int DX,int DY)
    {
        const bool Unknown=UnknownCase(*PC,K),Active=PC->Searching==uint8(K);
        const bool Highlight=(!Held && Hover==K) || Active;
        const bool Required=State->IsTraining() && !Unknown && IsFind(K) && State->Finds[uint8(K)-FirstFind].Type==Killhouse::Bills;
        const bool Quest=Required;
        const auto CardTint=Quest?Mint:Unknown?Muted:White;
        if (Highlight || Quest) Lit(X,Y,DX,DY,CardTint.CopyWithNewOpacity(Highlight?.42f:.3f));
        if (Unknown)
        {
            // Wrapped until somebody looks inside.
            const float Need=IsFind(K)?1.4f:RummageSeconds,Side=FMath::Min(DX,DY)+6;
            Layer(EArt::Bundle,X+(DX-Side)*.5f,Y+(DY-Side)*.5f-4,Side,Side);
            if (Active) Slashes(X0+X+7,Y0+Y+DY-20,10,(LocalTimeSeconds-PC->SearchStart)/Need*10,6,18,Gold);
            return;
        }
        const uint8 Type=IsFind(K)?State->Finds[uint8(K)-FirstFind].Type:0;
        const bool Wanted=State->IsNightShift() && Type && State->OrderTypes.Contains(Type);
        if (Wanted && !Highlight) Lit(X,Y,DX,DY,Mint.CopyWithNewOpacity(.3f));
        LootArt(K,X,Y,DX,DY);
        // A note only when an item is special. Everything else just shows its price.
        FString Tag;
        FLinearColor TagTint=Gold;
        if (Quest || Wanted) { Tag=Quest?TEXT("Take these"):TEXT("Side order"); TagTint=Mint; }
        else if (Type==TraceParcel::Type) { const bool Armed=TraceParcel::Armed(*State); Tag=Armed?TEXT("Alarmed"):TEXT("Safe now"); TagTint=Armed?Red:Mint; }
        else if (Type==OffBooks::Live)
            Tag=State->DyeAt>0?FString::Printf(TEXT("Inks in %d s"),FMath::Max(0,FMath::CeilToInt32(State->DyeAt-State->GetServerWorldTimeSeconds()))):FString(TEXT("Dye pack"));
        Print(X+5,Y,LabelFor(K,DX),White,DX<100?17:20,true);
        if (!Tag.IsEmpty() && DX>=125) Print(X+5,Y+DY-27,Tag,TagTint,18,true);
        Print(X+DX-5,Y+DY-27,Money(ValueOf(K)),Wanted || Quest?Mint:Gold,DX<100?18:22,true,true);
    };
    const auto& Items=Pack.Nearby;
    const int Left=GridX,Right=BagX+324;
    const bool InBox=Pack.BoxPage(Page);
    // Resolve inspection before sizing the frosted panel, including crew items
    // that live outside the backpack grid.
    #include "DockEquipment.inl"
    // Bag. Its head line answers the question you opened it for: what am I carrying, and does more fit?
    const float BagTop=GridY-60,BagH=(Pack.BagRows*154+204)*.5f;
    Layer(Expanded?EArt::Duffel4:EArt::Duffel3,GridX-32,BagTop,369,BagH);
    Redline->Headline(X0+Left,Y0+BagTop-66,Money(State->IsTraining()?(PC->bTrained?0:ADock04State::TrainingAward):StashValue(*State,*Op)),Gold,38);
    Print(Right,BagTop-74,FString::Printf(TEXT("%d of %d cells full"),Load,Capacity),Load>=Capacity?Gold:White,21,true,true);
    if (State->IsNightShift() && !(State->Progress&Delivered) && State->Carrier!=Op)
        Print(Right,BagTop-47,PayrollFits?TEXT("Payroll still fits"):TEXT("No room for the payroll"),PayrollFits?Mint:Red,20,true,true);
    else Print(Right,BagTop-47,FString::Printf(TEXT("%d free"),Capacity-Load),Muted,20,false,true);
    for (EJob K : Pack.Contents)
    {
        const uint8 Cell=PositionOf(*State,K);
        const auto P=Anchor(Cell),D=ShapeOf(*State,K,Cell&Rotated);
        const int A=GridX+P.X*PackCellPitch,B=GridY+P.Y*PackCellPitch,DX=D.X*PackCellPitch-3,DY=D.Y*PackCellPitch-3;
        Card(K,A,B,DX,DY);
        if (K==Drag) Lit(A,B,DX,DY,Deep.CopyWithNewOpacity(.8f));
    }
    auto DrawPlacement=[&](bool ToBox)
    {
        const FIntPoint P=(ToBox?BoxPoint(PC->PackCursor):GridPoint(PC->PackCursor,Pack.BagRows))-PC->GrabCell;
        const FIntPoint D=ShapeOf(*State,Drag,PC->bRotateItem);
        const FLinearColor Tint=Full?Red:Mint;
        for (int I=0;I<D.X;++I) for (int J=0;J<D.Y;++J)
        {
            const FIntPoint Cell(P.X+I,P.Y+J);
            if (!(ToBox?OnBox(Cell):OnGrid(Cell,Pack.BagRows))) continue;
            const int A=(ToBox?BoxX:GridX)+Cell.X*PackCellPitch,B=(ToBox?BoxY:GridY)+Cell.Y*PackCellPitch;
            Layer(EArt::Glow,A-9,B-9,PackCellPitch+15,PackCellPitch+15,Tint.CopyWithNewOpacity(.5f));
        }
    };
    if (Preview) DrawPlacement(false);
    const float Under=BagTop+BagH+4;
    if (State->IsTraining())
    {
        Print(Left,Under,PC->bTrained?TEXT("Practice only. Award already claimed."):TEXT("Board with the marked bills to earn it."),Mint,20,true);
        Print(Left,Under+27,TEXT("Anything else is practice and pays nothing."),White,19);
    }
    if (State->OrderTypes.Num()==2)
    {
        Print(Left,Under,FString::Printf(TEXT("Side order, $%d each for both"),State->OrderReward),Mint,20,true);
        for (int I=0;I<2;++I)
        {
            const uint8 Type=State->OrderTypes[I];
            if (!Type || Type>UE_ARRAY_COUNT(Catalog)) continue;
            bool Secured=false,Carried=false;
            for (const auto& F:State->Finds)
                if (F.Type==Type)
                {
                    Secured|=F.Stowed;
                    Carried|=F.Holder!=nullptr;
                }
            Print(Left,Under+26+I*24,Catalog[Type-1].Name,White,19);
            Print(Right,Under+26+I*24,Secured?TEXT("In the van"):Carried?TEXT("In a bag"):TEXT("Not found"),
                Secured?Mint:Carried?Gold:Muted,19,true,true);
        }
    }
    const int VX=BoxX,VR=InBox?VX+Columns*PackCellPitch-3:NearbyX+366;
    const bool Over=Dropping && FPackView::Column(PC->PackCursor)==0;
    if (InBox) Layer(EArt::Case,BoxX-28,BoxY-28,361,361);
    if (Over) Lit(BoxX,BoxY,305,InBox?305:170,Mint.CopyWithNewOpacity(.35f));
    const FString Place=!InBox?FString(TEXT("On the floor")):State->IsNightShift() && Pack.BoxIndex>=0 && Pack.BoxIndex<NightShift::SafeBox?
        FString(Freight::Sources[Pack.BoxIndex].Container):FString(TEXT("The safe"));
    Redline->Headline(X0+VX,Y0+(InBox?124:140),Place.ToUpper(),White,32);
    const bool Next=Pack.Pages()>1 && FPackView::Inside(PC->PackCursor,NearbyX+192,130,199,68);
    if (Pack.Pages()>1) Print(VR,InBox?122:138,FString::Printf(TEXT("Next page, %d of %d"),Page+1,Pack.Pages()),Next?Gold:White,18,true,true);
    if (!InBox && Items.IsEmpty()) Print(VX,230,Over?TEXT("Let go to drop it"):TEXT("Nothing in reach."),White,22);
    int Known=0,Value=0,Total=0;
    for (int I=0;I<Items.Num();++I)
    {
        if (Pack.PageOf(I)!=Page) continue;
        ++Total;
        const auto K=Items[I];
        if (!UnknownCase(*PC,K)) { ++Known; Value+=ValueOf(K); }
        const auto R=Pack.ItemRect(I,*PC);
        Card(K,R.Min.X,R.Min.Y,R.Width(),R.Height());
        if (K==Drag) Lit(R.Min.X,R.Min.Y,R.Width(),R.Height(),Deep.CopyWithNewOpacity(.8f));
    }
    if (Store) DrawPlacement(true);
    const int InfoY=InBox?BoxY+BoxRows*PackCellPitch+30:385;
    const auto Focus=Dragging?Drag:Hover;
    if (UsesGrid(Focus) && !UnknownCase(*PC,Focus))
    {
        // Space is the real price of loot, so say what each cell earns.
        const auto D=ShapeOf(*State,Focus,Dragging?PC->bRotateItem:
            (Pack.Contents.Contains(Focus)?(PositionOf(*State,Focus)&Rotated)!=0:
            InBox && IsFind(Focus) && (State->Finds[uint8(Focus)-FirstFind].BoxCell&Rotated)));
        const int Cells=FMath::Max(1,D.X*D.Y);
        Print(VX,InfoY+6,ItemName(Focus),White,27,true);
        Print(VR,InfoY+6,Money(ValueOf(Focus)),Gold,27,true,true);
        Print(VX,InfoY+43,Cells==1?FString(TEXT("Takes 1 cell")):FString::Printf(TEXT("Takes %d x %d, %d cells"),D.X,D.Y,Cells),White,21);
        Print(VR,InfoY+43,Money(ValueOf(Focus)/Cells)+TEXT(" a cell"),White,21,false,true);
        const uint8 Type=IsFind(Focus)?State->Finds[uint8(Focus)-FirstFind].Type:0;
        FString Why;
        FLinearColor WhyTint=Mint;
        if (Type==TraceParcel::Type && TraceParcel::Armed(*State)) { Why=TEXT("Picking it up trips the alarm. Cut security first."); WhyTint=Red; }
        else if (Type==OffBooks::Live) { Why=TEXT("Pack it before the ink goes off, or it's worth $250."); WhyTint=Gold; }
        else if (State->IsNightShift() && Type && State->OrderTypes.Contains(Type)) Why=TEXT("Half of the side order.");
        else if (Focus==EJob::Cash) { Why=TEXT("The job. Nobody is paid without it."); WhyTint=Gold; }
        if (!Why.IsEmpty()) Print(VX,InfoY+72,Why,WhyTint,20,true);
    }
    else
    {
        Print(VX,InfoY+10,Known<Total?FString::Printf(TEXT("Searched %d of %d"),Known,Total):FString(TEXT("Everything here")),White,24,true);
        Print(VR,InfoY+10,Money(Value),Gold,24,true,true);
        if (PC->Searching && Known<Total) Print(VX,InfoY+42,TEXT("Searching. Stay close and keep this open."),White,20);
        else if (InBox && UsesSafeLayout(*State,Pack.BoxIndex) && !Over) Print(VX,InfoY+42,TEXT("The gold and the rifle case won't both fit. Leave room for the bills."),Gold,18);
        else Print(VX,InfoY+42,Over?TEXT("Let go to drop it"):TEXT("Point at something to see what it's worth."),White,20);
    }
    Y0=2*CenterY;
    const bool Hurting=PC->Health<=36;
    Dim(W/S*.5f,Y0+800,W/S*1.9f,330,.95f);
    Redline->Headline(X0+45,Y0+752,FString::FromInt(PC->Health),Hurting?Red:White,34);
    Slashes(X0+118,Y0+752,25,PC->Health*.25f,7.5f,32,Hurting?Red:White);
    Glyph(EArt::IconVan,X0+336,Y0+754,32,White);
    if (State->IsTraining())
        Print(380,755,(State->Progress&Delivered)?TEXT("bills loaded"):TEXT("no bills yet"),White,21,true);
    else
    {
        Redline->Headline(X0+380,Y0+755,Money(State->CargoValue()),Gold,28);
        Print(392+Redline->HeadlineWidth(Money(State->CargoValue()),28),755,(State->Progress&Delivered)?TEXT("payroll is in"):TEXT("no payroll yet"),White,21,true);
    }
    Print(640,755,BoxPanel && !IsFind(Drag)?FString(TEXT("The payroll can't go in a box")):
        Full?FString(TEXT("Doesn't fit there")):
        Store?FString(TEXT("Let go to put it back")):
        Dropping?FString(TEXT("Let go to drop it")):
        Preview || TakingKey?FString(TEXT("Let go to pack it")):
        Held?FString(TEXT("Drag it to the bag")):
        HotWeapon!=INDEX_NONE?FString(TEXT("Click to switch to it")):
        PC->MessageUntil>LocalTimeSeconds?PC->PackMessage:FString(),Full?Red:Gold,22,true);
    if (Held) Hint(X0+1010,Y0+754,TEXT("R"),TEXT("Turn it"),21,White);
    else Hint(X0+960,Y0+754,TEXT("Ctrl click"),TEXT("Take it straight away"),21,White);
    Hint(X0+1320,Y0+754,TEXT("I"),TEXT("Close"),21,FPackView::CloseButton(PC->PackCursor,CenterY)?Gold:White);
    Y0=CenterY;
    if (Held)
    {
        // Draw last. Only the footprint snaps to the grid. The item follows every
        // pointer sample, including blocked cells and the space between panels.
        const bool Fits=((Preview || Store) && !Full) || TakingKey;
        const auto Tint=Dropping?Gold:Full?Red:Fits?Mint:White;
        const TCHAR* Action=Dropping?TEXT("Drop"):Full?TEXT("No room"):Store?TEXT("Put back"):Fits?TEXT("Pack it"):TEXT("");
        const int X=int(PC->PackCursor.X)+((W/S-X0)-PC->PackCursor.X>119?12:-116);
        const int Y=FMath::Clamp(int(PC->PackCursor.Y)-79,int(-Y0)+3,int(H/S-Y0)-102);
        LootArt(Drag,X,Y-13,104,104,false);
        if (*Action) Redline->Label(X0+X+52,Y0+Y+74,Action,Tint,22,false,false,true,true);
    }
    DrawTunePanel();
    if (LocalTimeSeconds-PC->LastDamage<.45f) Art(EArt::Halo,-W/S*.25f,-260,W/S*1.5f,420,Red.CopyWithNewOpacity(.6f));
    return;
}
