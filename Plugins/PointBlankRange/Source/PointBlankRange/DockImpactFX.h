#pragma once
#include "CoreMinimal.h"

class UInstancedStaticMeshComponent;
class UWorld;

enum class EDockSurface : uint8 { Concrete, Metal, Wood, Body };

// Local presentation only. The game state owns all components, so world
// teardown removes the whole pool, including the retained surface marks.
struct FDockImpactFX
{
    void Prepare(UWorld& World);
    void Emit(UWorld& World,FVector Point,FVector Normal,EDockSurface Surface,uint8 Slot);
    void Tick(float Dt);

private:
    enum ELayer : uint8 { Rim, Pit, Stone, Splinter, Cloth, Spark, Dust, Flash, Count };
    struct FParticle
    {
        FVector Start, Velocity, Size;
        float Life, Gravity, Spin;
        float Age=0;
    };
    struct FPool
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
        TArray<FParticle> Particles;
        int Cursor=0;
    };
    FPool Pools[Count];
    bool Ready=false;
    FRandomStream Random{7193};
};
