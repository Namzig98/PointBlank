// Garage layout in 1280 x 720 design units. The controller owns selection and
// transactions. No optimistic purchases or ready flags in this view.
{
    const float GW=W/LayoutScale,GH=H/LayoutScale;
    const float GL=52,GR=GW-52,GC=GW*.5f,GM=GH*.5f;
    const int32 Station=FMath::Clamp<int32>(PC->HQPanel,0,HQ::LoadoutPanel);
    const bool HostPlayer=PC->HasAuthority();
    const int32 GarageCrewCount=State->PlayerArray.Num();
    const bool AllReady=GarageCrewCount>0 && State->ReadyCount==GarageCrewCount;
    const auto Quote=[&](int Index){return HQ::Price(Index,PC->Extractions);};
    const int Rate=HQ::Discount(PC->Extractions),NextGoal=HQ::NextTier(PC->Extractions);
    const TCHAR* RouteNames[]={TEXT("Staff door"),TEXT("Loading dock"),TEXT("Reefer trailer")};
    const auto ItemTitle=[](int Id){ const FString Name=HQ::Items[Id].Name; return Name.Left(1).ToUpper()+Name.Mid(1); };
    // Your money, and one cut per operator that fills as they ready up.
    const auto Purse=[&]()
    {
        Dim(GR-90,40,900,420,.8f);
        Redline->Headline(GR,32,Money(PC->Balance),Gold,46,2);
        const FString Line=AllReady?FString(TEXT("Everyone is ready")):FString::Printf(TEXT("%d of %d ready"),int32(State->ReadyCount),GarageCrewCount);
        Slashes(GR-GarageCrewCount*14,94,GarageCrewCount,State->ReadyCount,14,28,AllReady?Mint:White);
        Redline->Label(GR-GarageCrewCount*14-12,93,Line,AllReady?Mint:White,22,false,true,false,true);
    };

    if (!Station)
    {
        const TCHAR* Doors[]={TEXT(""),TEXT("Open the armory"),TEXT("Look through supplies"),TEXT("Plan the job"),TEXT("Check the van")};
        const int32 Nearby=FMath::Clamp<int32>(PC->HQStation(),0,4);
        Dim(GL+140,60,1000,520,.78f);
        Art(EArt::Logo,GL-8,26,318,318*.2875f);
        Purse();
        if (PC->SettledRuns)
        {
            // Suggest an affordable unowned upgrade without spending or selecting it.
            int Upgrade=0;
            for (int I=1;I<HQ::ItemCount;++I)
                if (!(PC->Stock&HQ::ItemBit(I)) && Quote(I)<=PC->Balance &&
                    Quote(I)>Quote(Upgrade)) Upgrade=I;
            float LineY=138;
            const auto Fact=[&](const FString& Name,int64 Amount,FLinearColor Tint)
            {
                Redline->Headline(GL+4,LineY+5,Money(Amount),Tint,18);
                Redline->Label(GL+92,LineY,Name,White,21);
                LineY+=30;
            };
            Fact(PC->LastRaidNet<0?TEXT("lost on the last job"):TEXT("made on the last job, after gear"),PC->LastRaidNet<0?-PC->LastRaidNet:PC->LastRaidNet,PC->LastRaidNet<0?Red:Mint);
            Fact(TEXT("your best cut"),PC->BestRaidCut,White);
            if (Upgrade) Fact(FString(TEXT("buys the "))+FString(HQ::Items[Upgrade].Name).ToLower(),Quote(Upgrade),Gold);
        }
        // The job, bottom right, with the next thing the crew has to do.
        const TCHAR* Todo;
        if (!State->Contract) Todo=HostPlayer?TEXT("Pick a job at the planning table"):TEXT("The host picks a job at the planning table");
        else if (!PC->bReady) Todo=TEXT("Ready up at the van");
        else if (!AllReady) Todo=TEXT("You're ready. Waiting on the crew");
        else Todo=HostPlayer?TEXT("Launch it from the van"):TEXT("Waiting for the host to launch");
        Dim(GR-150,GH-80,1100,520,.85f);
        if (State->Contract==6) Lockup(GR,GH-138,TEXT("NIGHT"),TEXT("SHIFT"),46,White,2);
        else Lockup(GR,GH-138,State->Contract==5?TEXT("TUTORIAL"):TEXT("NO JOB"),FString(),46,White,2);
        Redline->Label(GR,GH-72,Todo,Gold,25,false,true,false,true);
        if (State->Contract==6)
            Redline->Label(GR,GH-178,FString(TEXT("In by the "))+FString(RouteNames[FMath::Min<int>(State->BriefRoute,2)]).ToLower(),White,22,false,true);
        Dim(GL+60,GH-50,620,260,.8f);
        Hint(GL,GH-74,TEXT("L"),TEXT("Your loadout"),24,White);
        if (Nearby)
        {
            const float AskW=HintWidth(TEXT("E"),Doors[Nearby],31);
            Dim(GC,GM+122,AskW*2.2f,210,.8f);
            Hint(GC-AskW*.5f,GM+98,TEXT("E"),Doors[Nearby],31,White);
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
        const float InfoX=GC+76,InfoR=GC+588,InfoW=InfoR-InfoX;

        // The screen tears along the logo's slash. The garage stays visible on the far side of it.
        Dim(GC+330,GM,GW*1.5f,GH*2.1f,.93f);
        Redline->Image(nullptr,0,0,GC-199,GH,Deep);
        Art(EArt::Slash,GX-190,GM-420,448,840,White.CopyWithNewOpacity(.028f));
        Art(EArt::Edge,GC-200,0,260,GH);
        // The map needs the room on a 16:9 screen. Wider ones have space for both.
        const bool Covered=(Planning && HQ::JobId(Selected)==6) || (Locker && PC->GearDrag!=INDEX_NONE);
        if (!Covered || GR-200>GC+630) Purse();
        const TCHAR* Titles[][2]={{TEXT(""),TEXT("")},{TEXT("GUN"),TEXT("WALL")},{TEXT("SUPPLY"),TEXT("SHELF")},{TEXT("THE"),TEXT("PLAN")},{TEXT("THE"),TEXT("VAN")},{TEXT("YOUR"),TEXT("KIT")}};
        Lockup(GX,GM-318,Titles[Station][0],Titles[Station][1],62,White);

        // One line of context, then the thing that changes prices or stakes.
        const TCHAR* Lead=Locker?TEXT("Anything you bring is gone if you miss the van."):
            Station==1?TEXT("One rifle at a time. The pistol is always free."):
            Station==2?TEXT("One of each. Yours until you use it or lose it."):
            Planning?TEXT("The host picks. A new job clears everyone's ready."):TEXT("Launching puts what you're carrying at risk.");
        Redline->Label(GX,GM-228,Lead,Muted,22);
        if (Vendor && !Locker)
        {
            const FString Terms=Rate?FString::Printf(TEXT("%d%% off rifles and armor"),Rate):FString(TEXT("Escape once for 10% off"));
            const int Need=NextGoal-PC->Extractions;
            Redline->Label(GX,GM-184,Terms,Rate?Mint:White,22,false,false,false,true);
            Slashes(GX+246,GM-182,5,PC->Extractions,15,28,Mint);
            if (Rate) Redline->Label(GX+332,GM-184,NextGoal?FString::Printf(TEXT("%d more for %d%%"),Need,HQ::Discount(NextGoal)):FString(TEXT("Best price")),White,22);
        }
        else if (!Planning)
        {
            Redline->Headline(GX,GM-182,Money(HQ::Value(PC->Kit)),Gold,30);
            Redline->Label(GX+Redline->HeadlineWidth(Money(HQ::Value(PC->Kit)),30)+14,GM-184,TEXT("of gear at risk"),White,22);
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
                Title=ItemTitle(I);
                if (!I || (PC->Kit & (HQ::ItemBit(I)))) { Status=TEXT("Bringing it"); Tint=Mint; }
                else if (PC->Stock & (HQ::ItemBit(I))) Status=TEXT("In your stash");
                else { Status=Money(Quote(I)); Tint=Quote(I)<=PC->Balance?Gold:Muted; }
            }
            else if (Planning)
            {
                Title=HQ::JobId(Row)==6?TEXT("Night Shift"):TEXT("Tutorial");
                if (State->Contract==HQ::JobId(Row)) { Status=TEXT("Tonight's job"); Tint=Mint; }
            }
            else
            {
                Title=Row?TEXT("Launch the heist"):PC->bReady?TEXT("Cancel ready"):TEXT("Ready up");
                if (Row && !HostPlayer) Status=TEXT("Host only");
                else if (Row && !AllReady) Status=TEXT("Waiting on the crew");
                else if (!Row && PC->bReady) { Status=TEXT("You're ready"); Tint=Mint; }
            }
            const bool Dense=Locker || Station==2;
            const float Size=Dense?24:29,TextY=RY+(RH-Size*1.2f)*.5f-1;
            if (Active)
            {
                // The choice is a cut across the page. It starts off the edge of the screen.
                Art(EArt::Rip,GX-66+4,RY-RH*.2f+6,UI::RowW+116,RH*1.46f,FLinearColor(.004f,.006f,.007f,1));
                Art(EArt::Rip,GX-66,RY-RH*.2f,UI::RowW+116,RH*1.46f,Red);
            }
            else if (PC->HQHover==Row) Art(EArt::Rip,GX-66,RY-RH*.2f,UI::RowW+116,RH*1.46f,White.CopyWithNewOpacity(.1f));
            Redline->Label(GX+(Active?10:0),TextY,Title,Active?Deep:White,Size,false,false,false,true);
            Redline->Label(GX+UI::RowW-(Dense?46:38),TextY+1,Status,Active?Deep:Tint,Size-3,false,true,false,true);
        }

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
            // Hang it in the light, the way it hangs on the wall.
            const float HangY=GM-(Locker?224:238),HangH=Locker?92.f:Station==1?126.f:170.f;
            Art(EArt::Halo,InfoX-90,HangY-120,InfoW+180,HangH+240,FLinearColor(1.f,.52f,.2f,.17f));
            const EArt Shown=I==0?EArt::Pistol:I==1?EArt::Carbine:I==2?EArt::Rifle:I==4?EArt::Armor:I==7?EArt::Daypack:EArt::Count;
            if (Shown!=EArt::Count)
            {
                Picture(Shown,InfoX+9,HangY+13,InfoW,HangH,FLinearColor(.004f,.006f,.007f,.9f));
                Picture(Shown,InfoX,HangY,InfoW,HangH,I<3?FLinearColor(1.55f,1.5f,1.42f):FLinearColor(1.1f,1.1f,1.1f));
            }
            else
            {
                const EArt Icons[]={EArt::IconAmmo,EArt::IconVest,EArt::IconTrauma,EArt::IconInjector,EArt::IconBag,EArt::IconPick};
                Glyph(Icons[I-3],InfoX+InfoW*.5f-HangH*.42f,HangY+HangH*.08f,HangH*.84f,White);
            }
            float InfoY=HangY+HangH+(Station==1?18:Locker?12:28);
            Redline->Headline(InfoX,InfoY,ItemTitle(I).ToUpper(),White,32);
            InfoY=Para(InfoX,InfoY+42,Uses[I],22,InfoW,White);
            if (Locker)
            {
                InfoY=GM+8;
                for (int P=0;P<HQ::PresetCount;++P)
                {
                    const int Mask=PC->Presets[P];
                    Keycap(InfoX,InfoY+8,FString::FromInt(P+1),24,Mask?1.f:.45f);
                    if (!Mask) Redline->Label(InfoX+52,InfoY+9,TEXT("Empty. Ctrl and the number saves this kit."),Muted,22);
                    else
                    {
                        FString Summary=(Mask&4)?TEXT("7.62 rifle"):(Mask&2)?TEXT("5.56 carbine"):TEXT("Pistol only");
                        const TCHAR* Short[]={TEXT(""),TEXT(""),TEXT(""),TEXT("ammo"),TEXT("armor"),TEXT("trauma kit"),TEXT("injector"),TEXT("field pack"),TEXT("lockpick")};
                        for (int K=3;K<HQ::ItemCount;++K) if (Mask&HQ::ItemBit(K)) Summary+=FString(TEXT(", "))+Short[K];
                        const int Missing=Mask&~PC->Stock;
                        Redline->Label(InfoX+52,InfoY-4,Summary,White,22,false,false,false,true);
                        Redline->Label(InfoX+52,InfoY+23,Missing?FString::Printf(TEXT("%s to replace what's missing"),*Money(HQ::RestockCost(Missing,PC->Extractions))):
                            FString(Mask==PC->Kit?TEXT("You're bringing this now"):TEXT("You own all of it")),Missing?Gold:Mint,21);
                    }
                    InfoY+=64;
                }
                float KX=GX;
                KX+=Hint(KX,GM+222,TEXT("1"),TEXT("Bring preset"),20,White)+20;
                KX+=Hint(KX,GM+222,TEXT("Ctrl 1"),TEXT("Save preset"),20,White)+20;
                Hint(GX,GM+264,TEXT("Backspace"),TEXT("Leave it all behind"),20,White);
#include "DockGearSlots.inl"
            }
            else if (Station==1)
            {
                // Compare with the gun you would otherwise deploy with.
                const int Mine=(PC->Kit&4)?2:(PC->Kit&2)?1:0;
                const auto& Gun=RangeWeapons::Slots[I];
                const auto& Own=RangeWeapons::Slots[Mine];
                const auto Rpm=[](const RangeWeapons::FSpec& Spec){ return Spec.RepeatSeconds>0?FMath::RoundToInt32(60.f/Spec.RepeatSeconds):0; };
                InfoY=GM+44;
                const auto Stat=[&](const TCHAR* Label,const FString& Value,float Amount,const FString& Change,bool Better)
                {
                    Redline->Label(InfoX,InfoY,Label,White,22,false,false,false,true);
                    Slashes(InfoX+98,InfoY+4,20,Amount*20,9,24,White);
                    Redline->Label(InfoX+294,InfoY,Value,White,22,false,false,false,true);
                    if (I!=Mine && !Change.IsEmpty()) Redline->Label(InfoR,InfoY,Change,Better?Mint:Red,22,false,true,false,true);
                    InfoY+=33;
                };
                const int MagDiff=Gun.Capacity-Own.Capacity,RpmDiff=Rpm(Gun)-Rpm(Own);
                const float LoadDiff=Gun.ReloadSeconds-Own.ReloadSeconds;
                Stat(TEXT("Magazine"),FString::Printf(TEXT("%d rounds"),Gun.Capacity),Gun.Capacity/30.f,
                    MagDiff?FString::Printf(TEXT("%d %s"),FMath::Abs(MagDiff),MagDiff>0?TEXT("more"):TEXT("fewer")):FString(),MagDiff>0);
                Stat(TEXT("Fire rate"),!Rpm(Gun)?FString(TEXT("Your trigger finger")):FString::Printf(TEXT("%d a minute"),Rpm(Gun)),
                    Rpm(Gun)?Rpm(Gun)/650.f:.5f,Rpm(Gun) && Rpm(Own) && RpmDiff?FString(RpmDiff>0?TEXT("faster"):TEXT("slower")):FString(),RpmDiff>0);
                Stat(TEXT("Reload"),FString::Printf(TEXT("%.2f s"),Gun.ReloadSeconds),FMath::Clamp((2.6f-Gun.ReloadSeconds)/1.3f,0.f,1.f),
                    FMath::Abs(LoadDiff)>.01f?FString::Printf(TEXT("%.2f s %s"),FMath::Abs(LoadDiff),LoadDiff<0?TEXT("faster"):TEXT("slower")):FString(),LoadDiff<0);
            }
            const int Saved=HQ::Items[I].Price-Quote(I);
            if (!I) Action=TEXT("Always with you");
            else if (Equipped) Action=TEXT("[ ENTER ]Leave it in the stash");
            else if (Owned) Action=TEXT("[ ENTER ]Bring it");
            else if (Locker) Action=FString(I<3?TEXT("Buy it at the gun wall for "):TEXT("Buy it at the shelf for "))+Money(Quote(I));
            else if (PC->Balance<Quote(I)) Action=FString::Printf(TEXT("You need %s more"),*Money(Quote(I)-PC->Balance));
            else Action=TEXT("[ ENTER ]Buy and bring it, ")+Money(Quote(I));
            if (!Locker && !Owned && Saved>0)
                Redline->Label(InfoX+16,GM+218,FString::Printf(TEXT("%s off the usual %s"),*Money(Saved),*Money(HQ::Items[I].Price)),Mint,22,false,false,false,true);

            // Restock a saved kit in one go.
            if (!Locker)
            {
                float RY=GM+UI::ActionY+12;
                for (int P=0;P<HQ::PresetCount;++P)
                    if (PC->Presets[P])
                    {
                        const int Missing=PC->Presets[P]&~PC->Stock,Due=HQ::RestockCost(Missing,PC->Extractions);
                        Hint(GX,RY,FString::Printf(TEXT("Shift %d"),P+1),Missing?FString::Printf(TEXT("Rebuy and bring preset %d, %s"),P+1,*Money(Due)):
                            FString::Printf(TEXT("Bring preset %d"),P+1),20,Due>PC->Balance?Muted:White);
                        RY+=39;
                    }
                Hint(GX,RY,TEXT("Shift Enter"),TEXT("Buy it, leave it in the stash"),20,White);
            }
        }
        else
        {
            const int Job=Planning?HQ::JobId(Selected):State->Contract;
            if (Planning && Job==6)
            {
#include "DockPlanning.inl"
            }
            else if (Planning || Job==5)
            {
                Redline->Headline(InfoX,GM-190,TEXT("THREE ROOMS, ONE SAFE"),White,40);
                float LineY=Para(InfoX,GM-130,TEXT("Five minutes. Guards hit half as hard and the gear is on loan."),24,InfoW,White);
                LineY=Para(InfoX,LineY+8,TEXT("Learn doors, reloading, the security panel, the drill and packing the bag. Get the marked bills to the van and leave with them."),24,InfoW,White);
                Redline->Headline(InfoX,LineY+30,TEXT("$1,500"),Gold,54);
                Redline->Label(InfoX+166,LineY+26,TEXT("the first time you finish it"),White,24,false,false,false,true);
                Redline->Label(InfoX+166,LineY+56,TEXT("A lockpick used in here is spent for real."),White,22);
            }
            else if (Job==6)
            {
                Lockup(InfoX,GM-206,TEXT("NIGHT"),TEXT("SHIFT"),50,White);
                Redline->Label(InfoX,GM-136,FString(TEXT("In by the "))+FString(RouteNames[FMath::Min<int>(State->BriefRoute,2)]).ToLower()+TEXT(". Payroll pays ")+Money(ADock04State::PayrollPerOperator)+TEXT(" each."),White,24);
                // The gun you're taking, then the gaps that change how the job plays.
                const EArt Gun=(PC->Kit&4)?EArt::Rifle:(PC->Kit&2)?EArt::Carbine:EArt::Pistol;
                Art(EArt::Halo,InfoX-90,GM-190,InfoW+180,300,FLinearColor(1.f,.52f,.2f,.15f));
                Picture(Gun,InfoX+8,GM-82,InfoW-60,104,FLinearColor(.004f,.006f,.007f,.9f));
                Picture(Gun,InfoX,GM-93,InfoW-60,104,FLinearColor(1.55f,1.5f,1.42f));
                float LineY=GM+22;
                const auto Check=[&](int Bit,EArt Icon,const TCHAR* Yes,const TCHAR* No)
                {
                    const bool Good=(PC->Kit&Bit)!=0;
                    Glyph(Icon,InfoX,LineY,30,Good?Mint:Gold);
                    Redline->Label(InfoX+44,LineY,Good?Yes:No,Good?White:Gold,23,false,false,false,true);
                    LineY+=37;
                };
                Check(HQ::PickKit,EArt::IconPick,TEXT("You can open the safe quietly"),TEXT("No lockpick. Brace the loud drill or defend for 22 s"));
                Check(16,EArt::IconVest,TEXT("Armor softens your first four hits"),TEXT("No armor. Every hit takes 12 health"));
                Check(32,EArt::IconTrauma,TEXT("You can heal once"),TEXT("No trauma kit. Lost health stays lost"));
                if (PC->Balance<HQ::RestockCost(PC->Kit,PC->Extractions))
                    Redline->Label(InfoX+16,GM+218,TEXT("You can't afford to replace this if you lose it."),Red,22,false,false,false,true);
            }
            else Para(InfoX,GM-130,HostPlayer?TEXT("Pick a job at the planning table first."):TEXT("The host has to pick a job first."),26,InfoW,White);
            if (Planning) Action=HostPlayer?FString(Job==6?TEXT("[ ENTER ]Set the job and this route"):TEXT("[ ENTER ]Set the job")):FString(TEXT("Only the host can set the job"));
            else if (!State->Contract) Action=TEXT("No job picked yet");
            else if (!Selected) Action=PC->bReady?TEXT("[ ENTER ]Cancel ready"):TEXT("[ ENTER ]Ready up");
            else if (!HostPlayer) Action=TEXT("Only the host can launch");
            else Action=AllReady?TEXT("[ ENTER ]Launch the heist"):TEXT("Everyone has to ready up first");
        }
        const bool Enabled=Action.StartsWith(TEXT("[ ENTER ]"));
        const bool Hot=Enabled && PC->HQHover==UI::Confirm;
        const float AX=GC+UI::ActionX,AY=GM+UI::ActionY;
        if (Enabled)
        {
            Art(EArt::Rip,AX+5,AY-9+7,UI::ActionW,66,FLinearColor(.004f,.006f,.007f,1));
            Art(EArt::Rip,AX,AY-9,UI::ActionW,66,Hot?White:Gold);
            const float EnterW=Keycap(AX+26,AY+6,TEXT("Enter"),21);
            Redline->Label(AX+EnterW+40,AY+4,Action.Mid(9),Deep,27,false,false,false,true);
        }
        else Redline->Label(AX+20,AY+4,Action,Muted,26,false,false,false,true);
        const bool CloseHot=PC->HQHover==UI::Close;
        Dim(GR-60,GH-50,560,250,.7f);
        Art(EArt::Logo,InfoX-2,GH-80,174,174*.2875f);
        Hint(GR-HintWidth(TEXT("Esc"),TEXT("Close"),22),GH-63,TEXT("Esc"),TEXT("Close"),22,CloseHot?Gold:White);
    }
    if (!PC->HQNote.IsEmpty())
    {
        const float NoteX=Station?GC+310:GC;
        Dim(NoteX,GH-92,Redline->TextWidth(PC->HQNote,25,true)*1.9f+80,170,.8f);
        Redline->Label(NoteX,GH-110,PC->HQNote,Gold,25,false,false,true,true);
    }
}
