#pragma once

#include <cmath>

namespace SnazBooth
{
    enum class Pattern { Smash, Twin, Pop, Water, Hoops };

    // Same order as the 15 game counters in luna.js, after the 36 rides.
    constexpr Pattern Theme(int Slot)
    {
        switch (Slot)
        {
        case 37: case 42: case 47: case 48: return Pattern::Twin;
        case 38: case 40: case 45: return Pattern::Pop;
        case 39: case 41: case 46: return Pattern::Water;
        case 43: case 44: case 50: return Pattern::Hoops;
        default: return Pattern::Smash;
        }
    }

    // Every distance is in cm along the same rail. The drawn mint plates
    // and the click test use exactly the same sample, including both lanes.
    struct Frame
    {
        double Pointer = 0, Target = 0, HalfWidth = 30;
        bool Twin = false;
        bool Hit() const
        {
            return std::abs(Pointer-Target)<=HalfWidth ||
                   (Twin && std::abs(Pointer+Target)<=HalfWidth);
        }
    };

    inline Frame Sample(int Slot, int Round, double Time)
    {
        const double Pace=1.+.045*(Slot%4)+.07*Round;
        const double T=Time*Pace+.15*(Slot%7);
        const double Side=Slot%2 ? -1. : 1.;
        switch (Theme(Slot))
        {
        case Pattern::Twin:
            // A steady arcade sweep through two slots that close in each turn.
            return {128.*(1.-2.*std::abs(std::fmod(T,2.)-1.)),86.-14.*Round,23.,true};
        case Pattern::Pop:
        {
            // The player holds a fixed mallet while a prize pops up in five holes.
            constexpr double Holes[]={-112.,56.,0.,112.,-56.,0.};
            const int Hole=int(std::fmod(T/.55,6.));
            return {0.,Side*Holes[Hole],24.,false};
        }
        case Pattern::Water:
            // Two out-of-phase currents occasionally catch up with each other.
            return {115.*std::sin(1.75*T),Side*68.*std::cos(1.35*T),29.,false};
        case Pattern::Hoops:
            // Release at the top of a bounce. Each basket has its own sweet spot.
            return {-(120.-11.*Round)*std::cos(3.45*T),106.-11.*Round,23.,false};
        default:
            // Swing at the middle of the stack, then either edge.
            return {129.*std::sin(2.04*T),Side*(Round==0?0.:Round==1?-64.:64.),32.,false};
        }
    }
}
