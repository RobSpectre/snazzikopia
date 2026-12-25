#pragma once

#include "SnazCity.h"
#include "SnazMesh.h"
#include "Components/StaticMeshComponent.h"

namespace SnazShopWardrobe
{
    inline const TCHAR* Name(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("Snow Day");
        case 1: return TEXT("Encore");
        case 2: return TEXT("Midnight Gala");
        default: return TEXT("Original");
        }
    }

    // Each outfit is a whole sculpted Snazzica from outfits() in
    // src/snazzica.js, with the joints and pivots of the original.
    inline const TCHAR* Figure(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("hero-snow");
        case 1: return TEXT("hero-encore");
        case 2: return TEXT("hero-gala");
        default: return TEXT("hero");
        }
    }

    // Changes her clothes by changing the mesh on every joint. Poses, blinks
    // and anything attached to her stay as they are. INDEX_NONE undresses to
    // the original. A joint missing from Cast.bin keeps what it wears.
    inline void Wear(int32 Index, const FSnazRig& Rig)
    {
        for (const auto& Joint : Rig.Joints)
            if (auto* Skin = Cast<UStaticMeshComponent>(Joint.Value))
                if (auto* Mesh = SnazMesh::Find(FName(*FString::Printf(TEXT("%s/%s"),Figure(Index),*Joint.Key.ToString()))))
                    Skin->SetStaticMesh(Mesh);
    }
}
