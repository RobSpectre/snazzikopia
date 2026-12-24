#pragma once

#include "CoreMinimal.h"
#include "SnazGamepad.h"

class ASnazController;
struct FSnazGuestPad;
class USceneComponent;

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
    void Placed(ASnazController& Game,bool bPartner,FVector Spot);
    void Walk(ASnazController& Game,FVector2D Input,float Dt);
    FVector2D Cursor=FVector2D::ZeroVector;
    FVector Feet=FVector::ZeroVector;
    int32 Index=0,Turn=0;
    bool bCanPlace=false,bCanErase=false;
    bool bKeys=false;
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
    float Swing=0.f,Reach=0.f,Clock=0.f;
    FIntPoint LastSize=FIntPoint::ZeroValue;
};
