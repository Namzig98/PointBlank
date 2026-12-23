#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class UMeshComponent;
class ULightComponent;
class AActor;

// Presentation only. No world lookups, role checks or item rules in callers.
namespace SceneFinish
{
enum class LightRig : uint8 { Workshop, Training, Depot };
enum class Surface : uint8 { Enamel, Concrete, Paving, Masonry, Wood, Carton, Grip, Steel, Lens, Bulb, Screen };
bool Active();
UMaterialInterface* Material(const TCHAR* Name,UMaterialInterface* Fallback);
void Art(UMeshComponent& Mesh);
void Coat(UMaterialInstanceDynamic& Material,Surface Kind,bool SetFinish=true);
UMaterialInstanceDynamic* Weapon(UMaterialInterface* Fallback,UObject* Outer,const FString& Slot,FLinearColor Tint);
void Contact(ULightComponent& Light,float Length);
void Lighting(AActor& Owner,LightRig Rig);
}
