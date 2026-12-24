#pragma once

#include "CoreMinimal.h"

class ASnazCity;
class ASnazPawn;
class USceneComponent;

// Cosmetic street life only. Walkers never add gameplay collision, save
// records or interaction prompts. All scene components belong to the city.
struct FSnazStreetPeople
{
    void Init(ASnazCity* City, ASnazPawn* Player);
    void Tick(float DeltaSeconds);
    // Supply vehicle footprints in centimetres before each Tick.
    void Avoid(FVector Center, float Radius);

private:
    struct FWalker
    {
        TWeakObjectPtr<USceneComponent> Body, Head, Arms[2], Legs[2];
        FVector At = FVector::ZeroVector;
        int32 Goal = 1, Direction = 1;
        double Yaw = 0., Step = 0., Motion = 0., Scale = 1.;
        double Pause = 0., Delay = 0., Look = 0., Phase = 0.;
        double Alarm = 0., WatchYaw = 0., Greet = 0.;
        bool bVisible = false;
    };

    TWeakObjectPtr<ASnazCity> Town;
    TWeakObjectPtr<ASnazPawn> Hero;
    TArray<FWalker> Walkers;
    struct FObstacle { FVector Center; double Radius; };
    TArray<FObstacle> Cars;
    double Time = 0.;
    bool Obstructed(FVector At) const;
    void Spawn(FWalker& W, int32 Index);
    void Advance(FWalker& W, int32 Index, double Dt, FVector Feet);
    void Pose(FWalker& W, int32 Index);
};
