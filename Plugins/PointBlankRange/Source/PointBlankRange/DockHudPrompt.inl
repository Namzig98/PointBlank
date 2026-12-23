// Center low. One thing you can do here, with what it costs you.
{
    const float Mid=Wide*.5f,Y=High*.655f;
    struct FChoice { FString Key,Does,Cost; FLinearColor Tint; };
    TArray<FChoice,TInlineAllocator<2>> Ask;
    const auto Offer=[&](const TCHAR* Key,const FString& Does,const FString& Cost,FLinearColor Tint)
    { Ask.Add({Key,Does,Cost,Tint}); };
    bool Dial=false;
    if (!Op->Life && View==Op)
    {
        for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
            if (It->Life==1 && *It!=Op && (It->GetActorLocation()-Op->GetActorLocation()).Size()<=220 && PC->LineOfSightTo(*It))
            {
                Offer(TEXT("E"),FString(TEXT("Revive "))+NameOf(*It),
                    FString::Printf(TEXT("%d s left"),FMath::Max(0,FMath::CeilToInt32(It->RescueEnd-Now))),Red);
                break;
            }
        const int Safe=Safes::Nearby(*State,*Op);
        if (Ask.Num()) {}
        else if (State->bLeaving) {}
        else if (Safes::AtIntercom(*State,*Op))
            Offer(TEXT("E"),TEXT("Fake a delivery"),FString::Printf(TEXT("Pulls staff to Receiving for %s. Works once."),*MinSec(DockDev::For(*State).Delivery)),White);
        else if (Safes::AtPanel(*State,*Op))
            Offer(TEXT("E"),Night?TEXT("Cut the sensors and shutters"):TEXT("Cut cameras and alarm"),
                !Night?FString(TEXT("Stops lockdown and backup.")):State->SecurityLevel<2?FString(TEXT("Also disarms the dye pack and the traced parcel.")):
                State->DyeAt>Now?FString(TEXT("Saves the manager's cut too. Guards stay on alert.")):FString(TEXT("Opens the shutters. Guards stay on alert.")),White);
        else if (Freight::AtBoard(*State,*Op))
        {
            if (!(State->Progress&Freight::Clearance) && Freight::SpecialBox(*State)!=INDEX_NONE)
                Offer(TEXT("E"),TEXT("Read the dispatch board"),TEXT("Shows where the best freight is and takes a crew pass."),White);
        }
        else if (Safe>=0 && Safes::Running(*State,Safe)) {}
        else if (Safe>=0)
        {
            const bool Pick=(PC->Kit&HQ::PickKit)!=0;
            Dial=PC->DialBox==Safe;
            const bool Wired=Night && !State->bSecurityOff && State->SecurityLevel<2;
            if (Dial) Offer(TEXT("E"),TEXT("Stop it on the green"),TEXT("A miss keeps the pick but makes guards suspicious."),White);
            else
            {
                if (Pick) Offer(TEXT("E"),TEXT("Pick the safe"),Wired?FString(TEXT("Quiet, but the door is still wired to the alarm.")):FString(TEXT("Quiet. Uses your pick.")),Wired?Red:White);
                Offer(TEXT("F"),TEXT("Drill the safe"),FString::Printf(TEXT("Loud. Hold the room for %g s."),DockDev::For(*State).Drill),White);
            }
        }
        else
        {
            for (const auto& Task : Tasks(*State,*Op))
            {
                if (!InReach(*Op,Task)) continue;
                if (Task.Kind==EJob::Cash) Offer(TEXT("E"),TEXT("Pack the payroll"),TEXT("Takes a 3 x 2 space."),White);
                else Offer(TEXT("E"),TEXT("Load the payroll"),FString(),White);
                break;
            }
            if (!Ask.Num() && Aboard && PocketCount(*State,*Op))
                Offer(TEXT("E"),TEXT("Load what you are carrying"),Money(StashValue(*State,*Op))+TEXT(" into the van"),White);
            if (!Ask.Num())
            {
                const auto Nearby=NearbyFinds(*State,*Op);
                const int Priority=Freight::SpecialBox(*State);
                if (Nearby.IsEmpty() && Freight::Sealed(*State,Priority) && InReach(*Op,{EJob::Cash,BoxLocation(*State,Priority),{}}))
                    Offer(TEXT(""),TEXT("Sealed"),TEXT("Get the pass from the dispatch board, or cut security."),Gold);
                else if (Nearby.IsEmpty() && ReachableBox(*State,*Op)!=INDEX_NONE)
                    Offer(TEXT("E"),TEXT("Open the empty box"),FString(),White);
                else if (Nearby.Num())
                {
                    const int I=uint8(Nearby[0])-FirstFind;
                    if (!State->Finds[I].Drop.IsZero()) Offer(TEXT("E"),TEXT("Search the dropped goods"),FString(),White);
                    else Offer(TEXT("E"),Night && State->Finds[I].BoxId<NightShift::SafeBox?
                        FString(TEXT("Search the "))+FString(Freight::Sources[State->Finds[I].BoxId].Container).ToLower():FString(TEXT("Search the safe")),FString(),White);
                }
            }
        }
        if (Loaded && Aboard && !State->bLeaving)
            Offer(TEXT("V"),TEXT("Call the departure"),FString::Printf(TEXT("The van goes in %d s. Get everyone in."),FMath::Min(State->IsTraining()?5:15,Seconds)),White);
    }
    float PW=0;
    for (const auto& One:Ask)
        PW=FMath::Max(PW,FMath::Max(Redline->TextWidth(One.Does,27,true),Redline->TextWidth(One.Cost,20))+(One.Key.IsEmpty()?0:52));
    float RowY=Y;
    for (const auto& One:Ask)
    {
        const float RowH=One.Cost.IsEmpty()?50:76,X=Mid-PW*.5f-18;
        Block(X,RowY,PW+36,RowH,Plate);
        float TextX=X+18;
        if (!One.Key.IsEmpty()) { Keycap(TextX,RowY+7,One.Key,25); TextX+=52; }
        Redline->Label(TextX,RowY+5,One.Does,One.Key.IsEmpty()?Gold:White,27,false,false,false,true);
        if (!One.Cost.IsEmpty()) Redline->Label(TextX,RowY+42,One.Cost,One.Tint,20);
        RowY+=RowH+6;
    }
    if (Dial)
    {
        const float Half=Safes::Window*400;
        Block(Mid-200,Y-34,400,18,Well);
        Block(Mid-Half,Y-34,Half*2,18,Mint);
        Block(Mid-203+400*Safes::Phase(Now,PC->DialStart),Y-42,6,34,White);
    }

    // Spoken lines sit under the prompt, clear of the sights.
    const auto Subtitle=[&](const FString& Who,const FString& Line,float LineY,float Alpha)
    {
        const float NameW=Who.IsEmpty()?0:Redline->TextWidth(Who,22,true)+12;
        const float Full=NameW+Redline->TextWidth(Line,22),X=Mid-Full*.5f;
        Block(X-14,LineY,Full+28,34,Plate.CopyWithNewOpacity(Plate.A*Alpha));
        if (!Who.IsEmpty()) Redline->Label(X,LineY+2,Who,Gold.CopyWithNewOpacity(Alpha),22,false,false,false,true);
        Redline->Label(X+NameW,LineY+2,Line,White.CopyWithNewOpacity(Alpha),22);
    };
    if (Night && State->DriverUntil>Now)
        Subtitle(TEXT("Driver"),State->DriverLine,High*.885f,FMath::Clamp(float(State->DriverUntil-Now)*3.f,0.f,1.f));
    if (View==Op && PC->GuardLineUntil>GetWorld()->GetTimeSeconds())
        Subtitle(TEXT("Guard"),PC->GuardLine,High*.845f,1);
}
