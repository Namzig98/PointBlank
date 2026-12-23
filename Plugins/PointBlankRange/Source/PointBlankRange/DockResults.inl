// Redline after-action report in 1280 x 720 design units. GameState owns the
// van and final headcounts. Only the owner controller knows the personal split.
const float RW=W/LayoutScale,RH=H/LayoutScale;
const float X=(RW-1064)*.5f,Y=(RH-598)*.5f,L=X+40,R=X+1024,M=X+460,P=X+526;
const FLinearColor Paper(1,.875f,.68f),Amber(1,.46f,.055f),Rule(1,.89f,.7f,.25f);
const auto Dollars=[](int64 Amount){ return TEXT("$")+FText::AsNumber(Amount).ToString(); };
const auto Clock=[](int32 Sec){ return FString::Printf(TEXT("%02d:%02d"),Sec/60,Sec%60); };
const auto Art=[&](EArt Kind){return GearIcons[uint8(Kind)].Get();};
const bool Alarmed=State->AlarmSeconds>=0;
const bool Paid=PC->ExitResult!=0 && !PC->bBankError && !State->bDevSandbox;
const int32 Payroll=State->LoadedCount()?State->PayrollValue():0;
const int32 Cargo=State->CargoValue();
const TCHAR* Heading=Won?TEXT("CREW EXTRACTED"):State->Outcome==2?TEXT("CREW WIPED"):
    Payroll?TEXT("VAN MISSED"):TEXT("PAYROLL MISSING");
const TCHAR* Status=PC->ExitResult==1?TEXT("ON BOARD"):PC->ExitResult==2?TEXT("LEFT BEHIND"):
    PC->ExitResult==3?TEXT("KILLED  /  HALF SHARE"):PC->ExitResult==4?TEXT("JOB FAILED"):TEXT("SETTLING");

Redline->Image(nullptr,0,0,RW,RH,FLinearColor(.003f,.006f,.009f,.54f));
Redline->Blur(X,Y,1064,598);
Redline->Image(Art(EArt::GlassPanel),X,Y,1064,598);
Redline->Image(nullptr,X,Y,1064,598,Ink);
Redline->Image(Art(EArt::Corner),X,Y,656,320);
Redline->Image(Art(EArt::Corner),X+500,Y+310,564,288,White,0,{-1,-1});
for (int I=0;I<3;++I) Redline->Image(nullptr,L+4+I*10,Y+28,5,21,Amber,26);
Redline->Label(L+46,Y+28,TEXT("DOCK 04    /    NIGHT SHIFT"),Paper,18,false,false,false,false,80);
Redline->Label(L,Y+58,Heading,Won?White:Red,40,true);
Redline->Image(Art(EArt::Swash),L-4,Y+106,245,13);
Redline->Label(R,Y+27,TEXT("TIME ON SITE"),Muted,17,false,true,false,false,75);
Redline->Label(R,Y+52,Clock(State->ElapsedSeconds),White,36,false,true,false,true);
Redline->Label(R,Y+98,Alarmed?TEXT("FIRST ALARM    ")+Clock(State->AlarmSeconds):FString(TEXT("NO ALARM")),Alarmed?Gold:Mint,18,false,true);
const float Fraction=Alarmed?FMath::Clamp(float(State->AlarmSeconds)/FMath::Max(1,State->ElapsedSeconds),0.f,1.f):1.f;
const float Reveal=FMath::InterpEaseOut(0.f,1.f,FMath::Clamp(PC->ReportAge/.75f,0.f,1.f),3.f);
// Stamp the earned approach after the count, leaving the payout legible throughout.
if (Paid && PC->StyleBonus>0 && PC->ReportAge>.48f)
{
    const float Stamp=FMath::InterpEaseOut(0.f,1.f,FMath::Clamp((PC->ReportAge-.48f)/.27f,0.f,1.f),3.f);
    const float Top=Y+48-10*(1-Stamp);
    const FLinearColor Accent=Alarmed?Amber:Mint;
    Redline->Image(nullptr,P,Top,245,63,Accent.CopyWithNewOpacity(.13f*Stamp));
    for (int I=0;I<3;++I) Redline->Image(nullptr,P+11+I*9,Top+12,4,39,Accent,16);
    Redline->Label(P+49,Top+7,Alarmed?TEXT("HEAVY HAUL"):TEXT("CLEAN GETAWAY"),Accent,21,false,false,false,true);
    Redline->Label(P+49,Top+35,TEXT("BONUS    +")+Dollars(PC->StyleBonus),Paper,16);
}
Redline->Image(nullptr,L,Y+138,R-L,3,Rule);
if (Reveal>0) Redline->Image(nullptr,L,Y+138,(R-L)*Reveal,3,Alarmed?Red:Mint);
if (Alarmed && Fraction>0) Redline->Image(nullptr,L,Y+138,(R-L)*FMath::Min(Fraction,Reveal),3,Mint);
if (Alarmed && Reveal>=Fraction) Redline->Image(nullptr,L+(R-L)*Fraction-2,Y+133,4,13,Paper,16);
Redline->Image(nullptr,M+33,Y+171,1,336,Rule);

