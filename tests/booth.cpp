// g++ -std=c++17 -Wall -Wextra -pedantic tests/booth.cpp -o /tmp/snaz-booth && /tmp/snaz-booth
#include "../Source/Snazzikopia/SnazBooth.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace SnazBooth;

int main()
{
    using P=Pattern;
    constexpr P List[]={P::Smash,P::Twin,P::Pop,P::Water,P::Pop,P::Water,P::Twin,
                        P::Hoops,P::Hoops,P::Pop,P::Water,P::Twin,P::Twin,P::Smash,P::Hoops};
    for (int Slot=36; Slot<=50; ++Slot)
    {
        assert(Theme(Slot)==List[Slot-36]);
        for (int Round=0; Round<3; ++Round)
        {
            const auto Initial=Sample(Slot,0,0);
            int Hits=0, Run=0, Longest=0, Wait=0, Worst=0;
            bool Left=false, Right=false;
            // A player on a slower machine still has several frames to react.
            constexpr int Hz=30, Frames=30*Hz;
            for (int I=0; I<Frames; ++I)
            {
                const auto F=Sample(Slot,Round,double(I)/Hz);
                assert(F.Twin==Initial.Twin && F.HalfWidth==Initial.HalfWidth);
                assert(std::abs(F.Pointer)+5<=160);
                assert(std::abs(F.Target)+F.HalfWidth+2<=160);
                if (F.Twin) assert(F.Target>F.HalfWidth+2);
                const bool A=std::abs(F.Pointer-F.Target)<=F.HalfWidth;
                const bool B=F.Twin && std::abs(F.Pointer+F.Target)<=F.HalfWidth;
                assert(F.Hit()==(A||B));
                Right|=A;
                Left|=B;
                Hits+=F.Hit();
                Run=F.Hit()?Run+1:0;
                Wait=F.Hit()?0:Wait+1;
                Longest=std::max(Longest,Run);
                Worst=std::max(Worst,Wait);
            }
            assert(Right && (Left==Initial.Twin));
            assert(Longest>=5 && Worst<3*Hz);
            assert(Hits>Frames/10 && Hits<Frames/2);
        }
    }
    std::puts("All 15 booths passed three-round timing, rail and scoring checks.");
}
