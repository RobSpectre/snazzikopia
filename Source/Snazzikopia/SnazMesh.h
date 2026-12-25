#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UProceduralMeshComponent;
class UStaticMesh;
class FStaticMeshRenderData;
struct FSnazPart;

// Real static meshes made while the game runs. They take the renderer's cached
// draw path, carry LODs and can be instanced. Nothing here needs editor data,
// so a packaged build makes exactly the same meshes.
namespace SnazMesh
{
    // The channels the master material reads. Color is the authored sRGB
    // albedo with ambient occlusion in alpha. UV0 is emission and roughness
    // (0 means .8), UV1 is fuzz and detail id. On flat box faces UV2 is the
    // position from the face centre and UV3 the half extents, both in cm along
    // the tangent and bitangent. They are zero on curved and sculpted skins,
    // whose tangent follows the fur.
    struct FVertex
    {
        FVector3f Pos, Normal, Tangent;
        FVector2f UV[4];
        FColor Color;
    };

    struct FGeometry
    {
        TArray<FVertex> Vertices;
        TArray<uint32> Indices;
        void Append(const FGeometry& Other, FVector3f Offset);
    };

    // Baked contact shade. A coarse grid over the still scenery answers how
    // much of the space in front of a vertex is taken up by its neighbours.
    class FContact
    {
    public:
        explicit FContact(const TArray<FSnazPart>& Parts);
        void Shade(FGeometry& Geometry, FVector Origin) const;
    private:
        struct FSolid { FVector3f Center, Half; FQuat4f Rotation; bool bTurned; };
        bool Filled(FVector3f Point) const;
        TArray<FSolid> Solids;
        TArray<int32> First, Entries;
        FVector2f Low=FVector2f::ZeroVector;
        FIntPoint Cells=FIntPoint::ZeroValue;
    };

    // Cook runs on any thread. Finish makes the asset on the game thread, and
    // the caller must hold it in a UPROPERTY or on a component.
    TUniquePtr<FStaticMeshRenderData> Cook(TConstArrayView<const FGeometry*> Lods);
    UStaticMesh* Finish(TUniquePtr<FStaticMeshRenderData> Data, UMaterialInterface* Paint);
    void Section(UProceduralMeshComponent& Mesh, int32 Index, const FGeometry& Geometry);

    // The sculpted cast and props in Content/Data/Cast.bin. Meshes are made
    // the first time they are asked for and shared from then on.
    bool Load(UMaterialInterface* Paint);
    void Unload();
    UStaticMesh* Find(FName Id);
}
