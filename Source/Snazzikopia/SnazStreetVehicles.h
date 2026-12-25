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

    // Sculpted in src/vehicles.js, in this same frame. The first four kinds
    // come in six paints, and sedan paint 5 is the checker cab. Police, bus
    // and karts have one livery each. Bodies never include wheels.
    FName MeshId(int32 Kind, int32 Paint = 0);
    FName WheelId(int32 Kind);

    // A vehicle in the city. With bWheels set it carries four wheels as
    // children, so hide it with propagation and remove it with Scrap().
    USceneComponent* Build(ASnazCity& City, int32 Kind, int32 Paint, FVector Origin, bool bWheels = false);
    // One wheel, attached to its body at the given corner, free to spin about Y.
    USceneComponent* BuildWheel(ASnazCity& City, int32 Kind, int32 Corner, USceneComponent& Body);
    USceneComponent* BuildPole(ASnazCity& City, FVector Origin);
    // Removes a body along with everything attached to it.
    void Scrap(ASnazCity& City, USceneComponent* Body);
}
