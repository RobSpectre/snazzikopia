#pragma once

// Footprints: which prints exist, how long they last and what ground takes
// them. Plain C++, so tests/snaz_tracks.cpp can check it without Unreal.
// SnazTracks.cpp draws them for ASnazCity::Stamp.
#include <algorithm>
#include <cmath>
#include <cstdint>

class ASnazCity;
class UMaterialInterface;

enum class ETrack : std::uint8_t { Boot, Paw, Snake, Tyre };

namespace SnazTracks
{
    inline constexpr int Kinds=4, Most=320;
    // Boots, paws, lengths of snake and lengths of tyre. A trail never grows
    // past this. The newest print takes the place of the oldest.
    inline constexpr int Slots[Kinds]={160,Most,80,160};
    inline constexpr double Life=25., Fade=1.5, Pass=.25;

    // Prints are made in order, so the ones that are due to go are always the
    // first few after Oldest.
    struct Ring
    {
        int Size=0, Oldest=0, Live=0;
        double Born[Most]={};
        int Stamp(double Now)
        {
            const int Slot=(Oldest+Live)%Size;
            if (Live==Size) Oldest=(Oldest+1)%Size;
            else ++Live;
            Born[Slot]=Now;
            return Slot;
        }
        // Calls Show(slot, size) for each print that is shrinking, and lets go
        // of the ones that are gone.
        template<class T> void Age(double Now,T&& Show)
        {
            for (int I=0, All=Live; I<All; ++I)
            {
                const int Slot=(Oldest+I)%Size;
                const double Left=std::clamp(1.-(Now-Born[Slot]-Life)/Fade,0.,1.);
                if (Left>=1.) break;
                Show(Slot,Left);
                Born[Slot]=Left>0.?Born[Slot]:-1.e9;
            }
            while (Live && Born[Oldest]<-1.e8) { Oldest=(Oldest+1)%Size; --Live; }
        }
    };

    // Metres, east and south like src/world.js.
    struct Area { double West, East, North, South; };
    inline bool Inside(const Area& A,double East,double South)
    {
        return East>A.West && East<A.East && South>A.North && South<A.South;
    }
    // Swept, paved, frozen or indoors. tests/city_life.test.js compares this
    // list with the ground that src/world.js lays.
    inline constexpr Area Hard[]={
        // Crosstown streets, the two avenues and the road to Queens.
        {-33.5,33.5,11.7,16.3}, {-33.5,30.45,-20.3,-15.7}, {-33.5,33.5,-38.3,-33.7},
        {-.15,4.15,-46,-10}, {-20.15,-15.85,-46,-10}, {57.1,62.9,-33,21}, {49,69,-30.9,-25.1},
        // Brandy Library, the winter garden, the pond, the putting green
        // and Liberty's star.
        {-16.4,-5.6,-12.9,-6.3}, {-33.5,-22.5,12.5,20.4}, {-14.5,.5,-67,-59}, {-65,-41,42,60},
        {-52.5,-43.5,7.5,16.5},
        // The bridges.
        {-14,0,36.2,43.8}, {14.2,21.8,-78,-72}, {25.2,32.8,-78,-72}, {35,49,-31.8,-24.2},
        {56.2,63.8,21,35}, {13.2,20.8,21,35}, {-25.2,-20.8,21,35}, {-43,-35,9.8,14.2},
        // Surf Avenue, the boardwalk, Luna Park and the Cyclone.
        {0,78,35,62.1}, {78,155,-6,63.2}, {155,195,-6,148}
    };
    inline bool OnSand(double East,double South) { return East>0. && East<155. && South>62.; }
    inline bool Hardened(double East,double South)
    {
        for (const Area& A : Hard) if (Inside(A,East,South)) return true;
        return false;
    }
    inline constexpr Area Lot={30.5,45.5,-19.5,-4.5};

    // Somebody was here first. Trails that are there from the start, from one
    // place to another.
    struct Trail { ETrack Kind; double East, South, ToEast, ToSouth; };
    inline constexpr Trail Trails[]={
        {ETrack::Boot,-9.9,6.5,-10.7,-2.8}, {ETrack::Boot,-9.2,-4,-9.3,1.6}, {ETrack::Boot,-24.3,3.6,-24,10.6},
        {ETrack::Boot,8,4,14,9}, {ETrack::Paw,9.9,-7.3,10.4,-2.4}, {ETrack::Paw,21,-4,15.4,-1.2},
        {ETrack::Paw,1,-63,3,-58}, {ETrack::Boot,-10,-51,-9.4,-54.6},
        {ETrack::Boot,-33,54,-29,44},
        // North Moore Street, up to the carpet with the heart in it.
        {ETrack::Boot,-11,-3.3,-11,-6.1},
        // And home again from the snow angels.
        {ETrack::Paw,-9.2,-55.2,-6.6,-52.4}, {ETrack::Paw,-2.6,-55.2,-.4,-51.6}, {ETrack::Boot,-12.2,-52.3,-13.4,-49.4}
    };

    // Prints the trails above and four snow angels into the ground.
    void Lay(ASnazCity& City,UMaterialInterface* Paint);
}
