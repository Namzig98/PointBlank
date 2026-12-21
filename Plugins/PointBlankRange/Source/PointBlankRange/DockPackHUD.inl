if (PC->bPacking && !Op->Life)
{
    const float S=FPackView::Scale(W,H), X0=W*.5f-PackWidth*.5f*S;
    const float CenterY=H*.5f-PackHeight*.5f*S;
    float Y0=CenterY;
    const FPackView Pack(*State,*Op);
    const int Load=PackLoad(*State,*Op);
    const int Occupied=OccupiedCells(*State,*Op);
    const int Page=FMath::Min(PC->LootPage,Pack.Pages()-1);
    const auto Drag=EJob(PC->DragItem), Hover=Pack.Hit(PC->PackCursor,Page,*PC);
    const bool Held=PC->DragItem && (PC->bDragOut?Pack.Contents.Contains(Drag):Pack.Nearby.Contains(Drag));
    const bool Dragging=Held && UsesGrid(Drag);
    const bool BoxPanel=Held && PC->bDragOut && PC->DragBox!=INDEX_NONE && FPackView::Column(PC->PackCursor)==0;
    const bool Store=BoxPanel && Pack.BoxPage(Page) && Pack.BoxIndex==PC->DragBox && OnBox(BoxPoint(PC->PackCursor));
    const bool Dropping=Held && PC->bDragOut && !BoxPanel && FPackView::DropZone(PC->PackCursor);
    const bool TakingKey=Held && !Dragging && FPackView::Column(PC->PackCursor)==1;
    const bool Preview=Dragging && OnGrid(GridPoint(PC->PackCursor));
    const uint8 Target=TargetCell(*PC,PC->PackCursor);
    const int PreviewMask=Preview?MaskOf(*State,Drag,Target):0;
    const bool Full=BoxPanel?(!Store || !FitsBox(*State,Drag,Pack.BoxIndex,BoxTarget(*PC,PC->PackCursor))):
        Preview && (!PreviewMask || (PreviewMask&OccupiedCells(*State,*Op,Drag)));
    const FLinearColor Glass(.005f,.006f,.009f,.82f),Tile(.004f,.006f,.008f,Tune[FDockUI::Tiles]),
        Line(.62f,.73f,.77f,.16f),Dark(.004f,.009f,.012f),Cream(1,.87f,.72f);
    auto Box=[&](float X,float Y,float DX,float DY,FLinearColor Color)
    { DrawRect(Color,X0+X*S,Y0+Y*S,DX*S,DY*S); };
    auto Frame=[&](float X,float Y,float DX,float DY,FLinearColor Color)
    {
        Box(X,Y,DX,1,Color); Box(X,Y+DY-1,DX,1,Color);
        Box(X,Y,1,DY,Color); Box(X+DX-1,Y,1,DY,Color);
    };
    auto Print=[&](float X,float Y,const FString& Label,FLinearColor Color,float Size,bool Italic=false,bool Right=false)
    { RText(X0+X*S,Y0+Y*S,Label,Color,Size*S*Tune[FDockUI::Labels],Italic,Right); };
    auto Art=[&](EArt Id,float X,float Y,float DX,float DY,bool Shadow=true)
    {
        UTexture2D* Tex=GearIcons[uint8(Id)];
        if (!Tex) return;
        const float Fit=FMath::Min(DX/Tex->GetSizeX(),DY/Tex->GetSizeY());
        const float TW=Fit*Tex->GetSizeX(),TH=Fit*Tex->GetSizeY();
        const float A=X0+(X+(DX-TW)*.5f)*S,B=Y0+(Y+(DY-TH)*.5f)*S;
        if (Shadow && Id!=EArt::Operator)
            DrawTexture(Tex,A+1*S,B+3*S,TW*S,TH*S,0,0,1,1,FLinearColor(0,0,0,.55f));
        DrawTexture(Tex,A,B,TW*S,TH*S,0,0,1,1);
    };
    auto Glow=[&](float X,float Y,float DX,float DY,FLinearColor Tint)
    {
        RWash(X0+X*S,Y0+Y*S,DX*S,DY*S,Tint);
    };
    auto Heading=[&](int X,int Y,const TCHAR* Label,int Width)
    {
        RBrush(X0+(X-7)*S,Y0+(Y+12)*S,Width*S,23*S,FLinearColor(.72f,.055f,.014f));
        Print(X,Y,Label,Cream,25,true);
    };
    auto Money=[](int Amount)
    { return FString(TEXT("$"))+FText::AsNumber(Amount).ToString(); };
    const float LocalTimeSeconds=GetWorld()->GetTimeSeconds();
    auto ItemName=[&](EJob Kind)->FString
    {
        if (IsFind(Kind)) return Catalog[State->Finds[uint8(Kind)-FirstFind].Type-1].Name;
        return Kind==EJob::Cash?TEXT("Cash shipment"):Kind==EJob::Jewels?TEXT("Jewels"):
            Kind==EJob::Goods?TEXT("Freight goods"):Kind==EJob::Badge?TEXT("Manager card"):TEXT("Freight seal");
    };
    auto ValueOf=[&](EJob Kind)
    {
        if (IsFind(Kind)) return Catalog[State->Finds[uint8(Kind)-FirstFind].Type-1].Value;
        return Kind==EJob::Cash?18000:Kind==EJob::Jewels?8000:Kind==EJob::Goods?4000:0;
    };
    auto LootArt=[&](EJob K,int X,int Y,int DX,int DY,bool Shadow=true)
    {
        static constexpr EArt FindArt[]={EArt::Phone,EArt::Passport,EArt::Ledger,EArt::Watch,EArt::Drive,
            EArt::Ingot,EArt::Cash,EArt::Cigars,EArt::Sapphire,EArt::Chip};
        static_assert(UE_ARRAY_COUNT(FindArt)==UE_ARRAY_COUNT(Catalog));
        EArt Icon=K==EJob::Cash?EArt::Cash:K==EJob::Seal?EArt::Seal:K==EJob::Badge?EArt::Badge:
            K==EJob::Jewels?EArt::Jewels:EArt::Freight;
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
        return K==EJob::Cash?TEXT("Cash"):K==EJob::Goods?TEXT("Goods"):TEXT("Jewels");
    };
    auto QuestItem=[](EJob K) { return K==EJob::Seal || K==EJob::Badge; };
    EJob Inspect=QuestItem(Drag)?Drag:QuestItem(Hover)?Hover:EJob::None;
    auto Card=[&](EJob K,int X,int Y,int DX,int DY)
    {
        const bool Unknown=UnknownCase(*PC,K),Active=PC->Searching==uint8(K);
        const bool Highlight=(!Held && Hover==K) || Active;
        const bool Quest=QuestItem(K);
        const auto Tone=Quest?Mint:Unknown?Muted:Gold;
        Box(X,Y,DX,DY,Tile);
        Glow(X+DX*.5f,Y+DY*.55f,DX,DY,Tone.CopyWithNewOpacity(Highlight?.17f:.075f));
        Frame(X,Y,DX,DY,Quest?Mint:Highlight?Gold:Line);
        if (Quest)
        {
            Box(X,Y,3,DY,Mint);
            if (Inspect==EJob::None && !Held && Hover==EJob::None) Inspect=K;
        }
        if (Unknown)
        {
            for(int J=12;J<DX+DY-9;J+=10)
            {
                const float A=FMath::Max(2,J-DY+2),B=FMath::Min(DX-2,J-2);
                DrawLine(X0+(X+A)*S,Y0+(Y+J-A)*S,X0+(X+B)*S,Y0+(Y+J-B)*S,FLinearColor(.036f,.04f,.045f),1);
            }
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
        Print(X+6,Y+3,LabelFor(K,DX),White,DX<100?14:16);
        Print(X+DX-6,Y+DY-19,Quest?FString(TEXT("QUEST")):Money(ValueOf(K)),Quest?Mint:Gold,15,false,true);
    };
    const auto& Items=Pack.Nearby;
    const int Left=GridX,Right=BagX+324;
    // Feather the equipment and vicinity backgrounds into the open sightline.
    if (auto* Veil=GearIcons[uint8(EArt::Veil)].Get())
    {
        const FLinearColor Tint(1,1,1,Tune[FDockUI::Veil]);
        DrawTexture(Veil,0,0,X0+846*S,Y0+775*S,.004f,.004f,.992f,.992f,Tint);
        DrawTexture(Veil,X0+919*S,0,W-X0-919*S,Y0+616*S,.996f,.004f,-.992f,.992f,Tint);
    }
    DrawExtractionClock();
    #include "DockEquipment.inl"
    Box(BagX-4,155,1,490,Line);
    Heading(Left,156,TEXT("BACKPACK"),146);
    Print(Right,160,FString::Printf(TEXT("%02d / %d CELLS"),Load,PackLimit),White,16,false,true);
    Art(EArt::Daypack,Left,211,54,65);
    Print(Left+65,221,TEXT("Daypack"),White,19);
    Print(Left+65,247,FString::Printf(TEXT("%d cells free"),PackLimit-Load),Muted,15);
    if ((State->Progress & ManifestRead) && State->Route && !SecurityOpen(*State))
    {
        Print(Right,214,TEXT("MANIFEST"),Mint,15,false,true);
        Print(Right,237,FString::Printf(TEXT("Freight 0%d"),State->Bay+1),White,16,false,true);
        Print(Right,257,State->Route==1?TEXT("Code / Customs"):TEXT("Code / Relay"),White,16,false,true);
    }
    else Print(Right,221,TEXT("4 x 3"),Muted.CopyWithNewOpacity(.55f),30,true,true);
    Box(Left,297,306,1,Line);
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
    DrawCells(GridX,GridY,Rows,Occupied);
    int Carried=0;
    for (EJob K : Pack.Contents)
    {
        const uint8 Cell=PositionOf(*State,K);
        const auto P=Anchor(Cell),D=ShapeOf(*State,K,Cell&Rotated);
        const int A=GridX+P.X*Pitch,B=GridY+P.Y*Pitch,DX=D.X*Pitch-3,DY=D.Y*Pitch-3;
        Carried+=ValueOf(K);
        Card(K,A,B,DX,DY);
        if (K==Drag) Box(A,B,DX,DY,Glass);
    }
    auto DrawPlacement=[&](bool ToBox)
    {
        const FIntPoint P=(ToBox?BoxPoint(PC->PackCursor):GridPoint(PC->PackCursor))-PC->GrabCell;
        const FIntPoint D=ShapeOf(*State,Drag,PC->bRotateItem);
        const FLinearColor Tint=Full?Red:Mint;
        for (int I=0;I<D.X;++I) for (int J=0;J<D.Y;++J)
        {
            const FIntPoint Cell(P.X+I,P.Y+J);
            if (!(ToBox?OnBox(Cell):OnGrid(Cell))) continue;
            const int A=(ToBox?BoxX:GridX)+Cell.X*Pitch,B=(ToBox?BoxY:GridY)+Cell.Y*Pitch;
            Box(A,B,Pitch-3,Pitch-3,Tint.CopyWithNewOpacity(.32f));
            Frame(A,B,Pitch-3,Pitch-3,Tint);
        }
    };
    if (Preview) DrawPlacement(false);
    Box(Left,582,306,1,Line);
    Print(Left,601,TEXT("CARRIED VALUE"),White,17);
    Print(Right,597,Money(Carried),Gold,21,false,true);
    // Quest items are crew-owned. Their tiles inspect the replicated access
    // state without creating a duplicate, sellable item in each player's bag.
    int QuestX=Left;
    auto CrewTile=[&](EJob K)
    {
        const int Y=636,DX=149,DY=64;
        const bool Hot=!Held && FPackView::Inside(PC->PackCursor,QuestX,Y,DX,DY);
        if (Hot) Inspect=K;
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
    const bool InBox=Pack.BoxPage(Page);
    const int VX=BoxX,VR=InBox?VX+Columns*Pitch-3:NearbyX+366;
    const bool Over=Dropping && FPackView::Column(PC->PackCursor)==0;
    if (Over) Frame(NearbyX,130,391,InBox?500:380,Mint);
    const FString Title=InBox?FString::Printf(TEXT("LOCKBOX %02d"),Pack.BoxIndex+1):FString(TEXT("VICINITY"));
    Heading(VX,156,*Title,InBox?152:122);
    const FString Source=Pack.Pages()>1?FString::Printf(TEXT("NEXT   %d/%d  >"),Page+1,Pack.Pages()):
        FString(InBox?TEXT("4 x 4"):TEXT("GROUND"));
    Print(VR,160,Source,White,16,false,true);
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
        Box(VX,Y,341,121,Ink);
        Box(VX,Y,3,121,Mint);
        Print(VX+13,Y+9,ItemName(Inspect),White,19);
        Print(VX+327,Y+12,TEXT("QUEST  /  CREW"),Mint,14,false,true);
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
    else Print(VX,InfoY+65,Over?FString(TEXT("Release to drop")):FString(TEXT("Valuables stowed   +"))+Money(StowedValue(*State)),White,16);
    Y0=2*CenterY;
    DrawRect(Ink,0,Y0+736*S,W,74*S);
    DrawRect(Line,0,Y0+736*S,W,1);
    Print(45,763,FString::Printf(TEXT("%d HP"),PC->Health),PC->Health<=36?Red:White,18);
    RHealth(X0+116*S,Y0+768*S,143*S,11*S,PC->Health);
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
        PC->Searching?FString(TEXT("Stay close. Closing cancels search.")):FString(TEXT("[1 / 2 / 3] Equip")),Full?Red:Muted,16);
    Print(1010,763,Held?TEXT("Drag to move       [R]  Rotate"):TEXT("Ctrl + Click   Quick take"),White,17);
    Print(1320,763,TEXT("[I]  Close"),FPackView::CloseButton(PC->PackCursor)?Gold:White,17);
    Y0=CenterY;
    if (Held)
    {
        // Draw last. Only the footprint snaps to the grid. The item follows every
        // pointer sample, including blocked cells and the space between panels.
        const bool Fits=((Preview || Store) && !Full) || TakingKey;
        const auto Tint=Dropping?Gold:Full?Red:Fits?Mint:White;
        const TCHAR* Action=QuestItem(Drag)?TEXT("QUEST"):Dropping?TEXT("DROP"):Full?TEXT("BLOCKED"):Store?TEXT("STORE"):Fits?TEXT("PLACE"):TEXT("TO PACK");
        const int X=int(PC->PackCursor.X)+((W-X0)/S-PC->PackCursor.X>119?12:-116);
        const int Y=FMath::Clamp(int(PC->PackCursor.Y)-79,int(-Y0/S)+3,int((H-Y0)/S)-102);
        LootArt(Drag,X,Y-13,104,104,false);
        Box(X+12,Y+74,80,22,Ink);
        Box(X+12,Y+74,3,22,Tint);
        Print(X+21,Y+76,Action,Tint,15);
    }
    DrawTunePanel();
    if (LocalTimeSeconds-PC->LastDamage<.45f) Box(0,0,PackWidth,5,Red);
    return;
}
