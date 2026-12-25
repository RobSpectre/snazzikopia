#pragma once

#include "SnazActingRules.h"

// What Rob does with himself while he stands and looks at the house. It has no
// words, and it never will have. Free of the engine for tests/snaz_partner.cpp.
namespace SnazPartnerRules
{
    using SnazActing::FPose;

    enum { RubHands, Rehearse, LookAtJess, Rare, ProudNod=Rare, Acts };
    inline constexpr double Times[Acts]={2.2,3.4,2.4,1.1};

    // Hanging arms and a level head are zero. Toward is where she is, in degrees
    // from straight ahead.
    inline FPose Act(int Which,double U,double Toward=0.)
    {
        using namespace SnazActing;
        FPose P;
        const double T=U*Times[Which<0 || Which>=Acts ? 0 : Which];
        if (Which==RubHands)
        {
            // It is cold out, and there is a house to finish.
            const double On=Window(U,.02,.17,.80,.97), Rub=6.*std::sin(2.*Pi*5.*T)*Window(U,.16,.24,.76,.84);
            P.Left={-50.*On+Rub,0.,-41.*On};
            P.Right={-50.*On-Rub,0.,41.*On};
            P.Head={5.*On,0.,2.*On};
            P.Z=On;
        }
        else if (Which==Rehearse)
        {
            // Three beats of a joke to nobody, a pause for effect, and it gets him.
            const double Tell=Window(U,.02,.12,.50,.62), Laugh=Window(U,.655,.71,.90,.985);
            const double Beats=Window(U,.13,.17,.175,.225)+Window(U,.25,.29,.295,.345)+Window(U,.37,.41,.415,.465);
            P.Right={-40.*Tell-7.*Beats,0.,-14.*Tell-4.*Beats};
            P.Head={6.*Beats-9.*Laugh,-9.*Tell,3.*Laugh};
            P.Left={-9.*Laugh,0.,-5.*Laugh};
            P.Right=P.Right+FTurn{-9.,0.,5.}*Laugh;
            P.Z=.7*(1.-std::cos(2.*Pi*5.*T))*Laugh;
            P.Smile=Window(U,.68,.70,.90,.92);
        }
        else if (Which==LookAtJess)
        {
            const double On=Window(U,.03,.22,.78,.97);
            P.Head={1.5*On,Clamp(Toward,-55.,55.)*On,(Toward<0. ? 5. : -5.)*On};
        }
        else if (Which==ProudNod)
        {
            const double On=Window(U,.03,.24,.74,.97), Nod=Window(U,.32,.48,.52,.70);
            P.Left={-14.*On,0.,26.*On};
            P.Right={-14.*On,0.,-26.*On};
            P.Head={10.*Nod-3.*On,0.,0.};
        }
        return P;
    }

    // Something after five seconds of standing about, then every six to eleven,
    // and never the same thing twice running. A step or a block ends it at once.
    struct FIdle
    {
        SnazActing::FHabit Habit;
        double Proud=0., Since=100.;

        void Start(uint32_t Seed) { *this=FIdle{}; Habit.Start(Seed,6.,11.); Habit.Wait=5.; }
        // A block is in. He looks at it once his hand is back, now and then.
        void Placed() { if (Since>6.) Proud=.35; }
        void Step(double Dt,bool bFree)
        {
            Since+=Dt;
            if (!bFree && Habit.Act<0) Habit.Wait=std::max(Habit.Wait,5.);
            if (Proud>0. && bFree && Habit.Act<0 && (Proud-=Dt)<=0.)
            {
                Proud=0.; Since=0.;
                Habit.Act=ProudNod; Habit.Time=0.; Habit.bCut=false;
                return;
            }
            const int Last=Habit.Last;
            Habit.Step(Dt,bFree,Rare,Times,6.,11.);
            // Only the ones on the list count as the last one.
            if (Habit.Last>=Rare) Habit.Last=Last;
        }
        double Weight() const { return Habit.Weight; }
        FPose Pose(double Toward) const { return Habit.Act<0 ? FPose{} : Act(Habit.Act,Habit.Along(Times),Toward); }
    };
}
