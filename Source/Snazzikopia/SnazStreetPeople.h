#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class ASnazCity;
class ASnazPawn;
class USceneComponent;

// Cosmetic street life only. Walkers never add gameplay collision, save
// records or interaction prompts. All scene components belong to the city.
struct FSnazStreetPeople
{
    // What a neighbour is saying to Snazzica, drawn by SnazBubbleHUD.inl.
    struct FSpeech
    {
        FString Name, Line;
        // The top of their hat, and how far that is above the pavement.
        FVector Head = FVector::ZeroVector;
        double Tall = 176.;
        // Hearts runs from 0 to 1 while they rise. Nothing to say, Alpha 0.
        float Alpha = 0.f, Hearts = 0.f;
    };
    // Nullptr unless somebody nearby is talking in this very city.
    static const FSpeech* Speaking(const ASnazCity& City);
    // Nothing that is really drawn stands between the lens and whoever has
    // their feet here. Nobody should talk from behind a building.
    static bool InSight(const ASnazCity& City, const ASnazPawn& Player, FVector Feet, double Tall);

    void Init(ASnazCity* City, ASnazPawn* Player);
    void Tick(float DeltaSeconds);
    // Supply vehicle footprints in centimetres before each Tick.
    void Avoid(FVector Center, float Radius);

private:
    struct FWalker
    {
        TWeakObjectPtr<USceneComponent> Body, Head, Lids, Arms[2], Legs[2];
        FVector At = FVector::ZeroVector;
        int32 Goal = 1, Direction = 1;
        double Yaw = 0., Step = 0., Motion = 0., Scale = 1.;
        double Pause = 0., Delay = 0., Look = 0., Phase = 0.;
        double Alarm = 0., WatchYaw = 0., Greet = 0.;
        double Idle = 0., Chat = 0., Shy = 0., Blink = 0., Love = 0.;
        double Crown = 176., Peek = 0.;
        bool bVisible = false, bSeen = false;
    };

    TWeakObjectPtr<ASnazCity> Town;
    TWeakObjectPtr<ASnazPawn> Hero;
    TArray<FWalker> Walkers;
    struct FObstacle { FVector Center; double Radius; };
    TArray<FObstacle> Cars;
    double Time = 0., Rest = 0.;
    FVector LastFeet = FVector::ZeroVector;
    int32 Speaker = INDEX_NONE;
    // What the speaker is saying, which line of theirs that is, and whether
    // she has had the time to read it.
    FString Said;
    int32 Card = 0;
    bool bHeard = false;
    // Until somebody else may start.
    double Pause = 0.;
    bool Obstructed(FVector At) const;
    void Spawn(FWalker& W, int32 Index);
    void Advance(FWalker& W, int32 Index, double Dt, FVector Feet);
    void Converse(FWalker& W, int32 Index, double Dt, FVector ToPlayer);
    void Pose(FWalker& W, int32 Index, double Dt);
};