// Gross cargo is useful even on failure. Never present it as banked money.
Redline->Label(L,Y+169,Won?TEXT("VAN   /   EXTRACTED"):TEXT("VAN   /   FORFEITED"),Won?Paper:Red,18,false,false,false,true,55);
Redline->Label(L,Y+201,Dollars(Cargo),Won?White:Muted,42,true);
Redline->Image(Art(EArt::Cash),M-106,Y+173,104,70,Won?White:Muted);
const auto Row=[&](float Left,float Right,float Top,const TCHAR* NameText,const FString& Value,FLinearColor Tint)
{
    Redline->Label(Left,Y+Top,NameText,Muted,19);
    Redline->Label(Right,Y+Top,Value,Tint,20,false,true);
};
Row(L,M,266,TEXT("Payroll"),Dollars(Payroll),White);
Row(L,M,300,TEXT("Extra valuables"),Dollars(Cargo-Payroll),White);
Row(L,M,334,TEXT("Crew paid"),State->bDevSandbox?FString(TEXT("Practice")):Dollars(State->CrewPaid),Paper);
Redline->Image(nullptr,L,Y+372,M-L,1,Rule);
Row(L,M,378,TEXT("Guards down"),FString::FromInt(State->GuardsDown),White);
Row(L,M,405,TEXT("Crew survived"),FString::Printf(TEXT("%d / %d"),State->Survived,State->DeployedCrew),White);
Row(L,M,432,TEXT("Aboard at end"),FString::Printf(TEXT("%d / %d"),int32(State->Passengers),State->DeployedCrew),White);

if (Paid)
{
    const int Wins=PC->Extractions;
    const int Goal=HQ::NextTier(Wins);
    const int Discount=HQ::Discount(Wins);
    const bool Unlocked=PC->ExitResult==1 && Wins>0 && Discount>HQ::Discount(Wins-1);
    Redline->Image(nullptr,L,Y+464,M-L,1,Rule);
    Redline->Label(L,Y+472,Unlocked?TEXT("SUPPLIER UPGRADED"):TEXT("SUPPLIER"),Unlocked?Mint:Paper,17,false,false,false,true);
    Redline->Label(M,Y+472,FString::Printf(TEXT("%d%% OFF RIFLES + ARMOR"),Discount),Gold,16,false,true);
    Redline->Label(L,Y+498,Goal?FString::Printf(TEXT("%d / %d extracts    /    Next discount   %d%%"),Wins,Goal,HQ::Discount(Goal)):
        FString::Printf(TEXT("%d extracts    /    Maximum discount"),Wins),Paper,17);
}
Redline->Label(P,Y+169,TEXT("YOUR PAYOUT"),Paper,18,false,false,false,true,55);
Redline->Label(R,Y+169,Status,PC->ExitResult==1?Mint:Gold,18,false,true);
Redline->Label(P,Y+201,PC->bBankError?FString(TEXT("SAVE FAILED")):State->bDevSandbox?FString(TEXT("TEST RUN")):
    Paid?Dollars(FMath::RoundToInt(PC->Payout*Reveal)):FString(TEXT("PENDING")),PC->bBankError?Red:Gold,42,true);
