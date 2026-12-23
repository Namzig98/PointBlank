// Center low. One thing you can do here, with what it costs you.
{
    const float Mid=Wide*.5f,Y=High*.655f;
    struct FChoice { FString Key,Does,Cost; FLinearColor Tint; };
    TArray<FChoice,TInlineAllocator<2>> Ask;
    const auto Offer=[&](const TCHAR* Key,const FString& Does,const FString& Cost,FLinearColor Tint)
    { Ask.Add({Key,Does,Cost,Tint}); };
    bool Dial=false;
    if (!Op->Life && View==Op && Seconds>0)
    {
        if (const auto* Patient=PC->FindReviveTarget())
            Offer(TEXT("E"),FString(TEXT("Revive "))+NameOf(Patient),
                FString::Printf(TEXT("%d s left"),FMath::Max(0,FMath::CeilToInt32(Patient->RescueEnd-Now))),Red);
        const int Safe=Safes::Nearby(*State,*Op);
        const bool HasGoods=Aboard && PocketCount(*State,*Op)>0;
        if (Ask.Num() || State->bLeaving) {}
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
        else if (Safe>=0 && Safes::Running(*State,Safe))
        {
            if (State->Driller==Op) Offer(TEXT("F"),TEXT("Bracing the drill"),TEXT("Let go to cover the door. The drill keeps running."),Mint);
            else if (State->Driller) Offer(TEXT(""),TEXT("Teammate bracing"),TEXT("Cover the door."),Gold);
            else if (Safes::FacingDrill(*State,*PC,*Op))
                Offer(TEXT("F"),TEXT("Hold to brace the drill"),TEXT("Finish faster. Let go to cover the door."),Mint);
            else if (Op->IsAiming()) Offer(TEXT(""),TEXT("Lower your sights to brace"),FString(),White);
            else if (Safes::CanDrill(*State,*PC,*Op))
                Offer(TEXT(""),TEXT("Move close and face the drill to brace"),FString(),White);
        }
        else if (Safe>=0)
        {
            const bool Pick=(PC->Kit&HQ::PickKit)!=0;
            Dial=PC->DialBox==Safe;
            const bool Wired=Night && !State->bSecurityOff && State->SecurityLevel<2;
            if (Dial) Offer(TEXT("E"),TEXT("Stop it on the green"),TEXT("A miss draws attention. F switches to the loud drill."),White);
            else
            {
                if (Pick) Offer(TEXT("E"),TEXT("Pick the safe"),Wired?FString(TEXT("Quiet, but the door is still wired to the alarm.")):FString(TEXT("Quiet. Uses your pick.")),Wired?Red:White);
                Offer(TEXT("F"),TEXT("Drill the safe"),FString::Printf(TEXT("Loud. Defend for %g s or hold F to speed it up."),DockDev::For(*State).Drill),White);
            }
        }
        else
        {
            for (const auto& Task : Tasks(*State,*Op))
            {
                if (!InReach(*Op,Task)) continue;
                if (Task.Kind==EJob::Cash) Offer(TEXT("E"),TEXT("Pack the payroll"),TEXT("Takes a 3 x 2 space."),White);
                else Offer(TEXT("E"),HasGoods?TEXT("Load payroll and extras"):TEXT("Load the payroll"),
                    Money(HasGoods?StashValue(*State,*Op):State->PayrollValue())+TEXT(" into the van"),White);
                break;
            }
            // The boarding lane extends beyond the rear doors' interaction range.
            if (!Ask.Num() && Aboard && State->Carrier==Op)
            {
                if (HasGoods) Offer(TEXT("E"),TEXT("Load extras only"),
                    Money(StashValue(*State,*Op)-State->PayrollValue())+TEXT(" now. Move closer to the rear doors for payroll."),Gold);
                else Offer(TEXT(""),TEXT("Move closer to the rear doors"),TEXT("Load the payroll there."),Gold);
            }
            if (!Ask.Num() && !HasGoods)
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
        // UseNearby still stows carried goods during the departure countdown.
        if (!Ask.Num() && HasGoods)
        {
            if (Night) Offer(TEXT("E"),TEXT("Load extras"),Money(StashValue(*State,*Op))+TEXT(" into the van"),White);
            else if (State->Finds.ContainsByPredicate([&](const FDockFind& F){return F.Type==Killhouse::Bills && F.Holder==Op;}))
                Offer(TEXT("E"),TEXT("Load the marked bills"),PC->bTrained?FString(TEXT("Practice only. Award already claimed.")):
                    Money(ADock04State::TrainingAward)+TEXT(" for your first successful boarding."),White);
            else Offer(TEXT("E"),TEXT("Load practice items"),TEXT("These items pay nothing."),White);
        }
        if (Loaded && Aboard && !State->bLeaving)
            Offer(TEXT("V"),TEXT("Call the departure"),FString::Printf(TEXT("The van goes in %d s. Get everyone in."),FMath::Min(State->IsTraining()?5:15,Seconds)),White);
    }
    float RowY=Y;
    if (Dial) Dim(Mid,Y-46,760,190,.8f*Dusk);
    if (Ask.Num()) Dim(Mid,Y+22+Ask.Num()*18,980,190+Ask.Num()*70,.8f*Dusk);
    for (const auto& One:Ask)
    {
        const float KeyW=One.Key.IsEmpty()?0.f:KeyWidth(One.Key,29)+14,DoesW=Redline->TextWidth(One.Does,31,true);
        const float X=Mid-(KeyW+DoesW)*.5f;
        if (!One.Key.IsEmpty()) Keycap(X,RowY-1,One.Key,29);
        Redline->Label(X+KeyW,RowY,One.Does,One.Key.IsEmpty()?Gold:White,31,false,false,false,true);
        if (!One.Cost.IsEmpty()) Redline->Label(Mid,RowY+42,One.Cost,One.Tint,23,false,false,true);
        RowY+=One.Cost.IsEmpty()?54:80;
    }
    if (Dial)
    {
        // The needle is a slash. Stop it inside the green cuts.
        constexpr int Cuts=39;
        const float Pitch=12,X=Mid-Cuts*Pitch*.5f;
        for (int I=0;I<Cuts;++I)
        {
            const float Along=(I+.5f)/Cuts-.5f;
            const bool Good=FMath::Abs(Along)<=Safes::Window;
            Art(EArt::Sliver,X+I*Pitch+1.5f,Y-66+2.5f,Pitch,Good?38:28,Coal);
            Art(EArt::Sliver,X+I*Pitch,Y-66,Pitch,Good?38:28,Good?Mint:White.CopyWithNewOpacity(.3f));
        }
        const float Needle=X+Cuts*Pitch*Safes::Phase(Now,PC->DialStart);
        Art(EArt::Slash,Needle-21,Y-96,48,90,Coal);
        Art(EArt::Slash,Needle-24,Y-100,48,90,Red);
    }

    // Spoken lines sit under the prompt, clear of the sights.
    const auto Subtitle=[&](const FString& Who,const FString& Line,float LineY,float Alpha)
    {
        const float NameW=Redline->TextWidth(Who,25,true)+12;
        const float Full=NameW+Redline->TextWidth(Line,25),X=Mid-Full*.5f;
        Dim(Mid,LineY+18,Full*1.8f,130,.7f*Dusk*Alpha);
        Redline->Label(X,LineY,Who,Gold.CopyWithNewOpacity(Alpha),25,false,false,false,true);
        Redline->Label(X+NameW,LineY,Line,White.CopyWithNewOpacity(Alpha),25);
    };
    if (Night && State->DriverUntil>Now)
        Subtitle(TEXT("Driver"),State->DriverLine,High*.885f,FMath::Clamp(float(State->DriverUntil-Now)*3.f,0.f,1.f));
    if (View==Op && PC->GuardLineUntil>GetWorld()->GetTimeSeconds())
        Subtitle(TEXT("Guard"),PC->GuardLine,High*.845f,1);
}
