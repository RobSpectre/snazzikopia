// c++ -std=c++17 -Wall -Wextra -pedantic tests/snaz_gamepad.cpp -o /tmp/snaz-pad && /tmp/snaz-pad
#include "../Source/Snazzikopia/SnazGamepad.h"
#include <cassert>
#include <cstdio>
#include <vector>

static void Sticks()
{
    assert(!SnazPad::Shape(.16,0.).Active());
    assert(!SnazPad::Shape(.1,-.1).Active());
    assert(std::abs(SnazPad::Shape(.58,0.).X-.5)<1.e-6);
    for (int I=0;I<360;++I)
    {
        const double X=std::cos(I*.0174532925), Y=std::sin(I*.0174532925);
        double Prev=0.;
        for (int J=0;J<=125;++J)
        {
            const double R=J*.01;
            const auto Out=SnazPad::Shape(X*R,Y*R);
            const double M=std::hypot(Out.X,Out.Y);
            assert(M+1.e-6>=Prev && M<=1.000001);
            assert(std::abs(X*Out.Y-Y*Out.X)<1.e-6);
            if (R>=1.) assert(std::abs(M-1.)<1.e-6);
            Prev=M;
        }
    }
}

static void Buttons()
{
    // A trigger pull can arrive as a button, as an axis, or as both.
    SnazPad::Trigger RT;
    assert(!RT.Update(.07f,false,false));
    assert(RT.Update(.5f,false,false));
    assert(!RT.Update(1.f,true,true));
    assert(!RT.Update(.2f,false,false) && RT.Held);
    assert(!RT.Update(.14f,false,false) && !RT.Held);
    assert(RT.Update(0.f,true,true));
    assert(!RT.Update(.8f,false,false));
    assert(!RT.Update(0.f,false,false));
    // A quick tap can press and release between two frames.
    assert(RT.Update(0.f,false,true) && !RT.Held);
    assert(!RT.Update(0.f,false,false));

    for (int Hz : {24,30,60,120,144})
    {
        SnazPad::Repeat Nav;
        const float Dt=1.f/Hz;
        assert(Nav.Step(-2,Dt)==-2);
        int Repeats=0;
        for (int Frame=1;Frame<=Hz;++Frame)
            if (Nav.Step(-2,Dt))
            {
                assert(Frame*Dt>=.35f);
                ++Repeats;
            }
        assert(Repeats>=4 && Repeats<=5);
        assert(Nav.Step(2,Dt)==2);
        assert(!Nav.Step(0,Dt));
        assert(Nav.Step(2,Dt)==2);
        // Open Shops, Park or Dex and keep the shortcut held across frames.
        // Nothing should move until the release, even after the repeat delay.
        for (int Shortcut : {1,-2,-1})
        {
            Nav.Enter(Shortcut);
            for (int Frame=0;Frame<Hz;++Frame) assert(!Nav.Step(Shortcut,Dt));
            assert(!Nav.Step(0,Dt));
            assert(Nav.Step(Shortcut,Dt)==Shortcut);
        }
        // A fresh press can navigate even before a held stick recenters.
        Nav.Enter(1);
        assert(!Nav.Step(1,Dt));
        assert(Nav.Step(2,Dt,true)==2);
        assert(!Nav.Step(2,Dt));
        Nav.Enter(0);
        assert(Nav.Step(1,Dt)==1);
    }
}

struct Rect
{
    double X,Y,Width,Height;
};

static void CheckReachable(const std::vector<Rect>& Items,int From)
{
    const int N=static_cast<int>(Items.size());
    std::vector<bool> Seen(N);
    std::vector<int> Pending={From};
    Seen[From]=true;
    while (!Pending.empty())
    {
        const int I=Pending.back();
        Pending.pop_back();
        for (int Dir : {-2,-1,1,2})
        {
            const int J=SnazPad::Neighbor(Items,N,I,Dir,[](int){return true;});
            assert(J>=0 && J<N);
            if (Seen[J]) continue;
            Seen[J]=true;
            Pending.push_back(J);
        }
    }
    for (bool Reachable : Seen) assert(Reachable);
}

static void Focus()
{
    // The left sidebar is more densely packed than the piece grid.
    for (int Count=1;Count<=15;++Count)
    {
        std::vector<Rect> Catalog;
        for (int I=0;I<12;++I) Catalog.push_back({20,92.+I*38.,177,34});
        for (int I=0;I<Count;++I) Catalog.push_back({235.+I%5*172,90.+I/5*157,164,148});
        CheckReachable(Catalog,12);
    }
    // Three station tabs, three corresponding item buttons, and the option
    // to put on Snazzica's original outfit again.
    std::vector<Rect> Shops;
    for (int I=0;I<3;++I) Shops.push_back({26.+I*348,89,338,49});
    for (int I=0;I<3;++I) Shops.push_back({32.+I*348,420,326,54});
    Shops.push_back({827,513,228,41});
    for (int I=0;I<3;++I) CheckReachable(Shops,I);
    SnazPad::Repeat Nav;
    for (int Station=0;Station<3;++Station)
    {
        Nav.Enter(1);
        int Focused=Station;
        auto Frame=[&](int Dir,bool Fresh=false)
        {
            const int Step=Nav.Step(Dir,1.f/60.f,Fresh);
            Focused=SnazPad::Neighbor(Shops,7,Focused,Step,[](int){return true;});
        };
        for (int I=0;I<60;++I) Frame(1);
        assert(Focused==Station);
        Frame(0);
        Frame(2,true);
        assert(Focused==Station+3);
    }
    // A hidden or overlapped control must never become the target.
    auto Visible=[](int I){return I!=1;};
    assert(SnazPad::Neighbor(Shops,7,0,1,Visible)==2);
    assert(SnazPad::Neighbor(Shops,7,2,-1,Visible)==0);
    assert(SnazPad::Neighbor(Shops,7,0,-1,Visible)==0);
    assert(SnazPad::Neighbor(Shops,7,-1,1,Visible)==-1);
}

int main()
{
    Sticks();
    Buttons();
    Focus();
    std::puts("Xbox sticks, triggers, directional repeat and menu navigation passed.");
}
