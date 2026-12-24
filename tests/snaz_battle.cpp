// Run with a C++17 compiler. This exercises the same turn rules as the HUD,
// including the missed-throw assist, full losses and automated capture timing.
#include "../Source/Snazzikopia/SnazBattleRules.h"
#include <cassert>
#include <cstdio>

using namespace SnazDuel;

static void WaitFor(FRound& Game,EPhase Phase,float Dt)
{
    for (int i=0; i<1500 && Game.Phase!=Phase; ++i) Game.Tick(Dt);
    assert(Game.Phase==Phase);
}

static void HitTarget(FRound& Game,float Dt)
{
    assert(Game.Phase==EPhase::Strike || Game.Phase==EPhase::Aim);
    for (int i=0; i<1500 && !Game.Inside(); ++i) Game.Tick(Dt);
    assert(Game.Inside());
    Game.Hit();
    assert(Game.bHit);
}

static void Battle(int Rival,float Dt)
{
    FRound Game;
    Game.Rival=Rival;
    for (int i=0; i<1000; ++i)
    {
        assert(Game.Cursor()>=0.f && Game.Cursor()<=1.f);
        assert(Game.Center()>=Game.Radius() && 1.f-Game.Center()>=Game.Radius());
        Game.Tick(Dt);
    }
    assert(Game.Phase==EPhase::Strike && Game.Hearts==3 && Game.Guard==3);
    for (int Life=3; Life>0; --Life)
    {
        while (Game.Inside()) Game.Tick(Dt);
        Game.Hit();
        assert(Game.Guard==3 && !Game.bHit);
        WaitFor(Game,EPhase::Incoming,Dt);
        Game.Dodge();
        assert(Game.bEarly && Game.Phase==EPhase::Incoming);
        Game.Hit();
        assert(Game.Phase==EPhase::Incoming);
        WaitFor(Game,EPhase::Return,Dt);
        assert(!Game.bDodged && Game.Hearts==Life-1);
        WaitFor(Game,Life==1 ? EPhase::Retry : EPhase::Strike,Dt);
    }
    const float OldRadius=Game.Radius();
    Game.Hit();
    assert(Game.Hearts==3 && Game.Guard==3 && Game.Retries==1 && Game.Rival==Rival);
    assert(Game.Radius()>OldRadius);
    for (int Guard=3; Guard>0; --Guard)
    {
        HitTarget(Game,Dt);
        Game.Hit(); // Repeat input while the attack animates cannot double-count.
        assert(Game.Guard==Guard-1);
        if (Guard==1) break;
        WaitFor(Game,EPhase::Incoming,Dt);
        Game.Dodge();
        assert(Game.Phase==EPhase::Incoming);
        while (!Game.Inside()) Game.Tick(Dt);
        Game.Dodge();
        assert(Game.Phase==EPhase::Return && Game.bDodged && Game.Hearts==3);
        WaitFor(Game,EPhase::Strike,Dt);
    }
    WaitFor(Game,EPhase::Aim,Dt);
    for (int i=0; i<3; ++i)
    {
        const float OldTarget=Game.Radius();
        assert(!Game.Inside());
        Game.Hit();
        assert(!Game.bHit);
        WaitFor(Game,EPhase::Miss,Dt);
        assert(Game.Misses==i+1);
        WaitFor(Game,EPhase::Aim,Dt);
        assert(Game.Hearts==3 && Game.Guard==0 && Game.Radius()>OldTarget);
    }
    assert(Game.Inside());
    Game.Hit();
    WaitFor(Game,EPhase::Done,Dt);
    assert(Game.bHit);
}

static float Demo(int Rival,float Dt)
{
    FRound Game;
    Game.Rival=Rival;
    int i=0;
    for (; i<4000 && Game.Phase!=EPhase::Done; ++i)
    {
        if (Game.Phase==EPhase::Incoming && Game.Progress()>=.63f) Game.Dodge();
        if ((Game.Phase==EPhase::Strike || Game.Phase==EPhase::Aim) &&
            Game.Inside() && Game.Cursor()>=Game.Center()) Game.Hit();
        Game.Tick(Dt);
    }
    assert(Game.Phase==EPhase::Done && Game.Hearts==3 && Game.Turn==2 && Game.Misses==0);
    return i*Dt;
}

int main()
{
    constexpr float Deltas[]={1.f/144.f,1.f/60.f,1.f/30.f,1.f/15.f,1.f/10.f,.5f};
    for (int i=0; i<6; ++i)
    {
        for (float Dt : Deltas)
        {
            Battle(i,Dt);
            Demo(i,Dt);
        }
        std::printf("Opponent %d captured in %.2f simulated seconds at 15 fps.\n",i+1,Demo(i,1.f/15.f));
    }
}
