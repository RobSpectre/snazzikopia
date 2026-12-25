#pragma once
#include "SnazCity.h"
#include "SnazVoyage.h"

struct FSnazVoyage;
class ASnazPawn;
class UStaticMesh;

namespace SnazRail
{
    // Arc includes a terminal distance for the closing segment. Callers wrap
    // the query into [0, Arc.Last()) before sampling position, roll or speed.
    inline int32 SegmentAt(const TArray<double>& Arc,double S)
    {
        int32 Left=0, Right=Arc.Num()-1;
        while (Right-Left>1)
        {
            const int32 Mid=Left+(Right-Left)/2;
            if (Arc[Mid]<=S) Left=Mid;
            else Right=Mid;
        }
        return Left;
    }
    // The line a group on the "path" axis follows, or null for all the others.
    TSharedPtr<FSnazVoyage> Chart(const TSharedPtr<FJsonObject>& Group);
}

// How one group travels, such as the ferry on its lap round the harbour.
struct FSnazVoyage
{
    SnazVoyage::Route Route;
    bool bAfloat=true; // turns with the line and rocks a little
};

// Residents of the waterfront: three bears and a duck at a paddling pool, two
// seals on a floe, and whoever took the ferry. They are sculpted in
// src/shoreprops.js, listed in City.json under "shore", and rest off screen.
struct FSnazShore
{
    void Load(ASnazCity& City,ASnazPawn* Player,const TSharedPtr<FJsonObject>& Data);
    void Tick(ASnazCity& City,float Dt);
    static bool Smoke(const ASnazCity& City);

private:
    struct FGuest
    {
        FName Kind;
        TWeakObjectPtr<UStaticMeshComponent> Body;
        FVector Home=FVector::ZeroVector;
        double Yaw=0., Turn=0.;
        // The seals hold their flippers apart in one and together in the other.
        UStaticMesh* Rest=nullptr;
        UStaticMesh* Open=nullptr;
        UStaticMesh* Shut=nullptr;
    };
    TArray<FGuest> Guests;
    TWeakObjectPtr<USceneComponent> Floe;
    TWeakObjectPtr<ASnazPawn> Hero;
    FVector Pool=FVector::ZeroVector, Ice=FVector::ZeroVector;
    double Time=0., Clapping=-1., Applause=0., Dared=0.;
    int32 Heard=0;
    // The elevated 7. It used to be cut away with its viaduct, and still
    // leaves the picture whenever it would run between her and the lens.
    TWeakObjectPtr<USceneComponent> Train;
    FBox Cars=FBox(ForceInit);
    // The slices of the city it runs on. Without them it would hang in the air.
    TArray<int32> Deck;
    bool bAside=false;
    void Clear(const ASnazCity& City);
    void Bears(ASnazCity& City,bool bFree);
    void Seals(ASnazCity& City,bool bFree,double Dt);
};
