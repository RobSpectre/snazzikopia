#pragma once

#include "CoreMinimal.h"

class ASnazCity;

// The paint shelf. A pot is an entry in City->Blocks like any other, so every
// device can reach it, but it colours a piece instead of becoming one. The
// colours and their numbers are in SnazHouseRules.h.
namespace SnazPaint
{
    // Put the pots on the shelf. Before the builder reads a save.
    void Stock(ASnazCity& City);
    // 1 to 12 is a colour, 0 rinses it off and -1 is not a pot at all.
    int32 Pot(FName Id);
}
