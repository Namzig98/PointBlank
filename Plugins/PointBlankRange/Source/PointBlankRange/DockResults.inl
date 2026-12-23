// After the job, in 1280 x 720 design units. GameState owns the van and final
// headcounts. Only the owner controller knows the personal split.
const bool Won=State->Outcome==1,Training=State->IsTraining();
const float RW=W/LayoutScale,RH=H/LayoutScale;
const float X=(RW-1136)*.5f,Y=(RH-640)*.5f,L=X+40,R=X+1096;
const bool Alarmed=State->AlarmSeconds>=0;
const bool Paid=PC->ExitResult!=0 && !PC->bBankError && !State->bDevSandbox;
const int32 Payroll=State->LoadedCount()?State->PayrollValue():0;
const int32 Cargo=State->CargoValue();
const FLinearColor Rule=Muted.CopyWithNewOpacity(.3f),Pen=Tone(24,42,46),Paper=Tone(233,232,222),Faint=Tone(92,108,108);
const TCHAR* Heading=!Won?(State->Outcome==2?TEXT("CREW WIPED OUT"):Payroll?TEXT("MISSED THE VAN"):TEXT("NO PAYROLL, NO PAY")):
    Training?TEXT("TRAINING DONE"):!Alarmed?TEXT("CLEAN GETAWAY"):PC->StyleBonus>0?TEXT("HEAVY HAUL"):TEXT("GOT AWAY");
const TCHAR* Status=PC->ExitResult==1?TEXT("You made the van."):PC->ExitResult==2?TEXT("The van left without you, so there's no cut."):
    PC->ExitResult==3?TEXT("You were killed. The crew got out, so you get half a share."):
    PC->ExitResult==4?(State->Outcome==2?TEXT("Nobody got out. Everything you carried is gone."):TEXT("The van left with nothing worth paying for.")):TEXT("Counting it up.");
const float Reveal=FMath::InterpEaseOut(0.f,1.f,FMath::Clamp(PC->ReportAge/.75f,0.f,1.f),3.f);

Block(0,0,RW,RH,Tone(8,22,24,.72f));
Block(X,Y,1136,640,Tone(18,45,47,.985f));
Redline->Image(GearIcons[uint8(EArt::HazardThin)],X,Y,1136,10);
Redline->Headline(L,Y+22,Heading,Won?White:Red,84);
Redline->Label(L,Y+122,Status,PC->ExitResult==1?Mint:White,23);

