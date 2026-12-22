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
        return Kind==EJob::Specimen?TEXT("Lab specimen"):Kind==EJob::Cash?(State->IsNightShift()?TEXT("Payroll"):TEXT("Cash shipment")):Kind==EJob::Jewels?TEXT("Jewels"):
            Kind==EJob::Goods?TEXT("Freight goods"):Kind==EJob::Badge?TEXT("Manager card"):TEXT("Freight seal");
    };
    auto ValueOf=[&](EJob Kind){ return LootValue(*State,Kind); };
    auto LootArt=[&](EJob K,int X,int Y,int DX,int DY,bool Shadow=true)
    {
        static constexpr EArt FindArt[]={EArt::Phone,EArt::Passport,EArt::Ledger,EArt::Watch,EArt::Drive,
            EArt::Ingot,EArt::Cash,EArt::Cigars,EArt::Sapphire,EArt::Chip,EArt::Ingot,EArt::Rifle};
        static_assert(UE_ARRAY_COUNT(FindArt)==UE_ARRAY_COUNT(Catalog));
        EArt Icon=K==EJob::Cash?EArt::Cash:K==EJob::Seal?EArt::Seal:K==EJob::Badge?EArt::Badge:
            K==EJob::Specimen?EArt::Sapphire:K==EJob::Jewels?EArt::Jewels:EArt::Freight;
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
        if (K==EJob::Badge) return TEXT("Card");
        if (K==EJob::Seal) return TEXT("Seal");
        return K==EJob::Specimen?TEXT("Specimen"):K==EJob::Cash?TEXT("Cash"):K==EJob::Goods?TEXT("Goods"):TEXT("Jewels");
    };
    auto QuestItem=[](EJob K) { return K==EJob::Seal || K==EJob::Badge; };
    EJob Inspect=QuestItem(Drag)?Drag:QuestItem(Hover)?Hover:EJob::None;
    auto Card=[&](EJob K,int X,int Y,int DX,int DY)
    {
        const bool Unknown=UnknownCase(*PC,K),Active=PC->Searching==uint8(K);
        const bool Highlight=(!Held && Hover==K) || Active;
        const bool Required=State->IsTraining() && !Unknown && IsFind(K) && State->Finds[uint8(K)-FirstFind].Type==Killhouse::Bills;
        const bool Quest=QuestItem(K) || Required;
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
            if (DY<Pitch)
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
        LootArt(K,X,Y,DX,DY);
        Print(X+6,Y+3,LabelFor(K,DX),Required?Mint:White,DX<100?14:16);
        Print(X+DX-6,Y+DY-19,Quest?FString(TEXT("QUEST")):Money(ValueOf(K)),Quest?Mint:Gold,15,false,true);
    };
    const auto& Items=Pack.Nearby;
    const int Left=GridX,Right=BagX+324;
    const bool InBox=Pack.BoxPage(Page);
    // Resolve inspection before sizing the frosted panel, including crew items
    // that live outside the backpack grid.
    if (!Held && Hover==EJob::None)
    {
        if (State->Progress&SealFound && FPackView::Inside(PC->PackCursor,Left,636,149,64)) Inspect=EJob::Seal;
        const int BadgeX=Left+((State->Progress&SealFound)?157:0);
        if (State->bHasBadge && FPackView::Inside(PC->PackCursor,BadgeX,636,149,64)) Inspect=EJob::Badge;
        for (int I=0;Inspect==EJob::None && I<Items.Num();++I)
            if (Pack.PageOf(I)==Page && QuestItem(Items[I])) Inspect=Items[I];
    }
    const int LootHeight=(InBox?500:380)+(Inspect!=EJob::None?80:0);
    Panel(20,318,550);
    Panel(BagX,341,(State->Progress&SealFound) || State->bHasBadge || State->IsTraining()?580:550);
    Panel(NearbyX,InBox?355:391,LootHeight);
    #include "DockEquipment.inl"
    Layer(EArt::Backpack,350,153,210,48);
    Print(Right,160,FString::Printf(TEXT("%02d / %d CELLS"),Load,Capacity),White,16,false,true);
    Art(EArt::Daypack,Left,211,54,65);
    Print(Left+65,221,Expanded?TEXT("Daypack +"):TEXT("Daypack"),White,19);
    Print(Left+65,247,FString::Printf(TEXT("%d cells free"),Capacity-Load),Muted,15);
    if ((State->Progress & ManifestRead) && State->Route && !SecurityOpen(*State))
    {
        Print(Right,214,TEXT("MANIFEST"),Mint,15,false,true);
        Print(Right,237,FString::Printf(TEXT("Freight 0%d"),State->Bay+1),White,16,false,true);
        Print(Right,257,State->IsPayroll()?TEXT("Customs / Payroll"):State->IsWiretap()?TEXT("Tap / Relay"):State->Route==1?TEXT("Code / Customs"):TEXT("Code / Relay"),White,16,false,true);
    }
    else Print(Right,221,Expanded?TEXT("4 x 4"):TEXT("4 x 3"),Muted.CopyWithNewOpacity(.55f),30,true,true);
    if (!Expanded) Box(Left,297,306,1,Line);
    auto DrawCells=[&](int X,int Y,int Height,int Used)
    {
        for (int I=0;I<Columns*Height;++I)
        {
            if (Used & (1<<I)) continue;
            const int A=X+(I%Columns)*Pitch,B=Y+(I/Columns)*Pitch;
            Box(A,B,Pitch-3,Pitch-3,Tile);
            Frame(A,B,Pitch-3,Pitch-3,Line);
        }
    };
    DrawCells(GridX,GridY,Pack.BagRows,Occupied);
    for (EJob K : Pack.Contents)
    {
        const uint8 Cell=PositionOf(*State,K);
        const auto P=Anchor(Cell),D=ShapeOf(*State,K,Cell&Rotated);
        const int A=GridX+P.X*Pitch,B=GridY+P.Y*Pitch,DX=D.X*Pitch-3,DY=D.Y*Pitch-3;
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
            const int A=(ToBox?BoxX:GridX)+Cell.X*Pitch,B=(ToBox?BoxY:GridY)+Cell.Y*Pitch;
            Box(A,B,Pitch-3,Pitch-3,Tint.CopyWithNewOpacity(.32f));
            Frame(A,B,Pitch-3,Pitch-3,Tint);
        }
    };
    if (Preview) DrawPlacement(false);
    Box(Left,Expanded?600:582,306,1,Line);
    Print(Left,Expanded?607:601,TEXT("CARRIED VALUE"),White,17);
    Print(Right,Expanded?603:597,Money(StashValue(*State,*Op)),Gold,21,false,true);
    // Quest items are crew-owned. Their tiles inspect the replicated access
    // state without creating a duplicate, sellable item in each player's bag.
    if (State->IsTraining())
    {
        Print(Left,643,TEXT("REQUIRED    /    MARKED BILLS"),Mint,16);
        Print(Left,670,TEXT("Choose a load. Extras are practice only."),White,15);
    }
    int QuestX=Left;
    auto CrewTile=[&](EJob K)
    {
        const int Y=636,DX=149,DY=64;
        const bool Hot=!Held && FPackView::Inside(PC->PackCursor,QuestX,Y,DX,DY);
        Box(QuestX,Y,DX,DY,Ink);
        Box(QuestX,Y,3,DY,Mint);
        Frame(QuestX,Y,DX,DY,Hot?White:Mint.CopyWithNewOpacity(.55f));
        Art(K==EJob::Seal?EArt::Seal:EArt::Badge,QuestX+8,Y+8,37,48);
        Print(QuestX+50,Y+9,TEXT("QUEST"),Mint,14);
        Print(QuestX+50,Y+31,ItemName(K),White,15);
        QuestX+=157;
    };
    if (State->Progress&SealFound) CrewTile(EJob::Seal);
    if (State->bHasBadge) CrewTile(EJob::Badge);
    const int VX=BoxX,VR=InBox?VX+Columns*Pitch-3:NearbyX+366;
    const bool Over=Dropping && FPackView::Column(PC->PackCursor)==0;
    if (Over) Frame(NearbyX,130,InBox?355:391,LootHeight,Mint);
    Layer(InBox?EArt::Lockbox:EArt::Vicinity,VX-10,153,210,48);
    if (InBox) Print(VX+122,156,FString::Printf(TEXT("%02d"),Pack.BoxIndex+1),Cream,22,true);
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
            for (int Y=R.Min.Y;Y<R.Max.Y;Y+=Pitch)
                for (int X=R.Min.X;X<R.Max.X;X+=Pitch)
                    Used|=1<<((Y-BoxY)/Pitch*Columns+(X-BoxX)/Pitch);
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
    const int InfoY=InBox?BoxY+BoxRows*Pitch+18:385;
    Box(VX,InfoY,VR-VX,1,Line);
    Print(VX,InfoY+16,TEXT("IDENTIFIED VALUE"),White,17);
    Print(VR,InfoY+11,Money(Value),Gold,21,false,true);
    const auto Focus=Dragging?Drag:Hover;
    if (Inspect!=EJob::None)
    {
        const bool Seal=Inspect==EJob::Seal;
        const int Y=InfoY+46;
        Box(VX,Y,VR-VX,121,Ink);
        Box(VX,Y,3,121,Mint);
        Print(VX+13,Y+9,ItemName(Inspect),White,19);
        Print(VR-14,Y+12,TEXT("QUEST  /  CREW"),Mint,14,false,true);
        if (Seal)
        {
            Print(VX+13,Y+40,TEXT("Validates the shipment for vault access."),White,16);
            Print(VX+13,Y+64,State->Route?TEXT("Also requires the code and power override."):
                TEXT("Also requires the power override."),White,16);
        }
        else
        {
            Print(VX+13,Y+40,TEXT("Bypasses the normal vault checks."),White,16);
            Print(VX+13,Y+64,TEXT("Hold F at the reader. Release in green."),White,16);
        }
        Print(VX+13,Y+93,SecurityOpen(*State)?TEXT("Vault open"):
            Seal?TEXT("Automatic  /  Shared with crew"):TEXT("Timed scan  /  Shared with crew"),Mint,15);
    }
    else if (UsesGrid(Focus) && !UnknownCase(*PC,Focus))
    {
        const auto D=ShapeOf(*State,Focus,Dragging?PC->bRotateItem:
            (Pack.Contents.Contains(Focus)?(PositionOf(*State,Focus)&Rotated)!=0:
            InBox && IsFind(Focus) && (State->Finds[uint8(Focus)-FirstFind].BoxCell&Rotated)));
        Print(VX,InfoY+65,FString::Printf(TEXT("%s    %d x %d    %s"),*ItemName(Focus),D.X,D.Y,*Money(ValueOf(Focus))),Gold,17);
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
    else if (InBox && UsesSafeLayout(*State,Pack.BoxIndex) && !Over)
        Print(VX,InfoY+65,Expanded?TEXT("Keep space for the shipment."):
            State->IsTraining()?TEXT("Gold or rifle case. Leave room for bills."):TEXT("Gold or rifle case. Reserve 3 x 2 for cash."),Gold,15);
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
    Print(286,763,FString::Printf(TEXT("VAN CARGO   %d / %d"),State->LoadedCount(),State->Capacity),White,17);
    Print(451,760,Money(State->CargoValue()),Gold,21);
    Print(610,763,BoxPanel && !IsFind(Drag)?FString(TEXT("Mission cargo cannot go in a lockbox.")):
        Full?FString(TEXT("Blocked. Item stays where it is.")):
        Store?FString(TEXT("Release to store in lockbox")):
        Dropping?FString(TEXT("Release to drop on the ground")):
        Preview || TakingKey?FString(TEXT("Release to place")):
        Held?FString(TEXT("Drag into backpack or release to cancel")):
        HotWeapon!=INDEX_NONE?FString(TEXT("Click to equip")):
        PC->MessageUntil>LocalTimeSeconds?PC->PackMessage:
        State->IsTraining()?FString(PocketCount(*State,*Op)?TEXT("Take marked bills. E closes your pack."):TEXT("Wait for marked bills, then Ctrl + click")):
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
        const TCHAR* Action=QuestItem(Drag)?TEXT("QUEST"):Dropping?TEXT("DROP"):Full?TEXT("BLOCKED"):Store?TEXT("STORE"):Fits?TEXT("PLACE"):TEXT("TO PACK");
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
