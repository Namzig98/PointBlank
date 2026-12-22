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
    {TEXT("Ink-stained bills"),TEXT("Stained"),250,2,2}
};
// Random bins use 2x2 quadrants. Only safes have room for the two oversized finds.
constexpr uint8 StandardFindTypes=10;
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
static_assert(UE_ARRAY_COUNT(Catalog)==Stained);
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
void BuildLockboxes(FDockBuilder& Map,ADock04State& State)
{
    using namespace Dock04;
    const int Count=State.IsNightShift()?NightShift::SafeBox:1;
    if (State.HasAuthority()) State.Finds.SetNum(Count*PerBox);
    for (int I=0; I<Count; ++I)
    {
        if (State.HasAuthority())
        {
            TArray<uint8> Choices;
            for (uint8 J=1;J<=StandardFindTypes;++J) Choices.Add(J);
            // G G G B    Gold and the long case cannot share the basic 4x3 pack.
            // G G G S    The final column fits both bills and a compact gem.
            // G G G .
            // R R R R
            constexpr uint8 SafeTypes[]={11,12,Killhouse::Bills,9};
            constexpr uint8 SafeCells[]={0,12,3,7};
            const bool SafeLayout=UsesSafeLayout(State,I);
            const int N=SafeLayout?PerBox:FMath::RandRange(2,PerBox);
            for (int J=0;J<N;++J)
            {
                const int K=SafeLayout?0:FMath::RandRange(0,Choices.Num()-1);
                auto& Find=State.Finds[I*PerBox+J];
                Find.Type=SafeLayout?SafeTypes[J]:Choices[K];
                if (State.IsNightShift() && I==OffBooks::Office && J==0) Find.Type=OffBooks::Live;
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
        Map.Box(P+FVector(0,0,37),{98,66,74},Deep);
        Map.Box(P+FVector(0,0,69),{102,70,10},Iron,0,false);
        Map.Box(P+FVector(0,0,60),{100,68,5},Amber,0,false);
        for (double D : {-1.,1.})
        {
            Map.Box(P+FVector(D*36,0,39),{9,70,74},Iron,0,false);
            Map.Box(P+FVector(D*36,0,65),{7,72,22},Amber,0,false);
            Map.Sign(P+FVector(0,D*35,38),D*90,*FString::Printf(TEXT("PB  %02d"),I+1),13,Chalk);
        }
        Map.Box(P+FVector(0,0,75),{27,14,2},Amber,0,false);
    }
}
}
