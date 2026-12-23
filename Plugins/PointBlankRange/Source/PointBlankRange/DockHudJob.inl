// Top left. The job right now, how to do it, and the optional money the crew already knows about.
{
    const auto* Bills=State->IsTraining()?State->Finds.FindByPredicate([](const FDockFind& F){return F.Type==Killhouse::Bills;}):nullptr;
    const bool Open=Night?BoxUnlocked(*State,NightShift::SafeBox):BoxUnlocked(*State,0);
    const bool Drilling=Safes::Running(*State,Night?NightShift::SafeBox:0);
    const bool HasPick=(PC->Kit&HQ::PickKit)!=0;
    const bool Loud=State->SecurityLevel>=2;
    const ACoopOperator* Carrying=Night?State->Carrier.Get():Bills?Bills->Holder.Get():nullptr;
    const bool Dropped=Night?!State->DropPoint.IsZero():Bills && !Bills->Drop.IsZero();
    const TCHAR* Prize=Night?TEXT("payroll"):TEXT("marked bills");
    FString Goal,Next;
    if (Op->Life==2)
    {
        Goal=State->bLeaving?TEXT("Crew departing"):TEXT("Watching the crew");
        Next=Night?TEXT("You get half a share if the crew gets the payroll out."):
            TEXT("Only operators aboard earn a training award.");
    }
    else if (State->bLeaving)
    {
        Goal=Aboard?TEXT("Stay in the van"):TEXT("Get in the van");
        Next=Aboard?TEXT("Anyone still outside gets left behind."):TEXT("It goes with or without you.");
    }
    else if (Loaded)
    {
        Goal=Night?TEXT("Leave or go back in"):TEXT("Leave in the van");
        if (!Aboard) Next=TEXT("Call the departure from the back of the van.");
        else if (Night) Next=TEXT("Call it, or risk another trip for more.");
        else Next=PC->bTrained?FString(TEXT("Practice only. Award already claimed.")):
            Money(ADock04State::TrainingAward)+TEXT(" for your first successful boarding.");
    }
    else if (Carrying==Op)
    {
        Goal=FString(TEXT("Get the "))+Prize+TEXT(" out");
        Next=Night?TEXT("Load it at the back of the van. Press G to drop it."):TEXT("Load the bills at the back of the van.");
    }
    else if (Carrying)
    {
        Goal=FString(TEXT("Cover "))+NameOf(Carrying);
        Next=FString(TEXT("They are carrying the "))+Prize+TEXT(".");
    }
    else if (Dropped)
    {
        Goal=FString(TEXT("Recover the "))+Prize;
        Next=TEXT("It was dropped. Anyone can pick it up.");
    }
    else if (State->IsTraining() && State->TrainingDoor<Killhouse::DoorCount)
    {
        const bool Wait=State->LessonUntil>Now || !State->TrainingDoor;
        Goal=Wait?TEXT("Stand by"):TEXT("Clear the room");
        Next=Wait?TEXT("The door opens when the timer runs out."):TEXT("Use the cover. R reloads.");
    }
    else if (Open)
    {
        Goal=FString(TEXT("Pack the "))+Prize;
        Next=Night?TEXT("It takes a 3 x 2 space in your bag."):TEXT("Search the safe, then move them to your bag.");
    }
    else if (Drilling)
    {
        Goal=TEXT("Defend the drill");
        Next=TEXT("Guards can hear it. The safe opens when it stops.");
    }
    else
    {
        Goal=Night?TEXT("Crack the safe"):TEXT("Open the safe");
        Next=State->bSecurityOff?(HasPick?TEXT("Sensors are off. Pick it and stay quiet."):TEXT("Sensors are off, but the drill is still loud.")):
            Loud?TEXT("They know you are here. Drill it and hold the room."):
            HasPick?TEXT("Cut the security panel, then pick it."):TEXT("Cut the security panel first. The drill is loud.");
    }
    // The slash in front of the job is the state of the building: quiet, wary, or loud.
    const FLinearColor Mood=Loud?Red:State->SecurityLevel==1?Gold:Mint;
    const float TX=Near+44;
    Dim(Near+180,Top+50,1300,640,Dusk);
    Art(EArt::Slash,Near-2+3,Top-14+5,45,84,Coal);
    Art(EArt::Slash,Near-2,Top-14,45,84,Mood);
    Redline->Headline(TX,Top,Goal.ToUpper(),White,40);
    Redline->Label(TX,Top+53,Next,White,24);

    float Y=Top+100;
    const auto Lead=[&](const FString& Name,const FString& Note,FLinearColor Tint)
    {
        Redline->Label(TX,Y,Name,White,22);
        Redline->Label(TX+Redline->TextWidth(Name,22)+12,Y,Note,Tint,22,false,false,false,true);
        Y+=30;
    };
    // Keep extras off the screen during a firefight. They come back once the payroll is safe.
    if (Night && (!Loud || Loaded) && !State->bLeaving)
    {
        const auto Follow=[&](auto Matches,const FString& Name,const FString& Where,FLinearColor Tint)
        {
            const auto* Item=State->Finds.FindByPredicate(Matches);
            if (!Item) return;
            if (Item->Stowed) Lead(Name,TEXT("in the van"),Mint);
            else if (Item->Holder) Lead(Name,Item->Holder==Op?FString(TEXT("in your bag")):NameOf(Item->Holder.Get())+TEXT(" has it"),Gold);
            else if (!Where.IsEmpty()) Lead(Name,Where,Tint);
        };
        // Dispatch intel stays readable after you walk away from the board.
        if (State->Progress&Freight::Clearance)
        {
            const bool Armed=TraceParcel::Armed(*State);
            Follow([](const FDockFind& F){return Freight::IsSpecial(F.Type);},TEXT("$3,600 freight in"),Sentence(Freight::Room(Freight::SpecialBox(*State))),Gold);
            Follow([](const FDockFind& F){return F.Type==TraceParcel::Type;},TEXT("$3,000 parcel in"),
                Sentence(TraceParcel::Room(*State))+(Armed?TEXT(", trips the alarm"):TEXT("")),Armed?Red:Gold);
        }
        if (State->OrderTypes.Num()==2)
            for (uint8 Type:State->OrderTypes)
                if (Type && Type<=UE_ARRAY_COUNT(Catalog))
                {
                    // Several boxes can hold the same goods. Report the one that is furthest along.
                    bool InVan=false; const ACoopOperator* Holder=nullptr;
                    for (const auto& F:State->Finds)
                        if (F.Type==Type) { InVan|=F.Stowed; if (F.Holder) Holder=F.Holder.Get(); }
                    Lead(FString(TEXT("Side order: "))+FString(Catalog[Type-1].Name).ToLower(),
                        InVan?FString(TEXT("in the van")):Holder==Op?FString(TEXT("in your bag")):Holder?NameOf(Holder)+TEXT(" has it"):FString(),InVan?Mint:Gold);
                }
    }
}
