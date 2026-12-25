// c++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/snaz_rink.cpp -o /tmp/snaz-rink && /tmp/snaz-rink
#include "../Source/Snazzikopia/SnazRinkRules.h"
#include <cassert>
#include <cstdio>

using namespace SnazRink;

int main()
{
    const Oval Ice;
    // The benches, the marshal and the finish line are on solid ground.
    assert(Inside(Ice,Ice.North,Ice.East));
    assert(Inside(Ice,Ice.North,Ice.East+640.) && !Inside(Ice,Ice.North,Ice.East+660.));
    assert(Inside(Ice,Ice.North-390.,Ice.East) && !Inside(Ice,Ice.North-410.,Ice.East));
    assert(!Inside(Ice,Ice.North+300.,Ice.East+500.));
    assert(!Inside(Ice,5400.,-600.) && !Inside(Ice,5800.,-1000.) && !Inside(Ice,5800.,-500.));

    // Everybody goes round against the clock: north, west, south, east.
    const Spot Top=On(Ice,1.,0.), Side=On(Ice,1.,Pi/2.);
    assert(std::abs(Top.North-6700.)<1.e-6 && std::abs(Side.East+1350.)<1.e-6);
    const struct { double Ring, Speed, Reach, Ahead; } Cast[]={{.8,80.,95.,210.},{.57,150.,62.,160.},{.37,70.,62.,160.},{.16,55.,62.,160.}};
    for (const auto& C : Cast)
    {
        Skater S;
        S.Ring=C.Ring; S.Speed=C.Speed; S.Reach=C.Reach; S.Ahead=C.Ahead;
        // A steady pace on every part of the oval, and nose first.
        for (int I=0; I<60*60; ++I)
        {
            const Spot Was=On(Ice,S.Ring,S.Turn);
            const double Yaw=Heading(Ice,S.Turn);
            assert(!S.Skate(Ice,1./60.,nullptr,0));
            const Spot Now=On(Ice,S.Ring,S.Turn);
            const double Way=std::hypot(Now.North-Was.North,Now.East-Was.East);
            assert(std::abs(Way*60./C.Speed-1.)<.03);
            assert(((Now.North-Was.North)*std::cos(Yaw)+(Now.East-Was.East)*std::sin(Yaw))/Way>.995);
            assert(Inside(Ice,Now.North,Now.East,-20.));
        }
        // They stop for her wherever she stands in their way, once, before
        // they touch her, and go on when she has gone.
        for (int Angle=0; Angle<24; ++Angle)
        {
            Skater T=S;
            const Spot Her=On(Ice,T.Ring,Along(Ice,T.Ring,Angle*Pi/12.,0.));
            T.Turn=Along(Ice,T.Ring,Angle*Pi/12.,-.45*2.*Pi*T.Ring*500.);
            if (T.Blocked(Ice,&Her,1)) continue; // the moose turns on a dinner plate
            int Decided=0;
            double Closest=1.e9;
            for (int I=0; I<60*40; ++I)
            {
                Decided+=T.Skate(Ice,1./60.,&Her,1);
                const Spot Now=On(Ice,T.Ring,T.Turn);
                Closest=std::min(Closest,std::hypot(Now.North-Her.North,Now.East-Her.East));
            }
            assert(Decided==1 && T.Pace==0. && T.bWaiting && T.Waited>5.);
            assert(Closest>(C.Ring>.7 ? 130. : 45.));
            for (int I=0; I<120; ++I) T.Skate(Ice,1./60.,nullptr,0);
            assert(T.Pace==1. && !T.bWaiting && T.Waited==0.);
        }
        // Somebody on the bank does not hold up the traffic.
        const Spot Bench{5800.,-1000.};
        for (int I=0; I<60*60; ++I) assert(!S.Skate(Ice,1./60.,&Bench,1) && S.Pace==1.);
    }

    // Two turns, then nine seconds of modesty.
    assert(Pirouette(0.)==0. && std::abs(Pirouette(1.7)-4.*Pi)<1.e-9 && std::abs(Pirouette(9.)-4.*Pi)<1.e-9);
    for (double T=0.; T<1.6; T+=.05) assert(Pirouette(T+.05)>Pirouette(T));
    std::puts("rink checks passed");
}
