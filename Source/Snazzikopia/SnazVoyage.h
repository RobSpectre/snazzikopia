#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

// How the ferry and the elevated train get about. A closed line of points is
// followed by distance, evenly or with stops. Everything is a function of the
// clock, so a frame may be skipped and nothing drifts. Centimetres and
// seconds, north then east. No Unreal in here, tests/snaz_voyage.cpp runs it.
namespace SnazVoyage
{
    struct Spot { double North=0., East=0.; };
    struct Route
    {
        std::vector<Spot> Points;
        std::vector<double> Arc;            // distance at each point, then the whole lap
        struct Call { double At, Wait; };   // where it stands, and for how long
        std::vector<Call> Calls;
        double Speed=100., Ease=2.;

        bool Set(std::vector<Spot> Line,double InSpeed)
        {
            Points=std::move(Line);
            Speed=std::abs(InSpeed);
            Arc.assign(1,0.);
            for (size_t I=0; I<Points.size(); ++I)
            {
                const Spot& A=Points[I];
                const Spot& B=Points[(I+1)%Points.size()];
                Arc.push_back(Arc.back()+std::hypot(B.North-A.North,B.East-A.East));
            }
            return Points.size()>2 && Lap()>1. && Speed>0.;
        }
        double Lap() const { return Arc.back(); }

        Spot On(double S) const
        {
            S=std::fmod(S,Lap());
            if (S<0.) S+=Lap();
            const size_t I=std::min(size_t(std::upper_bound(Arc.begin(),Arc.end(),S)-Arc.begin()),Points.size())-1;
            const Spot& A=Points[I];
            const Spot& B=Points[(I+1)%Points.size()];
            const double F=(S-Arc[I])/std::max(1.e-6,Arc[I+1]-Arc[I]);
            return {A.North+(B.North-A.North)*F,A.East+(B.East-A.East)*F};
        }
        // Radians from north towards east, smoothed over the length of a hull.
        double Heading(double S,double Reach=150.) const
        {
            const Spot Front=On(S+Reach), Back=On(S-Reach);
            return std::atan2(Front.East-Back.East,Front.North-Back.North);
        }

        // One leg between two calls: gather way, run, and come gently to rest.
        struct Leg { double Length, Gain, Time; };
        Leg Run(size_t From) const
        {
            const double A=Calls[From].At, B=Calls[(From+1)%Calls.size()].At;
            const double Length=B>A ? B-A : B-A+Lap();
            const double Gain=std::min(Ease,std::sqrt(Length*Ease/Speed));
            const double Top=Speed*Gain/Ease;
            return {Length,Gain,Length/Top+Gain};
        }
        double Period() const
        {
            if (Calls.empty()) return Lap()/Speed;
            double T=0.;
            for (size_t I=0; I<Calls.size(); ++I) T+=Calls[I].Wait+Run(I).Time;
            return T;
        }
        double Travelled(double Time) const
        {
            if (Calls.empty()) return std::fmod(Time,Period())*Speed;
            Time=std::fmod(Time,Period());
            for (size_t I=0; I<Calls.size(); ++I)
            {
                if (Time<Calls[I].Wait) return Calls[I].At;
                Time-=Calls[I].Wait;
                const Leg L=Run(I);
                if (Time<L.Time)
                {
                    const double Top=Speed*L.Gain/Ease, Rate=Top/L.Gain, Left=L.Time-Time;
                    if (Time<L.Gain) return Calls[I].At+.5*Rate*Time*Time;
                    if (Left<L.Gain) return Calls[I].At+L.Length-.5*Rate*Left*Left;
                    return Calls[I].At+.5*Top*L.Gain+Top*(Time-L.Gain);
                }
                Time-=L.Time;
            }
            return Calls.front().At;
        }
    };

    // Between three and four claps a second. True while the flippers meet.
    inline bool Clapped(double Time)
    {
        return Time>=0. && std::fmod(Time,.27)<.12;
    }
}
