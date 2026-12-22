// Fixed addresses keep a partly searched box stable across replication and reopens.
namespace
{
struct FFindSpec { const TCHAR* Name; const TCHAR* Short; int Value; int Width=1,Height=1; };
constexpr FFindSpec Catalog[]={
    {TEXT("Burner phone"),TEXT("Phone"),350,1,2},
    {TEXT("Forged passport"),TEXT("ID"),650,1,2},
    {TEXT("Cartel ledger"),TEXT("Ledger"),900,2,2},
    {TEXT("Gold watch"),TEXT("Watch"),1200},
    {TEXT("Offshore drive"),TEXT("Drive"),1050},
    {TEXT("Silver ingot"),TEXT("Silver"),800,2,1},
    {TEXT("Marked bills"),TEXT("Bills"),500},
    {TEXT("Smuggled cigars"),TEXT("Cigars"),450,2,1},
    {TEXT("Cut sapphire"),TEXT("Gem"),1600},
    {TEXT("Black market chip"),TEXT("Chip"),1400},
    {TEXT("Bonded gold"),TEXT("Gold"),4500,3,3},
    {TEXT("Rifle case"),TEXT("Rifle"),2400,4,1},
    {TEXT("Manager's cut"),TEXT("Mgr cut"),4200,2,2},
    {TEXT("Off-books cash"),TEXT("Cash"),4200,2,2},
    {TEXT("Ink-stained bills"),TEXT("Stained"),250,2,2},
    {TEXT("Customs seal"),TEXT("Seal"),750},
    {TEXT("Cash tips"),TEXT("Tips"),300},
    {TEXT("Cold shipment"),TEXT("Crate"),1100,2,2},
    {TEXT("Fake manifest"),TEXT("Forms"),850,2,1},
    {TEXT("Relay module"),TEXT("Relay"),700,2,1},
    {TEXT("Bonded silver"),TEXT("Bars"),3600,2,2},
    {TEXT("Stolen jewels"),TEXT("Jewels"),3600,2,2},
    {TEXT("Sealed kilo"),TEXT("Kilo"),3600,2,2},
    {TEXT("Bearer bonds"),TEXT("Bonds"),3600,2,2},
    {TEXT("Cipher kit"),TEXT("Kit"),3600,2,2},
    {TEXT("Traced parcel"),TEXT("Traced"),3000,2,2}
};
// Random bins use 2x2 quadrants. Only safes have room for the two oversized finds.
bool UsesSafeLayout(const ADock04State& State,int I)
{
    return State.IsTraining() && I==0;
}
constexpr int FirstFind=32, PerBox=4, FindCount=NightShift::SafeBox*PerBox;
static_assert(FirstFind+FindCount<=256);
namespace OffBooks
{
constexpr int Office=4, Index=Office*PerBox;
constexpr uint8 Live=13, Clean=14, Stained=15;

// Keep a stable ID and footprint while a client is inspecting or dragging it.
// Only a successful server pickup disarms the pack permanently.
void Update(ADock04State& State)
{
    if (!State.IsNightShift() || !State.Finds.IsValidIndex(Index) || State.Finds[Index].Type!=Live) return;
    auto& Cut=State.Finds[Index];
    // Expiry wins even when the switch RPC arrives before this frame's tick.
    if (State.DyeAt>0 && State.GetServerWorldTimeSeconds()>=State.DyeAt) Cut.Type=Stained;
    else if (State.bSecurityOff) Cut.Type=Clean;
    else return;
    State.DyeAt=0;
    State.ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("NS04 manager cut type=%d"),int(Cut.Type));
}
}
namespace Freight
{
// One-based catalog IDs. Only the manager's permanent slot uses a dye pack.
struct FSource { const TCHAR* Location; const TCHAR* Container; uint8 Pool[5]; uint8 Special; };
constexpr uint32 Trim[]={0xD2662A,0x59928A,0x7ABBD7,0xB58150,0xBD5252,0x8071AC};
constexpr FSource Sources[]={
    {TEXT("REEFER"),     TEXT("TRAILER CRATE"), {6,8,16,18,19},21},
    {TEXT("LOCKERS"),    TEXT("CREW LOCKER"),   {1,2,4,8,17},22},
    {TEXT("COLD STORE"), TEXT("COLD CASE"),     {6,7,9,16,18},23},
    {TEXT("DISPATCH"),   TEXT("FILE BOX"),      {1,2,3,16,19},24},
    {TEXT("MANAGER"),    TEXT("OFFICE SAFE"),   {3,4,5,7,9},0},
    {TEXT("ROOF"),       TEXT("SERVICE CASE"),  {1,5,6,10,20},25}
};
static_assert(UE_ARRAY_COUNT(Sources)==NightShift::SafeBox && UE_ARRAY_COUNT(Catalog)==26);
static_assert(UE_ARRAY_COUNT(Trim)==NightShift::SafeBox);
constexpr bool IsSpecial(uint8 Type) { return Type>=21 && Type<=25; }
const TCHAR* Room(int Box)
{
    return Box>=0 && Box<NightShift::SafeBox?Sources[Box].Location:TEXT("");
}
int SpecialBox(const ADock04State& State)
{
    // Address survives pickup, stow and reboxing. BoxId tracks the current box.
    const int Index=State.Finds.IndexOfByPredicate([](const FDockFind& F){return IsSpecial(F.Type);});
    return Index==INDEX_NONE?INDEX_NONE:Index/PerBox;
}
constexpr uint8 Clearance=1<<4;
const FVector Board(-100,1425,148);
bool AtBoard(const ADock04State& State,const ACoopOperator& Op)
{
    return State.IsNightShift() && !State.bLeaving && InReach(Op,{EJob::Power,Board,{}});
}
bool Sealed(const ADock04State& State,int Box)
{
    // Electronic seals on temperature-controlled and service shipments only.
    return State.IsNightShift() && !State.bSecurityOff && !(State.Progress&Clearance) &&
        (Box==0 || Box==2 || Box==5) && SpecialBox(State)==Box;
}
constexpr bool ValidSources()
{
    for (int I=0;I<NightShift::SafeBox;++I)
    {
        const auto& Source=Sources[I];
        if (I==OffBooks::Office ? Source.Special!=0 : !IsSpecial(Source.Special)) return false;
        uint32 Seen=0;
        for (uint8 Type:Source.Pool)
        {
            if (!Type || Type>20 || (Type>=11 && Type<=15) || (Seen&(1u<<Type))) return false;
            Seen|=1u<<Type;
            if (Catalog[Type-1].Width>2 || Catalog[Type-1].Height>2) return false;
        }
    }
    return true;
}
static_assert(ValidSources());
}
bool IsFind(EJob Kind) { return uint8(Kind)>=FirstFind && uint8(Kind)<FirstFind+FindCount; }
int StowedValue(const ADock04State& State)
{
    int Total=0;
    for (const auto& F : State.Finds)
        if (F.Stowed && F.Type) Total+=FMath::RoundToInt(Catalog[F.Type-1].Value*DockDev::For(State).Loot);
    return Total;
}
int PocketCount(const ADock04State& State,const ACoopOperator& Op)
{
    int N=0;
    for (const auto& F : State.Finds) N+=F.Holder==&Op;
    return N;
}
int ActiveBoxes(const ADock04State& State)
{
    if (State.IsNightShift()) return UE_ARRAY_COUNT(NightShift::Boxes);
    if (State.IsTraining()) return State.TrainingDoor==Killhouse::DoorCount?1:0;
    return 0;
}
FVector BoxLocation(const ADock04State& State,int Index)
{
    if (State.IsNightShift()) return NightShift::Boxes[Index];
    return Killhouse::Chest;
}
int ReachableBox(const ADock04State& State,const ACoopOperator& Op)
{
    for (int I=0;I<(State.IsNightShift()?NightShift::SafeBox:ActiveBoxes(State));++I)
        if (BoxUnlocked(State,I) && InReach(Op,{EJob::Cash,BoxLocation(State,I),FString()})) return I;
    return INDEX_NONE;
}
TArray<EJob,TInlineAllocator<4>> NearbyFinds(const ADock04State& State,const ACoopOperator& Op)
{
    TArray<EJob,TInlineAllocator<4>> Result;
    if (!ActiveBoxes(State)) return Result;
    for (int I=0;I<State.Finds.Num();++I)
    {
        const auto& F=State.Finds[I];
        if (!F.Type || F.Stowed || F.Holder) continue;
        if (F.Drop.IsZero() && !BoxUnlocked(State,F.BoxId)) continue;
        const FVector Point=F.Drop.IsZero()?BoxLocation(State,F.BoxId):FVector(F.Drop);
        if (InReach(Op,{EJob::Cash,Point,FString()})) Result.Add(EJob(FirstFind+I));
    }
    return Result;
}
#include "DockRisk.inl"

