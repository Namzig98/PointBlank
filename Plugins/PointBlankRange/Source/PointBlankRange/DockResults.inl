// After the job, in 1280 x 720 design units. GameState owns the van and final
// headcounts. Only the owner controller knows the personal split.
const bool Won=State->Outcome==1,Training=State->IsTraining();
const float RW=W/LayoutScale,RH=H/LayoutScale;
const float RC=RW*.5f,Y=(RH-720)*.5f,L=RC-584,R=RC+588;
const bool Alarmed=State->AlarmSeconds>=0;
const bool Paid=PC->ExitResult!=0 && !PC->bBankError && !State->bDevSandbox;
const int32 Payroll=State->LoadedCount()?State->PayrollValue():0;
const int32 Cargo=State->CargoValue();
const FLinearColor Pen=Tone(24,42,46),Faint=Tone(92,108,108);
const TCHAR* Titles[][2]={{TEXT("CREW"),TEXT("WIPED OUT")},{TEXT("MISSED"),TEXT("THE VAN")},{TEXT("NO"),TEXT("PAYDAY")},{TEXT("TRAINING"),TEXT("DONE")},{TEXT("CLEAN"),TEXT("GETAWAY")},{TEXT("HEAVY"),TEXT("HAUL")},{TEXT("GOT"),TEXT("AWAY")},{TEXT("HALF"),TEXT("A CUT")}};
const auto& Heading=Titles[!Won?(State->Outcome==2?0:Payroll?1:2):PC->ExitResult==2?1:Training?3:PC->ExitResult==3?7:!Alarmed?4:PC->StyleBonus>0?5:6];
const TCHAR* Status=State->bSettlementPending && PC->HasAuthority()?TEXT("Save pending. Left Shift + F5 leaves unsaved."):
    PC->bBankError?TEXT("Save failed. Waiting for host retry."):PC->ExitResult==1?TEXT("You made the van."):PC->ExitResult==2?TEXT("The van left without you, so there's no cut."):
    PC->ExitResult==3?(Training?TEXT("The crew got out. Only riders earn the training award."):
        TEXT("The crew got out. You get half a share.")):
    PC->ExitResult==4?(State->Outcome==2?TEXT("Nobody got out. What you carried is gone."):TEXT("The van left with nothing worth paying for.")):TEXT("Counting it up.");
const float Reveal=FMath::InterpEaseOut(0.f,1.f,FMath::Clamp(PC->ReportAge/.75f,0.f,1.f),3.f);


// The page tears along the logo's slash, with the scene still there behind the receipt.
Dim(RC+330,RH*.5f,RW*1.6f,RH*2.2f,.9f);
Redline->Image(nullptr,0,0,RC-59,RH,Deep);
Art(EArt::Slash,L-150,RH*.5f-430,459,860,White.CopyWithNewOpacity(.028f));
Art(EArt::Edge,RC-60,0,260,RH);
Lockup(L,Y+52,Heading[0],Heading[1],72,White);
Redline->Label(L,Y+152,Status,PC->ExitResult==1?Mint:Gold,27,false,false,false,true);

