// The rules of the pieces that do something, without Unreal.
#include "../Source/Snazzikopia/SnazHouseRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

using namespace SnazHouse;

int main()
{
    // Every tag of the catalogue, and nothing else.
    assert(Tag("lamp")==EUse::Lamp && Tag("FIRE")==EUse::Fire && Tag("sit")==EUse::Sit && Tag("piano")==EUse::Piano);
    assert(Tag("record")==EUse::Record && Tag("gift")==EUse::Gift && Tag("dish")==EUse::Dish && Tag("knock")==EUse::Knock);
    assert(Tag("")==EUse::None && Tag("None")==EUse::None && Tag("lam")==EUse::None && Tag("lamps")==EUse::None);

    // Switches come round, and a number nobody wrote becomes zero.
    for (EUse Use : {EUse::None,EUse::Lamp,EUse::Fire,EUse::Sit,EUse::Piano,EUse::Record,EUse::Gift,EUse::Dish,EUse::Knock})
    {
        int State=0;
        for (int I=0; I<States(Use); ++I) State=Next(Use,State);
        assert(State==0);
        assert(Known(Use,-1)==0 && Known(Use,States(Use))==0 && Known(Use,255)==0);
        assert(Known(Use,States(Use)-1)==States(Use)-1);
        // As placed, everything looks and shines as it did in older builds.
        assert(Shines(Use,0));
    }
    assert(Next(EUse::Lamp,200)==1);
    assert(!Shines(EUse::Lamp,1) && !Shines(EUse::Fire,1) && Shines(EUse::Record,1) && Shines(EUse::Gift,1));

    assert(std::strlen(Song(0))==0 && std::strlen(Song(Songs+1))==0);
    std::set<std::string> Heard;
    for (int I=1; I<=Songs; ++I) Heard.insert(Song(I));
    assert(int(Heard.size())==Songs && Heard.count("music_date") && States(EUse::Record)==Songs+1);

    // The tune stays inside one hand, ends at home and starts over.
    for (int I=0; I<TuneNotes; ++I) assert(TuneStep(I)>=0 && TuneStep(I)<=7);
    assert(TuneStep(0)==4 && TuneStep(TuneNotes-1)==0 && TuneStep(TuneNotes)==4 && TuneStep(-1)==4);
    assert(TunePitch(0)==1.f && TunePitch(-12)==.5f && TunePitch(7)<1.5f && TunePitch(7)>1.49f);
    assert(States(EUse::Piano)==1);

    // Saves hold these positions.
    assert(DyeColor(1)==0xd73848 && DyeColor(8)==0x3a4a8c && DyeColor(12)==0x3a2d4a);
    assert(DyeColor(0)==0 && DyeColor(13)==0 && KnownDye(12)==12 && KnownDye(13)==0 && KnownDye(-1)==0);

    // In front of her and in reach. Facing is north.
    assert(Near(139,0,0,1,0,Usual) && !Near(141,0,0,1,0,Usual));
    assert(Near(70,115,0,1,0,Usual) && !Near(40,115,0,1,0,Usual) && !Near(-120,0,0,1,0,Usual));
    // Right beside her is near enough without turning, but what she looks at wins.
    assert(Near(-100,0,0,1,0,Usual) && Rank(-60,0,0,1,0,Usual)>Rank(110,0,0,1,0,Usual));
    assert(Rank(-50,0,0,1,0,Usual)<Rank(110,0,0,1,0,Usual) && Rank(150,0,0,1,0,Usual)<0);
    assert(Near(100,0,160,1,0,Usual) && !Near(100,0,161,1,0,Usual) && !Near(100,0,-61,1,0,Usual));
    assert(Near(-20,0,0,1,0,Usual));
    // Beside a neighbour only what she stands right in front of.
    assert(Near(90,0,0,1,0,Polite) && !Near(100,0,0,1,0,Polite) && !Near(60,60,0,1,0,Polite));
    // Player two reaches all around.
    assert(Near(-150,0,0,1,0,Guest) && !Near(-161,0,0,1,0,Guest));

    // One lamp has all of its light, two still make more than one does, and a
    // whole field of them stays snow.
    assert(Share(Crowd(500))==1. && Crowd(0)==1. && 2*Share(Crowd(200))>1.4 && 9*Share(8*Crowd(200))<3.5);

    assert(Joined(0)==1. && Joined(1)>1. && Joined(3)==Joined(40) && Joined(40)<2.);

    // A fire never goes out and never flares.
    double Low=9., High=0.;
    for (double T=0.; T<60.; T+=.01) { Low=std::fmin(Low,Flicker(T)); High=std::fmax(High,Flicker(T)); }
    assert(Low>=.84-1.e-9 && High<=1.16+1.e-9 && Low<.88 && High>1.12);

    // Presents: always from the list, all of it in turn, and neighbours differ.
    constexpr int Kinds=sizeof(Surprises)/sizeof(*Surprises);
    static_assert(Kinds==10);
    std::set<int> Found;
    for (int I=0; I<10; ++I)
    {
        const int Which=Surprise(12,38,0,I);
        assert(Which>=0 && Which<Kinds);
        Found.insert(Which);
    }
    assert(int(Found.size())==Kinds);
    int Same=0;
    for (int X=-50; X<50; ++X) for (int Y=-50; Y<50; ++Y)
    {
        const int Which=Surprise(X,Y,0,0);
        assert(Which>=0 && Which<Kinds);
        Same+=Which==Surprise(X+1,Y,0,0);
    }
    assert(Same<1500);

    // Eight wishes in any order, each of them once.
    static_assert(Wishes==8 && AllWishes==255);
    for (int Start=0; Start<8; ++Start) for (int Way : {1,3,5,7})
    {
        int Bits=0;
        for (int I=0; I<8; ++I)
        {
            const int Wish=(Start+Way*I)%8, Before=Bits;
            Bits=Granted(Bits,Wish);
            assert(Bits==(Before|1<<Wish) && Bits!=Before && Granted(Bits,Wish)==Bits);
        }
        assert(Bits==AllWishes && NextWish(Bits)==-1);
    }
    // Following the hints gets there too, and an old journal starts at nothing.
    int Hints=0, Steps=0;
    for (int Bits=0; Steps<20 && NextWish(Bits)>=0; ++Steps) { Hints|=1<<NextWish(Bits); Bits=Granted(Bits,NextWish(Bits)); }
    assert(Steps==8 && Hints==AllWishes && NextWish(0)==FleurSill && NextWish(Granted(0,FleurSill))==MollySill);
    assert(KnownWishes(-1)==0 && KnownWishes(1<<20)==0 && KnownWishes(0x7fffffff)==255);
    assert(Granted(0,-1)==0 && Granted(0,8)==0 && Granted(-5,2)==4);

    assert(Pop(-1)==1. && Pop(0)==1. && Pop(.18)==1. && Pop(.09)>1.055 && Pop(.09)<1.0601);
    static_assert(sizeof(Knocks)/sizeof(*Knocks)==sizeof(KnockTone)/sizeof(*KnockTone));
    assert(Knocks[0]==0. && Knocks[1]<Knocks[2] && Knocks[2]<KnockRest);

    // Thirteen pots, each with its own name, and the rinse is number 0.
    std::set<std::string> Pots;
    for (int I=0; I<=Dyes; ++I) { Pots.insert(PotId(I)); Pots.insert(PotName(I)); }
    assert(int(Pots.size())==2*(Dyes+1) && !std::strcmp(PotId(0),"dye_rinse") && !std::strcmp(PotId(1),"dye_cranberry") && !std::strcmp(PotId(12),"dye_ink"));
    assert(!*PotId(13) && !*PotId(-1) && !*PotName(13) && DyeColor(DyeVanilla)==0xffebc4);

    // A pull is a row until it clearly is a floor, and never more than a hundred.
    const auto Is=[](Cells Far,int North,int East) { return Far.North==North && Far.East==East; };
    assert(Is(Pull(0,0),0,0) && Is(Pull(45,-40),0,0) && Is(Pull(400,0),4,0) && Is(Pull(0,-400),0,-4));
    assert(Is(Pull(600,60),6,0) && Is(Pull(-600,-70),-6,0) && Is(Pull(60,600),0,6) && Is(Pull(600,90),6,1));
    assert(Is(Pull(400,200),4,2) && Is(Pull(-400,200),-4,2) && Is(Pull(300,-300),3,-3));
    for (int North=-40; North<=40; ++North) for (int East=-40; East<=40; ++East)
    {
        const Cells Far=Pull(North*100.,East*100.);
        const int A=std::abs(Far.North)+1, B=std::abs(Far.East)+1;
        assert(A*B<=PullMost && Far.North*North>=0 && Far.East*East>=0 && std::abs(Far.North)<=std::abs(North));
        if ((std::abs(North)+1)*(std::abs(East)+1)<=PullMost) assert(Is(Far,North,East));
    }
    assert(Is(Pull(12000,0),99,0) && Is(Pull(5000,100),49,1) && Is(Pull(1500,300),15,3) && Is(Pull(3000,300),24,3));

    // A table stands on a rug, a cube and a deck keep to the grid, a wreath hangs.
    assert(Rests(100,100,0,75,100,true,true) && Rests(76,76,0,94,100,false,true) && Rests(100,100,0,3,100,false,false));
    assert(Rests(89,100,8,94,100,true,true) && Rests(100,100,0,100,100,true,true));
    assert(!Rests(100,100,0,100,100,true,false) && !Rests(100,100,0,50,50,true,false));
    assert(!Rests(25,88,6,94,100,false,true) && !Rests(4,90,3,94,100,false,true) && !Rests(12,100,50,88,100,false,false));

    // A room of five by five, walls two high, a flat roof, and a way out in the
    // middle of the north wall with a lintel over it. She stands in the middle.
    const auto House=[](int X,int Y,bool& bWall)
    {
        if (X<-3 || X>3 || Y<-3 || Y>3) return 0.;
        const bool bEdge=X==-3 || X==3 || Y==-3 || Y==3;
        bWall=bEdge && !(X==3 && Y==0);
        return 200.;
    };
    const Room Home=Room::Around(House);
    assert(Home.Cells==26 && Home.Lid==200. && Home.Has(2,2) && Home.Has(3,0) && !Home.Has(3,1) && !Home.Has(4,0));
    const double Climb=1./std::tan(37.*3.14159265358979/180.);
    for (int Turn=0; Turn<4; ++Turn)
    {
        // The way to the lens, seen from above.
        const double Yaw=(-45.+90.*Turn)*3.14159265358979/180., SX=-std::cos(Yaw)*Climb, SY=-std::sin(Yaw)*Climb;
        int Gone=0;
        for (int X=-3; X<=3; ++X) for (int Y=-3; Y<=3; ++Y)
        {
            assert(Home.Hides(X,Y,200,300,SX,SY)); // the roof
            const bool bEdge=std::abs(X)==3 || std::abs(Y)==3;
            if (!bEdge) { assert(!Home.Hides(X,Y,0,100,SX,SY) && !Home.Hides(X,Y,100,200,SX,SY)); continue; }
            if (X==3 && Y==0) continue;
            const bool bNear=(std::abs(X)==3 && X*SX>0.) || (std::abs(Y)==3 && Y*SY>0.);
            const bool bFar=(std::abs(X)!=3 || X*SX<0.) && (std::abs(Y)!=3 || Y*SY<0.);
            for (double Low : {0.,100.})
            {
                const bool bHides=Home.Hides(X,Y,Low,Low+100,SX,SY);
                if (bFar) assert(!bHides);
                if (bNear && std::abs(X)!=std::abs(Y)) assert(bHides);
                // Nothing is left hanging over a gap.
                if (Low==0. && bHides) assert(Home.Hides(X,Y,100,200,SX,SY));
                Gone+=bHides;
            }
        }
        assert(Gone>=20 && Gone<=28);
        // From every cell of the floor the lens is in sight.
        for (int X=-2; X<=2; ++X) for (int Y=-2; Y<=2; ++Y) for (double Z=5; Z<200; Z+=5)
        {
            const int PX=int(std::floor((X*100+SX*Z)/100+.5)), PY=int(std::floor((Y*100+SY*Z)/100+.5));
            if (std::abs(PX)>3 || std::abs(PY)>3 || (std::abs(PX)<3 && std::abs(PY)<3)) continue;
            const double Low=Z<100 ? 0 : 100;
            assert((PX==3 && PY==0) || Home.Hides(PX,PY,Low,Low+100,SX,SY));
        }
        // The house next door stays, and so does the cellar.
        assert(!Home.Hides(-8,8,0,100,0,0) && !Home.Hides(8,8,300,400,0,0) && !Home.Hides(0,0,-100,0,SX,SY));
    }
    // A passage one cell wide loses its near wall too.
    const Room Hallway=Room::Around([](int X,int Y,bool& bWall){bWall=Y!=0; return std::abs(X)>4 || std::abs(Y)>1 ? 0. : 200.;});
    assert(Hallway.Cells==9 && Hallway.Hides(0,1,0,100,0,Climb) && !Hallway.Hides(0,-1,0,100,0,Climb));
    // Under the open sky and on the roof there is no room.
    assert(!Room::Around([](int,int,bool&){return 0.;}).Cells);
    assert(!Room::Around([](int,int,bool&){return 0.;}).Hides(1,0,0,100,1,1));
    // A roof without walls is a room as far as it goes, and no further than her eyes.
    const Room Hall=Room::Around([](int,int,bool&){return 250.;});
    assert(Hall.Cells==Room::Side*Room::Side && Hall.Lid==250.);
    // Most of the ceiling counts, not the low beam she walks in under.
    const Room Beam=Room::Around([](int X,int Y,bool&){return X<0 || X>4 || std::abs(Y)>1 ? 0. : X==0 ? 200. : 300.;});
    assert(Beam.Lid==300. && Beam.Cells==15 && !Beam.Hides(2,0,200,250,0,0) && Beam.Hides(2,0,300,400,0,0));

    struct Point { double V[3]; double operator[](int I) const { return V[I]; } };
    const Point Head{{0,0,150}}, Lens{{-1,-1,1}};
    assert(Between(Head,Lens,Point{{-150,-150,200}},Point{{-50,-50,300}}));
    assert(!Between(Head,Lens,Point{{50,50,0}},Point{{150,150,100}}) && !Between(Head,Lens,Point{{-150,-150,0}},Point{{-50,-50,100}}));
    assert(!Between(Head,Lens,Point{{-150,50,200}},Point{{-50,150,300}}));

    assert(Landing(9.)==1. && Landing(-1.)<.8 && Landing(LandTime*.7)>1. && Landing(LandTime*.7)<1.12);
    std::puts("House rules passed");
}
