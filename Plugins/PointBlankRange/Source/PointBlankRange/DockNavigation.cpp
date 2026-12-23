#include "DockNavigation.h"
#include "Dock04Layout.h"
#include "GraphAStar.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

void FDockNavigation::AddBox(FVector Center,FVector Size)
{
    if (Upper) Upper->AddBox(Center,Size);
    if (Yard) Yard->AddBox(Center,Size);
    const FVector Low=Center-Size*.5, High=Center+Size*.5;
    if (Walls.IsEmpty())
    {
        // The layout emits the floor first.
        check(High.Z>=0);
        Origin=FVector(Low.X+Cell*.5,Low.Y+Cell*.5,High.Z+2);
        Width=FMath::FloorToInt(Size.X/Cell);
        Height=FMath::FloorToInt(Size.Y/Cell);
        Walls.Init(0,Width*Height);
        return;
    }
    if (Low.Z>Origin.Z+175 || High.Z<Origin.Z+3) return;
    const FVector Min=(Low-Origin-FVector(40))/Cell;
    const FVector Max=(High-Origin+FVector(40))/Cell;
    for (int Y=FMath::Max(0,FMath::CeilToInt(Min.Y));Y<=FMath::Min(Height-1,FMath::FloorToInt(Max.Y));++Y)
        for (int X=FMath::Max(0,FMath::CeilToInt(Min.X));X<=FMath::Min(Width-1,FMath::FloorToInt(Max.X));++X)
            Walls[Y*Width+X]=1;
}

FVector FDockNavigation::Point(int32 Index) const
{
    return Origin+FVector((Index%Width)*Cell,(Index/Width)*Cell,0);
}

bool FDockNavigation::Find(const AActor& Guard,EDockMove Move,FVector Target,FVector Anchor,
    FVector A,FVector B,FVector Avoid,TArray<FVector>& Out,int32 Preference) const
{
    Out.Reset();
    const FVector Start=Guard.GetActorLocation();
    if (Yard && A.Z< -100 && InCourt(A))
    {
        if (Move==EDockMove::Overwatch) return false;
        if ((Move==EDockMove::Return || Move==EDockMove::Patrol) &&
            (!InCourt(Target) || FMath::Abs(Target.Z-Yard->Origin.Z)>1)) return false;
        return Yard->FloorPath(Guard,Start,Move,Target,Anchor,A,B,Avoid,Out,Preference);
    }
    if (Upper) return WarehousePath(Guard,Move,Target,Anchor,A,B,Avoid,Out,Preference);
    return FloorPath(Guard,Start,Move,Target,Anchor,A,B,Avoid,Out,Preference);
}