// The count, on paper. Every line adds up to the total underneath it.
{
    // Cut the paper to the length of the count.
    const bool Count=Paid && Won,Stamp=Count && PC->StyleBonus>0 && !Alarmed;
    const int Lines=Training || PC->ExitResult==2?1:PC->ExitResult==3?3:2+(PC->StyleBonus?1:0)+(PC->OrderBonus?1:0);
    const float PX=X+696,PY=Y+34,PW=400,PH=!Count?254:Training?268:266+Lines*32+(Stamp?72:0),PL=PX+26,PR=PX+PW-26;
    Block(PX+6,PY+8,PW,PH,FLinearColor(0,0,0,.35f));
    Block(PX,PY,PW,PH,Paper);
    Redline->Label(PL,PY+16,TEXT("Your cut"),Pen,24,false,false,false,true);
    Redline->Label(PR,PY+19,Training?TEXT("Tutorial"):TEXT("Night Shift"),Faint,20,false,true);
    float LineY=PY+60;
    const auto Entry=[&](const FString& Name,int64 Amount,FLinearColor Tint)
    {
        Redline->Label(PL,LineY,Name,Pen,21);
        Redline->Label(PR,LineY,Money(Amount),Tint,21,false,true,false,true);
        LineY+=32;
    };
    const auto Tear=[&](){ for (float DX=PL;DX<PR;DX+=12) Block(DX,LineY+4,7,2,Faint); LineY+=16; };
    if (Paid && Won)
    {
        const int Base=PC->Payout-PC->StyleBonus-PC->OrderBonus;
        const bool Half=PC->ExitResult==3;
        const FLinearColor Good=Tone(16,110,84),Bad=Tone(186,34,22);
        if (Training) Entry(PC->Payout?TEXT("First time through"):TEXT("Already paid for this one"),PC->Payout,Pen);
        else if (PC->ExitResult==1 || Half)
        {
            // Rebuild the split from what was paid, so the column always foots.
            const int Full=Half?Base*2:Base;
            Entry(TEXT("Payroll"),ADock04State::PayrollPerOperator,Pen);
            Entry(TEXT("Your share of the extras"),Full-ADock04State::PayrollPerOperator,Pen);
            if (Half) Entry(TEXT("Killed, half share"),Base-Full,Bad);
            else
            {
                if (PC->StyleBonus) Entry(Alarmed?TEXT("Over $3,000 in extras"):TEXT("No alarm"),PC->StyleBonus,Good);
                if (PC->OrderBonus) Entry(TEXT("Side order"),PC->OrderBonus,Good);
            }
        }
        else Entry(TEXT("Left behind"),0,Bad);
        Tear();
        Redline->Label(PL,LineY+18,PC->bNewBest?TEXT("New best"):TEXT("Paid"),PC->bNewBest?Good:Pen,24,false,false,false,true);
        Redline->Headline(PR,LineY-6,Money(FMath::RoundToInt(PC->Payout*Reveal)),Pen,70,2);
        LineY+=80;
        const int Used=HQ::Value(PC->SpentKit|PC->LostKit);
        if (!Training)
        {
            Entry(Used?TEXT("Replacing your gear"):TEXT("No gear to replace"),-Used,Used?Bad:Pen);
            Tear();
            Redline->Label(PL,LineY+2,PC->Payout<Used?TEXT("Behind by"):TEXT("Ahead by"),Pen,23,false,false,false,true);
            Redline->Label(PR,LineY,Money(FMath::Abs(PC->Payout-Used)),PC->Payout<Used?Bad:Good,27,false,true,false,true);
        }
        if (Reveal>=1.f && Stamp)
        {
            // One rubber stamp, for the thing that is hardest to do.
            Block(PL,PY+PH-74,214,52,Bad);
            Block(PL+4,PY+PH-70,206,44,Paper);
            Redline->Headline(PL+107,PY+PH-72,TEXT("NO ALARM"),Bad,42,1);
        }
    }
    else
    {
        Redline->Headline(PL,PY+54,PC->bBankError?FString(TEXT("NOT SAVED")):State->bDevSandbox?FString(TEXT("TEST RUN")):Money(0),Tone(186,34,22),76);
        LineY=PY+154;
        const int Lost=HQ::Value(PC->SpentKit|PC->LostKit);
        if (PC->bBankError) Redline->Label(PL,LineY,TEXT("The payout could not be saved."),Pen,20);
        else if (State->bDevSandbox) Redline->Label(PL,LineY,TEXT("Practice only. Your bank is unchanged."),Pen,20);
        else
        {
            Entry(TEXT("Gear lost or used"),-Lost,Lost?Tone(186,34,22):Pen);
            Tear();
            Redline->Label(PL,LineY+2,TEXT("In the bank"),Pen,23,false,false,false,true);
            Redline->Label(PR,LineY,Money(PC->Balance),Pen,27,false,true,false,true);
        }
    }
}

// How the job went. Green is before the alarm, red is after it.
const float BarW=616,BarY=Y+196;
const float Fraction=Alarmed?FMath::Clamp(float(State->AlarmSeconds)/FMath::Max(1,State->ElapsedSeconds),0.f,1.f):1.f;
Redline->Label(L,BarY-32,TEXT("In"),Muted,19);
Redline->Label(L+BarW,BarY-32,FString(TEXT("Out at "))+MinSec(State->ElapsedSeconds),White,20,false,true,false,true);
Block(L,BarY,BarW,12,Well);
Block(L,BarY,BarW*FMath::Min(Fraction,Reveal),12,Mint);
if (Alarmed && Reveal>Fraction) Block(L+BarW*Fraction,BarY,BarW*(Reveal-Fraction),12,Red);
if (Alarmed)
{
    Block(L+BarW*Fraction-2,BarY-6,4,24,White);
    Redline->Label(L+FMath::Clamp(BarW*Fraction,0.f,BarW-150),BarY+20,FString(TEXT("Alarm at "))+MinSec(State->AlarmSeconds),Red,20,false,false,false,true);
}
else Redline->Label(L,BarY+20,Training?TEXT("Finished"):TEXT("Quiet the whole way"),Mint,20,false,false,false,true);

