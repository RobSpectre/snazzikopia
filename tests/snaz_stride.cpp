// c++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/snaz_stride.cpp -o /tmp/snaz-stride && /tmp/snaz-stride
#include "../Source/Snazzikopia/SnazStride.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace
{
    using namespace SnazStride;
    struct Box { double X0,Y0,X1,Y1; };
    struct Walker
    {
        std::vector<Box> City;
        Way At{}, Speed{};
        Memory M{};
        double Far=260.;
        int Turns=0;

        bool Shut(double X,double Y) const
        {
            for (const Box& B : City)
            {
                const double DX=X-std::clamp(X,B.X0,B.X1), DY=Y-std::clamp(Y,B.Y0,B.Y1);
                if (DX*DX+DY*DY<29.*29.) return true;
            }
            return false;
        }
        // The same order of work as ASnazPawn::Simulate.
        void Hold(Way Go,double Seconds,double Pace=420.)
        {
            const double Dt=.01;
            for (double T=0.; T<Seconds; T+=Dt)
            {
                const int Was=M.Side;
                const Way To=Round(At,Go,Dt,Far,M,[&](double X,double Y){return Shut(X,Y);});
                if (Was && M.Side && Was!=M.Side) ++Turns;
                const double Blend=Grip(false,true,Dt);
                Speed.X+=(To.X*Pace-Speed.X)*Blend;
                Speed.Y+=(To.Y*Pace-Speed.Y)*Blend;
                if (!Shut(At.X+Speed.X*Dt,At.Y)) At.X+=Speed.X*Dt;
                if (!Shut(At.X,At.Y+Speed.Y*Dt)) At.Y+=Speed.Y*Dt;
                assert(!Shut(At.X,At.Y));
            }
        }
    };
}

int main()
{
    const Box Stall{100,-150,300,150};
    const Way North{1.,0.};
    {
        // Straight at the middle of a three metre stall: past its front corner
        // within half a second, and on the far side soon after.
        Walker W; W.City={Stall}; W.At={70,10};
        W.Hold(North,.62);
        assert(W.At.X>75. && std::abs(W.At.Y)>170.);
        W.Hold(North,1.);
        assert(W.At.X>330. && W.Turns==0);
    }
    {
        // A tap against a stall must not walk her away from the counter.
        Walker W; W.City={Stall}; W.At={70,10};
        W.Hold(North,.06);
        assert(std::abs(W.At.Y-10.)<8.);
    }
    {
        // A corner she nearly cleared does not even slow her down.
        Walker W; W.City={Stall}; W.At={0,165};
        W.Hold(North,1.);
        assert(W.At.X>330.);
    }
    {
        // The leg of a bridge beside its railing, at a run: one side is shut.
        Walker W; W.City={{100,-44,285,44},{-900,-11,900,11}}; W.At={-200,41};
        W.Hold(North,1.,810.);
        assert(W.At.X>330. && W.At.Y>30.);
    }
    {
        // A house has no way round, so she stops and stands still.
        Walker W; W.City={{100,-900,300,900}}; W.At={60,0};
        W.Hold(North,2.);
        assert(std::abs(W.At.Y)<1. && W.At.X<72.);
        // A stick pushed slightly to one side still slides along the front.
        W.Hold({.97,.24},1.);
        assert(W.At.Y>150.);
    }
    {
        // Diagonals slide along by themselves, and round the end.
        Walker W; W.City={Stall}; W.At={60,0};
        W.Hold({.707,.707},1.2);
        assert(W.At.X>90. && W.At.Y>170.);
        W.At={60,0}; W.M={};
        W.Hold({.8,-.6},1.2);
        assert(W.At.Y<-170.);
    }
    {
        // Her own furniture never leads her far away.
        Walker W; W.City={{100,-50,200,50}}; W.At={70,0}; W.Far=34.;
        W.Hold(North,1.);
        assert(std::abs(W.At.Y)<1.);
        W.At={70,52}; W.M={};
        W.Hold(North,1.);
        assert(W.At.X>230.);
    }
    {
        // A pocket between three walls holds her without trembling.
        Walker W; W.City={{100,-90,200,90},{-100,-90,100,-70},{-100,70,100,90}}; W.At={60,0};
        W.Hold(North,2.);
        assert(std::hypot(W.At.X-71.,W.At.Y)<14. && W.Turns==0);
    }
    {
        // Ice: slow to start and slow to stop, but never for ever.
        double V=0.;
        for (int I=0; I<30; ++I) V+=(420.-V)*Grip(true,true,.01);
        assert(V>150. && V<300.);
        V=420.;
        for (int I=0; I<100; ++I) V-=V*Grip(true,false,.01);
        assert(V>90. && V<200.);
        for (int I=0; I<170; ++I) V-=V*Grip(true,false,.01,V);
        assert(V<3.);
    }
    {
        // Back to the nearest shore, a little way in, and never into a house.
        const Box Land[]={{0,0,1000,1000},{2000,0,3000,1000}};
        Way Spot{};
        const auto Free=[](double,double){return false;};
        assert(Shore({1400,500},Land,2,90.,Spot,Free) && Spot.X==910. && Spot.Y==500.);
        assert(Shore({1700,500},Land,2,90.,Spot,Free) && Spot.X==2090.);
        const auto House=[](double X,double Y){return X>700. && X<1001. && Y>350. && Y<650.;};
        assert(Shore({1400,500},Land,2,90.,Spot,House) && !House(Spot.X,Spot.Y));
        assert(!Shore({1400,500},Land,2,90.,Spot,[](double,double){return true;}));
    }
    std::puts("stride ok");
}
