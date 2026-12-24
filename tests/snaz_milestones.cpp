#include "../Source/Snazzikopia/SnazMilestones.h"
#include "../Source/Snazzikopia/SnazGamepad.h"

#include <cassert>
#include <vector>

int main()
{
    using namespace SnazMilestones;
    // Every old journal value must still point at the same conversation.
    // Visiting a place early, or keeping stamps on replay, never advances it.
    static_assert(Count==10 && Finished==12);
    constexpr int Numbers[]={0,1,2,3,4,5,6,7,8,9,0,10,0};
    constexpr int Punched[]={0,0,1,2,3,4,5,6,7,8,9,9,10};
    for (int Step=0; Step<=Finished; ++Step)
    {
        assert(Number(Step)==Numbers[Step]);
        assert(Completed(Step)==Punched[Step]);
        assert(RowStep(Step)==(Step ? Step : ReturnToCats));
        if (Number(Step)) assert(Completed(Step)+1==Number(Step));
    }

    // D-pad targets after map/pin duplicates are filtered. Starting on any
    // unfinished row, Jessica can reach every date, detour and the bus.
    struct Button { int X, Y, Width, Height; };
    std::vector<Button> Buttons;
    for (int I=0; I<LastStop; ++I) Buttons.push_back({639,191+33*I,263,33});
    for (int I=0; I<10; ++I) Buttons.push_back({918,191+33*I,263,33});
    Buttons.push_back({1009,89,172,54});
    Buttons.push_back({1059,13,125,43});
    const int N=int(Buttons.size());
    const auto To=[&](int Start,int Heading)
    {
        return SnazPad::Neighbor(Buttons,N,Start,Heading,[](int){return true;});
    };
    for (int I=0; I<LastStop-1; ++I)
    {
        assert(To(I,2)==I+1 && To(I+1,-2)==I);
        assert(To(I,1)==LastStop+I && To(LastStop+I,-1)==I);
    }
    assert(To(LastStop,-2)==N-2);
    assert(To(N-2,2)==LastStop);
    assert(To(N-2,-2)==N-1);
}
