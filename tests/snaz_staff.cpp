#include "../Source/Snazzikopia/SnazStaffRules.h"

#include <cassert>
#include <cstdio>

using namespace SnazStaff;

int main()
{
    assert(Who("staff-bartender")==Bartender && Who("staff-marshal")==Marshal && Who("staff-new")==Anybody && Who("")==Anybody);
    assert(Move("slide")==Slide && Move("scamper")==Scamper && Move("step")==Step && Move("")==Step);

    // Nobody jumps, whatever they are doing and however fast the game runs.
    // Rates are per second: a head can turn quickly, a body cannot.
    for (int Who=0; Who<=Anybody; ++Who)
        for (int Mode=0; Mode<4; ++Mode)
            for (double Rate : {30.,60.,120.})
            {
                double Work=1., Heed=0., Talk=0.;
                FPose Last=Pose(EWho(Who),0.,Work,Heed,Talk);
                for (int I=1; I<int(40*Rate); ++I)
                {
                    const double Time=I/Rate, Ease=1.-std::exp(-5./Rate);
                    const bool Busy=Mode==0 || (Mode==3 && std::fmod(Time,6.)<3.);
                    Work+=((Busy ? 1. : 0.)-Work)*Ease;
                    Heed+=((Busy ? 0. : 1.)-Heed)*Ease;
                    Talk+=((!Busy && (Mode==2 || std::fmod(Time,2.6)<1.4) ? 1. : 0.)-Talk)*Ease;
                    const FPose P=Pose(EWho(Who),Time,Work,Heed,Talk);
                    const auto Near=[&](double A,double B,double Speed,double Most)
                    {
                        assert(std::isfinite(A) && std::fabs(A)<=Most);
                        assert(std::fabs(A-B)<=Speed/Rate+.01);
                    };
                    Near(P.Lift,Last.Lift,75.,12.); Near(P.Lean,Last.Lean,90.,20.); Near(P.Turn,Last.Turn,90.,20.); Near(P.Roll,Last.Roll,120.,20.);
                    Near(P.Nod,Last.Nod,330.,45.); Near(P.Look,Last.Look,1000.,60.); Near(P.Tip,Last.Tip,200.,30.); Near(P.Neck,Last.Neck,45.,8.);
                    for (int S=0; S<2; ++S)
                    {
                        Near(P.Raise[S],Last.Raise[S],660.,150.);
                        Near(P.Out[S],Last.Out[S],420.,70.);
                    }
                    Near(P.Jaw,Last.Jaw,20.,1.001);
                    assert(P.Jaw>=0.);
                    Last=P;
                }
            }

    // Every way of getting there starts at the post, ends at the mark, never
    // turns back and has both feet on the ground at either end.
    for (EMove Kind : {Step,Scamper,Slide})
    {
        assert(Length(Kind,1.)>=.5 && Length(Kind,9.)<=1.4);
        double Along=0.;
        FTravel Last=Travel(Kind,0.);
        assert(Last.Along<1e-9 && std::fabs(Last.Lift)<1e-9 && std::fabs(Last.Lean)<1e-9 && std::fabs(Last.Stride)<1e-9);
        for (int I=1; I<=600; ++I)
        {
            const FTravel T=Travel(Kind,I/600.);
            assert(T.Along>=Along-1e-12 && T.Along<=1. && T.Along-Along<.02);
            assert(T.Lift>=-1e-9 && T.Lift<=30. && std::fabs(T.Lean-Last.Lean)<3. && std::fabs(T.Roll-Last.Roll)<2.);
            Along=T.Along;
            Last=T;
        }
        assert(std::fabs(Along-1.)<1e-9 && std::fabs(Last.Lift)<1e-6 && std::fabs(Last.Lean)<1e-6);
    }
    std::puts("staff ok");
}
