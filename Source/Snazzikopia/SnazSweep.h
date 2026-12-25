#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

class USceneComponent;
struct FSnazPart;
namespace SnazMesh { struct FGeometry; }

// A tube built from a dedicated joint's ordered centre samples. Identical
// cross sections are shared by the moving cat tails and the static coils.
class FSnazSweep
{
public:
    void Init(USceneComponent* Limb,const TArray<FSnazPart>& Samples);
    static void BuildStatic(const TArray<FSnazPart>& Samples,SnazMesh::FGeometry& Out);
    void Update(USceneComponent* Limb,const TArray<FVector>& Centers);

private:
    static constexpr int32 Sides=16;
    FVector2D Circle[Sides];
    TArray<double> Radii;
    TArray<FVector> Vertices,Normals;
    TArray<FProcMeshTangent> Flow;
    void Skin(const TArray<FSnazPart>& Samples,bool bFur,SnazMesh::FGeometry& Out);
    void Pose(const TArray<FVector>& Centers);
};
