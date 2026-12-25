#pragma once

#include <algorithm>

// Finds room for a neighbour's speech card. All sizes are in the HUD's own
// units, and nothing here needs Unreal, so tests/snaz_bubble.cpp can check it.
namespace SnazBubble
{
    struct Box
    {
        double L, T, R, B;
        double Shared(const Box& O) const
        {
            return std::max(0.,std::min(R,O.R)-std::max(L,O.L))*std::max(0.,std::min(B,O.B)-std::max(T,O.T));
        }
    };
    // The edge of the card that the tail grows from.
    enum class Tail { Bottom, Left, Right, Top };
    struct Spot { double Left, Top; Tail Side; };

    // Over the hat if it fits, then beside them, then at their feet. The first
    // place that covers no face and no button wins, or else the least bad one.
    inline Spot Place(const Box& Speaker,const Box& Jess,double W,double H,double Width,double Height,bool bWanted,bool bList=false)
    {
        constexpr double Edge=12., Roof=112., Gap=15.;
        const double Strip=bWanted ? 259. : 190.;
        // The panels Play() draws after the card: the date, the pets and the
        // ornaments beside them, Molly's list on the lot, the buttons on the
        // right, and the two docks along the bottom.
        const Box Taken[]={Speaker,Jess,{20,20,465,131},{20,137,247,183},{255,137,341,183},
            {20,190,bList ? 250. : 20.,236},{Width-390,20,Width-20,Strip},
            {20,Height-129,334,Height-20},{Width-334,Height-70,Width-20,Height-20}};
        const double X=(Speaker.L+Speaker.R)*.5, Middle=std::max(Edge,std::min(X-W*.5,Width-W-Edge));
        Spot Best{Middle,std::max(Roof,Speaker.T-H-Gap),Tail::Bottom};
        double Least=1.e12;
        const auto Try=[&](double Left,double Top,Tail Side)
        {
            const Box Card{Left,Top,Left+W,Top+H};
            if (Least<=0. || Card.L<Edge || Card.R>Width-Edge || Card.T<Roof || Card.B>Height-Edge) return;
            double Cost=0.;
            for (const Box& Other : Taken) Cost+=Card.Shared(Other);
            if (Cost<Least) { Least=Cost; Best={Left,Top,Side}; }
        };
        for (double Left : {Middle,std::min(Middle,Width-400.-W),std::max(Middle,475.),std::max(Middle,351.)})
            if (X>=Left && X<=Left+W) Try(Left,Speaker.T-H-Gap,Tail::Bottom);
        const bool bOutward=X>=(Jess.L+Jess.R)*.5;
        for (bool bRight : {bOutward,!bOutward})
            for (double Low : {Speaker.T-6.,136.,188.,Strip+5.})
                if (const double Top=std::max({Roof,Speaker.T-6.,Low}); Top<Speaker.B-28.)
                    Try(bRight ? Speaker.R+Gap : Speaker.L-Gap-W,Top,bRight ? Tail::Left : Tail::Right);
        Try(Middle,Speaker.B+Gap,Tail::Top);
        return Best;
    }
}
