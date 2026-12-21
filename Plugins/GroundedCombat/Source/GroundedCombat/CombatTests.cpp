#include "CombatSystem.h"
#include "CombatMath.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatSpringTest, "GroundedCombat.Spring",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatSpringTest::RunTest(const FString&)
{
    for (uint8 Id=0; Id<3; ++Id)
    {
        const auto* Profile = UCombatCalibers::Resolve(nullptr,Id);
        if (!TestNotNull(TEXT("Default caliber"),Profile)) return false;
        const double W = Profile->Frequency;
        FGroundedRecoilSpring Spring;
        Spring.Kick(*Profile, .5);
        Spring.Advance(1./W);
        TestTrue(TEXT("Weapon travel"),FMath::IsNearlyEqual(Spring.Weapon().GetLocation().X,-double(Profile->Kick),1.e-5));
        TestTrue(TEXT("Weapon pitch"),FMath::IsNearlyEqual(Spring.Weapon().Rotator().Pitch,Profile->Rotation.Pitch,1.e-5));
        TestTrue(TEXT("Camera pitch"),FMath::IsNearlyEqual(Spring.Camera().Pitch,Profile->Rotation.Pitch*Profile->CameraFraction,1.e-5));
        TestTrue(TEXT("Camera yaw"),FMath::IsNearlyEqual(Spring.Camera().Yaw,.5*Profile->Rotation.Yaw*Profile->CameraFraction,1.e-5));
        Spring.Advance(2.f);
        TestTrue(TEXT("Recoil settled"),Spring.Weapon().Equals(FTransform::Identity) && Spring.Camera().IsZero());
        FVector4 X(0,0,0,0), V(0,Profile->Rotation.Pitch*W*FMath::Exp(1.),0,0);
        FVector4 A=X,B=V;
        Grounded::Step(X,V,W,1./W);
        TestTrue(TEXT("Pitch peak"),FMath::Abs(X.Y-Profile->Rotation.Pitch)<1.e-5);
        for (int I=0;I<12;++I) Grounded::Step(A,B,W,1./(12*W));
        TestTrue(TEXT("Frame invariance"),A.Equals(X,1.e-5));
        Grounded::Step(X,V,W,1);
        TestTrue(TEXT("Settles without reversal"),X.Y>=0 && X.Y<.001);
    }
    TestNull(TEXT("Unknown ID"),UCombatCalibers::Resolve(nullptr,255));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatBalanceTest, "GroundedCombat.Support",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatBalanceTest::RunTest(const FString&)
{
    using namespace Grounded;
    const FVector2D A(-10,-12),B(10,12),H(10,5);
    TestTrue(TEXT("Centered"),Supported({0,0},A,B,H));
    TestTrue(TEXT("Sole edge"),Supported({20,17},A,B,H));
    TestFalse(TEXT("Outside diagonal"),Supported({-18,14},A,B,H));
    TestFalse(TEXT("Beyond toes"),Supported({21,12},A,B,H));
    TestTrue(TEXT("Coincident feet"),Supported(A,A,A,H));
    return true;
}
#endif
