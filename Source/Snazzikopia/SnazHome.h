#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SnazGamepad.h"
#include "SnazPartnerRules.h"
#include "SnazStride.h"

class ASnazController;
class IInputProcessor;
struct FSnazGuestPad;

// Two input streams, one authoritative construction grid. The second builder
// never owns a separate save or changes Snazzica's selected tool or cursor.
struct FSnazHome
{
    static constexpr int MinX=5,MaxX=19,MinY=31,MaxY=45;
    static FVector Center() { return FVector(1200,3800,0); }
    static FIntPoint Min() { return {MinX,MinY}; }
    static FIntPoint Max() { return {MaxX,MaxY}; }
    bool CanJoin(const ASnazController& Game) const;
    bool Join(ASnazController& Game);
    void Leave(ASnazController& Game);
    void Tick(ASnazController& Game,float Dt,bool bLive,const FSnazGuestPad* Guest=nullptr);
    bool Active() const { return Body.IsValid(); }
    bool Edit(ASnazController& Game,bool bErase);
    bool Aim(ASnazController& Game);
    // The piece under his cursor, if it stands on the lot.
    bool Pointed(FIntVector& Cell) const { Cell=Remove; return bCanErase; }
    void Placed(ASnazController& Game,bool bPartner,FVector Spot);
    void Walk(ASnazController& Game,FVector2D Input,float Dt);
    // Rob takes the seat B was pressed for. Any movement gets him up again.
    bool Sit(FVector Seat,double Yaw)
    {
        if (!Active()) return false;
        bSat=true; SeatAt=Seat; SeatYaw=Yaw;
        return true;
    }
    void Stand() { bSat=false; }
    // Where he takes up room, on his feet or on the couch.
    FVector Spot() const { return bSat ? SeatAt : Feet; }
    bool bSat=false;
    FVector SeatAt=FVector::ZeroVector;
    double SeatYaw=0.;
    // His shelf: single pieces he may place, in the order Snazzica sees them.
    // Offset 0 is the piece in his hand, 1 the next one.
    const TArray<int32>& Shelf() const { return Stock; }
    int32 Along(int32 Offset) const;
    void Restock(const ASnazController& Game);
    void Browse(const ASnazController& Game,int32 Pieces);
    void Jump(const ASnazController& Game,int32 Shelves);
    FVector2D Cursor=FVector2D::ZeroVector;
    FVector Feet=FVector::ZeroVector;
    int32 Index=0,Turn=0;
    bool bCanPlace=false,bCanErase=false;
    bool bKeys=false;
    // He walks on I J K L, on a keyboard without a number pad.
    bool bLetters=false;
    float HintTime=0.f;
    FString Hint;
private:
    bool bByJess=false,bByRob=false;
    FIntVector Target=FIntVector::ZeroValue,Remove=FIntVector::ZeroValue;
    SnazPad::Trigger LT,RT;
    SnazPad::Repeat Tools;
    TWeakObjectPtr<USceneComponent> Body,Preview;
    TMap<FName,TWeakObjectPtr<USceneComponent>> Parts;
    int32 GhostIndex=-1,GhostTurn=-1;
    TArray<int32> Stock;
    TSharedPtr<IInputProcessor> Relay;
    SnazStride::Memory Detour;
    float Lap=0.f; // 0 on his feet, 1 in the seat
    float Swing=0.f,Reach=0.f,Clock=0.f,Gait=0.f;
    uint64 Paced=0; // last frame he was walked
    SnazPartnerRules::FIdle Musing;
    SnazActing::FBlink Blink;
    FIntPoint LastSize=FIntPoint::ZeroValue;
};
