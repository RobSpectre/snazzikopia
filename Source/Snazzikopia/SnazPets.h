#pragma once

#include "CoreMinimal.h"
#include "SnazDog.h"
#include "SnazCat.h"
#include "SnazSweep.h"

class ASnazCity;
class ASnazPawn;
class USceneComponent;
struct FSnazRig;

class FSnazPets
{
public:
    void SetTail(FName Kind,const TArray<FSnazPart>& Samples,USceneComponent* Limb);
    void Animate(ASnazCity& City, ASnazPawn& Hero, FSnazRig& Rig, float Dt, bool bVisible);
    double Stroking() const { return Dog.Scratch; }
    bool Waiting() const { return bInvite && Dog.Waiting && !bPet; }
    void Request() { bPet=true; }
    FVector Head=FVector::ZeroVector;
private:
    struct FBrush
    {
        FSnazSweep Mesh;
        TArray<FVector> Rest,Pose;
        double LastUpdate=-1.;
        void Curl(USceneComponent* Limb,double Time,double Motion,bool bMolly,bool bNear);
    };
    FBrush Brushes[2];
    struct FStride
    {
        FVector At=FVector::ZeroVector;
        double Facing=0., Phase=0., Motion=0., Blocked=0.;
        bool bArrived=false,bLive=false;
        void Move(ASnazPawn& Hero,FVector Target,double Speed,double Dt,bool bDog);
    };
    FStride Walk[3];
    SnazCat::State Cats[2];
    SnazDog::State Dog;
    TWeakObjectPtr<USceneComponent> Toy;
    bool bPet=false,bInvite=false;
    double ToyRoll=0.;
};
