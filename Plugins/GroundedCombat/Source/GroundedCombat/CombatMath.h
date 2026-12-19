#pragma once
#include "CoreMinimal.h"

namespace Grounded
{
    // Exact solution of x'' + 2w x' + w² x = 0.
    inline void Step(FVector4& X, FVector4& V, double W, double Dt)
    {
        const FVector4 C = V + X * W;
        const double E = FMath::Exp(-W * Dt);
        X = (X + C * Dt) * E;
        V = (V - C * (W * Dt)) * E;
    }

    // Convex hull of identical axis-aligned sole rectangles in pawn space.
    // Test both box axes and the normal of the line connecting the feet.
    inline bool Supported(FVector2D P, FVector2D A, FVector2D B, FVector2D Half)
    {
        const FVector2D D = B-A;
        const FVector2D Q = P-(A+B)*.5;
        return FMath::Abs(Q.X) <= Half.X + .5*FMath::Abs(D.X)
            && FMath::Abs(Q.Y) <= Half.Y + .5*FMath::Abs(D.Y)
            && FMath::Abs(D.X*Q.Y-D.Y*Q.X) <= Half.X*FMath::Abs(D.Y)+Half.Y*FMath::Abs(D.X);
    }
}