// Night Shift has overlapping floor grids. Join them only along the actual
// stair runs. A climb is useful only if both sight and firing rays clear.
bool FDockNavigation::WarehousePath(const AActor& Guard,EDockMove Move,FVector Target,FVector Anchor,
    FVector A,FVector B,FVector Avoid,TArray<FVector>& Out,int32 Preference) const
{
    const FVector Start=Guard.GetActorLocation();
    const double Deck=Upper->Origin.Z;
    const bool Above=Start.Z>=Deck-.1;
    const bool Steps=!Above && Start.Z>2.1;

    const bool Shift=Move==EDockMove::Overwatch;
    const bool Transit=Move==EDockMove::Return || Move==EDockMove::Patrol;
    const bool ContactUp=Target.Z>Deck;
    // Preference < 0 requests the lower approach when no window works.
    const bool Up=Shift ? (ContactUp || Preference>=0) : Target.Z>=Deck-.1;
    if (!Steps && !Shift && (!Transit || Up==Above))
        return (Above?*Upper:*this).FloorPath(Guard,Start,Move,Target,Anchor,A,B,Avoid,Out,Preference);
    if (!Shift && !Transit) return false;

    auto& World=*Guard.GetWorld();
    const FCollisionQueryParams Query(NAME_None,false,&Guard);
    double Best=MAX_dbl;
    struct FFlight { FVector Foot,Crest,Landing; };
    const FFlight Flights[]={
        {{-1610,1900,2},{-920,1900,Deck},{-855,1900,Deck}},
        {{986,1900,2},{1680,1900,Deck},{1736,1900,Deck}},
        {{800,-1920,2},{800,-1230,Deck},{808,-1165,Deck}}};
    for (const auto& Flight:Flights)
    {
        const auto& [Foot,Crest,Landing]=Flight;
        if (Steps && FMath::PointDistToSegment(Start,Foot,Crest)>100) continue;
        TArray<FVector> Path;
        if (Steps || Above!=Up)
        {
            if (!Steps)
            {
                const auto& From=Above?*Upper:*this;
                if (!From.FloorPath(Guard,Start,EDockMove::Return,Above?Landing:Foot,Anchor,A,B,Avoid,Path,0)) continue;
            }
            if (Up)
            {
                Path.Add(Crest);
                Path.Add(Landing);
            }
            else
            {
                if (!Steps) Path.Add(Crest);
                Path.Add(Foot);
            }
        }
        else if (&Flight!=Flights) break;
        const FVector Entry=Path.IsEmpty()?Start:Path.Last();
        auto Try=[&](FVector End,EDockMove Intent)
        {
            TArray<FVector> Tail;
            if (!(Up?*Upper:*this).FloorPath(Guard,Entry,Intent,End,Anchor,Entry,Entry,Avoid,Tail,0)) return;
            double Cost=0;
            FVector From=Start;
            for (const auto* Leg:{&Path,&Tail})
                for (const FVector& P:*Leg) { Cost+=FVector::Distance(From,P); From=P; }
            if (Cost>=Best || (Shift && Cost>4100)) return;
            Best=Cost;
            Out=Path;
            Out.Append(Tail);
        };
        if (!Shift) Try(Target,Move);
        else if (ContactUp || !Up)
        {
            Try(Target,EDockMove::Fire);
            if (Out.IsEmpty()) Try(Target,EDockMove::Investigate);
        }
        else
        {
            // At the front rail, stand just inside the deck so the lowered
            // sightline clears the top bar without relaxing weapon traces.
            for (FVector P:{FVector(-750,1045,Deck),FVector(340,1045,Deck),FVector(655,-132,Deck),FVector(470,86,Deck),FVector(975,-650,Deck)})
            {
                const FVector End=Target+(P-Target).GetSafeNormal()*90;
                if (World.LineTraceTestByChannel(P+FVector(0,0,154),End,ECC_Visibility,Query) ||
                    World.LineTraceTestByChannel(P+FVector(0,0,120),End,ECC_Visibility,Query)) continue;
                Try(P,EDockMove::Return);
            }
        }
    }
    return !Out.IsEmpty();
}

