#pragma once

#include "CoreMinimal.h"

// Sunday Service Kart (models.js, vehicles 3, 2, 0), recut for Snazzica's
// 63 cm hip pivot and sculpted in src/vehicles.js. Local +X is the nose,
// +Y is right, Z=0 is the road.
namespace SnazShopKarts
{
    inline const TCHAR* Name(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("Toyota Prius");
        case 1: return TEXT("Mercedes E63 AMG");
        case 2: return TEXT("Massey Ferguson Combine");
        default: return TEXT("");
        }
    }

    inline double Radius(int32 Index) { return Index == 0 ? 17. : Index == 1 ? 18. : 23.; }

    // Front left, front right, rear left, rear right.
    inline FVector Axle(int32 Index, int32 Corner)
    {
        const double Span = Index == 0 ? 52. : Index == 1 ? 57. : 38.;
        return FVector((Corner < 2 ? Span : -Span) - (Index == 2 ? 9. : 0.),
                       (Corner % 2 ? 1. : -1.) * (Index == 2 ? 46. : 47.), Radius(Index));
    }
}
