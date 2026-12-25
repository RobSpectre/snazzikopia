#pragma once

#include "CoreMinimal.h"
#include "SnazShopLedger.h"
#include "UObject/WeakObjectPtr.h"

class ASnazController;
class USceneComponent;

class FSnazShop
{
public:
    void Init(ASnazController* Controller);
    void Tick(float Dt);
    bool Action(FName Id, int32 Value = 0);
    FString Prompt() const;
    void Reward(int32 Amount) { Ledger.Earn(Amount); }
    FString Serialize() const;
    void Restore(const FString& Data);
    static FVector Entrance(int32 Index);
    int32 Station() const { return Counter; }
    // Back to where she was when she opened it, still building if she was.
    void Leave();
    int32 Credits() const { return Ledger.Balance; }
    int32 Outfit() const { return Ledger.Wardrobe; }
    int32 Kart() const { return Ledger.Garage; }
    bool Owned(int32 Index, int32 Item) const { return Ledger.Owns(Index, Item); }
    bool IsDriving() const { return Body.IsValid(); }
    static int32 Price(int32 Index, int32 Item) { return FSnazShopLedger::Price(Index, Item); }
    static FString StationName(int32 Index);
    static FString ItemName(int32 Index, int32 Item);
    const FString& Message() const { return Feedback; }

private:
    friend class FSnazStreet;
    ASnazController* Host = nullptr;
    FSnazShopLedger Ledger;
    int32 Counter = 0;
    bool bErrand = false, bWasBuilding = false, bWasFlying = false;
    FVector CameFrom = FVector::ZeroVector;
    FRotator Faced = FRotator::ZeroRotator;
    FString Feedback;
    bool bPlaced = false;
    TWeakObjectPtr<USceneComponent> Body;
    TWeakObjectPtr<USceneComponent> Wheels[4];
    FVector LastPosition = FVector::ZeroVector;
    double Roll = 0., RearRoll = 0., LastHeading = 0., Steering = 0.;
    void PlaceCounters();
    int32 Nearest(bool bWithinReach) const;
    void Open(int32 Index, bool bTravel);
    void Select(int32 Item);
    void AddMaterial(int32 Item);
    void Dress();
    void Park();
    bool Drive();
};
