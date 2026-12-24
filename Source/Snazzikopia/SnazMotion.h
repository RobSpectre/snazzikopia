#pragma once
#include "SnazCity.h"

namespace SnazRail
{
    // Arc includes a terminal distance for the closing segment. Callers wrap
    // the query into [0, Arc.Last()) before sampling position, roll or speed.
    inline int32 SegmentAt(const TArray<double>& Arc,double S)
    {
        int32 Left=0, Right=Arc.Num()-1;
        while (Right-Left>1)
        {
            const int32 Mid=Left+(Right-Left)/2;
            if (Arc[Mid]<=S) Left=Mid;
            else Right=Mid;
        }
        return Left;
    }
}