if (Paid && Reveal>=1.f && PC->BestRaidCut>0)
    Redline->Label(R,Y+216,PC->bNewBest?FString(TEXT("NEW BEST")):TEXT("BEST    ")+Dollars(PC->BestRaidCut),
        PC->bNewBest?Mint:Muted,19,false,true);
const int32 Net=PC->Payout-HQ::Value(PC->SpentKit|PC->LostKit);
Row(P,R,253,TEXT("Base cut"),Paid?Dollars(PC->Payout-PC->StyleBonus-PC->OrderBonus):FString(TEXT("--")),White);
Row(P,R,278,TEXT("Side order"),Paid?(PC->OrderBonus?TEXT("+")+Dollars(PC->OrderBonus):FString(TEXT("None"))):FString(TEXT("--")),
    Paid && PC->OrderBonus?Mint:Muted);
Row(P,R,303,TEXT("Net at list prices"),Paid?(Net<0?TEXT("-")+Dollars(-Net):Dollars(Net)):FString(TEXT("--")),Paid && Net<0?Red:White);
Row(P,R,328,TEXT("Bank balance"),Paid?Dollars(PC->Balance):FString(TEXT("Unavailable")),White);
Row(P,R,353,TEXT("Loot left behind"),Dollars(PC->LostLoot),PC->LostLoot?Gold:White);
Redline->Image(nullptr,P,Y+382,R-P,1,Rule);
Redline->Label(P,Y+388,TEXT("YOUR KIT"),Paper,17,false,false,false,true,55);
// Two columns fit all eight optional item types, even on a wipe.
constexpr const TCHAR* Names[]={TEXT("Pistol"),TEXT("5.56 carbine"),TEXT("7.62 rifle"),TEXT("Spare ammo"),
    TEXT("Body armor"),TEXT("Trauma kit"),TEXT("Injector"),TEXT("Field pack"),TEXT("Slim pick")};
static_assert(UE_ARRAY_COUNT(Names)==UE_ARRAY_COUNT(HQ::Items));
int32 Entries=0;
for (int32 I=1;I<int32(UE_ARRAY_COUNT(Names));++I)
{
    const int32 Bit=HQ::ItemBit(I);
    if (!((PC->SpentKit|PC->LostKit)&Bit)) continue;
    const bool Used=(PC->SpentKit&Bit)!=0;
    const float Start=P+(Entries%2)*265,Top=Y+414+(Entries/2)*26;
    Redline->Label(Start,Top,Names[I],White,17);
    Redline->Label(Start+233,Top,Used?TEXT("USED"):TEXT("LOST"),Used?Gold:Red,16,false,true);
    ++Entries;
}
if (!Entries) Redline->Label(P,Y+420,PC->ExitResult?TEXT("No equipment lost or used"):TEXT("Settling equipment"),Muted,19);

Redline->Image(nullptr,L,Y+531,R-L,1,Rule);
const TCHAR* NextRun=State->bSettlementPending && PC->HasAuthority()?TEXT("Crew save pending. Left Shift + F5 leaves unsaved."):
    PC->bBankError?TEXT("Save failed. Waiting for host retry.") :State->bDevSandbox?TEXT("Practice only   /   No bank changes"):
    !Paid?TEXT("Settling your share..."):
    State->Outcome==2?TEXT("Crew wiped   /   Try the Staff intercom to draw guards away."):
    !Payroll?TEXT("No payout   /   Load payroll with E before chasing extras."):
    PC->ExitResult==3?TEXT("Half share   /   Stay alive and aboard for a full cut."):
    PC->ExitResult!=1?TEXT("No payout   /   Stay at the van's rear through departure."):
    Alarmed?TEXT("Cut sensors and use a pick. Board without an alarm for +$600."):
    TEXT("Going loud next time? Board with $3,000 in extras for +$600.");
Redline->Label(L,Y+551,NextRun,PC->bBankError?Red:Paper,17);
Redline->Label(R,Y+550,State->bSettlementPending && PC->HasAuthority()?TEXT("[ F5 ]    RETRY SAVES AND RETURN"):PC->HasAuthority()?(DockDev::Enabled(*State)?TEXT("[ F5 ]    FRESH TEST"):TEXT("[ F5 ]    RETURN TO GARAGE")):
    TEXT("WAITING FOR HOST"),Paper,18,false,true,false,true);
