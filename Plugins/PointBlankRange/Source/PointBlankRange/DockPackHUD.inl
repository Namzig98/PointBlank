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
    // Panels are solid so prices read the same in a dark room and a bright yard.
    const FLinearColor Panelling=Tone(18,45,47,FMath::Min(1.f,.88f+.4f*Tune[FDockUI::Veil])),Ghost=Tone(9,24,26,.78f),
        Tile=Tone(6,20,22,FMath::Min(1.f,.45f+Tune[FDockUI::Tiles])),Line=Muted.CopyWithNewOpacity(.28f);
    auto Box=[&](float X,float Y,float DX,float DY,FLinearColor Color)
    {
        // At compact scales adjacent subpixel edges can round to the same pixel.
        const float Pixel=1.f/S;
        if (DX==1) DX=FMath::Max(DX,Pixel);
        if (DY==1) DY=FMath::Max(DY,Pixel);
        Redline->Image(nullptr,X0+X,Y0+Y,DX,DY,Color);
    };
    auto Layer=[&](EArt Id,float X,float Y,float DX,float DY,FLinearColor Color=FLinearColor::White)
    {
        if (auto* Tex=GearIcons[uint8(Id)].Get()) Redline->Image(Tex,X0+X,Y0+Y,DX,DY,Color);
    };
    auto Panel=[&](int X,int DX,int DY)
    {
        Box(X,130,DX,DY,Panelling);
    };
    auto Frame=[&](float X,float Y,float DX,float DY,FLinearColor Color)
    {
        Box(X,Y,DX,1,Color); Box(X,Y+DY-1,DX,1,Color);
        Box(X,Y,1,DY,Color); Box(X+DX-1,Y,1,DY,Color);
    };
    auto Print=[&](float X,float Y,const FString& Label,FLinearColor Color,float Size,bool Italic=false,bool Right=false)
    { Redline->Label(X0+X,Y0+Y,Label,Color,Size*Tune[FDockUI::Labels]/.85f,Italic,Right); };
    auto Heading=[&](float X,float Y,const FString& Label,float Size=36)
    { Redline->Headline(X0+X,Y0+Y,Label.ToUpper(),White,Size); };
    auto Art=[&](EArt Id,float X,float Y,float DX,float DY,bool Shadow=true)
    {
        UTexture2D* Tex=GearIcons[uint8(Id)];
        if (!Tex) return;
        const float Fit=FMath::Min(DX/Tex->GetSizeX(),DY/Tex->GetSizeY());
        const float TW=Fit*Tex->GetSizeX(),TH=Fit*Tex->GetSizeY();
        const float A=X+(DX-TW)*.5f,B=Y+(DY-TH)*.5f;
        if (Shadow) Layer(Id,A+2,B+4,TW,TH,FLinearColor(0,0,0,.45f));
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
        Art(Icon,X+(DX-IW)*.5f,Y+(DY-IH)*.5f,IW,IH,Shadow);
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
        Box(X,Y,DX,DY,Tile);
        if (Highlight || Quest) Box(X,Y,DX,DY,CardTint.CopyWithNewOpacity(Highlight?.2f:.1f));
        Frame(X,Y,DX,DY,Quest?Mint:Highlight?White:Line);
        if (Unknown)
        {
            Layer(EArt::Hatch,X,Y,DX,DY);
            const float Need=IsFind(K)?1.4f:RummageSeconds;
            Print(X+DX/2-7,Y+DY/2-26,TEXT("?"),Active?Gold:Muted,34,true);
            Box(X+8,Y+DY-14,DX-16,6,Tile);
            if (Active) Box(X+8,Y+DY-14,(DX-16)*FMath::Clamp((LocalTimeSeconds-PC->SearchStart)/Need,0.f,1.f),6,Gold);
            return;
        }
        LootArt(K,X,Y,DX,DY);
        const uint8 Type=IsFind(K)?State->Finds[uint8(K)-FirstFind].Type:0;
        const bool Wanted=State->IsNightShift() && Type && State->OrderTypes.Contains(Type);
        // A corner tag only when an item is special. Everything else just shows its price.
        FString Tag;
        FLinearColor TagTint=Gold;
        if (Quest || Wanted) { Tag=Quest?TEXT("Take these"):TEXT("Side order"); TagTint=Mint; }
        else if (Type==TraceParcel::Type) { const bool Armed=TraceParcel::Armed(*State); Tag=Armed?TEXT("Alarmed"):TEXT("Safe now"); TagTint=Armed?Red:Mint; }
        else if (Type==OffBooks::Live)
            Tag=State->DyeAt>0?FString::Printf(TEXT("Inks in %d s"),FMath::Max(0,FMath::CeilToInt(State->DyeAt-State->GetServerWorldTimeSeconds()))):FString(TEXT("Dye pack"));
        Print(X+6,Y+2,LabelFor(K,DX),White,DX<100?16:18);
        if (!Tag.IsEmpty())
        {
            Box(X,Y+DY-3,DX,3,TagTint);
            Box(X,Y,DX,2,TagTint);
            if (DX>=125) Print(X+6,Y+DY-25,Tag,TagTint,16,true);
        }
        Print(X+DX-6,Y+DY-26,Money(ValueOf(K)),Wanted || Quest?Mint:Gold,DX<100?17:20,true,true);
    };
    const auto& Items=Pack.Nearby;
    const int Left=GridX,Right=BagX+324;
    const bool InBox=Pack.BoxPage(Page);
    // Resolve inspection before sizing the frosted panel, including crew items
    // that live outside the backpack grid.
    const int LootHeight=InBox?500:380;
    Panel(20,318,550);
    Panel(BagX,341,State->OrderTypes.Num()==2?590:State->IsTraining()?580:550);
    Panel(NearbyX,InBox?355:391,LootHeight);
    #include "DockEquipment.inl"
    Heading(Left,142,TEXT("Bag"));
    Print(Right,152,FString::Printf(TEXT("%d of %d cells full"),Load,Capacity),Load>=Capacity?Gold:White,19,true,true);
    const int NoteY=Expanded?200:216;
    if (!Expanded) Art(EArt::Daypack,Left,206,54,65);
    const int NoteX=Expanded?Left:Left+68;
    Print(NoteX,NoteY,Expanded?TEXT("Field pack, 4 x 4"):TEXT("Daypack, 4 x 3"),White,19);
    if (State->IsNightShift() && !(State->Progress&Delivered) && State->Carrier!=Op)
        Print(NoteX,NoteY+26,PayrollFits?TEXT("The payroll still fits"):TEXT("No 3 x 2 gap left for the payroll"),PayrollFits?Mint:Gold,18);
    else Print(NoteX,NoteY+26,FString::Printf(TEXT("%d cells free"),Capacity-Load),Muted,18);
    auto DrawCells=[&](int X,int Y,int Height,int Used)
    {
        for (int I=0;I<Columns*Height;++I)
        {
            if (Used & (1<<I)) continue;
            const int A=X+(I%Columns)*PackCellPitch,B=Y+(I/Columns)*PackCellPitch;
            Box(A,B,PackCellPitch-3,PackCellPitch-3,Tile);
            Frame(A,B,PackCellPitch-3,PackCellPitch-3,Line);
        }
    };
    DrawCells(GridX,GridY,Pack.BagRows,Occupied);
    for (EJob K : Pack.Contents)
    {
        const uint8 Cell=PositionOf(*State,K);
        const auto P=Anchor(Cell),D=ShapeOf(*State,K,Cell&Rotated);
        const int A=GridX+P.X*PackCellPitch,B=GridY+P.Y*PackCellPitch,DX=D.X*PackCellPitch-3,DY=D.Y*PackCellPitch-3;
        Card(K,A,B,DX,DY);
        if (K==Drag) Box(A,B,DX,DY,Ghost);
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
            Box(A,B,PackCellPitch-3,PackCellPitch-3,Tint.CopyWithNewOpacity(.32f));
            Frame(A,B,PackCellPitch-3,PackCellPitch-3,Tint);
        }
    };
    if (Preview) DrawPlacement(false);
    Box(Left,Expanded?600:582,306,1,Line);
    Print(Left,Expanded?603:592,TEXT("Carrying"),White,Expanded?19:20);
    if (Expanded) Print(Right,602,Money(StashValue(*State,*Op)),Gold,21,true,true);
    else Redline->Headline(X0+Right,Y0+585,Money(StashValue(*State,*Op)),Gold,33,2);
    if (State->IsTraining())
    {
        Print(Left,640,TEXT("You only need the marked bills."),Mint,18,true);
        Print(Left,668,TEXT("Anything else is practice and pays nothing."),Muted,18);
    }
    if (State->OrderTypes.Num()==2)
    {
        Box(Left,Expanded?634:628,306,1,Line);
        Print(Left,636,TEXT("Side order, load both"),White,18,true);
        Print(Right,636,FString::Printf(TEXT("$%d each"),State->OrderReward),Mint,18,true,true);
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
            Print(Left,663+I*25,Catalog[Type-1].Name,White,18);
            Print(Right,663+I*25,Secured?TEXT("In the van"):Carried?TEXT("In a bag"):TEXT("Not found"),
                Secured?Mint:Carried?Gold:Muted,18,false,true);
        }
    }
    const int VX=BoxX,VR=InBox?VX+Columns*PackCellPitch-3:NearbyX+366;
    const bool Over=Dropping && FPackView::Column(PC->PackCursor)==0;
    if (Over) Frame(NearbyX,130,InBox?355:391,LootHeight,Mint);
    const FString Place=!InBox?FString(TEXT("On the floor")):State->IsNightShift() && Pack.BoxIndex>=0 && Pack.BoxIndex<NightShift::SafeBox?
        FString(Freight::Sources[Pack.BoxIndex].Container):FString(TEXT("The safe"));
    Heading(VX,142,Place);
    const bool Next=Pack.Pages()>1 && FPackView::Inside(PC->PackCursor,NearbyX+192,130,199,68);
    if (Pack.Pages()>1) Print(VR,152,FString::Printf(TEXT("Next page, %d of %d"),Page+1,Pack.Pages()),Next?Gold:White,18,true,true);
    if (InBox)
    {
        int Used=0;
        for (int I=0;I<Pack.BoxCount;++I)
        {
            const auto R=Pack.ItemRect(I,*PC);
            for (int Y=R.Min.Y;Y<R.Max.Y;Y+=PackCellPitch)
                for (int X=R.Min.X;X<R.Max.X;X+=PackCellPitch)
                    Used|=1<<((Y-BoxY)/PackCellPitch*Columns+(X-BoxX)/PackCellPitch);
        }
        DrawCells(VX,BoxY,BoxRows,Used);
    }
    else if (Items.IsEmpty()) Print(VX,260,Over?TEXT("Let go to drop it"):TEXT("Nothing in reach."),Muted,20);
    int Known=0,Value=0,Total=0;
    for (int I=0;I<Items.Num();++I)
    {
        if (Pack.PageOf(I)!=Page) continue;
        ++Total;
        const auto K=Items[I];
        if (!UnknownCase(*PC,K)) { ++Known; Value+=ValueOf(K); }
        const auto R=Pack.ItemRect(I,*PC);
        Card(K,R.Min.X,R.Min.Y,R.Width(),R.Height());
        if (K==Drag) Box(R.Min.X,R.Min.Y,R.Width(),R.Height(),Ghost);
    }
    if (Store) DrawPlacement(true);
    const int InfoY=InBox?BoxY+BoxRows*PackCellPitch+18:385;
    Box(VX,InfoY,VR-VX,1,Line);
    const auto Focus=Dragging?Drag:Hover;
    if (UsesGrid(Focus) && !UnknownCase(*PC,Focus))
    {
        // Space is the real price of loot, so say what each cell earns.
        const auto D=ShapeOf(*State,Focus,Dragging?PC->bRotateItem:
            (Pack.Contents.Contains(Focus)?(PositionOf(*State,Focus)&Rotated)!=0:
            InBox && IsFind(Focus) && (State->Finds[uint8(Focus)-FirstFind].BoxCell&Rotated)));
        const int Cells=FMath::Max(1,D.X*D.Y);
        Print(VX,InfoY+10,ItemName(Focus),White,22,true);
        Print(VR,InfoY+10,Money(ValueOf(Focus)),Gold,22,true,true);
        Print(VX,InfoY+42,Cells==1?FString(TEXT("Takes 1 cell")):FString::Printf(TEXT("Takes %d x %d, %d cells"),D.X,D.Y,Cells),White,19);
        Print(VR,InfoY+42,Money(ValueOf(Focus)/Cells)+TEXT(" a cell"),White,19,false,true);
        const uint8 Type=IsFind(Focus)?State->Finds[uint8(Focus)-FirstFind].Type:0;
        FString Why;
        FLinearColor WhyTint=Mint;
        if (Type==TraceParcel::Type && TraceParcel::Armed(*State)) { Why=TEXT("Picking it up trips the alarm. Cut security first."); WhyTint=Red; }
        else if (Type==OffBooks::Live) { Why=TEXT("Pack it before the ink goes off, or it's worth $250."); WhyTint=Gold; }
        else if (State->IsNightShift() && Type && State->OrderTypes.Contains(Type)) Why=TEXT("Half of the side order.");
        else if (Focus==EJob::Cash) { Why=TEXT("The job. Nobody is paid without it."); WhyTint=Gold; }
        if (!Why.IsEmpty()) Print(VX,InfoY+70,Why,WhyTint,18);
    }
    else
    {
        Print(VX,InfoY+10,Known<Total?FString::Printf(TEXT("Searched %d of %d"),Known,Total):FString(TEXT("Everything here")),White,20);
        Print(VR,InfoY+10,Money(Value),Gold,22,true,true);
        if (PC->Searching && Known<Total) Print(VX,InfoY+42,TEXT("Searching. Stay close and keep this open."),Muted,18);
        else if (InBox && UsesSafeLayout(*State,Pack.BoxIndex) && !Over) Print(VX,InfoY+42,TEXT("The gold and the rifle case won't both fit. Leave room for the bills."),Gold,17);
        else Print(VX,InfoY+42,Over?TEXT("Let go to drop it"):TEXT("Point at something to see what it's worth."),Muted,18);
    }
    Y0=2*CenterY;
    Box(-X0,736,W/S,74,Tone(18,45,47));
    Box(-X0,733,W/S,3,Gold);
    const bool Hurting=PC->Health<=36;
    Redline->Headline(X0+45,Y0+746,FString::FromInt(PC->Health),Hurting?Red:White,40);
    Box(110,768,150,14,Well);
    Box(110,768,1.5f*PC->Health,14,Hurting?Red:White);
    Glyph(EArt::IconVan,X0+290,Y0+758,30,Muted);
    Print(330,760,(State->Progress&Delivered)?TEXT("Payroll is in, van holds"):TEXT("No payroll yet, van holds"),White,19);
    Redline->Headline(X0+590,Y0+749,Money(State->CargoValue()),Gold,34,2);
    Print(620,760,BoxPanel && !IsFind(Drag)?FString(TEXT("The payroll can't go in a box")):
        Full?FString(TEXT("Doesn't fit there")):
        Store?FString(TEXT("Let go to put it back")):
        Dropping?FString(TEXT("Let go to drop it")):
        Preview || TakingKey?FString(TEXT("Let go to pack it")):
        Held?FString(TEXT("Drag it to the bag")):
        HotWeapon!=INDEX_NONE?FString(TEXT("Click to switch to it")):
        PC->MessageUntil>LocalTimeSeconds?PC->PackMessage:FString(),Full?Red:Gold,19,true);
    if (Held) Hint(X0+1010,Y0+758,TEXT("R"),TEXT("Turn it"),19,White);
    else Hint(X0+960,Y0+758,TEXT("Ctrl click"),TEXT("Take it straight away"),19,White);
    Hint(X0+1320,Y0+758,TEXT("I"),TEXT("Close"),19,FPackView::CloseButton(PC->PackCursor,CenterY)?Gold:White);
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
        if (*Action)
        {
            Box(X+12,Y+74,84,26,Deep);
            Box(X+12,Y+74,4,26,Tint);
            Print(X+24,Y+75,Action,Tint,17,true);
        }
    }
    DrawTunePanel();
    if (LocalTimeSeconds-PC->LastDamage<.45f) Box(0,0,PackWidth,5,Red);
    return;
}