const auto Fact=[&](int Column,int Line,const TCHAR* Name,const FString& Value,FLinearColor Tint)
{
    const float FX=L+Column*322,FY=Y+262+Line*34;
    Redline->Label(FX,FY,Name,Muted,20);
    Redline->Label(FX+294,FY,Value,Tint,21,false,true,false,true);
};
Fact(0,0,TEXT("Payroll in the van"),Money(Payroll),Won?White:Muted);
Fact(0,1,TEXT("Extras in the van"),Money(Cargo-Payroll),Won?White:Muted);
Fact(0,2,TEXT("Paid to the whole crew"),State->bDevSandbox?FString(TEXT("Practice")):Money(State->CrewPaid),White);
Fact(1,0,TEXT("Got out"),FString::Printf(TEXT("%d of %d"),int32(State->Passengers),State->DeployedCrew),State->Passengers<State->DeployedCrew?Gold:White);
Fact(1,1,TEXT("Guards down"),FString::FromInt(State->GuardsDown),White);
Fact(1,2,TEXT("You left behind"),Money(PC->LostLoot),PC->LostLoot?Gold:White);

// What it did to your kit.
Block(L,Y+376,BarW,1,Rule);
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
Redline->Label(L,Y+388,TEXT("Used up"),Muted,20);
Redline->Label(L+90,Y+388,UsedUp.IsEmpty()?FString(TEXT("Nothing")):UsedUp,UsedUp.IsEmpty()?Muted:White,20);
Redline->Label(L,Y+418,TEXT("Lost"),Muted,20);
Redline->Label(L+90,Y+418,Gone.IsEmpty()?FString(TEXT("Nothing")):Gone,Gone.IsEmpty()?Muted:Red,20);

// Why go again. Name the next thing the money or the escapes will buy.
if (Paid && !Training)
{
    Block(L,Y+458,BarW,1,Rule);
    const int Escapes=PC->Extractions,NextGoal=HQ::NextTier(Escapes),Rate=HQ::Discount(Escapes);
    const bool Unlocked=PC->ExitResult==1 && !Training && Escapes>0 && Rate>HQ::Discount(Escapes-1);
    Redline->Label(L,Y+470,Unlocked?FString::Printf(TEXT("New price: %d%% off rifles and armor"),Rate):Rate?FString::Printf(TEXT("%d%% off rifles and armor"),Rate):FString(TEXT("No supplier discount yet")),
        Unlocked?Mint:White,21,false,false,false,true);
    Redline->Label(L+BarW,Y+471,NextGoal?FString::Printf(TEXT("%d more %s for %d%%"),NextGoal-Escapes,NextGoal-Escapes==1?TEXT("escape"):TEXT("escapes"),HQ::Discount(NextGoal)):FString(TEXT("Best price reached")),Muted,20,false,true);
    for (int I=0;I<5;++I) Block(L+I*124,Y+503,120,7,I<Escapes?Mint:Well);
    // Aim at the priciest thing you can already buy, or the cheapest one you can't.
    int Buy=0,Save=0;
    for (int I=1;I<HQ::ItemCount;++I)
    {
        if (PC->Stock&HQ::ItemBit(I)) continue;
        const int Cost=HQ::Price(I,Escapes);
        if (Cost<=PC->Balance) { if (!Buy || Cost>HQ::Price(Buy,Escapes)) Buy=I; }
        else if (!Save || Cost<HQ::Price(Save,Escapes)) Save=I;
    }
    if (Buy) Redline->Label(L,Y+522,FString::Printf(TEXT("You can afford the %s, %s."),*FString(Names[Buy]).ToLower(),*Money(HQ::Price(Buy,Escapes))),Gold,21);
    else if (Save) Redline->Label(L,Y+522,FString::Printf(TEXT("%s short of the %s."),*Money(HQ::Price(Save,Escapes)-PC->Balance),*FString(Names[Save]).ToLower()),White,21);
}
Block(X,Y+576,1136,64,Tone(11,31,33));
Redline->Label(L,Y+594,TEXT("In the bank"),Muted,21);
Redline->Headline(L+104,Y+580,Paid?Money(PC->Balance):FString(TEXT("--")),Gold,44);
if (PC->HasAuthority())
{
    const FString Go=DockDev::Enabled(*State)?TEXT("Run it again"):TEXT("Back to the garage");
    Hint(R-HintWidth(TEXT("F5"),Go,24),Y+590,TEXT("F5"),Go,24,White);
}
else Redline->Label(R,Y+593,TEXT("The host takes everyone back"),Muted,21,false,true);
