#pragma once

#include "CoreMinimal.h"
#include "SnazPartnerRules.h"

// How Rob carries himself. His sculpt and pivots come from src/people/rob.js.
// He faces -X, so a negative pitch swings a limb forward.
namespace SnazPartner
{
    struct FPose
    {
        // Unreal leaves a bare FRotator uninitialised. His left, then his right.
        FRotator Head = FRotator::ZeroRotator;
        FRotator Arms[2] = {FRotator::ZeroRotator, FRotator::ZeroRotator};
        FRotator Legs[2] = {FRotator::ZeroRotator, FRotator::ZeroRotator};
        double Rise = 0.;
    };

    // Step is the stride's phase, Gait eases from 0 standing to 1 walking,
    // Working runs 0 to 1 and back while he sets a block down, and Sit eases
    // to 1 while he is on the couch, with his origin at the top of the cushion.
    inline FPose Pose(double Clock, double Step, double Gait, double Working, double Sit = 0.)
    {
        FPose P;
        const double Stride=30.*Gait*FMath::Sin(Step), Rest=1.-Gait, Breath=FMath::Sin(Clock*3.2);
        P.Rise=1.15*Breath*Rest+FMath::Abs(Stride)*.085;
        P.Legs[0]=FRotator(-Stride,0.,0.);
        P.Legs[1]=FRotator(Stride,0.,0.);
        // Hands that have carried a great many boxes hang a little wide.
        P.Arms[0]=FRotator(.8*Stride,0.,1.5+Breath*Rest);
        P.Arms[1]=FRotator(-.8*Stride-80.*Working,0.,-1.5-Breath*Rest);
        // Between steps he looks the place over, then back at Jess.
        P.Head=FRotator(2.*FMath::Sin(Clock*2.1)+Rest*4.*FMath::Sin(Clock*.7)+9.*Working,
            Rest*15.*FMath::Sin(Clock*.53)*FMath::Abs(FMath::Sin(Clock*.31)),Rest*3.*FMath::Sin(Clock*.9));
        if (Sit>0.)
        {
            // Hips on the cushion, knees over the edge, and one arm along the
            // back in case anybody wants to lean on it.
            const double Up=1.-Sit;
            P.Rise=P.Rise*Up+Sit*(-53.+.5*Breath);
            P.Legs[0]=P.Legs[0]*Up+FRotator(-80.+1.5*FMath::Sin(Clock*.9),0.,0.)*Sit;
            P.Legs[1]=P.Legs[1]*Up+FRotator(-80.,0.,0.)*Sit;
            P.Arms[0]=P.Arms[0]*Up+FRotator(-34.+Breath,0.,6.)*Sit;
            P.Arms[1]=P.Arms[1]*Up+FRotator(-34.+Breath-46.*Working,0.,-6.)*Sit;
            P.Head.Pitch=P.Head.Pitch*Up+Sit*2.*Breath;
        }
        return P;
    }

    // What he gets up to between two blocks, on top of plain standing. Toward
    // is where she is, in degrees from straight ahead of him.
    inline void Idle(FPose& P, const SnazPartnerRules::FIdle& Rob, double Toward)
    {
        const double W=Rob.Weight();
        if (W<=0.) return;
        const auto Turn=[](const SnazActing::FTurn& T){return FRotator(T.Pitch,T.Yaw,T.Roll);};
        const auto Act=Rob.Pose(Toward);
        P.Head=P.Head*(1.-.8*W)+Turn(Act.Head)*W;
        P.Arms[0]=P.Arms[0]*(1.-W)+Turn(Act.Left)*W;
        P.Arms[1]=P.Arms[1]*(1.-W)+Turn(Act.Right)*W;
        P.Rise+=Act.Z*W;
    }
}
