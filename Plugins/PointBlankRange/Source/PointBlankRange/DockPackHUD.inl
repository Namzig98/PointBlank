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
    const FLinearColor Glass(.005f,.006f,.009f,.82f),Tile(.012f,.014f,.018f,Tune[FDockUI::Tiles]),
        Line(.8f,.82f,.84f,.16f),Dark(.004f,.009f,.012f),Cream(1,.88f,.74f);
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
        Redline->Blur(X0+X,Y0+130,DX,DY);
        const float Shade=Tune[FDockUI::Veil];
        Layer(EArt::GlassPanel,X,130,DX,DY,FLinearColor(1,1,1,FMath::Min(1.f,Shade*5)));
        if (Shade>.2f) Box(X,130,DX,DY,Dark.CopyWithNewOpacity(Shade-.2f));
    };
    auto Frame=[&](float X,float Y,float DX,float DY,FLinearColor Color)
    {
        Box(X,Y,DX,1,Color); Box(X,Y+DY-1,DX,1,Color);
        Box(X,Y,1,DY,Color); Box(X+DX-1,Y,1,DY,Color);
    };
    auto Print=[&](float X,float Y,const FString& Label,FLinearColor Color,float Size,bool Italic=false,bool Right=false)
    { Redline->Label(X0+X,Y0+Y,Label,Color,Size*Tune[FDockUI::Labels]/.85f,Italic,Right); };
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
        const auto Tone=Quest?Mint:Unknown?Muted:Gold;
        Box(X,Y,DX,DY,Tile);
        if (!Unknown && !Quest)
        {
            const auto Tint=IsFind(K) && ValueOf(K)<1000?FLinearColor(.33f,.92f,1.f,.75f):FLinearColor::White;
            Layer(EArt::CashTile,X,Y,DX,DY,Tint);
        }
        if (Highlight || Quest) Box(X,Y,DX,DY,Tone.CopyWithNewOpacity(Highlight?.16f:.07f));
        Frame(X,Y,DX,DY,Quest?Mint:Highlight?Gold:Line);
        if (Quest)
        {
            Box(X,Y,3,DY,Mint);
        }
        if (Unknown)
        {
            Layer(EArt::Hatch,X,Y,DX,DY);
            if (DY<PackCellPitch)
            {
                Print(X+DX/2-8,Y+10,TEXT("?"),Gold,32,true);
                Box(X+7,Y+DY-13,DX-14,4,Line);
                if (Active) Box(X+7,Y+DY-13,(DX-14)*FMath::Clamp((LocalTimeSeconds-PC->SearchStart)/1.4f,0.f,1.f),4,Gold);
                return;
            }
            Print(X+DX/2-10,Y+34,TEXT("?"),Gold,38,true);
            Print(X+DX/2-32,Y+92,Active?TEXT("SEARCHING"):TEXT("UNKNOWN"),White,13);
            Box(X+10,Y+122,DX-20,4,Line);
            if (Active) Box(X+10,Y+122,(DX-20)*FMath::Clamp((LocalTimeSeconds-PC->SearchStart)/(IsFind(K)?1.4f:RummageSeconds),0.f,1.f),4,Gold);
            return;
        }
        if (IsFind(K) && Freight::IsSpecial(State->Finds[uint8(K)-FirstFind].Type))
        {
            Frame(X,Y,DX,DY,Gold);
            Print(X+6,Y+DY-19,TEXT("PREMIUM"),Gold,14,true);
        }
        LootArt(K,X,Y,DX,DY);
        if (State->IsNightShift() && IsFind(K))
        {
            const uint8 Type=State->Finds[uint8(K)-FirstFind].Type;
            if (State->OrderTypes.Contains(Type)) Frame(X,Y,DX,DY,Mint);
            else if (Type && Buyer::Grade(Type)<3)
                Box(X,Y,3,DY,Buyer::Grade(Type)==2?Gold:Buyer::Grade(Type)==1?FLinearColor(.2f,.58f,1.f):Line);
        }
        Print(X+6,Y+3,LabelFor(K,DX),Required?Mint:White,DX<100?14:16);
        if (IsFind(K) && State->Finds[uint8(K)-FirstFind].Type==TraceParcel::Type)
        {
            const bool Armed=TraceParcel::Armed(*State);
            Frame(X,Y,DX,DY,Armed?Gold:Mint);
            Print(X+6,Y+DY-19,Armed?TEXT("ALARM"):TEXT("CLEAR"),Armed?Gold:Mint,13,true);
        }
        if (IsFind(K) && State->Finds[uint8(K)-FirstFind].Type==OffBooks::Live)
        {
            const int LeftSeconds=FMath::Max(0,FMath::CeilToInt(State->DyeAt-State->GetServerWorldTimeSeconds()));
            Print(X+6,Y+DY-19,State->DyeAt>0?FString::Printf(TEXT("INK %ds"),LeftSeconds):FString(TEXT("DYE PACK")),Gold,14);
        }
        Print(X+DX-6,Y+DY-19,Quest?FString(TEXT("QUEST")):Money(ValueOf(K)),Quest?Mint:Gold,15,false,true);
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
    Layer(EArt::Backpack,350,153,210,48);
    Print(Right,160,FString::Printf(TEXT("%02d / %d CELLS"),Load,Capacity),White,16,false,true);
    Art(EArt::Daypack,Left,211,54,65);
    Print(Left+65,221,Expanded?TEXT("Daypack +"):TEXT("Daypack"),White,19);
    Print(Left+65,247,FString::Printf(TEXT("%d cells free"),Capacity-Load),Muted,15);
    Print(Right,221,Expanded?TEXT("4 x 4"):TEXT("4 x 3"),Muted.CopyWithNewOpacity(.55f),30,true,true);
    if (!Expanded) Box(Left,297,306,1,Line);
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
        if (K==Drag) Box(A,B,DX,DY,Glass);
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
    // Training teaches grid space with priced examples. Only the once-per-
    // operator boarding award can reach the bank.
    const bool TutorialPack=State->IsTraining();
    const int BoardingAward=PC->bTrained?0:ADock04State::TrainingAward;
    Print(Left,Expanded?607:601,TutorialPack?TEXT("BOARDING AWARD"):TEXT("CARRIED VALUE"),White,17);
    Print(Right,Expanded?603:597,Money(TutorialPack?BoardingAward:StashValue(*State,*Op)),Gold,21,false,true);
    const bool BillsLoaded=State->IsTraining() && (State->Progress&Delivered)!=0;
    const bool CarryingBills=Bills && Bills->Holder==Op;
    const bool CrewHasBills=Bills && Bills->Holder && !CarryingBills;
    const bool CanSeeBills=Bills && Items.ContainsByPredicate([&](EJob Item)
    {
        return IsFind(Item) && &State->Finds[uint8(Item)-FirstFind]==Bills && !UnknownCase(*PC,Item);
    });
    if (State->IsTraining())
    {
        Print(Left,643,BillsLoaded?TEXT("VAN   /   BILLS LOADED"):
            CarryingBills?TEXT("PACKED   /   MARKED BILLS"):
            CrewHasBills?TEXT("CREW   /   CARRYING BILLS"):TEXT("REQUIRED   /   MARKED BILLS"),Mint,16);
        Print(Left,670,PC->bTrained?TEXT("Practice only. Award already claimed."):
            TEXT("Board to earn it. Extras are practice."),White,15);
    }
    if (State->OrderTypes.Num()==2)
    {
        Print(Left,635,TEXT("SIDE ORDER   /   STOW BOTH"),Mint,15,true);
        Print(Right,635,FString::Printf(TEXT("+$%d each"),State->OrderReward),Gold,15,false,true);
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
            Print(Left,658+I*21,Catalog[Type-1].Name,White,16);
            Print(Right,658+I*21,Secured?TEXT("IN VAN"):Carried?TEXT("CARRIED"):TEXT("FIND"),
                Secured?Mint:Carried?Gold:White,15,false,true);
        }
    }
    const int VX=BoxX,VR=InBox?VX+Columns*PackCellPitch-3:NearbyX+366;
    const bool Over=Dropping && FPackView::Column(PC->PackCursor)==0;
    if (Over) Frame(NearbyX,130,InBox?355:391,LootHeight,Mint);
    if (InBox && State->IsNightShift() && Pack.BoxIndex>=0 && Pack.BoxIndex<NightShift::SafeBox)
        Print(VX,156,FString::Printf(TEXT("%02d  %s"),Pack.BoxIndex+1,Freight::Sources[Pack.BoxIndex].Container),Cream,18,true);
    else
    {
        Layer(InBox?EArt::Lockbox:EArt::Vicinity,VX-10,153,210,48);
        if (InBox) Print(VX+122,156,FString::Printf(TEXT("%02d"),Pack.BoxIndex+1),Cream,22,true);
    }
    const FString Source=Pack.Pages()>1?FString::Printf(TEXT("NEXT   %d/%d  >"),Page+1,Pack.Pages()):
        FString(InBox?TEXT("4 x 4"):TEXT("GROUND"));
    const bool Next=Pack.Pages()>1 && FPackView::Inside(PC->PackCursor,NearbyX+192,130,199,68);
    Print(VR,160,Source,Next?Gold:White,16,false,true);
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
    else if (Items.IsEmpty()) Print(VX,260,Over?TEXT("Release to drop"):TEXT("No items within reach"),Muted,18);
    int Known=0,Value=0,Total=0;
    for (int I=0;I<Items.Num();++I)
    {
        if (Pack.PageOf(I)!=Page) continue;
        ++Total;
        const auto K=Items[I];
        if (!UnknownCase(*PC,K)) { ++Known; Value+=ValueOf(K); }
        const auto R=Pack.ItemRect(I,*PC);
        Card(K,R.Min.X,R.Min.Y,R.Width(),R.Height());
        if (K==Drag) Box(R.Min.X,R.Min.Y,R.Width(),R.Height(),Glass);
    }
    if (Store) DrawPlacement(true);
    const int InfoY=InBox?BoxY+BoxRows*PackCellPitch+18:385;
    Box(VX,InfoY,VR-VX,1,Line);
    Print(VX,InfoY+16,TutorialPack?TEXT("PRACTICE VALUE"):TEXT("IDENTIFIED VALUE"),White,17);
    Print(VR,InfoY+11,Money(Value),Gold,21,false,true);
    const auto Focus=Dragging?Drag:Hover;
    if (UsesGrid(Focus) && !UnknownCase(*PC,Focus))
    {
        const auto D=ShapeOf(*State,Focus,Dragging?PC->bRotateItem:
            (Pack.Contents.Contains(Focus)?(PositionOf(*State,Focus)&Rotated)!=0:
            InBox && IsFind(Focus) && (State->Finds[uint8(Focus)-FirstFind].BoxCell&Rotated)));
        if (State->IsNightShift() && IsFind(Focus))
        {
            const uint8 Type=State->Finds[uint8(Focus)-FirstFind].Type;
            constexpr const TCHAR* Grades[]={TEXT("COMMON"),TEXT("UNCOMMON"),TEXT("RARE"),TEXT("PREMIUM")};
            const bool Wanted=State->OrderTypes.Contains(Type);
            if (Type) Print(VX,InfoY+41,FString(Grades[Buyer::Grade(Type)])+(Wanted?TEXT("    /    SIDE ORDER"):TEXT("")),Wanted?Mint:White,14,true);
        }
        if (TutorialPack && Bills && IsFind(Focus) && &State->Finds[uint8(Focus)-FirstFind]==Bills)
            Print(VX,InfoY+65,TEXT("Marked bills   1 x 1    Load at van"),Mint,16);
        else if (IsFind(Focus) && State->Finds[uint8(Focus)-FirstFind].Type==TraceParcel::Type && TraceParcel::Armed(*State))
            Print(VX,InfoY+65,TEXT("Pickup trips alarm. Cut sensors first."),Gold,16);
        else Print(VX,InfoY+65,FString::Printf(TEXT("%s    %d x %d    %s"),*ItemName(Focus),D.X,D.Y,*Money(ValueOf(Focus))),Gold,17);
    }
    else if (PC->Searching && Known<Total)
    {
        const float Angle=LocalTimeSeconds*5;
        for (int J=0;J<12;++J)
        {
            const float A=Angle+J*.43f;
            Box(VX+8+8*FMath::Cos(A),InfoY+73+8*FMath::Sin(A),2.5f,2.5f,Gold.CopyWithNewOpacity((J+1)/12.f));
        }
        Print(VX+30,InfoY+65,TEXT("Rummaging..."),White,17);
        Print(VR,InfoY+65,FString::Printf(TEXT("%d of %d"),FMath::Min(Known+1,Total),Total),Gold,17,false,true);
    }
    else if (State->IsTraining() && !Over)
        Print(VX,InfoY+65,BillsLoaded?TEXT("Stay at the rear of the van."):
            CarryingBills?TEXT("Stow the bills at the van with E."):
            CrewHasBills?TEXT("Cover your teammate on the way back."):
            CanSeeBills?(Load>=Capacity?TEXT("Free one cell for the bills."):TEXT("Ctrl + click Bills to pack them.")):
            TEXT("Find the marked bills."),Gold,15);
    else if (InBox && UsesSafeLayout(*State,Pack.BoxIndex) && !Over)
        Print(VX,InfoY+65,Expanded?TEXT("Keep space for the shipment."):
            TEXT("Gold or rifle case. Reserve 3 x 2 for cash."),Gold,15);
    else Print(VX,InfoY+65,Over?FString(TEXT("Release to drop")):FString(TEXT("Valuables stowed   +"))+Money(StowedValue(*State)),White,16);
    Y0=2*CenterY;
    Box(-X0,736,W/S,74,Ink);
    Box(-X0,736,W/S,1,Line);
    Print(45,763,FString::Printf(TEXT("%d HP"),PC->Health),PC->Health<=36?Red:White,18);
    for (int I=0;I<10;++I)
    {
        const float Filled=FMath::Clamp(PC->Health*.1f-I,0.f,1.f);
        Box(116+14*I,768,12,11,Line);
        if (Filled>0) Box(116+14*I,768,12*Filled,11,PC->Health<=36?Red:CombatAmber);
    }
    if (State->IsTraining())
        Print(286,763,BillsLoaded?TEXT("VAN   /   BILLS LOADED"):TEXT("VAN   /   NO BILLS"),Gold,17);
    else
    {
        Print(286,763,FString::Printf(TEXT("VAN CARGO   %d / %d"),State->LoadedCount(),State->Capacity),White,17);
        Print(451,760,Money(State->CargoValue()),Gold,21);
    }
    Print(610,763,BoxPanel && !IsFind(Drag)?FString(TEXT("Mission cargo cannot go in a lockbox.")):
        Full?FString(TEXT("Blocked. Item stays where it is.")):
        Store?FString(TEXT("Release to store in lockbox")):
        Dropping?FString(TEXT("Release to drop on the ground")):
        Preview || TakingKey?FString(TEXT("Release to place")):
        Held?FString(TEXT("Drag into backpack or release to cancel")):
        HotWeapon!=INDEX_NONE?FString(TEXT("Click to equip")):
        PC->MessageUntil>LocalTimeSeconds?PC->PackMessage:
        State->IsTraining()?FString(BillsLoaded?TEXT("E to close. Board at the van's rear."):
            CarryingBills?TEXT("E to close. Take the bills to the van."):
            CrewHasBills?TEXT("E to close. Escort the carrier."):
            PC->Searching?TEXT("Stay close while searching for bills."):
            CanSeeBills?TEXT("Drag Bills to a free cell or Ctrl + click."):TEXT("E to close. Search near the bills.")):
        PC->Searching?FString(TEXT("Stay close. Closing cancels search.")):FString(TEXT("[1 / 2 / 3] Equip")),Full?Red:Muted,16);
    Print(1010,763,Held?TEXT("Drag to move       [R]  Rotate"):TEXT("Ctrl + Click   Quick take"),White,17);
    Print(1320,763,TEXT("[I]  Close"),FPackView::CloseButton(PC->PackCursor,CenterY)?Gold:White,17);
    Y0=CenterY;
    if (Held)
    {
        // Draw last. Only the footprint snaps to the grid. The item follows every
        // pointer sample, including blocked cells and the space between panels.
        const bool Fits=((Preview || Store) && !Full) || TakingKey;
        const auto Tint=Dropping?Gold:Full?Red:Fits?Mint:White;
        const TCHAR* Action=Dropping?TEXT("DROP"):Full?TEXT("BLOCKED"):Store?TEXT("STORE"):Fits?TEXT("PLACE"):TEXT("TO PACK");
        const int X=int(PC->PackCursor.X)+((W/S-X0)-PC->PackCursor.X>119?12:-116);
        const int Y=FMath::Clamp(int(PC->PackCursor.Y)-79,int(-Y0)+3,int(H/S-Y0)-102);
        LootArt(Drag,X,Y-13,104,104,false);
        Box(X+12,Y+74,80,22,Ink);
        Box(X+12,Y+74,3,22,Tint);
        Print(X+21,Y+76,Action,Tint,15);
    }
    DrawTunePanel();
    if (LocalTimeSeconds-PC->LastDamage<.45f) Box(0,0,PackWidth,5,Red);
    return;
}
