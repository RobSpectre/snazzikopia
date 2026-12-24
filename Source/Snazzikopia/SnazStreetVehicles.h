#pragma once

#include "SnazCity.h"

// Local centimetres. Origin at road level, +X through the nose, +Y right.
namespace SnazStreetVehicles
{
    enum EKind : int32 { Sedan, SUV, Hatch, Limo, Police, Bus, Prius, AMG, Combine, Count };
    inline bool IsKart(int32 Kind) { return Kind >= Prius && Kind <= Combine; }

    const TCHAR* Name(int32 Kind);
    FVector Size(int32 Kind); // Full length, width and height, excluding riders.
    double Radius(int32 Kind); // Rolling radius of the tire.
    FVector Axle(int32 Kind, int32 Corner); // Front left, front right, rear left, rear right.
    TArray<FSnazPart> Wheel(int32 Kind); // Centered on zero, spins about Y.

    // Pass true for one complete ambient mesh. Otherwise attach four Wheel()
    // meshes at Axle() for independent steering and rolling. Sedan paint 5
    // has the checker-cab fittings. Police and bus use fixed liveries.
    TArray<FSnazPart> Model(int32 Kind, int32 Paint = 0, bool bWheels = false);

    // M14 sign, facing both +X and -X. Ground origin, 28 x 64 x 260 cm.
    TArray<FSnazPart> StopPole();
}
