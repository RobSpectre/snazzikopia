#pragma once

#include <algorithm>
#include <cmath>

namespace SnazStreetRules
{
    enum class Intent { Idle, Exit, Transit, Take };
    inline Intent Choose(bool CanUse,bool Stolen,bool AtStop,bool NearBus,bool Parked,bool NearCar)
    {
        if (!CanUse) return Intent::Idle;
        if (Stolen) return Intent::Exit;
        if (AtStop) return Intent::Transit;
        if (NearCar && Parked) return Intent::Take;
        if (NearBus) return Intent::Transit;
        return NearCar?Intent::Take:Intent::Idle;
    }

    inline double Edge(double Forward,double Right,double Length,double Width)
    {
        const double X=std::max(0.,std::abs(Forward)-Length*.5);
        const double Y=std::max(0.,std::abs(Right)-Width*.5);
        return std::hypot(X,Y);
    }

    // No persistent currency penalties. A getaway costs time, an impound
    // costs the stolen vehicle. Purchased karts never enter this state.
    struct Wanted
    {
        int Stars=0;
        double Escalation=0., Cool=0., Stopped=0., Time=0.;
        void Theft()
        {
            Stars=std::min(6,Stars+1);
            Cool=Stopped=Escalation=Time=0.;
        }
        bool Step(double Dt, bool DrivingStolen, double Speed, bool Trick)
        {
            if (!Stars) return false;
            if (!DrivingStolen)
            {
                Stopped=Escalation=Time=0.;
                Cool+=Dt;
                if (Cool>=5.) { --Stars; Cool-=5.; }
                return false;
            }
            Time+=Dt;
            if (Speed>85. || Trick)
                Escalation+=Dt*(Trick?1.8:(Speed>1020.?1.35:1.));
            if (Escalation>=9. && Stars<6) { ++Stars; Escalation-=9.; }
            if (Time>7.-Stars*.55 && Speed<85. && !Trick) Stopped+=Dt;
            else Stopped=0.;
            if (Stopped<5.-Stars*.42) return false;
            *this=Wanted{};
            return true;
        }
    };

    // Cover the entire body with a short row of overlapping clearance tests.
    // The horizontal projection of each slice is bounded even at 45 degrees.
    template<class Test>
    bool Obstructed(double Length,double Width,Test Check)
    {
        const int Slices=std::max(1,int(std::ceil(Length/80.)));
        const double Step=Length/Slices, Radius=std::hypot(Step,Width)*.5;
        for (int I=0;I<Slices;++I)
            if (Check((I+.5)*Step-Length*.5,Radius)) return true;
        return false;
    }
    inline double TripTime(double Metres) { return std::max(2.25,1.3+Metres/24.); }
    inline double Progress(double Seconds, double Duration)
    {
        const double T=std::clamp(Seconds/Duration,0.,1.);
        constexpr double Ramp=.13;
        if (T<Ramp) return T*T/(2.*Ramp*(1.-Ramp));
        if (T>1.-Ramp) return 1.-(1.-T)*(1.-T)/(2.*Ramp*(1.-Ramp));
        return (T-Ramp*.5)/(1.-Ramp);
    }
}
