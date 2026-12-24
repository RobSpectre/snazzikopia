#pragma once

#include "CoreMinimal.h"
#include "SnazPutt.h"

class ASnazController;
class USceneComponent;

class FSnazActivities
{
public:
    void Start(FName Id, ASnazController* PC);
    void Tick(float Dt);
    void Click();
    void Stop();
    bool IsGolf() const { return Mode == TEXT("golf"); }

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
    SnazPutt::Point Cursor() const;
    void DrawAim();
};
