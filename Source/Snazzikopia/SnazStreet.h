#pragma once

#include "CoreMinimal.h"
#include "SnazStreetRules.h"

class ASnazController;
struct FSnazStreetState;

// One local street simulation per game. Owned cars and unlocks stay in Shop.
class FSnazStreet
{
public:
    void Init(ASnazController* Controller);
    void Tick(float DeltaSeconds);
    bool Action(FName Id, int32 Value = 0);
    FString Prompt() const;
    int32 Heat() const;
    bool Stolen() const;
    FString VehicleName() const;
    static constexpr int32 BusCount() { return 8; }
    static FString BusName(int32 Index);
    static FVector BusPosition(int32 Index);
    int32 BusStop() const;
    int32 BusDestination() const;
    bool OnBus() const;
    // She read the list and stayed. Her tools go back in her hands.
    void CloseBus();
    float BusProgress() const;
    // Whether a car on this street is standing on, or driving over, this spot.
    // Snazzica's pets keep off the bonnets.
    bool Occupied(FVector Feet) const;
    // Useful for a map marker or a scripted walk to a parked car.
    FVector NearestCar() const;
private:
    ASnazController* Host = nullptr;
    TSharedPtr<FSnazStreetState> State;
    int32 NearestStop() const;
    int32 ReachableCar(bool bLimitRange) const;
    SnazStreetRules::Intent Context(int32& Target) const;
    void ExitCar(bool bCaught);
    void ExitBus(bool bArrived);
    void OpenBus();
    bool bWasBuilding=false;
    void Ride(int32 Index);
    void TakeCar(int32 Index);
};
