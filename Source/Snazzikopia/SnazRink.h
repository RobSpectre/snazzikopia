#pragma once

#include "CoreMinimal.h"
#include "SnazRinkRules.h"

class ASnazCity;
class ASnazPawn;
class FJsonObject;
class UStaticMeshComponent;

// The hen, the moose, the mole with his chair and the raccoon on the ice
// machine. They only skate while somebody can see them, never collide, and
// wait for Snazzica and her pets.
struct FSnazRink
{
    void Load(ASnazCity& City,ASnazPawn* Player,const TSharedPtr<FJsonObject>& Data);
    void Tick(ASnazCity& City,float Dt);
    bool OnIce(FVector Feet) const;
    // Used by the smoke run: everybody is on the ice and stops for her.
    static bool Smoke(const ASnazCity& City);

private:
    struct FMember
    {
        FName Kind;
        TWeakObjectPtr<UStaticMeshComponent> Body;
        SnazRink::Skater Rules;
        double Phase=0., Slip=0.;
    };
    SnazRink::Oval Ice;
    TArray<FMember> Members;
    TWeakObjectPtr<UStaticMeshComponent> Chair;
    TWeakObjectPtr<ASnazPawn> Hero;
    double Clock=0.;
    bool bRink=false, bAwake=false, bWelcomed=false, bArrived=false;
    bool InSight(const ASnazCity& City) const;
    void Wake(bool bShow);
};
