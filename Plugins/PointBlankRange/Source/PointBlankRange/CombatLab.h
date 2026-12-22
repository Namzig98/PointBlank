#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"

// Production gains are absolute multipliers. Only a live lab world can override them.
namespace CombatLab
{
enum EKnob { Lift, Drift, Return, Camera, Snap, Raise, Flinch, Pressure, Spread, Tracking, Shot, Contact, Pass, Damage, Pulse, Count };
struct FMix
{
    // Lift, drift, recovery, camera, snap, ADS speed
    float Gun[3][Raise+1]={
        {1.7f,2.5f,1.55f,1.1f,1.55f,1.2f}, // pistol
        {2.5f,3.f,1.f,1.5f,0.f,.6f},       // 5.56
        {1.4f,1.4f,.9f,1.45f,1.f,1.f}      // 7.62
    };
    float Shared[Count-Flinch]={2.f,1.45f,1,1,1.2f,1,1,1,1};
    constexpr float At(EKnob K,int Slot) const { return K<=Raise?Gun[Slot][K]:Shared[K-Flinch]; }
    float& At(EKnob K,int Slot) { return K<=Raise?Gun[Slot][K]:Shared[K-Flinch]; }
};
inline constexpr FMix Defaults{};
#if !UE_BUILD_SHIPPING
inline TWeakObjectPtr<UWorld> Owner;
inline FMix Mix;
inline bool Stock=false;
#endif
inline bool Active(const UWorld* World)
{
#if !UE_BUILD_SHIPPING
    return World && Owner.Get()==World;
#else
    return false;
#endif
}
inline float Gain(const UWorld* World,EKnob K,int Slot=0)
{
#if !UE_BUILD_SHIPPING
    if (Active(World) && !Stock && Slot>=0 && Slot<3) return Mix.At(K,Slot);
#endif
    return Slot>=0 && Slot<3 ? Defaults.At(K,Slot) : 1.f;
}
}
