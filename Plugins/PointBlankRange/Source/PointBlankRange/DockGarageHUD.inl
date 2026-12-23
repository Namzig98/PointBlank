// Garage layout in 1280 x 720 design units. The controller owns selection and
// transactions. No optimistic purchases or ready flags in this view.
{
    const float GW=W/LayoutScale,GH=H/LayoutScale;
    const float GL=52,GR=GW-52,GC=GW*.5f,GM=GH*.5f;
    const FLinearColor Paper(1,.875f,.68f),Amber(1,.46f,.055f),Coal(.009f,.013f,.016f),Rule(1,.89f,.7f,.26f);
    const auto GArt=[&](EArt Index){return GearIcons[uint8(Index)].Get();};
    const auto Dollars=[](int64 Amount){return TEXT("$")+FText::AsNumber(Amount).ToString();};
    const auto Stripe=[&](float X,float Y,float Width,float Height)
    {
        Redline->Image(nullptr,X,Y,Width-104,Height,Amber);
        Redline->Image(GArt(EArt::Tab),X+Width-104,Y,104,Height,Amber,0,{1,-1});
        Redline->Image(GArt(EArt::Swash),X+Width-164,Y+Height-5,144,13,FLinearColor::White,-3);
    };
    const TCHAR* Stations[]={TEXT("GARAGE"),TEXT("ARMORY"),TEXT("SUPPLIES"),TEXT("PLAN HEIST"),TEXT("DEPLOY"),TEXT("PERSONAL LOADOUT")};
    const int32 Station=FMath::Clamp<int32>(PC->HQPanel,0,HQ::LoadoutPanel);
    const bool HostPlayer=PC->HasAuthority();
    const int32 GarageCrewCount=State->PlayerArray.Num();
    const TCHAR* Mission=State->Contract?HQ::Job(State->Contract).Name:TEXT("NO CONTRACT");
    const bool AllReady=GarageCrewCount>0 && State->ReadyCount==GarageCrewCount;
    if (Station)
    {
        Redline->Image(nullptr,0,0,GW,GH,FLinearColor(.005f,.009f,.015f,.45f));
        Redline->Image(GArt(EArt::Plate),0,0,GC+490,GH);
    }
    Redline->Image(GArt(EArt::Corner),0,0,720,315);
    Redline->Image(GArt(EArt::Corner),GW-680,0,680,260,FLinearColor::White,0,{-1,1});
    Redline->Image(GArt(EArt::Corner),0,GH-425,920,425,FLinearColor::White,0,{1,-1});
    Redline->Image(GArt(EArt::Corner),GW-830,GH-330,830,330,FLinearColor::White,0,{-1,-1});
    for (int32 Slash=0;Slash<3;++Slash)
        Redline->Image(nullptr,GL+5+10*Slash,35,5,22,Amber,26);
    Redline->Label(GL+48,35,TEXT("SAFEHOUSE   /   GARAGE"),Paper,18,false,false,false,false,80);
    Redline->Label(GR,35,FString::Printf(TEXT("CREW   %02d / 04     ·     READY   %02d / %02d"),GarageCrewCount,int32(State->ReadyCount),GarageCrewCount),
        Paper,18,false,true,false,false,64);
    Redline->Label(GR,63,PC->bReady?TEXT("YOU   /   READY"):TEXT("YOU   /   PREPARING"),PC->bReady?Mint:Gold,16,false,true);
    Redline->Image(nullptr,GL,GH-73,GR-GL,1,Rule);
    Redline->Label(GL,GH-57,TEXT("PERSONAL CASH"),Paper,17,false,false,false,false,52);
    Redline->Label(GL+146,GH-61,Dollars(PC->Balance),Gold,22,false,false,false,true);
    const auto Quote=[&](int Index){return HQ::Price(Index,PC->Extractions);};
    constexpr int PickIndex=8;
    static_assert(HQ::ItemBit(PickIndex)==HQ::PickKit);
    const bool PickEquipped=(PC->Kit&HQ::PickKit)!=0;
    const bool PickStored=(PC->Stock&HQ::PickKit)!=0 && !PickEquipped;
    // Keep the same personal progression strip visible at every station.
    const int NextGoal=HQ::NextTier(PC->Extractions);
    const int Rate=HQ::Discount(PC->Extractions);
    const FString TargetText=NextGoal?
        FString::Printf(TEXT("%d / %d extracts    /    Next    %d%% off"),PC->Extractions,NextGoal,HQ::Discount(NextGoal)):
        FString::Printf(TEXT("%d extracts    /    Maximum discount"),PC->Extractions);
    Redline->Image(nullptr,GC-199,22,398,70,Ink);
    Redline->Label(GC,28,Rate?FString::Printf(TEXT("SUPPLIER    /    %d%% OFF RIFLES + ARMOR"),Rate):
        FString(TEXT("SUPPLIER    /    RIFLES + ARMOR")),Paper,17,false,false,true,true);
    Redline->Label(GC,52,TargetText,Gold,16,false,false,true);
    for (int I=0;I<5;++I)
        Redline->Image(nullptr,GC-175+71*I,79,66,4,I<PC->Extractions?Amber:Rule);
    if (!Station)
    {
        const int32 Nearby=FMath::Clamp<int32>(PC->HQStation(),0,4);
        Redline->Image(GArt(EArt::GarageMark),GL,71,252,70);
        if (PC->SettledRuns)
        {
            // Suggest an affordable unowned upgrade without spending or selecting it.
            int Upgrade=0;
            for (int I=1;I<HQ::ItemCount;++I)
                if (!(PC->Stock&HQ::ItemBit(I)) && Quote(I)<=PC->Balance &&
                    Quote(I)>Quote(Upgrade)) Upgrade=I;
            const float CardHeight=Upgrade?96.f:68.f;
            Redline->Image(nullptr,GL,149,358,CardHeight,Ink);
            Redline->Image(nullptr,GL,149,3,CardHeight,Amber);
            Redline->Label(GL+14,157,TEXT("NIGHT SHIFT    /    BEST CUT    ")+Dollars(PC->BestRaidCut),Gold,17);
            const FString NetText=PC->LastRaidNet<0?TEXT("-")+Dollars(-PC->LastRaidNet):Dollars(PC->LastRaidNet);
            Redline->Label(GL+14,183,TEXT("Last net after kit    ")+NetText,PC->LastRaidNet<0?Red:Mint,18);
            if (Upgrade)
                Redline->Label(GL+14,211,FString(Upgrade<3?TEXT("Armory    /    "):TEXT("Supplies    /    "))+
                    HQ::Items[Upgrade].Name+TEXT("    ")+Dollars(Quote(Upgrade)),Paper,17);
        }
        // Explain the next decision in the existing two-line station strip.
        const bool FirstVisit=!PC->bTrained && !PC->SettledRuns && !State->Contract;
        const bool Training=State->Contract==5;
        Redline->Label(GL,GH-185,FirstVisit?TEXT("FIRST JOB   /   WASD TO MOVE"):TEXT("[ L ]   STASH  /  LOADOUT"),Gold,16,false,false,false,false,80);
        if (FirstVisit)
        {
            Redline->Label(GL,GH-154,TEXT("[ E ]   Use the planning table on the right"),Paper,19);
            Redline->Label(GL,GH-125,HostPlayer?TEXT("Try Tutorial or go straight to Night Shift."):
                TEXT("The host picks the job. Ready at the van."),Paper,19);
        }
        else if (Training)
        {
            Redline->Label(GL,GH-154,TEXT("Training includes a loaner carbine."),Paper,19);
            Redline->Label(GL,GH-125,PickEquipped?TEXT("Using your own pick spends it."):
                TEXT("No purchase needed. Use the free drill."),Paper,19);
        }
        else
        {
            Redline->Label(GL,GH-154,PickEquipped?FString(TEXT("Slim pick equipped   /   One safe")):
                PickStored?FString(TEXT("[ L ]   Equip your stored slim pick")):
                TEXT("02   Supplies   /   Slim pick   ")+Dollars(Quote(PickIndex)),Paper,19);
            Redline->Label(GL,GH-125,PickEquipped?TEXT("Cut sensors first for a quiet opening."):
                TEXT("Or keep your cash. The free drill is loud."),Paper,19);
        }
        Redline->Label(GR,GH-153,TEXT("CREW CONTRACT"),Gold,18,false,true,false,false,70);
        Redline->Label(GR,GH-127,Mission,Paper,33,false,true,false,true);
        const TCHAR* NextStep=!State->Contract?(HostPlayer?TEXT("03   Planning   /   Choose a contract"):TEXT("Waiting for the host to choose a contract")):
            !PC->bReady?TEXT("04   Deploy   /   [ E ]   Ready at the van"):
            !AllReady?TEXT("Waiting for the crew to ready up"):
            HostPlayer?TEXT("04   Deploy   /   Launch from the van"):TEXT("Waiting for the host to launch");
        Redline->Label(GR,GH-57,NextStep,Paper,18,false,true);
        if (Nearby)
        {
            Stripe(GC-136,GM+90,272,49);
            Redline->Label(GC-108,GM+101,FString::Printf(TEXT("[ E ]    %s"),Stations[Nearby]),Coal,22,false,false,false,true);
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
        const float GX=GC+UI::ListX+14,GY=GM+UI::ListY,InfoX=GC+72;
        Redline->Image(GArt(EArt::GarageMark),GX,GM-247,324,90);
        Redline->Label(GX,GM-147,Stations[Station],Paper,20,false,false,false,true,78);
        for (int32 Row=0;Row<Rows;++Row)
        {
            const bool Active=Row==Selected;
            const int32 I=First+Row;
            const float RY=GY+Row*UI::RowPitch(Station);
            FString Title,Status;
            if (Vendor)
            {
                Title=FString(HQ::Items[I].Name).ToUpper();
                if (!I || (PC->Kit & (HQ::ItemBit(I)))) Status=TEXT("EQUIPPED");
                else if (PC->Stock & (HQ::ItemBit(I))) Status=TEXT("STASHED");
                else Status=Locker?TEXT("NOT OWNED"):Dollars(Quote(I));
            }
            else if (Planning)
            {
                Title=HQ::Job(HQ::JobId(Row)).Name;
                if (State->Contract==HQ::JobId(Row)) Status=TEXT("SELECTED");
            }
            else
            {
                Title=Row?TEXT("LAUNCH HEIST"):PC->bReady?TEXT("CANCEL READY"):TEXT("READY UP");
                if (Row && !HostPlayer) Status=TEXT("HOST ONLY");
                else if (Row && !AllReady) Status=TEXT("WAITING");
            }
            if (Active) Stripe(GX-14,RY,UI::RowW,UI::RowH(Station));
            else if (PC->HQHover==Row)
                Redline->Image(nullptr,GX-14,RY,UI::RowW,UI::RowH(Station),Amber.CopyWithNewOpacity(.24f));
            Redline->Label(GX+4,RY+(Locker?5:Station==2?6:10),Title,Active?Coal:Paper,Locker?19:22,false,false,false,true);
            Redline->Label(GX+422,RY+(Locker?7:Station==2?9:13),Status,Active?Coal:Gold,17,false,true);
        }
        Redline->Image(GArt(EArt::Plate),InfoX-30,GM-172,832,311);
        Redline->Image(nullptr,InfoX-30,GM-172,3,311,Amber);
        Redline->Label(InfoX,GM-146,Locker?TEXT("PISTOL + DRILL   /   ALWAYS AVAILABLE"):Vendor?TEXT("LOADOUT   /   PERSONAL"):TEXT("DISPATCH   /   CREW CONTRACT"),Gold,17,false,false,false,false,70);
        FString Action;
        if (Vendor)
        {
            const int32 I=First+Selected;
            const bool Owned=!!(PC->Stock & (HQ::ItemBit(I)));
            const bool Equipped=!!(PC->Kit & (HQ::ItemBit(I)));
            Redline->Label(InfoX,GM-110,FString(HQ::Items[I].Name).ToUpper(),Paper,30,false,false,false,true);
            Redline->Label(InfoX,GM-60,HQ::Items[I].Detail,White,18);
            if (Locker)
            {
                Redline->Label(InfoX,GM-24,TEXT("Equipped value   /   ")+Dollars(HQ::Value(PC->Kit)),Gold,19);
                for (int P=0;P<HQ::PresetCount;++P)
                {
                    const int Mask=PC->Presets[P];
                    FString Summary=FString::Printf(TEXT("[ %d ]   "),P+1);
                    if (!Mask) Summary+=TEXT("Empty");
                    else
                    {
                        Summary+=(Mask&4)?TEXT("7.62"):(Mask&2)?TEXT("5.56"):TEXT("Pistol");
                        Summary+=TEXT("   /   ")+Dollars(HQ::Value(Mask));
                        if (Mask&~PC->Stock) Summary+=TEXT("   /   Restock ")+Dollars(HQ::RestockCost(Mask&~PC->Stock,PC->Extractions));
                        else if (Mask==PC->Kit) Summary+=TEXT("   /   Active");
                    }
                    Redline->Label(InfoX,GM+12+P*32,Summary,Paper,18);
                }
                Redline->Label(InfoX,GM+88,TEXT("CTRL + 1 / 2   Save      1 / 2   Equip"),Paper,17);
                Redline->Label(InfoX,GM+114,TEXT("BACKSPACE   Stash all optional gear"),Muted,16);
            }
            else if (Station==1)
            {
                const EArt Guns[]={EArt::Pistol,EArt::Carbine,EArt::Rifle};
                Redline->Image(GArt(Guns[I]),InfoX,GM-16,I?344:130,I==2?86:I?92:104);
            }
            else
            {
                if (I==4 || I==7)
                    Redline->Image(GArt(I==4?EArt::Armor:EArt::Daypack),InfoX,GM-12,I==4?90:81,90);
                if (I==PickIndex)
                {
                    Redline->Label(InfoX,GM-14,TEXT("Cut security first. A live safe trips the alarm."),Paper,18);
                    Redline->Label(InfoX,GM+20,TEXT("Press E to start. Press E again in the center."),Paper,18);
                    Redline->Label(InfoX,GM+96,TEXT("FREE ALTERNATIVE   /   F   Drill loud for 22s"),Gold,16);
                }
                else if (I!=4 || !Rate) Redline->Label(InfoX,GM+96,TEXT("LIMIT   /   ONE PER OPERATOR"),Gold,16);
            }
            const int Saved=HQ::Items[I].Price-Quote(I);
            if (!Locker && Saved>0)
                Redline->Label(InfoX,GM+96,TEXT("List  ")+Dollars(HQ::Items[I].Price)+TEXT("    /    Supplier saves  ")+Dollars(Saved),Mint,17);
            if (!I) Action=TEXT("Standard issue   /   Always equipped");
            else if (Equipped) Action=TEXT("[ ENTER ]   UNEQUIP");
            else if (Owned) Action=TEXT("[ ENTER ]   EQUIP");
            else if (Locker) Action=(I<3?TEXT("Armory   /   "):TEXT("Supplies   /   "))+Dollars(Quote(I));
            else if (PC->Balance<Quote(I)) Action=TEXT("Need ")+Dollars(Quote(I)-PC->Balance)+TEXT(" more");
            else Action=TEXT("[ ENTER ]   BUY + EQUIP    /    ")+Dollars(Quote(I));
        }
        else
        {
            const int Job=Planning?HQ::JobId(Selected):State->Contract;
            const auto* Brief=Job?&HQ::Job(Job):nullptr;
            if (Planning && Job==6)
#include "DockPlanning.inl"
            else if (Job==5)
            {
                Redline->Label(InfoX,GM-108,TEXT("TUTORIAL   /   5 MIN"),Paper,32,false,false,false,true);
                Redline->Label(InfoX,GM-56,PC->bTrained?FString(TEXT("PRACTICE   /   AWARD CLAIMED")):
                    TEXT("FIRST CLEAR ABOARD   /   ")+Dollars(ADock04State::TrainingAward),Gold,21);
                Redline->Label(InfoX,GM+5,TEXT("Clear two guards. Pack marked bills."),Paper,19);
                Redline->Label(InfoX,GM+44,TEXT("Load the van and stay aboard to extract."),Paper,19);
                Redline->Label(InfoX,GM+86,PickEquipped?TEXT("Loaner carbine. Using your own pick spends it."):
                    TEXT("Loaner carbine and free drill. No purchase needed."),Paper,17);
            }
            else
            {
            Redline->Label(InfoX,GM-108,Job==6?TEXT("NIGHT SHIFT"):TEXT("DISPATCH"),Paper,32,false,false,false,true);
            Redline->Label(InfoX,GM-56,Job==6?TEXT("PAYROLL   /   10 MIN"):Brief?Brief->Name:Mission,Gold,21);
            Redline->Label(InfoX,GM+5,Brief?Brief->Brief:TEXT("Choose a job at the planning table."),Paper,19);
            Redline->Label(InfoX,GM+44,Brief?Brief->Access:TEXT("No active job"),Paper,19);
            if (Job==6 && !Planning)
                Redline->Label(InfoX,GM+86,TEXT("Gear at risk   /   ")+Dollars(HQ::Value(PC->Kit)),Gold,18);
            else Redline->Label(InfoX,GM+86,TEXT("Start at dispatch. Equipped gear is at risk."),Muted,17);
            }
            if (Job==6 && State->Contract==6)
                Redline->Label(InfoX,GM+125,FString(TEXT("Crew plan   /   "))+(State->BriefRoute==2?TEXT("Reefer"):State->BriefRoute==1?TEXT("Loading"):TEXT("Staff")),Gold,16);
            if (Planning) Action=HostPlayer?TEXT("[ ENTER ]   SELECT CONTRACT"):TEXT("Only the host can choose a contract");
            else if (!State->Contract) Action=TEXT("Choose a contract at the planning table first");
            else if (!Selected) Action=PC->bReady?TEXT("[ ENTER ]   CANCEL READY"):TEXT("[ ENTER ]   READY UP");
            else if (!HostPlayer) Action=TEXT("Only the host can launch");
            else Action=AllReady?TEXT("[ ENTER ]   LAUNCH HEIST"):TEXT("Waiting for everyone to ready up");
        }
        const bool Enabled=Action.StartsWith(TEXT("[ ENTER ]"));
        const bool Hot=Enabled && PC->HQHover==UI::Confirm;
        if (Enabled)
        {
            Redline->Image(nullptr,GC+UI::ActionX,GM+UI::ActionY,UI::ActionW,UI::ActionH,Hot?Amber:Coal);
            Redline->Image(nullptr,GC+UI::ActionX,GM+UI::ActionY,3,UI::ActionH,Amber);
        }
        Redline->Label(InfoX,GM+165,Action,Hot?Coal:Enabled?Gold:Muted,21,false,false,false,true);
        const bool CloseHot=PC->HQHover==UI::Close;
        Redline->Label(GR-174,GH-57,TEXT("CLICK  /  WHEEL   TO SELECT"),Paper,17,false,true);
        Redline->Image(nullptr,GR-UI::CloseW,GH-66,UI::CloseW,UI::CloseH,CloseHot?Amber:Coal);
        Redline->Label(GR-UI::CloseW*.5f,GH-57,TEXT("CLOSE   [ ESC ]"),CloseHot?Coal:Paper,17,false,false,true);
        if (!Vendor && PC->HQNote.IsEmpty())
        {
            const TCHAR* Guide=Planning?(HostPlayer?(State->Contract?TEXT("A new plan resets ready votes.   [ E ]   Close and go to the van."):
                TEXT("Confirm a job, then ready up at the van.")):TEXT("Review the plan here. The host chooses the job.")):
                !State->Contract?TEXT("Go to 03   /   Planning first."):
                !PC->bReady?TEXT("Each player must confirm Ready Up."):
                !AllReady?TEXT("Wait for every player to ready up."):
                !HostPlayer?TEXT("All ready. Waiting for the host."):
                Selected?TEXT("All ready. Confirm to leave."):TEXT("All ready.   [ DOWN ]   Select Launch Heist.");
            Redline->Label(GC,GH-113,Guide,Paper,18,false,false,true);
        }
        if (Vendor && !Locker && PC->HQNote.IsEmpty())
            Redline->Label(GC,GH-113,TEXT("SHIFT + ENTER   /   Buy unowned gear directly into your stash"),Paper,18,false,false,true);
#include "DockGearSlots.inl"
        if (Vendor && !Locker)
            for (int P=0;P<HQ::PresetCount;++P)
                if (PC->Presets[P])
                    Redline->Label(InfoX,GM-210+P*27,FString::Printf(TEXT("SHIFT + %d   /   Restock + equip    "),P+1)+Dollars(HQ::RestockCost(PC->Presets[P]&~PC->Stock,PC->Extractions)),Paper,16);
    }
    if (!PC->HQNote.IsEmpty())
    {
        Redline->Image(nullptr,GC-290,GH-121,580,40,Coal);
        Redline->Label(GC,GH-112,PC->HQNote,Gold,18,false,false,true);
    }
}
