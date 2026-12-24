#include "../Source/Snazzikopia/SnazStreetRules.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace SnazStreetRules;

namespace
{
    // Binary-exact ticks make the cooldown boundary independent of frame jitter.
    constexpr int Hz=32;
    constexpr double Dt=1./Hz;

    void Cruise(Wanted& Heat, int Ticks, bool Stolen, double Speed, bool Trick=false)
    {
        for (int I=0; I<Ticks; ++I)
            assert(!Heat.Step(Dt,Stolen,Speed,Trick));
    }

    double TimeToSecondStar(double Speed, bool Trick)
    {
        Wanted Heat;
        Heat.Theft();
        for (int I=1; I<=10*Hz; ++I)
        {
            assert(!Heat.Step(Dt,true,Speed,Trick));
            if (Heat.Stars==2) return I*Dt;
        }
        return -1.;
    }

    void Pursuit()
    {
        Wanted Heat;
        Cruise(Heat,30*Hz,false,1450,true);
        Cruise(Heat,30*Hz,true,1450,true);
        assert(Heat.Stars==0);

        const double Ordinary=TimeToSecondStar(500,false);
        const double Fast=TimeToSecondStar(1200,false);
        const double Burnout=TimeToSecondStar(0,true);
        assert(Ordinary==9.);
        assert(std::abs(Fast-9./1.35)<=Dt);
        assert(std::abs(Burnout-5.)<=Dt);
        assert(Burnout<Fast && Fast<Ordinary);

        Heat.Theft();
        Cruise(Heat,8*Hz,true,500);
        assert(Heat.Stars==1);
        Heat.Theft();
        Cruise(Heat,2*Hz,true,500);
        assert(Heat.Stars==2); // The previous car's timer didn't carry over.
        Cruise(Heat,90*Hz,true,1200,true);
        Heat.Theft();
        assert(Heat.Stars==6);

        // A purchased kart can do tricks during the cooldown.
        Cruise(Heat,5*Hz-1,false,1450,true);
        assert(Heat.Stars==6);
        Cruise(Heat,1,false,1450,true);
        assert(Heat.Stars==5);
        Cruise(Heat,4*Hz,false,0);
        Heat.Theft();
        Cruise(Heat,2*Hz,false,0);
        assert(Heat.Stars==6); // A fresh theft resets partial cooldown.
        Cruise(Heat,28*Hz,false,0);
        assert(Heat.Stars==0);
    }

    void Impound()
    {
        Wanted Heat;
        Heat.Theft();
        Cruise(Heat,10*Hz,true,0);
        assert(Heat.Stars==1);
        // Moving briefly breaks the consecutive stop. Even a stationary
        // burnout is an active maneuver and must not count as a stop.
        Cruise(Heat,1,true,300);
        Cruise(Heat,4*Hz,true,0);
        Cruise(Heat,40*Hz,true,0,true);
        assert(Heat.Stars==6 && Heat.Stopped==0.);
        Cruise(Heat,2*Hz,true,0);
        bool Caught=false;
        for (int I=0; I<Hz; ++I) Caught|=Heat.Step(Dt,true,0,false);
        assert(Caught && Heat.Stars==0 && Heat.Time==0. && Heat.Escalation==0.);
        Cruise(Heat,15*Hz,true,0);
        Heat.Theft();
        Cruise(Heat,10*Hz,true,0);
        Caught=false;
        for (int I=0; I<2*Hz; ++I) Caught|=Heat.Step(Dt,true,0,false);
        assert(Caught && Heat.Stars==0);
    }

    void BusTrips()
    {
        assert(TripTime(0)==2.25 && TripTime(12)==2.25);
        assert(std::abs(TripTime(120)-6.3)<1.e-10);
        for (double Duration : {TripTime(10),TripTime(120),TripTime(600)})
        {
            auto At=[&](double Fraction){return Progress(Fraction*Duration,Duration);};
            assert(At(-.1)==0. && At(0)==0. && At(1)==1. && At(1.1)==1.);
            assert(std::abs(At(.5)-.5)<1.e-10);
            for (int I=1; I<=1000; ++I)
            {
                const double T=I/1000.;
                assert(At(T)>At(T-.001));
                assert(std::abs(At(T)+At(1.-T)-1.)<1.e-10);
            }
            const double CruiseSpeed=At(.51)-At(.5);
            assert(At(.01)<CruiseSpeed && 1.-At(.99)<CruiseSpeed);
            assert(std::abs(At(.31)-At(.30)-CruiseSpeed)<1.e-10);
            // No sudden velocity jump between the ramp and constant speed.
            for (double T : {.13,.87})
                assert(std::abs(At(T+.0001)-2*At(T)+At(T-.0001))<1.e-7);
        }
    }

