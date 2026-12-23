#pragma once
#include "CoreMinimal.h"

enum class EDockMove : uint8 { Patrol, Return, Investigate, Shelter, Fire, Flank, Overwatch, Inspect };

// The runtime shed has a single continuous ground slab. Rasterize its
// blocking shapes once on the server. Every chosen segment is then swept
// against the live world, including characters and the moving gate.
struct FDockNavigation
{
    static constexpr int32 Cell=50;
    FVector Origin;
    int32 Width=0, Height=0;
    TArray<uint8> Walls;
    // Night Shift assigns its upstairs patrols an independent walkable slab.
    TSharedPtr<FDockNavigation> Upper;
    // Only the container court, ending before the turn into the van alley.
    TSharedPtr<FDockNavigation> Yard;
    static bool InCourt(const FVector& P)
    {
        return P.X>=-5150 && P.X<=-2775 && P.Y>=-2125 && P.Y<=625;
    }
    TArray<FBox> Shutters;
    FBox Gate=FBox(ForceInit);

    void AddBox(FVector Center,FVector Size);
    bool Find(const AActor& Guard, EDockMove Move, FVector Target, FVector Anchor,
        FVector A,FVector B,FVector Avoid,TArray<FVector>& Out,int32 Preference=0) const;
private:
    bool WarehousePath(const AActor& Guard,EDockMove Move,FVector Target,FVector Anchor,
        FVector A,FVector B,FVector Avoid,TArray<FVector>& Out,int32 Preference) const;
    bool FloorPath(const AActor& Guard,FVector Start,EDockMove Move,FVector Target,FVector Anchor,
        FVector A,FVector B,FVector Avoid,TArray<FVector>& Out,int32 Preference) const;
    FVector Point(int32 Index) const;
};
