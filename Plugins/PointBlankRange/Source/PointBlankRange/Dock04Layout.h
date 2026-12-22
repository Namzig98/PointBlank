#pragma once

#include "CoreMinimal.h"
#include "DockFruitMarkers.h"

// Shared van geometry and crew start positions in centimetres.
namespace Dock04
{
inline constexpr double SpawnYaw = 0.;
inline const FVector VanRear(-4140,-1900,0);

inline FVector NightSpawn(int Slot)
{
    return FruitCo::CrewSpawn+FVector(145*(Slot/2),Slot%2?100:-100,96);
}
inline FVector LoadingPoint() { return VanRear+FVector(140,0,92); }
inline FVector Spawn(int32 Slot)
{
    return VanRear+FVector(400-240*(Slot/2), Slot%2 ? 120 : -120, 96);
}

inline constexpr uint32 Iron=0x253639, Rubber=0x172225, Tin=0x697A79, Wall=0xB4AD92;
inline constexpr uint32 Chalk=0xF5F1DC, Teal=0x237675, Deep=0x174B50, Glass=0x365764;
inline constexpr uint32 Amber=0xF2A52E, Clay=0xAD5636, Tile=0x8B8B7F, Red=0xEB3E29;
inline constexpr uint32 Wood=0xB98854, Paper=0xD4B280, Band=0x795336, Lamp=0xFFEDBF;

template<class T>
void BuildVan(T& Map,FVector Offset=FVector::ZeroVector,double Facing=1)
{
    auto Body=[&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Color)
    { Map.Box(VanRear+Offset+FVector(Facing*(X+1500),Y,Z),{DX,DY,DZ},Color); };
    auto Detail=[&](double X,double Y,double Z,double DX,double DY,double DZ,uint32 Color)
    { Map.Box(VanRear+Offset+FVector(Facing*(X+1500),Y,Z),{DX,DY,DZ},Color,0,false); };
    auto VanStripe=[&](double X,double Y,double DX,double DY,uint32 Color)
    { Detail(X,Y,.5,DX,DY,.6,Color); };
    // White van, facing out to -X. Open rear cargo slot and twin tail lamps.
    Body(-1780,0,80,560,214,62,Chalk);
    Body(-1710,0,171,380,214,126,Chalk);
    Body(-1950,0,151,100,208,96,Glass);
    Body(-1760,0,241,490,216,16,Chalk);
    Body(-1950,0,215,110,210,36,Chalk);
    Detail(-1518,0,152,6,178,149,Rubber);
    Detail(-1514,0,96,6,174,26,Wood);
    Detail(-1508,0,53,24,222,16,Iron);
    for(double S : {-1.,1.})
    {
        Detail(-1514,S*99,131,14,13,67,Red);
        Detail(-1510,S*99,100,10,13,14,Chalk);
        Detail(-1780,S*108,87,560,4,17,Deep);
        Detail(-1890,S*110,170,9,8,122,Chalk);
        for(double X : {-1950.,-1620.})
        {
            Body(X,S*97,34,71,30,68,Rubber);
            Detail(X,S*113,34,38,5,38,Tin);
        }
        VanStripe(-1710,S*194,830,8,Chalk);
        VanStripe(-1250,S*250,500,8,Amber);
    }
    VanStripe(-1500,0,8,380,Amber);
    Map.Light(VanRear+Offset+FVector(Facing*290,0,335),Facing<0?220:720,560,0xE7F6FF);
    Detail(-1510,0,225,9,104,15,Iron);
    for (double S : {-1.,1.})
    {
        Detail(-1509,86*S,153,8,7,128,Tin);
        Detail(-1700,S*109,161,4,3,123,Tin);
        Detail(-1875,S*109,161,4,3,123,Tin);
        Detail(-1790,S*109,144,30,4,8,Iron);
        Detail(-1509,S*59,224,9,18,8,Red);
    }
    VanStripe(-1000,0,8,500,Amber);
}

}
