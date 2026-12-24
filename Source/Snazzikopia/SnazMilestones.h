#pragma once

// A saved step points to the next conversation. The cats host the opening
// and the return to Tribeca. Neither visit spends one of the ten tickets.
// Keep this independent of stamps, which survive a replay and can be earned
// while exploring the city in any order.
namespace SnazMilestones
{
    inline constexpr int Count=10;
    inline constexpr int ReturnToCats=Count;
    inline constexpr int LastStop=ReturnToCats+1;
    inline constexpr int Finished=LastStop+1;

    constexpr int Number(int Step)
    {
        if (Step==LastStop) return Count;
        return Step>0 && Step<ReturnToCats ? Step : 0;
    }

    constexpr int Completed(int Step)
    {
        if (Step>=Finished) return Count;
        if (Step>=ReturnToCats) return Count-1;
        return Step>0 ? Step-1 : 0;
    }

    // Display the cat paw between stops nine and ten. The opening and
    // return share that row, pin and travel action.
    constexpr int RowStep(int Step) { return Step==0 ? ReturnToCats : Step; }
}
