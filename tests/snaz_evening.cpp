#include "../Source/Snazzikopia/SnazEveningRules.h"

#include <cassert>
#include <cstdio>
#include <set>

using namespace SnazEvening;

int main()
{
    // Bits from an old, new or damaged journal.
    assert(Count(0)==0 && Count(AllOrnaments)==10 && Count(1<<Hook)==1);
    assert(Masked(-1,AllOrnaments)==0 && Masked(1<<20,AllOrnaments)==0 && Masked(0x7fffffff,AllPrizes)==127);
    assert(Clamped(-4,Notes)==0 && Clamped(4,Notes)==4 && Clamped(400,Notes)==10);
    assert(List(Finished)==0 && List(Confessed|Finished|5)==(Confessed|5));
    assert(List(AllNeeds|Finished|Confessed)==(AllNeeds|Finished|Confessed) && List(-8)==0);

    // Favours go one step at a time, and only from the step they are at.
    for (int I=0; I<Favors; ++I)
    {
        int Bits=0;
        assert(FavorAt(Bits,I)==Unasked && Step(Bits,I,Promised)==0 && Step(Bits,I,Done)==0);
        Bits=Step(Bits,I,Unasked);
        assert(FavorAt(Bits,I)==Promised && Step(Bits,I,Unasked)==Bits && Step(Bits,I,Done)==Bits && Earned(Bits)==0);
        Bits=Step(Bits,I,Promised);
        assert(FavorAt(Bits,I)==Done && Earned(Bits)==0);
        Bits=Step(Bits,I,Done);
        assert(FavorAt(Bits,I)==Thanked && Step(Bits,I,Thanked)==Bits && Earned(Bits)==1<<(I+1));
        for (int J=0; J<Favors; ++J) assert(J==I || FavorAt(Bits,J)==Unasked);
    }
    assert(Step(0,-1,Unasked)==0 && Step(0,Favors,Unasked)==0 && FavorAt(0,-1)==Thanked && FavorAt(0,Favors)==Thanked);
    // Whatever a journal holds, it reads as six favours that can be finished.
    for (int Bad : {-1,1<<12,0x7fffffff,-4096,0x5555,0xaaaa})
    {
        int Bits=Masked(Bad,AllFavors);
        for (int I=0; I<Favors; ++I) for (int From : {Unasked,Promised,Done}) Bits=Step(Bits,I,From);
        assert(Bits==AllFavors && (Earned(Bits)|1)==AllPrizes);
    }

    // A neighbour says hello, then asks. Three visits, three lines, and all of
    // it comes round before any of it comes back.
    for (unsigned Seed=0; Seed<50; ++Seed)
    {
        SmallTalk Dot;
        int Favor=Unasked, Before=-1;
        std::set<int> Visits;
        for (int Visit=0; Visit<4; ++Visit)
        {
            const int Said=Dot.Next(3,Favor,true,Seed*31u+Visit*7u);
            assert(Visit!=0 || Said==0);
            assert(Visit!=1 || Said==SmallTalk::Ask);
            assert(Visits.insert(Said).second);
            if (Said==SmallTalk::Ask) Favor=Promised;
            Dot.Said(Said,3);
            Before=Said;
        }
        // Still open: she is reminded, but not every time.
        int Reminders=0;
        for (int Visit=0; Visit<12; ++Visit)
        {
            const int Said=Dot.Next(3,Favor,true,Seed+Visit*11u);
            assert(Said!=Before && (Said==SmallTalk::Ask || (Said>=0 && Said<3)));
            Reminders+=Said==SmallTalk::Ask;
            Dot.Said(Said,3);
            Before=Said;
        }
        assert(Reminders==3);
        Favor=Done;
        assert(Dot.Next(3,Favor,true,Seed)==SmallTalk::Thanks);
        Dot.Said(SmallTalk::Thanks,3);
        for (int Visit=0; Visit<9; ++Visit)
        {
            const int Said=Dot.Next(3,Thanked,true,Seed+Visit);
            assert(Said>=0 && Said<3 && Said!=Before);
            Dot.Said(Said,3);
            Before=Said;
        }
        // Nobody asks before the date has begun, or somebody with no favour.
        SmallTalk Kofi;
        Visits.clear();
        for (int Visit=0; Visit<3; ++Visit)
        {
            const int Said=Kofi.Next(3,Visit%2 ? int(Unasked) : FavorAt(0,-1),false,Seed+Visit);
            assert(Said<3 && Visits.insert(Said).second);
            Kofi.Said(Said,3);
        }
    }

    // Nobody repeats a line until every line has been heard.
    for (int Size : {1,2,5,32})
    {
        Deck Cards;
        std::set<int> Heard;
        for (int I=0; I<Size; ++I)
        {
            assert(!Cards.Spent(Size));
            const int Pick=Cards.Deal(Size,unsigned(I*7919+13),[](int){return true;});
            assert(Pick>=0 && Pick<Size && Heard.insert(Pick).second);
        }
        assert(Cards.Spent(Size) && Cards.Deal(Size,3,[](int){return true;})==-1);
    }
    // Someone who isn't there is skipped, and keeps the line for later.
    Deck Cards;
    assert(Cards.Deal(3,8,[](int I){return I==2;})==2);
    assert(Cards.Deal(3,8,[](int I){return I==2;})==-1);
    assert(Cards.Deal(3,8,[](int I){return I!=1;})==0);
    assert(Cards.Deal(3,8,[](int){return true;})==1);

    // Two evenings of standing about. Remarks stay fourteen seconds apart, talk
    // about places at least fifty-five, and the first comes within a minute.
    for (bool bBusy : {false,true})
    {
        Pace Beat;
        double Last=-100., First=-1.;
        int Said=0;
        for (double T=0.; T<3600.; T+=.05)
        {
            Beat.Tick(.05);
            if (!(bBusy ? Beat.Open() : Beat.Chatty())) continue;
            assert(T-Last>=(bBusy ? 13.9 : 54.9));
            if (First<0.) First=T;
            Last=T;
            ++Said;
            Beat.Spoke(unsigned(Said*7919));
        }
        assert(First<60. && Said>40);
        if (!bBusy) assert(Said<66);
    }

    // The caper before the list before small talk, and first come first served.
    const int Ranks[]={Event,Chore,Caper,Caper};
    const auto Rank=[&](int I){return Ranks[I];};
    assert(Choose(4,Rank,[](int){return true;})==2);
    assert(Choose(4,Rank,[](int I){return I<2;})==1);
    assert(Choose(4,Rank,[](int){return false;})==-1 && Choose(0,Rank,[](int){return true;})==-1);

    // Four undos are building. The fifth within twenty seconds is a game.
    Fuss Paw;
    for (double T : {1.,3.,5.,7.}) assert(!Paw.Undone(T));
    assert(Paw.Undone(9.));
    Fuss Slow;
    for (int I=0; I<30; ++I) assert(!Slow.Undone(I*6.));
    std::puts("Evening rules passed");
}
