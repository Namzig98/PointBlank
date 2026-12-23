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
    if (State->bLeaving)
    {
        Goal=Aboard?TEXT("Stay in the van"):TEXT("Get in the van");
        Next=Aboard?TEXT("Anyone still outside gets left behind."):TEXT("It goes with or without you.");
    }
    else if (Loaded)
    {
        Goal=Night?TEXT("Leave or go back in"):TEXT("Leave in the van");
        Next=Aboard?TEXT("Call it, or risk another trip for more."):TEXT("Call the departure from the back of the van.");
    }
    else if (Carrying==Op)
    {
        Goal=FString(TEXT("Get the "))+Prize+TEXT(" out");
        Next=TEXT("Load it at the back of the van. G drops it.");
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
        Goal=Night?TEXT("Crack the payroll safe"):TEXT("Open the safe");
        Next=State->bSecurityOff?(HasPick?TEXT("Sensors are off. Pick it and stay quiet."):TEXT("Sensors are off, but the drill is still loud.")):
            Loud?TEXT("They know you are here. Drill it and hold the room."):
            HasPick?TEXT("Cut the security panel, then pick the safe."):TEXT("Cut the security panel first. The drill is loud.");
    }
    Goal=Goal.ToUpper();

    struct FLead { FString Name,Note; FLinearColor Tint; };
    TArray<FLead,TInlineAllocator<4>> Leads;
    // Keep extras off the screen during a firefight. They come back once the payroll is safe.
    if (Night && (!Loud || Loaded) && !State->bLeaving)
    {
        const auto Follow=[&](auto Matches,const FString& Name,const FString& Where)
        {
            const auto* Item=State->Finds.FindByPredicate(Matches);
            if (!Item) return;
            if (Item->Stowed) Leads.Add({Name,TEXT("in the van"),Mint});
            else if (Item->Holder) Leads.Add({Name,Item->Holder==Op?FString(TEXT("in your bag")):NameOf(Item->Holder.Get())+TEXT(" has it"),Gold});
            else if (!Where.IsEmpty()) Leads.Add({Name,Where,White});
        };
        // Dispatch intel stays readable after you walk away from the board.
        if (State->Progress&Freight::Clearance)
        {
            Follow([](const FDockFind& F){return Freight::IsSpecial(F.Type);},TEXT("Priority freight, $3,600"),Sentence(Freight::Room(Freight::SpecialBox(*State))));
            Follow([](const FDockFind& F){return F.Type==TraceParcel::Type;},TEXT("Traced parcel, $3,000"),
                Sentence(TraceParcel::Room(*State))+(TraceParcel::Armed(*State)?TEXT(", trips the alarm"):TEXT("")));
        }
        if (State->OrderTypes.Num()==2)
            for (uint8 Type:State->OrderTypes)
                if (Type && Type<=UE_ARRAY_COUNT(Catalog))
                {
                    // Several boxes can hold the same goods. Prefer the one that is furthest along.
                    bool InVan=false; const ACoopOperator* Holder=nullptr;
                    for (const auto& F:State->Finds)
                        if (F.Type==Type) { InVan|=F.Stowed; if (F.Holder) Holder=F.Holder.Get(); }
                    Leads.Add({FString(TEXT("Side order: "))+FString(Catalog[Type-1].Name).ToLower(),
                        InVan?FString(TEXT("in the van")):Holder==Op?FString(TEXT("in your bag")):Holder?NameOf(Holder)+TEXT(" has it"):FString(TEXT("not found yet")),
                        InVan?Mint:Holder?Gold:White});
                }
    }
    float PW=FMath::Max(Redline->HeadlineWidth(Goal,44),Redline->TextWidth(Next,22));
    for (const auto& Lead:Leads) PW=FMath::Max(PW,Redline->TextWidth(Lead.Name,20)+Redline->TextWidth(Lead.Note,20,true)+34);
    PW+=36;
    const float PH=90+(Leads.Num()?14+Leads.Num()*27:0);
    Block(Near,Top,PW,PH,Plate);
    Block(Near,Top,6,PH,Gold);
    Redline->Headline(Near+20,Top+3,Goal,White,44);
    Redline->Label(Near+20,Top+52,Next,White,22);
    float Y=Top+96;
    if (Leads.Num()) Block(Near+20,Y-6,PW-36,1,Muted.CopyWithNewOpacity(.35f));
    for (const auto& Lead:Leads)
    {
        Redline->Label(Near+20,Y,Lead.Name,Muted,20);
        Redline->Label(Near+PW-16,Y,Lead.Note,Lead.Tint,20,false,true,false,true);
        Y+=27;
    }
}
