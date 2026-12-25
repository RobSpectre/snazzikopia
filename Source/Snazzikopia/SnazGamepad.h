#pragma once

#include <cmath>

// Input shaping is shared by the controller and the standalone tests. Keep the
// stick circular so walking diagonally and aiming along an axis feel alike.
namespace SnazPad
{
    struct Stick
    {
        double X, Y;
        bool Active() const { return X!=0. || Y!=0.; }
    };

    inline Stick Shape(double X, double Y)
    {
        const double R=std::sqrt(X*X+Y*Y);
        constexpr double Dead=.16;
        if (R<=Dead) return {0.,0.};
        const double Gain=(R>=1. ? 1. : (R-Dead)/(1.-Dead))/R;
        return {X*Gain,Y*Gain};
    }

    // Unlike movement, a menu step repeats only after a deliberate hold.
    struct Repeat
    {
        int Direction=0;
        float Delay=0.f;
        bool WaitForRelease=false;

        // Opening a panel with the D-pad must not immediately move the
        // selection. A walking stick held on entry also needs to recenter.
        void Enter(int Held)
        {
            Direction=0;
            Delay=0.f;
            WaitForRelease=Held!=0;
        }

        int Step(int Next,float Dt,bool FreshPress=false)
        {
            if (WaitForRelease && Next && !FreshPress) return 0;
            WaitForRelease=false;
            if (Next!=Direction || FreshPress)
            {
                Direction=Next;
                Delay=.36f;
                return Next;
            }
            if (!Next || (Delay-=Dt)>0.f) return 0;
            Delay=.14f;
            return Next;
        }
    };

    struct Trigger
    {
        bool Held=false;
        bool Update(float Value,bool Down,bool Pressed)
        {
            // Some drivers expose both a digital press and an axis for a
            // single pull. One edit per squeeze, even if the events stagger.
            const bool WasHeld=Held;
            Held=Down || Value>(WasHeld ? .15f : .45f);
            return !WasHeld && (Pressed || Held);
        }
    };

    // D-pad directions: -1 left, +1 right, -2 up, +2 down. Prefer controls
    // on the same track but let Jess cross from the shelf into the side list.
    template<typename Controls,typename Predicate>
    int Neighbor(const Controls& Items,int Count,int From,int Direction,Predicate CanVisit)
    {
        if (From<0 || From>=Count || Direction==0) return From;
        const bool Row=Direction==1 || Direction==-1;
        const auto& A=Items[From];
        int Best=From;
        double Cost=1.e30;
        for (int I=0; I<Count; ++I)
        {
            if (I==From || !CanVisit(I)) continue;
            const auto& B=Items[I];
            const double X=B.X-A.X+(B.Width-A.Width)*.5;
            const double Y=B.Y-A.Y+(B.Height-A.Height)*.5;
            const double Along=(Row?X:Y)*(Direction<0?-1.:1.);
            if (Along<=.5) continue;
            const double Across=std::abs(Row?Y:X);
            const double Gap=Across-.5*(Row ? A.Height+B.Height : A.Width+B.Width);
            const double Score=Along+1.65*Across+(Gap>0.?Gap*3.:0.);
            if (Score<Cost) { Cost=Score; Best=I; }
        }
        return Best;
    }
}

struct FSnazGamepad
{
    int Focus=-1;
    SnazPad::Repeat Nav;
    SnazPad::Trigger LT,RT;
    // The trigger that is drawing pieces, -1 left, 1 right.
    int Brush=0;
    float MouseX=0.f,MouseY=0.f;
    bool bMouseKnown=false;
    bool bWaitForNeutral=false;
};
