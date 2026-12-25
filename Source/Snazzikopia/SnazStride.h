#pragma once

// How she gets round things that stand in her way, and how she glides on ice.
// Plain C++, so tests/snaz_stride.cpp can walk her into a wall without Unreal.
#include <algorithm>
#include <cmath>

namespace SnazStride
{
    struct Way { double X=0., Y=0.; };

    // What she remembers from one step to the next while something blocks her.
    struct Memory { double Push=0., Rest=0.; int Side=0; };

    // Everything solid in the city is a box along the two axes. Pressing
    // straight at a flat side leaves nothing to slide along, so look for the
    // nearest end of it and walk round. A tap only rounds a corner she nearly
    // cleared. Holding on for a moment goes round a whole stall.
    constexpr double Corner=42., Growth=2200., Feeler=6.;

    // Go is the wanted velocity direction, at most 1 long. Shut(X,Y) says that
    // she cannot stand there. Far is how long a way round she would take.
    template<class Test>
    Way Round(Way At, Way Go, double Dt, double Far, Memory& M, Test Shut)
    {
        const double Size=std::hypot(Go.X,Go.Y);
        if (Size<.05) { M={}; return Go; }
        const bool North=std::abs(Go.X)>=std::abs(Go.Y);
        const double Major=North?Go.X:Go.Y, Minor=(North?Go.Y:Go.X)/Size;
        const double Ahead=Major>0.?1.:-1.;
        const auto Bad=[&](double Along,double Aside)
        {
            return North ? Shut(At.X+Along*Ahead,At.Y+Aside) : Shut(At.X+Aside,At.Y+Along*Ahead);
        };
        if (!Bad(Feeler,0.))
        {
            // A moment of free road before the choice of side is forgotten.
            if ((M.Rest+=Dt)>.12) M={};
            return Go;
        }
        M.Rest=0.;
        M.Push+=Dt;
        const auto Turned=[&](double Along,double Aside)
        {
            Along*=Ahead;
            return North ? Way{Along*Size,Aside*Size} : Way{Aside*Size,Along*Size};
        };
        const double Lean=Minor>.05?1.:Minor<-.05?-1.:0.;
        // A true diagonal slides along the wall on its own.
        if (std::abs(Minor)>.6 && !Bad(0.,Lean*4.)) return Go;

        const double Reach=std::min(Far,Corner+Growth*std::max(0.,M.Push-.05));
        const auto Find=[&](double Side,double Limit)
        {
            for (double D=4.; D<=Limit; D+=D<40.?4.:8.)
            {
                if (Bad(0.,Side*D)) return 1.e9;
                if (!Bad(Feeler,Side*D) && !Bad(18.,Side*D) && !Bad(34.,Side*D)) return D;
            }
            return 1.e9;
        };
        double Left=Find(-1.,Reach), Right=Find(1.,Reach);
        // Against the way she leans only a small step is welcome, and a side
        // once chosen stays chosen, or she would tremble in the middle.
        if (Lean>0. && Left>Corner && Right<1.e8) Left=1.e9;
        if (Lean<0. && Right>Corner && Left<1.e8) Right=1.e9;
        double Side=0.;
        if (M.Side<0 && Left<1.e8) Side=-1.;
        else if (M.Side>0 && Right<1.e8) Side=1.;
        else if (Left<1.e8 || Right<1.e8) Side=Right<=Left?1.:-1.;
        M.Side=int(Side);
        if (Side!=0.) return Turned(.3,Side*.95);
        // No way round. A slight angle still slides along at a fair pace.
        if (Lean!=0. && !Bad(0.,Lean*4.)) return Turned(.4,Lean*std::max(.5,std::abs(Minor)));
        return Go;
    }

    // Share of the gap to the wanted speed that closes in one step. On ice she
    // coasts, and the last slow bit ends quickly instead of creeping on.
    inline double Grip(bool Ice,bool Pushing,double Dt,double Speed=1000.)
    {
        return 1.-std::exp(-(!Ice ? 22. : Pushing ? 2.6 : Speed<60. ? 5. : 1.15)*Dt);
    }

    // The nearest place to stand on a shore made of rectangles, a little way in.
    template<class Rect,class Test>
    bool Shore(Way At, const Rect* Land, int Num, double Inset, Way& Spot, Test Shut)
    {
        double Best=1.e18;
        for (int I=0; I<Num; ++I)
        {
            const auto& R=Land[I];
            const double GX=std::min(Inset,(R.X1-R.X0)*.5), GY=std::min(Inset,(R.Y1-R.Y0)*.5);
            for (int Ring=0; Ring<14; ++Ring) for (int K=0; K<(Ring?8:1); ++K)
            {
                const double Turn=K*.785398163397448;
                const Way P{std::clamp(At.X+Ring*90.*std::cos(Turn),R.X0+GX,R.X1-GX),
                            std::clamp(At.Y+Ring*90.*std::sin(Turn),R.Y0+GY,R.Y1-GY)};
                const double Range=std::hypot(P.X-At.X,P.Y-At.Y);
                if (Range*Range>=Best || Shut(P.X,P.Y)) continue;
                Best=Range*Range;
                Spot=P;
            }
        }
        return Best<1.e17;
    }
}
