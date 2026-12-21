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
    {TEXT("Black market chip"),TEXT("Chip"),1400}
};
const FVector Lockboxes[]={
    {-1770,970,86},{1380,-3090,86},{2620,-850,86}, // receiving, workshop, dispatch
    {-1840,5830,86},{1830,6960,86},{6130,6730,86}, // service, admin, relay
    {-1840,-6280,86},{1650,-7750,86},{6120,-7770,86}, // garages, customs, depot
    {10730,-7720,86},{8250,-3060,86},{9610,-1740,86} // motor pool, freight, counting house
};
constexpr int FirstFind=32, PerBox=4, FindCount=UE_ARRAY_COUNT(Lockboxes)*PerBox;
static_assert(FirstFind+FindCount<=256);
bool IsFind(EJob Kind) { return uint8(Kind)>=FirstFind && uint8(Kind)<FirstFind+FindCount; }
int StowedValue(const ADock04State& State)
{
    int Total=0;
    for (const auto& F : State.Finds)
        if (F.Stowed && F.Type) Total+=Catalog[F.Type-1].Value;
    return Total;
}
int PocketCount(const ADock04State& State,const ACoopOperator& Op)
{
    int N=0;
    for (const auto& F : State.Finds) N+=F.Holder==&Op;
    return N;
}
int ReachableBox(const ADock04State& State,const ACoopOperator& Op)
{
    if (State.Route)
        for (int I=0;I<int(UE_ARRAY_COUNT(Lockboxes));++I)
            if (InReach(Op,{EJob::Cash,Lockboxes[I],FString()})) return I;
    return INDEX_NONE;
}
TArray<EJob,TInlineAllocator<4>> NearbyFinds(const ADock04State& State,const ACoopOperator& Op)
{
    TArray<EJob,TInlineAllocator<4>> Result;
    if (!State.Route) return Result;
    for (int I=0;I<State.Finds.Num();++I)
    {
        const auto& F=State.Finds[I];
        if (!F.Type || F.Stowed || F.Holder) continue;
        const FVector Point=F.Drop.IsZero()?Lockboxes[F.BoxId]:FVector(F.Drop);
        if (InReach(Op,{EJob::Cash,Point,FString()})) Result.Add(EJob(FirstFind+I));
    }
    return Result;
}
void BuildLockboxes(FDockBuilder& Map,ADock04State& State)
{
    using namespace Dock04;
    if (State.HasAuthority()) State.Finds.SetNum(FindCount);
    for (int I=0; I<int(UE_ARRAY_COUNT(Lockboxes)); ++I)
    {
        if (State.HasAuthority())
        {
            TArray<uint8> Choices;
            for (uint8 J=1;J<=UE_ARRAY_COUNT(Catalog);++J) Choices.Add(J);
            const int N=FMath::RandRange(2,PerBox);
            for (int J=0;J<N;++J)
            {
                const int K=FMath::RandRange(0,Choices.Num()-1);
                auto& Find=State.Finds[I*PerBox+J];
                Find.Type=Choices[K];
                Find.BoxId=I;
                Find.BoxCell=(J%2)*2+(J/2)*8;
                Choices.RemoveAtSwap(K);
            }
        }
        const FVector P=Lockboxes[I]-FVector(0,0,86);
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