    void Interactions()
    {
        // With no stop nearby, a parked car beats an approaching bus.
        // A moving car yields to the bus. A distant parked car is irrelevant.
        struct Nearby { bool Bus,Parked,Car; Intent Expected; };
        constexpr Nearby Cases[]={
            {false,false,false,Intent::Idle}, {false,true,false,Intent::Idle},
            {false,false,true, Intent::Take}, {false,true,true, Intent::Take},
            {true, false,false,Intent::Transit}, {true,true,false,Intent::Transit},
            {true, false,true, Intent::Transit}, {true,true,true, Intent::Take}
        };
        for (const auto& N : Cases)
        {
            assert(Choose(true,false,false,N.Bus,N.Parked,N.Car)==N.Expected);
            assert(Choose(true,false,true,N.Bus,N.Parked,N.Car)==Intent::Transit);
            for (bool AtStop : {false,true})
            {
                assert(Choose(true,true,AtStop,N.Bus,N.Parked,N.Car)==Intent::Exit);
                for (bool Stolen : {false,true})
                    assert(Choose(false,Stolen,AtStop,N.Bus,N.Parked,N.Car)==Intent::Idle);
            }
        }
    }

    void BodyDistance()
    {
        // A stretched limo's bumper can be close even with its center far away.
        auto Limo=[](double X,double Y){return Edge(X,Y,420.,166.);};
        assert(Limo(0,0)==0.);
        for (int X : {-1,1})
        for (int Y : {-1,1})
        {
            assert(Limo(X*209,Y*82)==0.);
            assert(Limo(X*210,Y*83)==0.);
            assert(Limo(X*225,Y*70)==15.);
            assert(Limo(X*190,Y*283)==200.);
            assert(std::abs(Limo(X*240,Y*123)-50.)<1.e-10); // 30 by 40 beyond corner.
        }
        assert(Edge(125,-68,190,136)==30.); // Compact kart, same centimetre units.
    }

    void Obstructions()
    {
        // Centimetres, including the compact kart and full stretched bodies.
        struct Size { double L,W; };
        constexpr Size Fleet[]={{190,136},{236,146},{282,152},{298,160},
                                {306,166},{420,166},{540,208}};
        for (const auto [Length,Width] : Fleet)
        for (int Angle : {0,15,45,90,135,220,315})
        {
            const double Radians=Angle*std::acos(-1.)/180.;
            const double C=std::cos(Radians), S=std::sin(Radians);
            // Synthetic placed blocks stay axis aligned in world space while
            // the vehicle and the longitudinal clearance probes rotate.
            auto Blocked=[&](double X,double Y,double Half)
            {
                return Obstructed(Length,Width,[&](double Ahead,double Radius)
                {
                    const double Dx=std::max(0.,std::abs(X-Ahead*C)-Half);
                    const double Dy=std::max(0.,std::abs(Y-Ahead*S)-Half);
                    return Dx*Dx+Dy*Dy<Radius*Radius;
                });
            };
            assert(!Blocked(0,Length+Width,50));
            assert(!Blocked(-S*(Width*.5+100),C*(Width*.5+100),50));
            for (int U=-8; U<=8; ++U)
            for (int V=-4; V<=4; ++V)
            {
                const double Along=Length*U/16., Across=Width*V/8.;
                const double X=C*Along-S*Across, Y=S*Along+C*Across;
                assert(Blocked(X,Y,.1)); // Thin post anywhere in the body.
                if (std::abs(U)==8 && std::abs(V)==4)
                {
                    // The nearest corner of a one-metre block overlaps this
                    // vehicle corner by only one millimetre on each axis.
                    assert(Blocked(X+std::copysign(49.9,X),Y+std::copysign(49.9,Y),50));
                }
            }
        }
    }
}

int main()
{
    Pursuit();
    Impound();
    BusTrips();
    Interactions();
    BodyDistance();
    Obstructions();
}