// The count, on a till roll. Every line adds up to the total underneath it.
{
    const bool Count=Paid && Won,Stamped=Count && PC->StyleBonus>0 && !Alarmed;
    const float PW=430,PH=Count && !Training?537.f:325.f,PX=RC+186,PY=Y+(PH>400?64:120),PL=PX+48,PR=PX+PW-50;
    Redline->Tilt(FVector2D(PX+PW*.5f,PY+PH*.5f),2.2f);
    Art(PH>400?EArt::ReceiptLong:EArt::ReceiptShort,PX,PY,PW,PH);
    Redline->Label(PL,PY+34,TEXT("Your cut"),Pen,28,false,false,false,true);
    Redline->Label(PR,PY+38,Training?TEXT("Tutorial"):TEXT("Night Shift"),Faint,23,false,true);
    float LineY=PY+82;
    const auto Entry=[&](const FString& Name,int64 Amount,FLinearColor Tint)
    {
        Redline->Label(PL,LineY,Name,Pen,23,false,false,false,true);
        Redline->Label(PR,LineY,Money(Amount),Tint,24,false,true,false,true);
        LineY+=34;
    };
    const auto Tear=[&](){ for (float DX=PL;DX<PR-4;DX+=13) Redline->Image(nullptr,DX,LineY+5,7,2,Faint); LineY+=18; };
    const FLinearColor Good=Tone(10,98,74),Bad=Tone(186,34,22);
    if (Count)
    {
        const int Base=PC->Payout-PC->StyleBonus-PC->OrderBonus;
        const bool Half=PC->ExitResult==3;
        if (Training) Entry(PC->ExitResult!=1?TEXT("Did not board"):PC->Payout?TEXT("First time through"):
            TEXT("Practice. Already paid"),PC->Payout,Pen);
        else if (PC->ExitResult==1 || Half)
        {
            // Rebuild the split from what was paid, so the column always foots.
            const int Whole=Half?Base*2:Base;
            Entry(TEXT("Payroll"),ADock04State::PayrollPerOperator,Pen);
            Entry(TEXT("Share of the extras"),Whole-ADock04State::PayrollPerOperator,Pen);
            if (Half) Entry(TEXT("Killed, half share"),Base-Whole,Bad);
            else
            {
                if (PC->StyleBonus) Entry(Alarmed?TEXT("Over $3,000 in extras"):TEXT("No alarm"),PC->StyleBonus,Good);
                if (PC->OrderBonus) Entry(TEXT("Side order"),PC->OrderBonus,Good);
            }
        }
        else Entry(TEXT("Left behind"),0,Bad);
        Tear();
        Redline->Label(PL,LineY+22,PC->bNewBest?TEXT("New best"):TEXT("Paid"),PC->bNewBest?Good:Pen,28,false,false,false,true);
        Redline->Headline(PR,LineY+12,Money(FMath::RoundToInt(PC->Payout*Reveal)),Pen,58,2);
        LineY+=88;
        const int Used=HQ::Value(PC->SpentKit|PC->LostKit);
        if (!Training)
        {
            Entry(Used?TEXT("Replacing your gear"):TEXT("No gear to replace"),-Used,Used?Bad:Pen);
            Tear();
            Redline->Label(PL,LineY+2,PC->Payout<Used?TEXT("Behind by"):TEXT("Ahead by"),Pen,27,false,false,false,true);
            Redline->Label(PR,LineY,Money(FMath::Abs(PC->Payout-Used)),PC->Payout<Used?Bad:Good,31,false,true,false,true);
            LineY+=48;
        }
        // One rubber stamp, for the thing that is hardest to do.
        if (Reveal>=1.f && Stamped) Art(EArt::Stamp,PL-34,PY+PH-96,226,77,Bad.CopyWithNewOpacity(.92f),-9);
    }
    else
    {
        Redline->Headline(PL,PY+88,PC->bBankError?FString(TEXT("NOT SAVED")):State->bDevSandbox?FString(TEXT("TEST RUN")):Money(0),Bad,58);
        LineY=PY+172;
        const int Lost=HQ::Value(PC->SpentKit|PC->LostKit);
        if (PC->bBankError) Redline->Label(PL,LineY,TEXT("The payout could not be saved."),Pen,22);
        else if (State->bDevSandbox) Redline->Label(PL,LineY,TEXT("Practice only. Your bank is unchanged."),Pen,22);
        else
        {
            Entry(TEXT("Gear lost or used"),-Lost,Lost?Bad:Pen);
            Tear();
            Redline->Label(PL,LineY+2,TEXT("In the bank"),Pen,26,false,false,false,true);
            Redline->Label(PR,LineY,Money(PC->Balance),Pen,30,false,true,false,true);
        }
    }
    Redline->Tilt();
}

// The whole job as one torn line. Mint until the alarm, orange after it.
{
    constexpr int Cuts=54;
    const float Pitch=11.4f,LineY=Y+232;
    const float Fraction=Alarmed?FMath::Clamp(float(State->AlarmSeconds)/FMath::Max(1,State->ElapsedSeconds),0.f,1.f):1.f;
    const float Quiet=Cuts*Fraction,Shown=Cuts*Reveal;
    Slashes(L,LineY,Cuts,FMath::Min(Quiet,Shown),Pitch,44,Mint);
    if (Alarmed)
        for (int I=FMath::CeilToInt32(Quiet);I<Cuts;++I)
            if (I<Shown) Art(EArt::Sliver,L+I*Pitch,LineY-2,Pitch,48,Red);
    const float End=L+Cuts*Pitch;
    Redline->Label(End,LineY+52,FString(TEXT("Out at "))+MinSec(State->ElapsedSeconds),White,23,false,true,false,true);
    if (Alarmed) Redline->Label(L+FMath::Clamp(Quiet*Pitch,0.f,Cuts*Pitch-270),LineY+52,FString(TEXT("Alarm at "))+MinSec(State->AlarmSeconds),Red,23,false,false,false,true);
    else Redline->Label(L,LineY+52,Training?TEXT("Finished"):TEXT("Quiet the whole way"),Mint,23,false,false,false,true);
}

// Numbers first, then what they count.
const auto Fact=[&](int Column,int Line,const FString& Value,const FString& Name,FLinearColor Tint)
{
    const float FX=L+Column*330,FY=Y+340+Line*36;
    Redline->Headline(FX,FY+5,Value,Tint,22);
    Redline->Label(FX+Redline->HeadlineWidth(Value,22)+12,FY,Name,White,23);
};
if (Training)
{
    Fact(0,0,Payroll?TEXT("YES"):TEXT("NO"),TEXT("marked bills loaded"),Payroll?Mint:Gold);
    Fact(0,1,Money(ADock04State::TrainingAward),TEXT("first boarding award"),White);
}
else
{
    Fact(0,0,Money(Payroll),TEXT("payroll in the van"),Payroll?White:Muted);
    Fact(0,1,Money(Cargo-Payroll),TEXT("in extras"),Cargo>Payroll?White:Muted);
}
Fact(0,2,State->bDevSandbox?FString(TEXT("--")):Money(State->CrewPaid),TEXT("paid to the crew"),State->CrewPaid?White:Muted);
Fact(1,0,FString::Printf(TEXT("%d of %d"),int32(State->Passengers),State->DeployedCrew),TEXT("got out"),State->Passengers<State->DeployedCrew?Gold:White);
Fact(1,1,FString::FromInt(State->GuardsDown),State->GuardsDown==1?TEXT("guard down"):TEXT("guards down"),White);
if (PC->LostLoot) Fact(1,2,Money(PC->LostLoot),TEXT("you left behind"),Gold);

