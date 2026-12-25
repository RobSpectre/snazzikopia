#pragma once

#include "CoreMinimal.h"
#include "SnazCity.h"
#include "SnazLifeRules.h"
#include "UObject/WeakObjectPtr.h"

class ASnazPawn;
class ASnazController;
class UStaticMesh;
class UStaticMeshComponent;
class FJsonObject;

namespace SnazLife
{
    // Whether the street camera shows this spot, or anything within Margin.
    bool InView(const ASnazPawn& Hero, const FVector& At, double Margin);
    // False while tools/profile.py --try snaz.Life=0 measures an empty street.
    bool Awake();
}

// Gulls, pigeons, a raccoon with a system, and snowmen who were not facing
// that way. Everything here reacts to Snazzica and her pets, and never during
// a conversation, a battle or a ride. The rules are in SnazLifeRules.h.
struct FSnazStreetLife
{
    void Load(ASnazCity& City, ASnazPawn* Player, const TSharedPtr<FJsonObject>& Data);
    void Tick(ASnazCity& City, float Dt);
    bool Smoke(const ASnazCity& City) const;

private:
    struct FFlock
    {
        SnazLife::Flock<16> Rules;
        FVector Home=FVector::ZeroVector;
        bool bPigeon=false, bShown=false, bSettled=false;
        struct FSkin
        {
            TWeakObjectPtr<UStaticMeshComponent> Body;
            UStaticMesh* Still=nullptr;
            UStaticMesh* Peck=nullptr;
            double Scale=1.;
        };
        TArray<FSkin> Skins;
        TWeakObjectPtr<UStaticMesh> Wings;
    };
    TArray<FFlock> Flocks;
    void Settle(ASnazCity& City, FFlock& Flock);
    void Birds(ASnazCity& City, const ASnazController& PC, double Dt, bool bCalm);

    SnazLife::Tenant Raccoon;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Cans;
    TWeakObjectPtr<UStaticMeshComponent> Bandit;
    TArray<TWeakObjectPtr<USceneComponent>> Treasure;
    int32 Can=INDEX_NONE;
    double Facing=0.;
    void Rummage(ASnazCity& City, double Dt, bool bCalm);

    struct FMan
    {
        TWeakObjectPtr<UStaticMeshComponent> Body;
        SnazLife::Watcher Rules;
    };
    TArray<FMan> Snowmen;
    int32 Met=0;
    void Watch(ASnazCity& City, double Dt, bool bCalm);

    struct FTree
    {
        TWeakObjectPtr<UStaticMeshComponent> Body;
        FQuat Rest=FQuat::Identity;
        double Age=100., Away=0.;
    };
    TArray<FTree> Trees;
    struct FClump { TWeakObjectPtr<UStaticMeshComponent> Body; FVector At=FVector::ZeroVector, Speed=FVector::ZeroVector; float Age=-1.f, Wait=0.f; };
    TArray<FClump> Clumps;
    int32 Next=0;
    void Brush(ASnazCity& City, double Dt, bool bCalm);

    // What is said once a session, when the ticket line is free.
    TSet<FName> Said;
    struct FWord { FName Once; FString Text; double Wait; };
    TArray<FWord> Words;
    void Remark(FName Once, const TCHAR* Text, double Wait);

    TWeakObjectPtr<ASnazPawn> Hero;
    double Time=0., Poll=0.;
};
