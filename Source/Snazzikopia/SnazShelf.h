#pragma once

#include "CoreMinimal.h"

class ASnazCity;
class ASnazController;
class ASnazHUD;

// What is on which shelf of the handpurse, and on the belt below it.
// SnazShelfHUD.inl draws both.
struct FSnazShelf
{
    // Everything, Recent, the shelves that have something on them, Kits, Boutique.
    static TArray<FString> Names(const ASnazCity& City);
    // Its place in Names, or -1. "tile-metal" finds Tile & metal.
    static int32 Find(const ASnazCity& City, const FString& Name);
    static TArray<int32> Pieces(const ASnazHUD& HUD, const ASnazCity& City);
    static int32 PerPage(const ASnazController& Game);
    static void Open(ASnazController& Game, const FString& Name, int32 Page = 0);
    // Turn pages, and roll over into the next shelf after the last one.
    static void Flip(ASnazController& Game, int32 Pages);
    static void Step(ASnazController& Game, int32 Shelves);
    // The wheel, the arrows and the number keys. True when the key was for us.
    static bool Keys(ASnazController& Game);

    // The piece on a number key, as a place in City.Blocks.
    static int32 OnBelt(const ASnazController& Game, int32 Slot);
    static bool Kept(const ASnazController& Game, int32 Slot);
    // Slot below zero takes the next one along.
    static void Keep(ASnazController& Game, int32 Index, int32 Slot);
    // A new piece from the shelf moves in where nothing is kept.
    static void Took(ASnazController& Game, int32 Index);
    static void Starter(ASnazController& Game);
    static bool Smoke(ASnazController& Game);
};