bool FDockNavigation::FloorPath(const AActor& Guard,FVector Start,EDockMove Move,FVector Target,FVector Anchor,
    FVector A,FVector B,FVector Avoid,TArray<FVector>& Out,int32 Preference) const
{
    Out.Reset();
    if (Walls.IsEmpty()) return false;
    const bool Flank=Move==EDockMove::Flank;
    const bool Shelter=Move==EDockMove::Shelter;
    const bool Fire=Move==EDockMove::Fire;
    const bool Transit=Move==EDockMove::Patrol || Move==EDockMove::Return;
    const bool Tactical=Flank || Shelter || Fire;

    const FVector Axis=(Anchor-Target).GetSafeNormal2D();
    FRandomStream Picks(Preference);
    const int SideBias=Picks.FRand()<.5f?-1:1;
    const FVector Up(0,0,88);
    const float Limit=Transit?7800.f:Flank?2900.f:Shelter?650.f:Fire?800.f:1150.f;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(DockPath),false,&Guard);
    auto& World=*Guard.GetWorld();
    const auto Body=FCollisionShape::MakeCapsule(32,83);
    auto Walk=[&](FVector P,FVector Q)
    {
        if (Flank && FMath::PointDistToSegment(Target,P,Q)<440) return false;
        return !World.SweepTestByChannel(P+Up,Q+Up,FQuat::Identity,ECC_Visibility,Body,Query);
    };
    if (Transit && Walk(Start,Target))
    {
        Out.Add(Target);
        return true;
    }

    // Use Unreal's bounded graph search to price all reachable positions
    // once per decision. The grid adapts the runtime layout to GraphAStar.
    const bool Detour=!Avoid.IsNearlyZero();
    auto Pass=[&](int X,int Y)
    {
        if (X<0 || Y<0 || X>=Width || Y>=Height || Walls[Y*Width+X]) return false;
        const FVector P=Point(Y*Width+X);
        if (Gate.IsValid && Gate.IsInsideOrOnXY(P)) return false;
        for (const auto& Box:Shutters) if (Box.IsInsideOrOnXY(P)) return false;
        if (Detour && FVector::Dist2D(P,Avoid)<85) return false;
        return !Flank || FVector::Dist2D(P,Target)>=465;
    };
    struct FGroundGraph
    {
        using FNodeRef=int32;
        const decltype(Pass)& Open;
        int W;
        double Limit;
        int GetNeighbourCount(int) const { return 8; }
        bool IsValidRef(int I) const { return I!=INDEX_NONE; }
        int GetNeighbour(int I,int N) const
        {
            static constexpr int DX[]={-1,0,1,-1,1,-1,0,1}, DY[]={-1,-1,-1,0,0,1,1,1};
            const int X=I%W,Y=I/W,U=X+DX[N],V=Y+DY[N];
            if (!Open(U,V) || (DX[N] && DY[N] && (!Open(U,Y) || !Open(X,V)))) return INDEX_NONE;
            return V*W+U;
        }
        double GetCostLimit() const { return Limit; }
        double GetHeuristicScale() const { return 1.; }
        double GetHeuristicCost(int,int) const { return 0.; }
        bool IsTraversalAllowed(int,int) const { return true; }
        bool WantsPartialSolution() const { return false; }
        bool ShouldIgnoreClosedNodes() const { return true; }
        double GetTraversalCost(int L,int R) const
        {
            const int Diff=FMath::Abs(L-R);
            return Diff==1 || Diff==W ? Cell : Cell*1.41421356;
        }
    };
    const int SX=FMath::RoundToInt((Start.X-Origin.X)/Cell);
    const int SY=FMath::RoundToInt((Start.Y-Origin.Y)/Cell);
    int StartId=INDEX_NONE;
    double Closest=100.;
    for (int Y=SY-1;Y<=SY+1;++Y)
        for (int X=SX-1;X<=SX+1;++X)
        {
            if (!Pass(X,Y)) continue;
            const int I=Y*Width+X;
            const double D=FVector::Dist2D(Start,Point(I));
            if (D<Closest && Walk(Start,Point(I))) { StartId=I; Closest=D; }
        }
    if (StartId==INDEX_NONE) return false;
    FGroundGraph Graph{Pass,Width,Limit};
    FGraphAStar<FGroundGraph> Search(Graph);
    Search.FloodFrom(FGraphAStarDefaultNode<FGroundGraph>(StartId),Graph);
    struct FCandidate { int32 Id; double Value; };
    TArray<FCandidate> Candidates;
    for (const auto& Node : Search.NodePool)
    {
        if (!Node.IsClosed()) continue;
        const int I=Node.NodeRef, X=I%Width, Y=I/Width;
        const FVector P=Point(I);
        const double D=FVector::Dist2D(P,Target);
        const double Home=FMath::PointDistToSegment(P,A,B);
        if (Transit && D<85 && Walk(P,Target))
        {
            Candidates.Add({Node.SearchNodeIndex,0});
            break;
        }
        const double StandOff=Flank?580.:Move==EDockMove::Inspect?85.:300.;
        if (!Transit && Home<(Flank?1950:1000) && Node.TraversalCost>52 && D>StandOff)
        {
            const double Angle=1.-Axis.Dot((P-Target).GetSafeNormal2D());
            const bool Edge=!Pass(X-1,Y) || !Pass(X+1,Y) || !Pass(X,Y-1) || !Pass(X,Y+1);
            if (!Flank || (Angle>.24 && D<4100 && Node.TraversalCost>440))
            {
                double Value=-Node.TraversalCost-.22*Home;
                if (Flank)
                {
                    const double Side=Axis.Cross((P-Target).GetSafeNormal2D()).Z;
                    Value+=FMath::Min(Angle,1.2)*1450-FMath::Abs(D-1130)*.5+(Edge?180:0);
                    // Vary side and break ties among similarly priced positions.
                    Value+=SideBias*Side*210.+Picks.FRandRange(-65.f,65.f);
                }
                else if (Tactical) Value+=(Edge?105:0)-(D<480?300:0);
                else Value=-D-.27*Node.TraversalCost-.48*Home;
                Candidates.Add({Node.SearchNodeIndex,Value});
            }
        }
    }
    Candidates.Sort([](const FCandidate& L,const FCandidate& R){ return L.Value>R.Value; });
    int Budget=Flank?280:90;
    for (const auto& C : Candidates)
    {
        if (--Budget<0) break;
        const FVector P=Point(Search.NodePool[C.Id].NodeRef);
        if (Tactical)
        {
            const FVector End=Target+(P-Target).GetSafeNormal()*65;
            auto Visible=[&](FVector From)
            {
                return !World.LineTraceTestByChannel(From,End,ECC_Visibility,Query);
            };
            if (Shelter)
            {
                // Require actual protection and a short step to a shooting lane.
                if (Visible(P+FVector(0,0,98))) continue;
                const FVector Side=(P-Target).GetSafeNormal2D().Cross(FVector::UpVector)*155;
                bool Peek=false;
                for (double Sign : {-1.,1.})
                {
                    const FVector Q=P+Side*Sign;
                    if (Walk(P,Q) && Visible(Q+FVector(0,0,127))) { Peek=true; break; }
                }
                if (!Peek) continue;
            }
            else if (!Visible(P+FVector(0,0,154)) || !Visible(P+FVector(0,0,125))) continue;
        }
        if (World.OverlapBlockingTestByChannel(P+Up,FQuat::Identity,ECC_Visibility,Body,Query)) continue;
        // Pull corners tight only when the capsule clears the entire shortcut.
        TArray<FVector> Back;
        if (Transit) Back.Add(Target);
        for (int I=C.Id;I!=INDEX_NONE;I=Search.NodePool[I].ParentNodeIndex) Back.Add(Point(Search.NodePool[I].NodeRef));
        FVector From=Start;
        Out.Reset();
        while (Back.Num())
        {
            int K=0;
            while (K<Back.Num() && !Walk(From,Back[K])) ++K;
            if (K==Back.Num())
            {
                Out.Reset();
                // A patrol can occupy the only corner on the cheapest route.
                // Reuse the blocked-cell detour once, before giving up. A
                // detour always has a nonzero Avoid, so this cannot recurse
                // again. Every segment still needs a clear capsule sweep.
                if (Transit && !Detour)
                {
                    FHitResult Contact;
                    if (World.SweepSingleByChannel(Contact,From+Up,Back.Last()+Up,FQuat::Identity,
                        ECC_Visibility,Body,Query) && !Contact.ImpactPoint.IsNearlyZero() &&
                        FVector::Dist2D(Target,Contact.ImpactPoint)>95.)
                        return FloorPath(Guard,Start,Move,Target,Anchor,A,B,Contact.ImpactPoint,Out,Preference);
                }
                break;
            }
            From=Back[K];
            Out.Add(From);
            Back.SetNum(K,EAllowShrinking::No);
        }
        if (Out.Num()) return true;
    }
    return false;
}
