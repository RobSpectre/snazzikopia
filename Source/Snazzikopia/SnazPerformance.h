#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

class ASnazController;

// The handheld settings are a renderer budget, independent of input layout
// and window dimensions. Both profiles play the same city and simulation.
namespace SnazQuality
{
    bool Handheld();
    void Apply(bool bMeasuring);
    inline int32 Segments(bool Pipe,double Radius)
    {
        if (!Handheld()) return Pipe?10:(Radius>12.?20:12);
        if (Pipe) return 8;
        return Radius>18.?16:(Radius>5.?10:8);
    }
}

// Real frame intervals and per-thread cost along a fixed route:
//   -SnazProfile                      every area, one minute with loading
//   -SnazAreas=bowery,walk            only these stops
//   -SnazTry="r.ShadowQuality=0;ShowFlag.Bloom=0,r.SSR.Quality=0"
//                                     then compare each ;-separated group of
//                                     settings (development builds)
struct FSnazBenchmark
{
    bool Enabled=false;
    void Tick(ASnazController& PC);
private:
    enum { Frame, Game, Render, RHI, GPU, Channels };
    int32 Pass=0, Trial=0, Step=0;
    double Last=0.;
    int64 Draws=0, Primitives=0;
    TArray<double> Samples[Channels];
    TArray<FName> Route;
    TArray<FString> Trials;
    TMap<FString,FString> Restore;
    FString Report;
    bool Begin(ASnazController& PC);
    void Arrive(ASnazController& PC);
    void Move(ASnazController& PC,float Dt);
    void Change(ASnazController& PC,const FString& Settings);
    void Write(ASnazController& PC);
    FString Trying() const;
};
