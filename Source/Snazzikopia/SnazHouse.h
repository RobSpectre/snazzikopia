#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "SnazHouseRules.h"

class ASnazCity;
class ASnazController;
class ASnazPawn;
class USceneComponent;
struct FSnazBlock;
struct FSnazPiece;

// The placed pieces that do something: lamps, the hearth, record players,
// presents, Ada's dish and the front door. ASnazPawn owns the pieces and says
// when one comes, changes or goes. The rules are in SnazHouseRules.h.
struct FSnazHouse
{
    struct FLive
    {
        FIntVector Cell=FIntVector::ZeroValue;
        FName Id, Use;
        int32 Turn=0;
        uint8 State=0;
        FVector At=FVector::ZeroVector; // the middle of its base
        bool bAboveFree=false;          // a metre of air on top of it
    };
    void Init(ASnazController& Game);
    void Tick(ASnazController& Game,float Dt);
    // What Enter, a click or A would do here. Empty when nothing is in reach.
    FString Prompt(const ASnazController& Game) const;
    // The same for player two, who uses B or numpad 5.
    FString GuestPrompt(const ASnazController& Game,FVector* Spot=nullptr) const;
    bool Touch(ASnazController& Game,bool bGuest=false);
    // A click on a piece. From further away she walks there and then uses it.
    bool Click(ASnazController& Game);
    // Whether there is still a cushion where somebody sits.
    bool HasSeat(FVector Seat) const;
    void Spawned(const FSnazPiece& Piece,const FSnazBlock& Block,USceneComponent* Root);
    void Restyled(const FSnazPiece& Piece);
    void Removed(FIntVector Cell);
    void Cleared();
    // The first piece she ever sets down that does something gets a word.
    void Placed(ASnazController& Game,int32 Before);
    // The cue of the record player nearest to Feet, or nothing.
    FName Record(FVector Feet) const;
    // Everything that does something, and everything a pet can lie on.
    TConstArrayView<FLive> Live() const { return Pieces; }
    // Goes up whenever a piece comes, goes or changes, and at every knock.
    int32 Revision=0;
    // How often a brush has been put to something.
    int32 Painted=0;
    // The door somebody has just knocked on, while it is worth answering.
    const FLive* Answer() const;
    // She has seen who it is. The knocker still has a moment's peace.
    void Answered() { bAnswered=true; }
    // How high the top of a piece is above its own foot.
    double Top(const FLive& Piece) const;
    // Whether the cushion she has belongs to a couch, where there is room.
    bool OnCouch(FVector Seat) const;
    // Which of the pets' wishes are true at this moment, one bit each. Two of
    // them pass too quickly to be seen here: a clean dish and an open present.
    int32 Content(const ASnazController& Game) const;
    // Ada has finished what was in the dish.
    void Emptied(ASnazController& Game,FIntVector Cell);
    bool Smoke(ASnazController& Game);

private:
    struct FShine
    {
        FIntVector Cell=FIntVector::ZeroValue;
        FVector At=FVector::ZeroVector;
        FLinearColor Color, Dyed;
        float Range=0.f, Power=0.f;
        int32 Slot=INDEX_NONE;
        float Share=1.f;
        bool bOn=true, bFire=false, bTinted=false;
    };
    struct FPop
    {
        TWeakObjectPtr<USceneComponent> Root;
        FVector Size;
        float Age=0.f;
    };
    const FLive* Find(const ASnazController& Game,bool bGuest) const;
    const FLive* At(FIntVector Cell) const;
    FString Verb(const FLive& Piece) const;
    FVector Cushion(const FLive& Piece) const;
    bool Taken(const ASnazController& Game,FVector Seat,bool bGuest) const;
    const FLive* Vacant(const ASnazController& Game,const FLive& Wanted,bool bGuest) const;
    bool Use(ASnazController& Game,FIntVector Cell,bool bGuest=false);
    void Switch(FIntVector Cell,uint8 State);
    void Pop(FIntVector Cell);
    void Dark(FShine& Shine);
    void Relight(FVector Feet);
    void Headroom(FIntVector Cell);

    TWeakObjectPtr<ASnazCity> City;
    TWeakObjectPtr<ASnazPawn> Builder;
    TArray<FLive> Pieces;
    TArray<FShine> Shines;
    TArray<FPop> Pops;
    FIntVector Errand=FIntVector::ZeroValue;
    bool bErrand=false, bRelight=false;
    int32 Opened=0, Knocks=0;
    FIntVector Door=FIntVector::ZeroValue;
    double Clock=0., Knocked=-100., Played=-100.;
    int32 Note=0;
    bool bAnswered=false;
    float Rest=0.f, Crackle=0.f;
};
