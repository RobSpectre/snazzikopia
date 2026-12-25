#pragma once

#include "CoreMinimal.h"
#include "SnazPutt.h"

class ASnazController;
class USceneComponent;
struct FSnazRig;

class FSnazActivities
{
public:
    void Start(FName Id, ASnazController* PC);
    void Tick(float Dt);
    void Click();
    void Putt(SnazPutt::Point Target);
    void Stop();
    // She called it off herself, so somebody says something kind.
    void Leave();
    bool IsGolf() const { return Mode == TEXT("golf"); }
    // The putter in her hands, and both arms up at the finish line. Runs
    // after the city has posed her for the street.
    bool Posing() const { return IsGolf() || Partying(); }
    void Pose(FSnazRig& Rig) const;
    // The finish of the marathon. The game waits for her to enjoy it.
    bool Partying() const { return Reveller != nullptr; }
    void TickParty(float Dt, bool bEnough);
    // Plays the whole round, or runs the whole race, for the smoke test.
    void AutoFinish();
    // The first hole's throne, for anybody who needs one in a picture.
    static void Throne(TArray<struct FSnazPart>& Parts, FVector At);

private:
    ASnazController* Host = nullptr;
    FName Mode = NAME_None;
    TArray<TWeakObjectPtr<USceneComponent>> Props;
    void ClearProps();
    void Finish(const FString& Result);
    USceneComponent* AddProp(const TArray<struct FSnazPart>& Parts, FVector Origin);

    // Marathon
    int32 Gate = 0;
    float Elapsed = 0.f;
    bool bStarted = false;
    double RunLength = 0.0;
    double CompletedDistance = 0.0;
    void CreateGate();
    void TickRace(float Dt);
    FString Clock() const;
    double Miles() const;
    // How close she came to this gate, and when she was last told about it.
    double Closest = 0.0;
    float Warned = -100.f;

    // The party after it
    ASnazController* Reveller = nullptr;
    float Party = 0.f, Closer = 0.f;
    FVector Tape = FVector::ZeroVector, Mark = FVector::ZeroVector;
    FString News;
    void StartParty(ASnazController* PC, const FString& Time, const FString& Note, const FString& Result);
    void EndParty();

    // Mini golf
    int32 HoleIndex = 0;
    int32 Strokes = 0;
    int32 HoleShots = 0;
    float Transition = 0.f;
    double Accumulator = 0.0;
    FVector ReturnSpot = FVector::ZeroVector;
    SnazPutt::Course Green;
    SnazPutt::Ball Ball;
    TWeakObjectPtr<USceneComponent> BallMesh;
    TArray<TWeakObjectPtr<USceneComponent>> Dots;
    void CreateHole();
    void TickGolf(float Dt);
    // Where she stands over the ball, on the green's own axes.
    enum class EMood : uint8 { Calm, Cheer, Shrug };
    TWeakObjectPtr<USceneComponent> Putter;
    SnazPutt::Point Spot, Stance, Way{0,1}, Target;
    double Facing = 0.0, Hop = 0.0, Paces = 0.0, Lift = 0.0;
    float Swing = -1.f, Mooded = 0.f;
    int32 Side = 1;
    EMood Mood = EMood::Calm;
    bool bAsked = false, bStruck = false, bThere = false;
    void Address(SnazPutt::Point Aim);
    void TickPlayer(float Dt);
    void PlacePutter() const;
    SnazPutt::Point Cursor() const;
    void DrawAim();
};
