#pragma once

#include "CoreMinimal.h"

class ASnazController;
class USceneComponent;
struct FSnazPart;

// A ride temporarily owns the camera. All the props are ordinary city meshes
// in the existing level, so disembarking never reloads the world.
class FSnazPark
{
public:
    bool Active() const { return Host!=nullptr; }
    void Start(ASnazController* PC, FName Kind, int32 Index=INDEX_NONE);
    void Stop();
    void Tick(float Dt);
    void Click();
    void View();
private:
    ASnazController* Host = nullptr;
    FName Mode, Stamp;
    int32 Slot=INDEX_NONE, Attempts=0, Hits=0, Angle=0;
    float Time=0.f, Timeout=0.f, LastClick=-1.f;
    double Distance=0., Speed=0.;
    FVector Landing=FVector::ZeroVector;
    TArray<TWeakObjectPtr<USceneComponent>> Props;
    USceneComponent* Add(const TArray<FSnazPart>& Parts, FVector Center);
    void Cyclone();
    void Midway();
    void Sideshow();
    void Finish(const FString& Line);
    void Camera(FVector Eye, FVector Target, float Field=62.f, float Roll=0.f);
};
