#pragma once

// The evening's rules, without any Unreal types, so tests/snaz_evening.cpp
// can check them.
namespace SnazEvening
{
    // The journal keeps one bit per ornament. The last is the bare hook on
    // the festive tree, which only counts once she is back in Tribeca.
    constexpr int Ornaments=10, Hook=Ornaments-1, AllOrnaments=(1<<Ornaments)-1;
    constexpr int Prizes=7, AllPrizes=(1<<Prizes)-1;
    // Molly's list has six bits. Then: every box ticked, and confession heard.
    constexpr int Needs=6, AllNeeds=(1<<Needs)-1, Finished=1<<6, Confessed=1<<7, AllList=255;
    // Two bits each for six neighbours, and ten notes on the gate.
    constexpr int Favors=6, AllFavors=(1<<2*Favors)-1, Notes=10;

    inline int Count(int Bits)
    {
        int Total=0;
        for (unsigned B=unsigned(Bits); B; B&=B-1) ++Total;
        return Total;
    }
    // A journal from elsewhere can hold anything. Never refuse it.
    inline int Masked(int Value,int Bits) { return Value<0 ? 0 : Value&Bits; }
    inline int Clamped(int Value,int Most) { return Value<0 ? 0 : Value>Most ? Most : Value; }
    // Only a finished list can be marked finished.
    inline int List(int Value)
    {
        const int Bits=Masked(Value,AllList);
        return (Bits&AllNeeds)==AllNeeds ? Bits : Bits&~Finished;
    }

    // How far along a favour is. Hearing the ask is agreeing to it.
    enum Favor { Unasked, Promised, Done, Thanked };
    inline int FavorAt(int Bits,int I) { return I<0 || I>=Favors ? int(Thanked) : Bits>>2*I&3; }
    // One step on, and only from the step it is really at.
    inline int Step(int Bits,int I,int From)
    {
        return I>=0 && I<Favors && From>=Unasked && From<Thanked && FavorAt(Bits,I)==From ? Bits+(1<<2*I) : Bits;
    }
    // The first keepsake is the cats' tree. The others follow the favours, and
    // whoever has been thanked has hers, whatever else the journal says.
    inline int Earned(int Bits)
    {
        int Out=0;
        for (int I=0; I<Favors; ++I) if (FavorAt(Bits,I)==Thanked) Out|=1<<(I+1);
        return Out;
    }

    // Deals up to 32 lines without repeating one until all have been heard.
    // Fits says which of them somebody present could say right now.
    struct Deck
    {
        unsigned Heard=0;
        template<class F> int Deal(int Size,unsigned Dice,F&& Fits)
        {
            int Ready=0;
            for (int I=0; I<Size; ++I) Ready+=!(Heard>>I&1u) && Fits(I);
            if (!Ready) return -1;
            int Pick=int(Dice%unsigned(Ready));
            for (int I=0; I<Size; ++I)
                if (!(Heard>>I&1u) && Fits(I) && Pick--==0)
                {
                    Heard|=1u<<I;
                    return I;
                }
            return -1;
        }
        bool Spent(int Size) const { return Count(int(Heard))>=Size; }
    };

    // What one neighbour says next. Line 0 is their hello, and the favour comes
    // up the second time. After that nothing is repeated until all of it has
    // been heard, and then an open favour is mentioned once more.
    struct SmallTalk
    {
        static constexpr int Ask=100, Thanks=101;
        unsigned Heard=0;
        int Last=-1;
        int Next(int Size,int Favor,bool bMayAsk,unsigned Dice) const
        {
            const bool bRound=Count(int(Heard))>=Size;
            if (Favor==Done) return Thanks;
            if (Heard && bMayAsk && (Favor==Unasked || (Favor==Promised && bRound && Last!=Ask))) return Ask;
            if (!(Heard&1u)) return 0;
            Deck Cards;
            Cards.Heard=!bRound ? Heard : Last>=0 && Last<Size && Size>1 ? 1u<<Last : 0u;
            return Cards.Deal(Size,Dice,[](int){return true;});
        }
        void Said(int Pick,int Size)
        {
            Last=Pick;
            if (Pick<0 || Pick>=Size) return;
            if (Count(int(Heard))>=Size) Heard=0;
            Heard|=1u<<Pick;
        }
    };

    // How often anybody speaks. Remarks keep fourteen seconds apart, and idle
    // talk about places comes along much less often than that.
    struct Pace
    {
        static constexpr double Gap=14., Soonest=55., Latest=85.;
        double Rest=0., Wander=20.;
        void Tick(double Dt) { Rest-=Dt; Wander-=Dt; }
        bool Open() const { return Rest<=0.; }
        bool Chatty() const { return Open() && Wander<=0.; }
        void Spoke(unsigned Dice)
        {
            Rest=Gap;
            Wander=Soonest+double(Dice%1000u)*(Latest-Soonest)/999.;
        }
    };

    // What matters most is said first: the caper, the list, then the rest.
    enum Rank { Chatter, Event, Chore, Caper };
    // The first of the highest rank that can be said now, or -1.
    template<class R,class F> int Choose(int Size,R&& RankOf,F&& Ready)
    {
        int Best=-1;
        for (int I=0; I<Size; ++I)
            if (Ready(I) && (Best<0 || RankOf(I)>RankOf(Best))) Best=I;
        return Best;
    }

    // Five things taken back within twenty seconds is a cat's idea of fun.
    struct Fuss
    {
        double Times[5]={-100.,-100.,-100.,-100.,-100.};
        int At=0;
        bool Undone(double Now)
        {
            Times[At]=Now;
            At=(At+1)%5;
            return Now-Times[At]<20.;
        }
    };
}
