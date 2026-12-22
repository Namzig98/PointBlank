#pragma once

#include "CombatSystem.h"

// Absolute pitch/yaw targets in units of the carbine's tuned camera kick.
// A pause relaxes the offset without moving the player's underlying aim.
struct FCarbineSpray
{
    static constexpr double ResetSeconds = .45;
    uint8 Next() const { return Age >= ResetSeconds ? 1 : FMath::Min(int32(Step) + 1, 30); }
    uint8 Current() const { return Step; }

    void Begin(uint8 Index, const FCaliberBallisticsData& Profile)
    {
        // Climb, drift right, cross left, then correct right. Interpolate
        // between shot landmarks so the path is repeatable across magazines.
        struct FLandmark { int Round; double Up, Right; };
        static constexpr FLandmark Path[] = {
            {1, 0, 0}, {4, .9, .4}, {7, 2.1, 2}, {11, 2.8, 11},
            {13, 3, 12}, {17, 3.2, 0}, {21, 3, -10}, {23, 3.15, -11},
            {27, 3.4, 2}, {30, 3.2, 6}
        };
        Start = Offset;
        Age = 0;
        Step = Index;
        Target = FVector2D::ZeroVector;
        if (!Step) return;
        for (int I = 1; I < UE_ARRAY_COUNT(Path); ++I)
        {
            const auto& A = Path[I-1];
            const auto& B = Path[I];
            if (Step > B.Round) continue;
            const double T = double(Step - A.Round) / (B.Round - A.Round);
            Target = FVector2D(FMath::Lerp(A.Up, B.Up, T) * Profile.Rotation.Pitch,
                               FMath::Lerp(A.Right, B.Right, T) * Profile.Rotation.Yaw)
                     * FMath::Clamp(Profile.CameraFraction, 0.f, 1.f);
            break;
        }
    }

    void Advance(float Dt)
    {
        if (Age >= ResetSeconds) return;
        Age += Dt;
        const double Rise = FMath::SmoothStep(0., .095, Age);
        const double Relax = FMath::SmoothStep(.17, ResetSeconds, Age);
        Offset = (Start + (Target - Start) * Rise) * (1. - Relax);
    }

    FVector2D Offset = FVector2D::ZeroVector;
private:
    double Age = ResetSeconds;
    uint8 Step = 0;
    FVector2D Start = FVector2D::ZeroVector, Target = FVector2D::ZeroVector;
};

// The weapon keeps its immediate mechanical impulse. The camera and shot
// direction share a softer response, independent of mouse input.
struct FOperatorRecoil
{
    void Kick(const FCaliberBallisticsData& Profile, double Side)
    {
        Mechanical.Kick(Profile, Side);
        // Response = (x/3)^3 exp(3-x), x = Rate * seconds. Unit peak at
        // x=3, with zero starting velocity and acceleration. Match the old
        // spring's integral e/Omega until the comfort limit. Even for fast
        // weapon recovery, spread the camera rise over at least 60 ms.
        constexpr double E = 2.718281828459045;
        constexpr double RateScale = 6.0 * E * E / 27.0;
        Rate = FMath::Min(3.0 / 0.060, RateScale * FMath::Clamp(Profile.Frequency, 1.f, 100.f));
        const double Gain = FMath::Clamp(Profile.CameraFraction, 0.f, 1.f);
        Drive += FVector2D(Profile.Rotation.Pitch, Side * Profile.Rotation.Yaw) * (Gain * RateScale * E);
    }

    void Advance(float Dt)
    {
        Spray.Advance(Dt);
        Mechanical.Advance(Dt);
        if (Dt <= 0 || Rate == 0) return;

        // Exact integration of four cascaded stages, including overlapping shots.
        const double X = Rate * Dt;
        const double Decay = FMath::Exp(-X);
        const double HalfSquare = X * X * 0.5;
        View = (View + Rise * X + Transfer * HalfSquare + Drive * (HalfSquare * X / 3.0)) * Decay;
        Rise = (Rise + Transfer * X + Drive * HalfSquare) * Decay;
        Transfer = (Transfer + Drive * X) * Decay;
        Drive *= Decay;
        if (View.IsNearlyZero(1.e-7) && Rise.IsNearlyZero(1.e-7) &&
            Transfer.IsNearlyZero(1.e-7) && Drive.IsNearlyZero(1.e-7))
        {
            Drive = Transfer = Rise = View = FVector2D::ZeroVector;
            Rate = 0;
        }
    }

    FTransform Weapon() const { return Mechanical.Weapon(); }
    FCarbineSpray Spray;
    FRotator Camera() const { return FRotator(View.X + Spray.Offset.X, View.Y + Spray.Offset.Y, 0); }

private:
    FGroundedRecoilSpring Mechanical;
    FVector2D Drive = FVector2D::ZeroVector, Transfer = FVector2D::ZeroVector;
    FVector2D Rise = FVector2D::ZeroVector, View = FVector2D::ZeroVector;
    double Rate = 0;
};