namespace Buyer
{
int Grade(uint8 Type)
{
    const int Value=Catalog[Type-1].Value;
    return Value>=3000?3:Value>=1200?2:Value>=700?1:0;
}
int Draw(const TArray<uint8>& Pool)
{
    constexpr int Tickets[]={5,3,1,1};
    int Total=0;
    for (uint8 Type:Pool) Total+=Tickets[Grade(Type)];
    int Roll=FMath::RandHelper(Total);
    for (int I=0;I<Pool.Num();++I)
        if ((Roll-=Tickets[Grade(Pool[I])])<0) return I;
    return 0;
}

// Choose after all special slots have replaced their ordinary rolls.
// Prefer two goods that cannot both be found in the same container.
void Assign(ADock04State& State)
{
    TMap<uint8,int32> Locations;
    for (int I=0;I<State.Finds.Num();++I)
    {
        const uint8 Type=State.Finds[I].Type;
        if ((Type>=1 && Type<=10) || (Type>=16 && Type<=20))
            Locations.FindOrAdd(Type)|=1<<(I/PerBox);
    }
    TArray<FIntPoint> Separate,Pairs;
    for (const auto& A:Locations)
        for (const auto& B:Locations)
            if (A.Key<B.Key)
            {
                Pairs.Emplace(A.Key,B.Key);
                if (!(A.Value&B.Value)) Separate.Emplace(A.Key,B.Key);
            }
    const auto& Options=Separate.IsEmpty()?Pairs:Separate;
    State.OrderTypes.Reset();
    if (Options.IsEmpty()) return;
    const auto Pair=Options[FMath::RandHelper(Options.Num())];
    State.OrderTypes={uint8(Pair.X),uint8(Pair.Y)};
}
}
void BuildLockboxes(FDockBuilder& Map,ADock04State& State)
{
    using namespace Dock04;
    const int Count=State.IsNightShift()?NightShift::SafeBox:1;
    if (State.IsNightShift())
    {
        Map.Box(Freight::Board+FVector(0,10,0),{165,6,87},Deep,0,false);
        Map.Box(Freight::Board+FVector(0,5,23),{156,4,28},Teal,0,false);
        Map.Sign(Freight::Board+FVector(0,1,23),-90,TEXT("DISPATCH"),15,Chalk);
        Map.Sign(Freight::Board+FVector(0,1,-2),-90,TEXT("PRIORITY LOAD"),12,Chalk);
        Map.Box(Freight::Board+FVector(0,4,-23),{48,6,18},Amber,0,false);
        Map.Sign(Freight::Board+FVector(0,-1,-23),-90,TEXT("PASS"),10,Deep);
    }
    int PremiumBox=INDEX_NONE;
    if (State.HasAuthority())
    {
        State.Finds.SetNum(Count*PerBox);
        if (State.IsNightShift())
        {
            PremiumBox=FMath::RandRange(0,Count-2);
            if (PremiumBox>=OffBooks::Office) ++PremiumBox;
        }
    }
    for (int I=0; I<Count; ++I)
    {
        if (State.HasAuthority())
        {
            TArray<uint8> Choices;
            if (State.IsNightShift()) for (uint8 Type:Freight::Sources[I].Pool) Choices.Add(Type);
            // G G G B    Gold and the long case cannot share the basic 4x3 pack.
            // G G G S    The final column fits both bills and a compact gem.
            // G G G .
            // R R R R
            constexpr uint8 SafeTypes[]={11,12,Killhouse::Bills,9};
            constexpr uint8 SafeCells[]={0,12,3,7};
            const bool SafeLayout=UsesSafeLayout(State,I);
            const int N=SafeLayout?PerBox:FMath::RandRange(2,PerBox);
            const int PremiumSlot=I==PremiumBox?FMath::RandRange(0,N-1):INDEX_NONE;
            for (int J=0;J<N;++J)
            {
                const int K=SafeLayout?0:Buyer::Draw(Choices);
                auto& Find=State.Finds[I*PerBox+J];
                Find.Type=SafeLayout?SafeTypes[J]:Choices[K];
                if (I==OffBooks::Office && J==0) Find.Type=OffBooks::Live;
                if (J==PremiumSlot) Find.Type=Freight::Sources[I].Special;
                Find.BoxId=I;
                Find.BoxCell=SafeLayout?SafeCells[J]:(J%2)*2+(J/2)*8;
                if (!SafeLayout) Choices.RemoveAtSwap(K);
            }
        }
        const FVector P=BoxLocation(State,I)-FVector(0,0,86);
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Finds")))
        {
            const FBox Bounds=FBox::BuildAABB(P+FVector(0,0,38),FVector(51,36,37));
            for (const auto& Group : Map.Groups)
            {
                if (!(Group.Key&0x1000000u)) continue;
                for (int J=0;J<Group.Value->GetInstanceCount();++J)
                {
                    FTransform T;
                    Group.Value->GetInstanceTransform(J,T);
                    ensureAlwaysMsgf(!Bounds.Intersect(FBox::BuildAABB(T.GetLocation(),T.GetScale3D()*50)),
                        TEXT("Lockbox %d inside %s"),I+1,*T.GetLocation().ToCompactString());
                }
            }
        }
        const uint32 Stripe=State.IsNightShift()?Freight::Trim[I]:Amber;
        Map.Box(P+FVector(0,0,37),{98,66,74},Deep);
        if (ReceivingArt::Active(Map) && ReceivingArt::Piece(Map,TEXT("TransitCase"),P))
        {
            for (double Side:{-1.,1.})
            {
                Map.Box(P+FVector(0,Side*36,59),{58,3,5},Stripe,0,false);
                Map.Box(P+FVector(Side*50,0,60),{3,66,5},Stripe,0,false);
                Map.Sign(P+FVector(0,Side*36,42),Side*90,Freight::Room(I),8,Chalk);
                Map.Sign(P+FVector(0,Side*36,28),Side*90,*FString::Printf(TEXT("%02d"),I+1),10,Chalk);
            }
            Map.Box(P+FVector(0,15,76),{51,8,2},Stripe,0,false);
            continue;
        }
        Map.Box(P+FVector(0,0,69),{102,70,10},Iron,0,false);
        Map.Box(P+FVector(0,0,60),{100,68,5},Stripe,0,false);
        for (double D : {-1.,1.})
        {
            Map.Box(P+FVector(D*36,0,39),{9,70,74},Iron,0,false);
            Map.Box(P+FVector(D*36,0,65),{7,72,22},Stripe,0,false);
            if (State.IsNightShift())
            {
                Map.Sign(P+FVector(0,D*35,42),D*90,Freight::Room(I),8,Chalk);
                Map.Sign(P+FVector(0,D*35,28),D*90,*FString::Printf(TEXT("%02d"),I+1),10,Chalk);
            }
            else Map.Sign(P+FVector(0,D*35,38),D*90,*FString::Printf(TEXT("PB  %02d"),I+1),13,Chalk);
        }
        Map.Box(P+FVector(0,0,75),{27,14,2},Stripe,0,false);
    }
    if (PremiumBox!=INDEX_NONE)
    {
        TraceParcel::Assign(State,PremiumBox);
        Buyer::Assign(State);
        ensureAlways(Freight::SpecialBox(State)==PremiumBox && State.Finds[OffBooks::Index].Type==OffBooks::Live);
        UE_LOG(LogTemp,Display,TEXT("NS05 consignment assigned to %s"),Freight::Room(PremiumBox));
    }
}
}
