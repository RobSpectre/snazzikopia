#pragma once

#include "CoreMinimal.h"

class USceneComponent;
struct FSnazPart;

// A tube built from a dedicated joint's ordered centre samples. Identical
// cross sections are shared by the moving cat tails and the static coils.
class FSnazSweep
{
public:
    void Init(USceneComponent* Limb,const TArray<FSnazPart>& Samples);
    static void BuildStatic(USceneComponent* Limb,const TArray<FSnazPart>& Samples);
    void Update(USceneComponent* Limb,const TArray<FVector>& Centers);

private:
    static constexpr int32 Sides=16;
    FVector2D Circle[Sides];
    TArray<double> Radii;
    TArray<FVector> Vertices,Normals;
    void Pose(const TArray<FVector>& Centers);
};
