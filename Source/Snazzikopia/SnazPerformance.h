#pragma once
#include "CoreMinimal.h"

class ASnazController;

// The handheld settings are a renderer budget, independent of input layout
// and window dimensions. Both profiles play the same city and simulation.
namespace SnazQuality
{
    inline bool Handheld()
    {
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("SnazHandheld"));
        return Enabled;
    }
    void Apply(bool bMeasuring);
    inline int32 Segments(bool Pipe,double Radius)
    {
        if (!Handheld()) return Pipe?10:(Radius>12.?20:12);
        if (Pipe) return 8;
        return Radius>18.?16:(Radius>5.?10:8);
    }
}

struct FSnazBenchmark
{
    bool Enabled=false;
    int32 Pass=0, Frame=0;
    double Last=0.;
    TArray<double> FrameTimes;
    FString Report;
    void Tick(ASnazController& PC);
};