// What it did to your kit.
constexpr const TCHAR* Names[]={TEXT("Pistol"),TEXT("5.56 carbine"),TEXT("7.62 rifle"),TEXT("Spare ammo"),
    TEXT("Body armor"),TEXT("Trauma kit"),TEXT("Injector"),TEXT("Field pack"),TEXT("Lockpick")};
static_assert(UE_ARRAY_COUNT(Names)==UE_ARRAY_COUNT(HQ::Items));
FString UsedUp,Gone;
for (int32 I=1;I<int32(UE_ARRAY_COUNT(Names));++I)
{
    const int32 Bit=HQ::ItemBit(I);
    FString* List=(PC->SpentKit&Bit)?&UsedUp:(PC->LostKit&Bit)?&Gone:nullptr;
    if (List) *List+=List->IsEmpty()?FString(Names[I]):FString(TEXT(", "))+FString(Names[I]).ToLower();
}
float KitY=Y+462;
const auto KitLine=[&](const TCHAR* What,const FString& List,FLinearColor Tint)
{
    if (List.IsEmpty()) return;
    Redline->Label(L,KitY,What,Tint,23,false,false,false,true);
    Redline->Label(L+Redline->TextWidth(What,23,true)+12,KitY,List,White,23);
    KitY+=32;
};
KitLine(TEXT("Lost"),Gone,Red);
KitLine(TEXT("Used up"),UsedUp,Gold);
if (Training) KitLine(TEXT("Loaner"),TEXT("returned to the garage"),Mint);
else if (Gone.IsEmpty() && UsedUp.IsEmpty()) KitLine(TEXT("Kit"),TEXT("came home in one piece"),Mint);

// Why go again. Name the next thing the money or the escapes will buy.
if (Paid && !Training)
{
    const int Escapes=PC->Extractions,NextGoal=HQ::NextTier(Escapes),Rate=HQ::Discount(Escapes);
    const bool Unlocked=PC->ExitResult==1 && Escapes>0 && Rate>HQ::Discount(Escapes-1);
    const FString Terms=Unlocked?FString::Printf(TEXT("New price, %d%% off rifles and armor"),Rate):Rate?FString::Printf(TEXT("%d%% off rifles and armor"),Rate):FString(TEXT("Escape once for 10% off rifles and armor"));
    const float TermsY=Y+544;
    Redline->Label(L,TermsY,Terms,Unlocked?Mint:White,24,false,false,false,true);
    const float After=L+Redline->TextWidth(Terms,24,true)+18;
    Slashes(After,TermsY+2,5,Escapes,14,28,Mint);
    if (Rate) Redline->Label(After+82,TermsY,NextGoal?FString::Printf(TEXT("%d more for %d%%"),NextGoal-Escapes,HQ::Discount(NextGoal)):FString(TEXT("best price")),White,23);
    // Aim at the priciest thing you can already buy, or the cheapest one you can't.
    int Buy=0,Save=0;
    for (int I=1;I<HQ::ItemCount;++I)
    {
        if (PC->Stock&HQ::ItemBit(I)) continue;
        const int Cost=HQ::Price(I,Escapes);
        if (Cost<=PC->Balance) { if (!Buy || Cost>HQ::Price(Buy,Escapes)) Buy=I; }
        else if (!Save || Cost<HQ::Price(Save,Escapes)) Save=I;
    }
    if (Buy) Redline->Label(L,TermsY+34,FString::Printf(TEXT("You can afford the %s, %s."),*FString(Names[Buy]).ToLower(),*Money(HQ::Price(Buy,Escapes))),Gold,23);
    else if (Save) Redline->Label(L,TermsY+34,FString::Printf(TEXT("%s short of the %s."),*Money(HQ::Price(Save,Escapes)-PC->Balance),*FString(Names[Save]).ToLower()),White,23);
}
if (Paid)
{
    Redline->Headline(L,Y+644,Money(PC->Balance),Gold,38);
    Redline->Label(L+Redline->HeadlineWidth(Money(PC->Balance),38)+16,Y+646,TEXT("in the bank"),White,24,false,false,false,true);
}
Art(EArt::Logo,RC+134,Y+633,166,166*.2875f);
if (PC->HasAuthority())
{
    const FString Go=State->bSettlementPending?TEXT("Retry saves and return"):DockDev::Enabled(*State)?TEXT("Run it again"):TEXT("Back to the garage");
    Hint(R-HintWidth(TEXT("F5"),Go,27),Y+646,TEXT("F5"),Go,27,White);
}
else Redline->Label(R,Y+646,TEXT("The host takes everyone back"),White,24,false,true);
