// c++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/snaz_partner.cpp -o /tmp/snaz-partner && /tmp/snaz-partner
// Rob, standing about. Every curve starts and ends at rest, nothing snaps, and
// whatever he is doing is over before his first step is.
#include "../Source/Snazzikopia/SnazPartnerRules.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace SnazPartnerRules;
using SnazActing::FTurn;
using SnazActing::Pi;

static std::vector<double> Fields(const FPose& P)
{
    std::vector<double> V;
    for (const FTurn& T : {P.Head,P.Left,P.Right}) { V.push_back(T.Pitch); V.push_back(T.Yaw); V.push_back(T.Roll); }
    V.push_back(P.Z);
    return V;
}
static double Gap(const FPose& A,const FPose& B)
{
    const auto X=Fields(A), Y=Fields(B);
    double Most=0.;
    for (size_t I=0; I<X.size(); ++I) { assert(std::isfinite(X[I]) && std::abs(X[I])<90.); Most=std::max(Most,std::abs(X[I]-Y[I])); }
    return Most;
}

int main()
{
    static const char* Names[]={"rub hands","rehearse","look at Jess","proud nod"};
    static_assert(sizeof(Names)/sizeof(*Names)==Acts,"an act without a name");
    for (int A=0; A<Acts; ++A) for (double Toward : {-170.,-30.,0.,55.,120.})
    {
        assert(Gap(Act(A,0.,Toward),FPose{})<1.e-6 && Gap(Act(A,1.,Toward),FPose{})<1.e-6);
        double Fastest=0.;
        FPose Was=Act(A,0.,Toward);
        const double Dt=1./480.;
        for (double T=Dt; T<=Times[A]; T+=Dt)
        {
            const FPose P=Act(A,T/Times[A],Toward);
            Fastest=std::max(Fastest,Gap(P,Was)/Dt);
            assert(std::abs(P.Head.Yaw)<=55. && P.Z>=-1.e-9 && P.Z<=1.41);
            // Nothing here has a mouth to move or a body to throw about.
            assert(P.Jaw==0. && P.Body.Pitch==0. && P.LegL==0. && P.LegR==0.);
            Was=P;
        }
        assert(Fastest>10. && Fastest<420.);
        if (Toward==55.) std::printf("%-13s fastest %4.0f per second\n",Names[A],Fastest);
    }
    // He does find her: straight at her within reach of his neck.
    assert(std::abs(Act(LookAtJess,.5,31.).Head.Yaw-31.)<1.e-6 && std::abs(Act(LookAtJess,.5,-140.).Head.Yaw+55.)<1.e-6);
    // The pause before the laugh is a pause.
    for (double U=.625; U<.65; U+=.002) assert(Gap(Act(Rehearse,U),FPose{})<.01);

    for (int Rate : {20,30,60,120})
    {
        const double Dt=1./Rate;
        // Ten minutes on the lot without a block.
        FIdle Rob;
        Rob.Start(17);
        int Seen[Acts]={}, Last=-1, Count=0;
        double Quiet=0., First=-1., T=0.;
        FPose Was;
        double WasWeight=0.;
        for (int I=0; I<Rate*600; ++I,T+=Dt)
        {
            const int Before=Rob.Habit.Act;
            Rob.Step(Dt,true);
            const int Now=Rob.Habit.Act;
            if (Now>=0 && Before<0)
            {
                if (First<0.) First=T;
                assert(Now!=Last && (Count==0 || Quiet>5.9) && Quiet<11.2);
                Last=Now; ++Seen[Now]; ++Count;
            }
            Quiet=Now<0 ? Quiet+Dt : 0.;
            const FPose P=Rob.Pose(40.)*Rob.Weight();
            // The act is done when it stops: nothing is left to jump back.
            if (Before>=0 && Now<0) assert(Gap(Was*WasWeight,FPose{})<4.);
            Was=Rob.Pose(40.); WasWeight=Rob.Weight();
            Gap(P,FPose{});
        }
        assert(First>4.9 && First<5.2 && Count>45 && Count<75);
        assert(Seen[RubHands] && Seen[Rehearse] && Seen[LookAtJess] && !Seen[ProudNod]);

        // Interrupted at every tenth of every act, he is still again in .15 s.
        for (int A=0; A<Acts; ++A) for (double At=.1; At<1.; At+=.1)
        {
            FIdle R;
            R.Start(3);
            R.Habit.Act=A;
            for (double S=0.; S<At*Times[A]; S+=Dt) R.Step(Dt,true);
            double Gone=0.;
            while (R.Habit.Act>=0) { R.Step(Dt,false); Gone+=Dt; assert(Gone<.4); if (Gone>=.15-1.e-9) assert(Gap(R.Pose(55.)*R.Weight(),FPose{})<1.2); }
            // And he stands for five seconds before he starts on anything else.
            for (double S=0.; S<4.8; S+=Dt) { R.Step(Dt,true); assert(R.Habit.Act<0); }
        }
        // A block, a short wait for his hand, a nod. The next few get none.
        FIdle R;
        R.Start(5);
        int Nods=0;
        for (int Block=0; Block<8; ++Block)
        {
            R.Placed();
            for (double S=0.; S<.38; S+=Dt) R.Step(Dt,false);
            for (double S=0.; S<1.7; S+=Dt) { const int B=R.Habit.Act; R.Step(Dt,true); Nods+=R.Habit.Act==ProudNod && B!=ProudNod; }
        }
        assert(Nods==3 || Nods==2);
        // He walked off before he got round to it, and does it at the next stop
        // or not at all, but never on the move.
        for (int I=0; I<Rate*8; ++I) R.Step(Dt,false);
        R.Placed();
        for (int I=0; I<Rate*3; ++I) { R.Step(Dt,false); assert(R.Habit.Act<0); }
    }
    std::puts("snaz_partner passed");
}
