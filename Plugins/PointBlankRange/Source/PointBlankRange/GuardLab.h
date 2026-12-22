#pragma once
#include "CombatLab.h"
#if !UE_BUILD_SHIPPING
#include "GuardPolicy.h"
#include "DockGuard.h"

// One standalone development world. Kept separate from the read-only heist policy.
namespace GuardLab
{
struct FTrial : FGuardPolicy
{
    bool Enabled=false, Learned=false, Loaded=false;
    int Seed=2694, Decisions=0, Switches=0, Arrivals=0, Peeks=0, Blocked=0;
    // Debug selection never feeds into simulation or policy evaluation.
    int32 Selected=-1;
    bool Inspect=true;
    FString Last;
    FGuardSearchPolicy Tactics;
    int TacticalCalls=0, LastPrediction=-1, LastChoice=-1, LastExecuted=-1, LastScript=-1, LastPost=-1;
    bool Load()
    {
        const FString Root=FPaths::ProjectSavedDir()/TEXT("GuardLab");
        if (!LoadPolicy(Root/TEXT("History/policy.txt")) ||
            !Tactics.LoadWeights(Root/TEXT("Tactics/policy.txt"),TEXT("NS11D1")))
        {
            UE_LOG(LogTemp,Warning,TEXT("NS11D invalid model, using scripted decisions"));
            return false;
        }
        const float X[]={.2f,.7f,.6f,.4f,1,0,1,0,.8f,.5f,.4f,.3f};
        float Q[6];
        Tactics.Predict(X,Q);
        UE_LOG(LogTemp,Display,TEXT("NS11D ready parity=%.8f,%.8f,%.8f,%.8f,%.8f,%.8f"),
            Q[0],Q[1],Q[2],Q[3],Q[4],Q[5]);
        return true;
    }
};
inline FTrial Trial;
inline bool Active(const UWorld* World)
{
    return Trial.Enabled && CombatLab::Active(World) && World->GetNetMode()==NM_Standalone;
}
inline const TCHAR* Action(int Index)
{
    static const TCHAR* Names[]={TEXT("Investigate"),TEXT("Hold angle"),TEXT("Reposition"),
        TEXT("Retreat"),TEXT("Coordinate"),TEXT("Disengage")};
    return Index>=0 && Index<6?Names[Index]:TEXT("Pending");
}

inline int Choose(ADockGuard& Guard,const float* X,uint8 Mask,int Scripted)
{
    auto& T=Trial;
    float Q[6]={};
    int Best=INDEX_NONE;
    if (T.Loaded)
    {
        Best=T.Tactics.Select(X,Mask,Q);
    }
    ++T.TacticalCalls;
    T.LastPost=Guard.Post;
    T.LastScript=Scripted;
    T.LastPrediction=Best;
    T.LastChoice=T.Learned && Best>=0 ? Best : Scripted;
    T.LastExecuted=-1;
    UE_LOG(LogTemp,Display,TEXT("NS11D choice post=%d learned=%d mask=%d script=%d best=%d choice=%d q=%.4f,%.4f,%.4f,%.4f,%.4f,%.4f"),
        T.LastPost,T.Learned,Mask,Scripted,Best,T.LastChoice,Q[0],Q[1],Q[2],Q[3],Q[4],Q[5]);
    return T.LastChoice;
}

inline void Executed(int ActionIndex)
{
    Trial.LastExecuted=ActionIndex;
    UE_LOG(LogTemp,Display,TEXT("NS11D applied post=%d learned=%d action=%d"),Trial.LastPost,Trial.Learned,ActionIndex);
}

inline void Summary()
{
    const auto& T=Trial;
    UE_LOG(LogTemp,Display,TEXT("NS11B trial seed=%d learned=%d choices=%d switches=%d shelters=%d peeks=%d blocked=%d"),
        T.Seed,T.Learned,T.Decisions,T.Switches,T.Arrivals,T.Peeks,T.Blocked);
}
}
#endif
