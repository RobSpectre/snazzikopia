// c++ -std=c++17 -Wall -Wextra tests/snaz_pace.cpp -o /tmp/snaz_pace && /tmp/snaz_pace
#include "../Source/Snazzikopia/SnazPace.h"
#include <cassert>
#include <cstdio>

using namespace SnazPace;

// Work at full size in ms. A third of it does not depend on the pixels.
static double Cost(double Full,int Percent) { const double R=double(Percent)/Steps[0]; return Full*(1./3.+2./3.*R*R); }

struct Run { int Changes=0, Percent=0; double Busy=0.; };
static Run Play(Governor& G,double Full,double Seconds)
{
    Run Out;
    for (double T=0.; T<Seconds;)
    {
        Out.Busy=Cost(Full,G.Percent());
        const double Dt=Out.Busy>16.7 ? Out.Busy/1000. : 1./60.;
        Out.Changes+=G.Frame(Dt,Out.Busy);
        T+=Dt;
    }
    Out.Percent=G.Percent();
    return Out;
}

int main()
{
    // A scene that fits is never touched.
    { Governor G; const Run R=Play(G,14.,60.); assert(R.Changes==0 && R.Percent==Steps[0]); }
    // A slow one steps down until it fits, within a few seconds.
    { Governor G; const Run R=Play(G,19.,10.); assert(R.Percent<Steps[0] && R.Busy<=Late); }
    // Hopeless is still bounded.
    { Governor G; const Run R=Play(G,60.,60.); assert(R.Percent==Steps[3] && R.Changes==1); }
    { Governor G(Lowest(1800)); const Run R=Play(G,60.,60.); assert(R.Percent==Steps[Last]); }
    // Never under 600 lines, except in a small window, which stops at 60 percent.
    assert(Steps[Lowest(720)]==60 && Steps[Lowest(1080)]==60 && Steps[Lowest(1440)]==45 && Steps[Lowest(1800)]==38);
    // Two seconds of settling, one of measuring, one step.
    { Governor G; const Run R=Play(G,23.8,4.); assert(R.Changes==1 && R.Busy<=Late+.5); }
    // Sharp again once the heavy place is behind her.
    { Governor G; Play(G,22.,15.); const Run R=Play(G,10.,60.); assert(R.Percent==Steps[0]); }
    // No scene makes it flicker between two steps.
    for (double Full=12.; Full<30.; Full+=.25) { Governor G; Play(G,Full,15.); const Run R=Play(G,Full,300.); assert(R.Changes<=2); }
    // One hitch, a pause or a missing timer changes nothing.
    { Governor G; Play(G,12.,10.); assert(!G.Frame(.4,400.) && !G.Frame(5.,12.) && !G.Frame(.016,0.)); assert(Play(G,12.,20.).Changes==0); }
    std::puts("pace ok");
}
