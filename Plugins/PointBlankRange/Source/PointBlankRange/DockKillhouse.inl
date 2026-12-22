#include "DockBank.h"
#include "Engine/GameInstance.h"

namespace Killhouse
{
constexpr float ReadTime=10.f;
constexpr int DoorCount=3;
constexpr uint8 Bills=7; // Marked bills in the shared loot catalog.
const FVector Chest(-195,-1900,86);
const FVector Bypass(-730,-1360,147);
FVector Door(int I) { return {-3070.+1170*I,I==1?-1600.:-2200.,147}; }
struct FLesson { const TCHAR* Title; const TCHAR* First; const TCHAR* Second; };
constexpr FLesson Lessons[]={
    {TEXT("01    /    ENTRY"),TEXT("Move with WASD. Check the doorway before stepping out."),
        TEXT("Right mouse to aim. Left mouse to fire. Clear the guard.")},
    {TEXT("02    /    CROSSING"),TEXT("R reloads. Press E at the CUT panel to disable security."),
        TEXT("Or leave it on and risk backup. Clear the next guard.")},
    {TEXT("03    /    THE SCORE"),TEXT("F drills for 22s. Defend, then E to loot. Buy picks at HQ."),
        TEXT("Pack marked bills. In lockdown use the teal side exit.")}
};
static_assert(UE_ARRAY_COUNT(Lessons)==DoorCount);

void Build(FDockBuilder& Room)
{
    using namespace Dock04;
    Room.Box({-2500,-1900,-16},{5200,1600,32},Tile);
    BuildVan(Room);
    for (double S:{-1.,1.})
    {
        Room.Box({-2500,-1900+790*S,225},{5200,20,450},Deep);
        Room.Box({-2500+2590*S,-1900,225},{20,1600,450},Tin);
        Room.Box({-2500,-1900+777*S,88},{5160,4,22},Amber,0,false);
        Room.Box({-2500,-1900+777*S,350},{5160,4,6},Chalk,0,false);
    }
    for (int I=0;I<DoorCount;++I)
    {
        const auto P=Door(I);
        for (double S:{-1.,1.})
        {
            const bool SideExit=I==2 && S>0;
            const double End=SideExit?Bypass.Y-120:-1900+S*790, Edge=P.Y+S*150;
            if (SideExit)
            {
                Room.Box({P.X,-1180,225},{32,120,450},Wood);
                Room.Box({P.X,Bypass.Y,372},{32,240,156},Teal);
                for (double Face:{-1.,1.})
                    Room.Sign({P.X+Face*19,Bypass.Y,365},Face>0?0:180,TEXT("SIDE EXIT"),29,Chalk);
                for (double Side:{-1.,1.})
                    Room.Box({P.X,Bypass.Y+Side*121,147},{42,10,294},Teal);
                Room.Box({P.X,Bypass.Y,1},{520,18,2},Teal,0,false);
            }
            Room.Box({P.X,(End+Edge)/2,225},{32,FMath::Abs(End-Edge),450},Wood);
            Room.Box({P.X,Edge+S*10,148},{45,20,296},Iron);
            for (int J=0;J<5;++J)
                Room.Box({P.X,Edge+S*10,30.+J*54},{47,22,22},Amber,0,false);
            Room.Box({P.X+S*124,P.Y,1},{175,9,2},Amber,0,false);
        }
        Room.Box({P.X,P.Y,372},{32,300,156},Deep);
        Room.Sign({P.X-19,P.Y,360},180,I==0?TEXT("01   ENTRY"):I==1?TEXT("02   CLEAR"):TEXT("03   CASH"),41,Chalk);
        Room.Sign({P.X+19,P.Y,360},0,TEXT("EXIT   /   VAN"),35,Chalk);
        Room.Light({P.X+440,-1900,365},3400,930,Lamp);
    }
    auto Crate=[&](double X,double Y,double H)
    {
        Room.Box({X,Y,H/2},{146,194,H},Teal);
        for (double S:{-1.,1.}) Room.Box({X,Y+S*68,H/2},{148,12,H+2},Band,0,false);
        Room.Box({X,Y,H+3},{150,198,6},Iron,0,false);
    };
    Crate(-2760,-1850,118);
    Crate(-2260,-2400,96);
    Crate(-1590,-1920,116);
    Crate(-1310,-2460,92);
    Crate(-405,-2460,130);
    Room.Sign({74,-1900,213},180,TEXT("LOCKBOX   /   01"),46,Chalk);
    Room.Sign({-4960,-1900,321},0,TEXT("EXTRACTION"),72,Chalk);
}
}

void ADock04State::TickTraining()
{
    if (!HasAuthority() || Outcome || TrainingDoor>=Killhouse::DoorCount) return;
    const float Now=GetServerWorldTimeSeconds();
    if (LessonUntil<=0)
    {
        if (!TrainingDoor)
        {
            // Wait for the crew to finish travel, but tolerate a disconnected guest.
            if (!RaidId.IsValid() || (Deadline-Now>285 &&
                GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.Num())) return;
        }
        for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
            if (!It->bDown) return;
        LessonUntil=Now+Killhouse::ReadTime;
        UE_LOG(LogTemp,Display,TEXT("Killhouse brief door=%d start=%.2f"),TrainingDoor,Now);
        ForceNetUpdate();
        return;
    }
    if (Now<LessonUntil) return;
    const int Index=TrainingDoor++;
    UE_LOG(LogTemp,Display,TEXT("Killhouse opened door=%d held=%.2f"),Index,Now-LessonUntil+Killhouse::ReadTime);
    LessonUntil=0;
    ApplyProgress();
    if (Index<2)
    {
        const double X=Killhouse::Door(Index).X+850;
        ADockGuard::SpawnPost(*GetWorld(),Index,{X,Index==0?-2070.:-1730.,2},{X,-1900,2},180);
    }
    ForceNetUpdate();
}
