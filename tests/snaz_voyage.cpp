// c++ -std=c++17 tests/snaz_voyage.cpp -o /tmp/voyage && /tmp/voyage
#include "../Source/Snazzikopia/SnazVoyage.h"
#include <cstdio>
#include <cstdlib>

static void Check(bool bGood,const char* What) { if (!bGood) { std::printf("FAILED %s\n",What); std::exit(1); } }

int main()
{
    using namespace SnazVoyage;
    // A square of ten metres, followed evenly.
    Route Square;
    Check(!Square.Set({{0,0},{100,0}},100.),"two points are no lap");
    Check(Square.Set({{0,0},{1000,0},{1000,1000},{0,1000}},200.),"a square is one");
    Check(std::abs(Square.Lap()-4000.)<1.e-6 && std::abs(Square.Period()-20.)<1.e-6,"lap and period");
    Check(std::abs(Square.On(1500.).North-1000.)<1.e-6 && std::abs(Square.On(1500.).East-500.)<1.e-6,"half way up the second side");
    Check(std::abs(Square.On(-500.).East-500.)<1.e-6,"backwards from the start");
    Check(std::abs(Square.On(4500.).North-500.)<1.e-6,"and once more round");
    Check(std::abs(Square.Heading(500.))<1.e-6 && std::abs(Square.Heading(1500.)-1.570796)<1.e-4,"north, then east");
    // The heading turns through a corner and never jumps.
    double Last=Square.Heading(0.);
    for (double S=2.; S<=4000.; S+=2.)
    {
        const double Now=Square.Heading(S);
        Check(std::abs(std::remainder(Now-Last,6.283185307))<.05,"a smooth turn");
        Last=Now;
    }
    // Any lap later it is in the same place, which is what lets a frame be skipped.
    for (double T=0.; T<20.; T+=.37)
        Check(std::abs(Square.Travelled(T)-Square.Travelled(T+400.))<1.e-6,"no drift");

    // There and back along one line with three calls.
    Route Rail;
    Check(Rail.Set({{0,0},{1200,0},{2400,0},{1200,0}},500.),"there and back");
    Rail.Calls={{0.,6.},{1200.,5.},{2400.,6.},{3600.,5.}};
    double At=Rail.Travelled(0.), Fastest=0., Still=0., Speed=0.;
    for (double T=.01; T<Rail.Period(); T+=.01)
    {
        const double Now=Rail.Travelled(T), Rate=(Now-At)/.01;
        Check(Rate>=-1.e-6 && Rate<=501.,"forwards, and never over the limit");
        Check(std::abs(Rate-Speed)<=500./2.*.01+1.e-3,"nobody spills a coffee");
        Fastest=std::max(Fastest,Rate);
        Still+=Rate<1.e-9 ? .01 : 0.;
        At=Now;
        Speed=Rate;
    }
    Check(Fastest>450.,"it does get going");
    Check(std::abs(Still-22.)<.2,"every wait is kept");
    int Claps=0;
    bool bWas=false;
    for (double T=0.; T<2.7; T+=.01) { const bool bNow=Clapped(T); Claps+=bNow && !bWas; bWas=bNow; }
    Check(Claps==10 && !Clapped(-1.),"a round of applause");
    std::puts("voyage ok");
}
