// Calm patrol only. Aim at familiar work areas, never at hidden actors.
// Advance owns turn speed. Sense uses the actual facing throughout the turn.
namespace GuardRoutine
{
static FVector Look(const ADockGuard& Guard,FVector Task,FVector Next,float Hold,bool Shaken,float Nerve,int Visit)
{
    const FVector Here=Guard.GetActorLocation();
    const FVector Aisle=(Next-Here).GetSafeNormal2D();
    if (Hold<=.82f) return Aisle;

    const FVector Work=(Task-Here).GetSafeNormal2D();
    if (Work.IsNearlyZero()) return Aisle;

    // Vary the choice between visits, not frames. Brief stops and the
    // opening patrol keep the authored work bearing. Most visits stay quiet.
    const int Beat=(Visit*3+Guard.Post*5)%7;
    if (Visit<=0 || Hold>1.85f || (!Shaken && Beat>=(Nerve<.4f?3:2))) return Work;

    // A nervous guard checks the approach. Others glance across to the
    // adjacent shift station even if the person there has moved on.
    FVector Across=Aisle;
    if (!Shaken && Nerve>=.4f)
    {
        using namespace FruitCo;
        FVector Station=Guard02_Crew1_PatrolB;
        switch (Guard.Post)
        {
        case 0: Station=Guard01_Crew1_PatrolA; break;
        case 1: Station=Guard02_Crew1_PatrolA; break;
        case 2: Station=Guard00_Crew1_PatrolB; break;
        case 4: case 12: Station=Guard03_Crew1_PatrolB; break;
        case 6: case 11: Station=SecurityPanel; break;
        case 8: Station=Guard09_Crew1_PatrolB; break;
        case 9: case 10: Station=Guard08_Crew1_PatrolA; break;
        }
        Across=(Station-Here).GetSafeNormal2D();
    }
    // Avoid a full about-face for a passing glance.
    const double Delta=FMath::FindDeltaAngleDegrees(Work.Rotation().Yaw,Across.Rotation().Yaw);
    const double Limit=Shaken?62.:44.;
    return Work.RotateAngleAxis(FMath::Clamp(Delta,-Limit,Limit),FVector::UpVector);
}
}
