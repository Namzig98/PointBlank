// Garage layout in 1280 x 720 design units. The controller owns selection and
// transactions. No optimistic purchases or ready flags in this view.
{
    const float GW=W/LayoutScale,GH=H/LayoutScale;
    const float GL=52,GR=GW-52,GC=GW*.5f,GM=GH*.5f;
    const FLinearColor Wall=Tone(18,45,47,.985f),Rule=Muted.CopyWithNewOpacity(.3f);
    const auto GArt=[&](EArt Index){return GearIcons[uint8(Index)].Get();};
    const TCHAR* Stations[]={TEXT("Garage"),TEXT("Armory"),TEXT("Supplies"),TEXT("Plan the job"),TEXT("The van"),TEXT("Your loadout")};
    const int32 Station=FMath::Clamp<int32>(PC->HQPanel,0,HQ::LoadoutPanel);
    const bool HostPlayer=PC->HasAuthority();
    const int32 GarageCrewCount=State->PlayerArray.Num();
    const bool AllReady=GarageCrewCount>0 && State->ReadyCount==GarageCrewCount;
    const auto Quote=[&](int Index){return HQ::Price(Index,PC->Extractions);};
    const int Rate=HQ::Discount(PC->Extractions),NextGoal=HQ::NextTier(PC->Extractions);
    const TCHAR* RouteNames[]={TEXT("Staff door"),TEXT("Loading dock"),TEXT("Reefer trailer")};
    const auto JobName=[](int Id){ return FString(Id==6?TEXT("Night Shift"):Id==5?TEXT("Tutorial"):TEXT("No job yet")); };
    // One pip per operator, filled as they ready up.
    const auto ReadyPips=[&](float Right,float Y)
    {
        const FString Line=AllReady?FString(TEXT("Everyone is ready")):FString::Printf(TEXT("%d of %d ready"),int32(State->ReadyCount),GarageCrewCount);
        for (int I=0;I<GarageCrewCount;++I)
            Block(Right-(GarageCrewCount-I)*22+4,Y+5,18,18,I<State->ReadyCount?Mint:Well);
        Redline->Label(Right-GarageCrewCount*22-6,Y+1,Line,AllReady?Mint:White,20,false,true);
    };

    // Header: who you are playing as, what you can spend, whether the crew is ready.
    Block(0,0,GW,64,Wall);
    Block(0,64,GW,4,Gold);
    Redline->Headline(GL,9,TEXT("RIFT HEIST"),White,40);
    Redline->Headline(GR,9,Money(PC->Balance),Gold,40,2);
    ReadyPips(GR-Redline->HeadlineWidth(Money(PC->Balance),40)-30,17);

    if (!Station)
    {
        const int32 Nearby=FMath::Clamp<int32>(PC->HQStation(),0,4);
        if (PC->SettledRuns)
        {
            // Suggest an affordable unowned upgrade without spending or selecting it.
            int Upgrade=0;
            for (int I=1;I<HQ::ItemCount;++I)
                if (!(PC->Stock&HQ::ItemBit(I)) && Quote(I)<=PC->Balance &&
                    Quote(I)>Quote(Upgrade)) Upgrade=I;
            const float CardH=Upgrade?112.f:78.f;
            Block(GL,94,372,CardH,Ink);
            Redline->Label(GL+16,102,TEXT("Last job, after kit"),White,20);
            Redline->Label(GL+356,102,Money(PC->LastRaidNet),PC->LastRaidNet<0?Red:Mint,21,false,true,false,true);
            Redline->Label(GL+16,132,TEXT("Best cut on Night Shift"),White,20);
            Redline->Label(GL+356,132,Money(PC->BestRaidCut),White,21,false,true,false,true);
            if (Upgrade)
            {
                Block(GL+16,164,340,1,Rule);
                Redline->Label(GL+16,170,FString(TEXT("You can afford the "))+FString(HQ::Items[Upgrade].Name).ToLower(),Gold,20);
                Redline->Label(GL+356,170,Money(Quote(Upgrade)),Gold,21,false,true,false,true);
            }
        }
        // Contract, bottom right. States the next thing the crew has to do.
        const FString Todo=State->Contract?(PC->bReady?FString(AllReady?TEXT("Launch it from the van."):TEXT("You're ready. Waiting on the crew.")):FString(TEXT("Ready up at the van."))):
            FString(HostPlayer?TEXT("Pick a job at the planning table."):TEXT("The host picks a job at the planning table."));
        Block(GR-400,GH-164,400,112,Ink);
        Redline->Headline(GR-384,GH-160,JobName(State->Contract).ToUpper(),State->Contract?White:Muted,40);
        if (State->Contract==6)
            Redline->Label(GR-16,GH-146,FString(TEXT("In by the "))+FString(RouteNames[FMath::Min<int>(State->BriefRoute,2)]).ToLower(),Muted,19,false,true);
        Redline->Label(GR-384,GH-96,Todo,Gold,22);
        const float KeysW=HintWidth(TEXT("L"),TEXT("Your loadout"),20)+28;
        Block(GL,GH-96,KeysW,44,Ink);
        Hint(GL+14,GH-88,TEXT("L"),TEXT("Your loadout"),20,White);
        if (Nearby)
        {
            const float AskW=HintWidth(TEXT("E"),Stations[Nearby],27)+36;
            Block(GC-AskW*.5f,GM+92,AskW,54,Ink);
            Hint(GC-AskW*.5f+18,GM+100,TEXT("E"),Stations[Nearby],27,White);
        }
    }
    else
    {
        const bool Locker=Station==HQ::LoadoutPanel;
        const bool Vendor=Station<=2 || Locker;
        const bool Planning=Station==3;
        namespace UI=DockStationUI;
        const int32 Rows=UI::Rows(Station);
        const int32 Selected=FMath::Clamp<int32>(PC->HQSelection,0,Rows-1);
        const int32 First=Locker?1:Station==2?3:0;
        const float GX=GC+UI::ListX,GY=GM+UI::ListY;
        // Right side: a pegboard, or the plan pinned over it.
        const float PX=GC-80,PY=GM-276,PanelW=668,PanelH=415,InfoX=PX+24,InfoR=PX+PanelW-24;
        Block(0,68,GW,GH-68,Tone(8,22,24,.80f));
        Block(0,68,GX+UI::RowW+24,GH-68,Wall);
        Redline->Headline(GX,GM-280,FString(Stations[Station]).ToUpper(),White,62);

        // One line of context, then the thing that changes prices or stakes.
        const TCHAR* Lead=Locker?TEXT("Anything you bring is lost if you don't make the van."):
            Station==1?TEXT("You carry one rifle at a time. The pistol is always free."):
            Station==2?TEXT("Lasts until you use it or lose it. One of each."):
            Planning?TEXT("The host picks. Changing the job clears everyone's ready."):TEXT("Launching puts what you're carrying at risk.");
        Redline->Label(GX,GM-204,Lead,Muted,20);
        if (Vendor && !Locker)
        {
            const FString Terms=Rate?FString::Printf(TEXT("%d%% off rifles and armor"),Rate):FString(TEXT("No supplier discount yet"));
            const int Need=NextGoal-PC->Extractions;
            const FString Goal=NextGoal?FString::Printf(TEXT("%d more %s for %d%%"),Need,Need==1?TEXT("escape"):TEXT("escapes"),HQ::Discount(NextGoal)):FString(TEXT("Best price reached"));
            Redline->Label(GX,GM-165,Terms,Rate?Mint:White,20,false,false,false,true);
            Redline->Label(GX+UI::RowW,GM-165,Goal,Muted,20,false,true);
            for (int I=0;I<5;++I)
                Block(GX+I*96,GM-134,91,6,I<PC->Extractions?Mint:Well);
        }
        else if (!Planning)
        {
            Redline->Label(GX,GM-162,TEXT("Gear at risk"),White,20);
            Redline->Headline(GX+UI::RowW,GM-172,Money(HQ::Value(PC->Kit)),Gold,36,2);
        }
        for (int32 Row=0;Row<Rows;++Row)
        {
            const bool Active=Row==Selected;
            const int32 I=First+Row;
            const float RY=GY+Row*UI::RowPitch(Station),RH=UI::RowH(Station);
            FString Title,Status;
            FLinearColor Tint=White;
            if (Vendor)
            {
                Title=HQ::Items[I].Name;
                Title=Title.Left(1).ToUpper()+Title.Mid(1);
                if (!I || (PC->Kit & (HQ::ItemBit(I)))) { Status=TEXT("Bringing it"); Tint=Mint; }
                else if (PC->Stock & (HQ::ItemBit(I))) Status=TEXT("In your stash");
                else { Status=Money(Quote(I)); Tint=Quote(I)<=PC->Balance?Gold:Muted; }
            }
            else if (Planning)
            {
                Title=JobName(HQ::JobId(Row));
                if (State->Contract==HQ::JobId(Row)) { Status=TEXT("Tonight's job"); Tint=Mint; }
            }
            else
            {
                Title=Row?TEXT("Launch the heist"):PC->bReady?TEXT("Not ready after all"):TEXT("Ready up");
                if (Row && !HostPlayer) Status=TEXT("Host only");
                else if (Row && !AllReady) Status=TEXT("Waiting on the crew");
                else if (!Row && PC->bReady) { Status=TEXT("You're ready"); Tint=Mint; }
            }
            if (Active) Redline->Image(GArt(EArt::Stripe),GX,RY,UI::RowW,RH,Gold);
            else Block(GX,RY,UI::RowW,RH,PC->HQHover==Row?Tone(44,84,85):Tone(27,60,62));
            const float Size=Locker || Station==2?21:24,TextY=RY+(RH-Size*1.2f)*.5f-1;
            Redline->Label(GX+16,TextY,Title,Active?Deep:White,Size,false,false,false,true);
            Redline->Label(GX+UI::RowW-16,TextY+1,Status,Active?Deep:Tint,Size-2,false,true);
        }

        if (!Planning || Selected==0) Redline->Image(GArt(EArt::Pegboard),PX,PY,PanelW,PanelH);
        FString Action;
        if (Vendor)
        {
            const int32 I=First+Selected;
            const bool Owned=!!(PC->Stock & (HQ::ItemBit(I)));
            const bool Equipped=!!(PC->Kit & (HQ::ItemBit(I)));
            // Plain numbers from the rules, not mood copy.
            const TCHAR* Uses[]={
                TEXT("Always with you, and never lost."),
                TEXT("Automatic. A full magazine lasts about three seconds and climbs as it goes."),
                TEXT("One shot per click. Hits hardest and does the most damage to arms and legs."),
                TEXT("Three more magazines for each gun you bring. Used up when you deploy."),
                TEXT("The first four hits cost you 8 health instead of 12. Good as new if you make it back."),
                TEXT("Heals 50 once, over two seconds. Shooting or getting hit stops it but keeps the kit."),
                TEXT("The hit that would kill you leaves you on 35 health instead. Works once."),
                TEXT("16 cells instead of 12. Payroll takes 6, so your free space goes from 6 to 10."),
                TEXT("Opens the payroll safe without a drill. One use. A job with no alarm pays $600 back.")};
            static_assert(UE_ARRAY_COUNT(Uses)==UE_ARRAY_COUNT(HQ::Items));
            float InfoY=PY+20;
            if (Locker)
            {
#include "DockGearSlots.inl"
                InfoY+=62;
            }
            FString Name=HQ::Items[I].Name;
            Redline->Label(InfoX,InfoY,Name.Left(1).ToUpper()+Name.Mid(1),White,34,false,false,false,true);
            Redline->Label(InfoX,InfoY+45,Uses[I],White,20);
            if (Locker)
            {
                for (int P=0;P<HQ::PresetCount;++P)
                {
                    const int Mask=PC->Presets[P];
                    const float BY=PY+176+P*78;
                    Block(InfoX,BY,PanelW-48,70,Well);
                    Keycap(InfoX+14,BY+20,FString::FromInt(P+1),21,Mask!=0);
                    if (!Mask) { Redline->Label(InfoX+62,BY+21,TEXT("Empty. Ctrl and the number saves what you're bringing."),Muted,20); continue; }
                    FString Summary=(Mask&4)?TEXT("7.62 rifle"):(Mask&2)?TEXT("5.56 carbine"):TEXT("Pistol only");
                    const TCHAR* Short[]={TEXT(""),TEXT(""),TEXT(""),TEXT("ammo"),TEXT("armor"),TEXT("trauma kit"),TEXT("injector"),TEXT("field pack"),TEXT("lockpick")};
                    for (int K=3;K<HQ::ItemCount;++K) if (Mask&HQ::ItemBit(K)) Summary+=FString(TEXT(", "))+Short[K];
                    const int Missing=Mask&~PC->Stock;
                    Redline->Label(InfoX+62,BY+7,Summary,White,20);
                    Redline->Label(InfoX+62,BY+35,Missing?FString::Printf(TEXT("%s to replace what you're missing"),*Money(HQ::RestockCost(Missing,PC->Extractions))):
                        FString(Mask==PC->Kit?TEXT("You're bringing this now"):TEXT("You own all of it")),Missing?Gold:Mint,19);
                }
                float KX=InfoX;
                KX+=Hint(KX,PY+PanelH-62,TEXT("1"),TEXT("Bring preset"),19,White)+26;
                KX+=Hint(KX,PY+PanelH-62,TEXT("Ctrl 1"),TEXT("Save preset"),19,White)+26;
                Hint(KX,PY+PanelH-62,TEXT("Backspace"),TEXT("Leave it all"),19,White);
            }
            else if (Station==1)
            {
                const EArt Guns[]={EArt::Pistol,EArt::Carbine,EArt::Rifle};
                Picture(Guns[I],InfoX+100+6,PY+103+9,420,112,FLinearColor(0,0,0,.45f));
                Picture(Guns[I],InfoX+100,PY+103,420,112,FLinearColor(1.5f,1.5f,1.5f));
                // Compare with the gun you would otherwise deploy with.
                const int Mine=(PC->Kit&4)?2:(PC->Kit&2)?1:0;
                const auto& Gun=RangeWeapons::Slots[I];
                const auto& Own=RangeWeapons::Slots[Mine];
                const auto Rpm=[](const RangeWeapons::FSpec& Spec){ return Spec.RepeatSeconds>0?FMath::RoundToInt32(60.f/Spec.RepeatSeconds):0; };
                const auto Stat=[&](int Line,const TCHAR* Label,const FString& Value,float Amount,float Before,const FString& Change,bool Better)
                {
                    const float SY=PY+230+Line*36,BarX=InfoX+140,BarW=250;
                    Redline->Label(InfoX,SY,Label,Muted,20);
                    Block(BarX,SY+9,BarW,12,Well);
                    Block(BarX,SY+9,BarW*Amount,12,White);
                    if (I!=Mine) Block(BarX+BarW*Before-1,SY+4,3,22,Gold);
                    Redline->Label(BarX+BarW+16,SY,Value,White,20,false,false,false,true);
                    if (I!=Mine && !Change.IsEmpty()) Redline->Label(InfoR,SY,Change,Better?Mint:Red,20,false,true);
                };
                const int MagDiff=Gun.Capacity-Own.Capacity,RpmDiff=Rpm(Gun)-Rpm(Own);
                const float LoadDiff=Gun.ReloadSeconds-Own.ReloadSeconds;
                Stat(0,TEXT("Magazine"),FString::Printf(TEXT("%d rounds"),Gun.Capacity),Gun.Capacity/30.f,Own.Capacity/30.f,
                    MagDiff?FString::Printf(TEXT("%d %s"),FMath::Abs(MagDiff),MagDiff>0?TEXT("more"):TEXT("fewer")):FString(),MagDiff>0);
                Stat(1,TEXT("Fire rate"),!Rpm(Gun)?FString(TEXT("As fast as you click")):FString::Printf(TEXT("%d a minute, %s"),Rpm(Gun),Gun.bAutomatic?TEXT("automatic"):TEXT("one per click")),
                    Rpm(Gun)?Rpm(Gun)/650.f:.5f,Rpm(Own)?Rpm(Own)/650.f:.5f,FString(),RpmDiff>0);
                Stat(2,TEXT("Reload"),FString::Printf(TEXT("%.2f s"),Gun.ReloadSeconds),Gun.ReloadSeconds/2.2f,Own.ReloadSeconds/2.2f,
                    FMath::Abs(LoadDiff)>.01f?FString::Printf(TEXT("%.2f s %s"),FMath::Abs(LoadDiff),LoadDiff<0?TEXT("faster"):TEXT("slower")):FString(),LoadDiff<0);
                Redline->Label(InfoX,PY+338,TEXT("Ammo issued"),Muted,20);
                Redline->Label(InfoX+140,PY+338,FString::Printf(TEXT("%d loaded, %d spare%s"),Gun.Capacity,Gun.Capacity*((PC->Kit&8)?5:2),(PC->Kit&8)?TEXT(" with your extra ammo"):TEXT("")),White,20);
                if (I!=Mine)
                {
                    Block(InfoX,PY+381,3,18,Gold);
                    Redline->Label(InfoX+12,PY+376,FString(TEXT("Marks your "))+HQ::Items[Mine].Name,Muted,19);
                }
            }
            else
            {
                const EArt Icons[]={EArt::IconAmmo,EArt::IconVest,EArt::IconTrauma,EArt::IconInjector,EArt::IconBag,EArt::IconPick};
                if (I==4 || I==7)
                {
                    Picture(I==4?EArt::Armor:EArt::Daypack,InfoX+206,PY+127,200,190,FLinearColor(0,0,0,.4f));
                    Picture(I==4?EArt::Armor:EArt::Daypack,InfoX+200,PY+118,200,190);
                }
                else Glyph(Icons[Selected],PX+PanelW*.5f-65,PY+150,130,White);
            }
            const int Saved=HQ::Items[I].Price-Quote(I);
            if (!Locker && Saved>0)
                Redline->Label(InfoR,PY+PanelH-39,FString::Printf(TEXT("%s, down from %s"),*Money(Quote(I)),*Money(HQ::Items[I].Price)),Mint,20,false,true);
            if (!I) Action=TEXT("Always with you");
            else if (Equipped) Action=TEXT("[ ENTER ]Leave it in the stash");
            else if (Owned) Action=TEXT("[ ENTER ]Bring it");
            else if (Locker) Action=FString(I<3?TEXT("Buy it at the armory for "):TEXT("Buy it at supplies for "))+Money(Quote(I));
            else if (PC->Balance<Quote(I)) Action=FString::Printf(TEXT("You need %s more"),*Money(Quote(I)-PC->Balance));
            else Action=TEXT("[ ENTER ]Buy and bring it for ")+Money(Quote(I));

            // Restock a saved kit in one go.
            if (!Locker)
            {
                float RY=GM+UI::ActionY+2;
                for (int P=0;P<HQ::PresetCount;++P)
                    if (PC->Presets[P])
                    {
                        const int Missing=PC->Presets[P]&~PC->Stock,Due=HQ::RestockCost(Missing,PC->Extractions);
                        Hint(GX,RY,FString::Printf(TEXT("Shift %d"),P+1),Missing?FString::Printf(TEXT("Buy the rest of preset %d and bring it, %s"),P+1,*Money(Due)):
                            FString::Printf(TEXT("Bring preset %d"),P+1),19,Due>PC->Balance?Muted:White);
                        RY+=34;
                    }
                Hint(GX,RY,TEXT("Shift Enter"),TEXT("Buy it and leave it in the stash"),19,White);
            }
        }
        else
        {
            const int Job=Planning?HQ::JobId(Selected):State->Contract;
            if (Planning && Job==6)
            {
#include "DockPlanning.inl"
            }
            else if (Planning)
            {
                Redline->Label(InfoX,PY+20,TEXT("Three rooms, two guards, one safe"),White,34,false,false,false,true);
                const TCHAR* Lines[]={TEXT("Five minutes. Guards hit half as hard, and the gear is on loan."),
                    TEXT("Learn doors, reloading, the security panel, the drill and packing the bag."),
                    TEXT("Get the marked bills to the van and leave with them.")};
                for (int I=0;I<3;++I) Redline->Label(InfoX,PY+72+I*30,Lines[I],White,21);
                Block(InfoX,PY+180,PanelW-48,1,Rule);
                Redline->Label(InfoX,PY+196,TEXT("Pays, first time only"),Muted,21);
                Redline->Headline(InfoX,PY+220,TEXT("$1,500"),Gold,62);
                Redline->Label(InfoX,PY+PanelH-44,TEXT("A lockpick used in here is spent for real."),Muted,20);
            }
            else
            {
                Redline->Headline(InfoX,PY+12,JobName(Job).ToUpper(),White,52);
                Redline->Label(InfoR,PY+32,Job==6?FString(TEXT("In by the "))+FString(RouteNames[FMath::Min<int>(State->BriefRoute,2)]).ToLower():Job==5?FString(TEXT("Loaner gear")):FString(),White,22,false,true);
                if (Job==6)
                {
                    // Kit list first, then the gaps that change how the job plays.
                    Redline->Label(InfoX,PY+86,TEXT("You're bringing"),Muted,20);
                    FString Kit=(PC->Kit&4)?TEXT("7.62 rifle"):(PC->Kit&2)?TEXT("5.56 carbine"):TEXT("Pistol only");
                    const TCHAR* Short[]={TEXT(""),TEXT(""),TEXT(""),TEXT("spare ammo"),TEXT("body armor"),TEXT("trauma kit"),TEXT("injector"),TEXT("field pack"),TEXT("lockpick")};
                    for (int I=3;I<HQ::ItemCount;++I) if (PC->Kit&HQ::ItemBit(I)) Kit+=FString(TEXT(", "))+Short[I];
                    Redline->Label(InfoX,PY+112,Kit,White,22);
                    Block(InfoX,PY+154,PanelW-48,1,Rule);
                    float LineY=PY+168;
                    const auto Check=[&](bool Good,const TCHAR* Yes,const TCHAR* No)
                    {
                        Block(InfoX,LineY+6,16,16,Good?Mint:Gold);
                        Redline->Label(InfoX+30,LineY,Good?Yes:No,Good?White:Gold,21);
                        LineY+=33;
                    };
                    Check((PC->Kit&HQ::PickKit)!=0,TEXT("You can open the safe quietly."),TEXT("No lockpick. You'd have to drill, and that is 22 loud seconds."));
                    Check((PC->Kit&16)!=0,TEXT("Armor takes the edge off your first four hits."),TEXT("No armor. Every hit takes 12 health."));
                    Check((PC->Kit&32)!=0,TEXT("You can heal once."),TEXT("No trauma kit. Lost health stays lost."));
                    Check(PC->Balance>=HQ::RestockCost(PC->Kit,PC->Extractions),TEXT("You could afford to replace all of this."),TEXT("You can't afford to replace all of this if you lose it."));
                    Redline->Label(InfoX,PY+PanelH-60,TEXT("Payroll pays"),Muted,20);
                    Redline->Headline(InfoX+112,PY+PanelH-74,Money(ADock04State::PayrollPerOperator),Gold,46);
                    Redline->Label(InfoR,PY+PanelH-60,TEXT("each, plus a share of the extras"),Muted,20,false,true);
                }
                else Redline->Label(InfoX,PY+90,Job==5?TEXT("Clear the rooms and bring the marked bills back. A used lockpick is gone for good."):
                    HostPlayer?TEXT("Pick a job at the planning table first."):TEXT("The host has to pick a job first."),White,21);
            }
            if (Planning) Action=HostPlayer?FString(Job==6?TEXT("[ ENTER ]Set the job and this route"):TEXT("[ ENTER ]Set the job")):FString(TEXT("Only the host can set the job"));
            else if (!State->Contract) Action=TEXT("No job picked yet");
            else if (!Selected) Action=PC->bReady?TEXT("[ ENTER ]Take back your ready"):TEXT("[ ENTER ]Ready up");
            else if (!HostPlayer) Action=TEXT("Only the host can launch");
            else Action=AllReady?TEXT("[ ENTER ]Launch the heist"):TEXT("Everyone has to ready up first");
        }
        const bool Enabled=Action.StartsWith(TEXT("[ ENTER ]"));
        const bool Hot=Enabled && PC->HQHover==UI::Confirm;
        const float AX=GC+UI::ActionX,AY=GM+UI::ActionY;
        Block(AX,AY,UI::ActionW,UI::ActionH,Hot?White:Enabled?Gold:Tone(27,60,62));
        if (Enabled)
        {
            Block(AX+12,AY+9,66,28,Deep);
            Redline->Label(AX+45,AY+11,TEXT("Enter"),White,18,false,false,true,true);
            Redline->Label(AX+94,AY+8,Action.Mid(9),Deep,24,false,false,false,true);
        }
        else Redline->Label(AX+18,AY+9,Action,Muted,22);
        const bool CloseHot=PC->HQHover==UI::Close;
        Block(GR-UI::CloseW,GH-66,UI::CloseW,UI::CloseH,CloseHot?White:Tone(27,60,62));
        Keycap(GR-UI::CloseW+14,GH-59,TEXT("Esc"),18);
        Redline->Label(GR-24,GH-59,TEXT("Close"),CloseHot?Deep:White,20,false,true,false,true);
    }
    if (!PC->HQNote.IsEmpty())
    {
        const float NoteW=Redline->TextWidth(PC->HQNote,21,true)+36;
        const float NoteX=Station?GC+DockStationUI::ActionX:GC-NoteW*.5f;
        Block(NoteX,GH-112,NoteW,38,Deep);
        Redline->Label(NoteX+18,GH-107,PC->HQNote,Gold,21,false,false,false,true);
    }
}
