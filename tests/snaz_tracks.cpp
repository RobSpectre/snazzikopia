// c++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/snaz_tracks.cpp -o /tmp/snaz-tracks && /tmp/snaz-tracks
#include "../Source/Snazzikopia/SnazTracks.h"
#include <cassert>
#include <cstdio>
#include <set>

using namespace SnazTracks;

int main()
{
    // Two minutes of walking never uses more than the slots it started with,
    // and every print is gone within 27 seconds.
    for (int Kind=0; Kind<Kinds; ++Kind)
    {
        Ring Prints;
        Prints.Size=Slots[Kind];
        std::set<int> Used, Seen;
        double Now=0., Next=0.;
        for (int Step=0; Step<120*60; ++Step)
        {
            Now=Step/60.;
            for (; Next<=Now; Next+=.24) { const int Slot=Prints.Stamp(Now); assert(Slot>=0 && Slot<Prints.Size); Used.insert(Slot); Seen.insert(Slot); }
            if (Step%15==0) Prints.Age(Now,[&](int Slot,double Size) { assert(Size>=0. && Size<1.); if (Size<=0.) Seen.erase(Slot); });
            assert(Prints.Live<=Prints.Size);
            assert(int(Seen.size())==Prints.Live);
        }
        assert(int(Used.size())<=Prints.Size);
        for (int Step=0; Step<110; ++Step) Prints.Age(Now+Step*.25,[&](int Slot,double Size) { if (Size<=0.) Seen.erase(Slot); });
        assert(Prints.Live==0 && Seen.empty());
        // And the ring starts again without a gap.
        const int First=Prints.Stamp(500.), Second=Prints.Stamp(500.1);
        assert(Second==(First+1)%Prints.Size && Prints.Live==2);
    }
    // A full ring gives up its oldest print, in order.
    Ring Small;
    Small.Size=4;
    for (int I=0; I<9; ++I) assert(Small.Stamp(I)==I%4);
    assert(Small.Live==4 && Small.Born[Small.Oldest]==5.);

    // Prints shrink, they do not pop.
    Ring One;
    One.Size=4;
    One.Stamp(0.);
    double Last=1.;
    for (double T=0.; T<30.; T+=Pass) One.Age(T,[&](int,double Size) { assert(Size<Last && Last-Size<.2); Last=Size; });
    assert(Last==0. && One.Live==0);

    assert(Hardened(0,14) && !Hardened(-6,-54) && Hardened(17,28) && !Hardened(33,66));
    assert(OnSand(33,66) && !OnSand(-6,-54) && !OnSand(33,50));
    assert(Hardened(20,55) && Hardened(60,0) && !Hardened(0,6) && !Hardened(38,-12));
    for (const Trail& T : Trails)
        for (int I=0; I<=10; ++I)
        {
            const double East=T.East+(T.ToEast-T.East)*I/10., South=T.South+(T.ToSouth-T.South)*I/10.;
            assert(!Inside(Lot,East,South));
            assert(!Hardened(East,South));
        }
    std::puts("tracks ok");
}
