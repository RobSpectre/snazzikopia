#pragma once

// The rink in Central Park: where the ice ends and how skaters mind their
// manners. Plain C++ in centimetres, north and east, so tests/snaz_rink.cpp
// can check it without Unreal. SnazRink.cpp puts the skaters on it.
#include <algorithm>
#include <cmath>

namespace SnazRink
{
    inline constexpr double Pi=3.14159265358979;

    struct Oval { double North=6300., East=-700., HalfNorth=400., HalfEast=650.; };
    struct Spot { double North=0., East=0.; };

    inline bool Inside(const Oval& Ice,double North,double East,double Grow=0.)
    {
        const double N=(North-Ice.North)/(Ice.HalfNorth+Grow), E=(East-Ice.East)/(Ice.HalfEast+Grow);
        return N*N+E*E<=1.;
    }
    // Everybody goes round the same way, against the clock from above. Ring is
    // the share of the full oval and Turn the angle from its north end.
    inline Spot On(const Oval& Ice,double Ring,double Turn)
    {
        return {Ice.North+Ring*Ice.HalfNorth*std::cos(Turn),Ice.East-Ring*Ice.HalfEast*std::sin(Turn)};
    }
    // Centimetres along the ring for each radian, and the way it leads there.
    inline double Stretch(const Oval& Ice,double Ring,double Turn)
    {
        return Ring*std::hypot(Ice.HalfNorth*std::sin(Turn),Ice.HalfEast*std::cos(Turn));
    }
    inline double Heading(const Oval& Ice,double Turn)
    {
        return std::atan2(-Ice.HalfEast*std::cos(Turn),-Ice.HalfNorth*std::sin(Turn));
    }
    // The angle a given distance farther along, in steps short enough for the
    // tight ends.
    inline double Along(const Oval& Ice,double Ring,double Turn,double Distance)
    {
        for (int I=0; I<4; ++I) Turn+=Distance*.25/std::max(1.,Stretch(Ice,Ring,Turn));
        return Turn;
    }

    struct Skater
    {
        double Ring=.5, Speed=100., Turn=0.;
        // How much room it needs to the side, and how far ahead it looks.
        double Reach=62., Ahead=160.;
        double Pace=1.; // 1 at full speed, 0 waiting
        double Waited=0.;
        bool bWaiting=false;

        bool Blocked(const Oval& Ice,const Spot* People,int Count) const
        {
            for (double Step=0.; Step<=Ahead+.1; Step+=Ahead*.25)
            {
                const Spot Next=On(Ice,Ring,Along(Ice,Ring,Turn,Step));
                // Somebody who has just been let past does not count.
                const double Way=Step>0. ? Reach : Reach*.6;
                for (int I=0; I<Count; ++I)
                    if (std::hypot(People[I].North-Next.North,People[I].East-Next.East)<Way) return true;
            }
            return false;
        }
        // True in the moment it decides to wait for somebody.
        bool Skate(const Oval& Ice,double Dt,const Spot* People,int Count)
        {
            const bool bWas=bWaiting;
            bWaiting=Blocked(Ice,People,Count);
            Waited=bWaiting ? Waited+Dt : 0.;
            Pace=bWaiting ? std::max(0.,Pace-Dt*2.6) : std::min(1.,Pace+Dt*.8);
            Turn=std::fmod(Along(Ice,Ring,Turn,Speed*Pace*Dt),2.*Pi);
            return bWaiting && !bWas;
        }
    };

    // Two full turns in a second and a half, once in every eleven.
    inline double Pirouette(double Time)
    {
        const double T=std::clamp(std::fmod(Time,11.)/1.7,0.,1.);
        return 4.*Pi*T*T*(3.-2.*T);
    }
}
