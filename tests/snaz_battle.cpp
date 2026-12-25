// Run with a C++17 compiler. This exercises the same turn rules as the HUD,
// including the missed-throw assist, full losses and automated capture timing.
// The pets' assists are played out exhaustively further down.
#include "../Source/Snazzikopia/SnazBattleRules.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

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

// The three-move duel exactly as it shipped. A game without a call has to match
// it bit for bit, whoever is standing beside her and however full the meter is.
struct Classic
{
    EPhase Phase=EPhase::Strike;
    int Rival=0, Guard=3, Hearts=3, Turn=0, Misses=0, Retries=0;
    float Elapsed=0.f, Deflection=0.f;
    bool bHit=false, bDodged=false, bEarly=false;

    void Enter(EPhase Next) { Phase=Next; Elapsed=0.f; bEarly=false; }
    float Duration() const
    {
        static constexpr float Threat[]={1.14f,1.3f,1.25f,1.16f,1.65f,1.22f};
        switch (Phase)
        {
        case EPhase::Clash: return .48f;
        case EPhase::Incoming: return Threat[Rival]+(Turn%2 ? .12f : 0.f);
        case EPhase::Return: return .45f;
        case EPhase::Flight: return .69f;
        case EPhase::Catch: return 1.85f;
        case EPhase::Miss: return .7f;
        default: return 1.f;
        }
    }
    float Progress() const { const float T=Elapsed/Duration(); return T>1.f ? 1.f : T; }
    float Span() const
    {
        static constexpr float Speeds[]={1.48f,1.68f,1.63f,1.57f,1.85f,1.54f};
        return Phase==EPhase::Aim ? 1.83f : Speeds[Rival]+(Turn%2 ? .12f : 0.f);
    }
    float Cursor() const
    {
        if (Phase==EPhase::Incoming) return Progress();
        const float T=Elapsed/Span();
        return T<1.f ? T : 2.f-T;
    }
    float Center() const
    {
        static constexpr float Patterns[6][3]={
            {.33f,.67f,.33f}, {.63f,.34f,.54f}, {.32f,.57f,.68f},
            {.52f,.68f,.33f}, {.46f,.59f,.48f}, {.58f,.36f,.65f}};
        if (Phase==EPhase::Incoming) return .68f;
        if (Phase==EPhase::Aim) return .5f;
        return Patterns[Rival][Turn%3];
    }
    float Radius() const
    {
        if (Phase==EPhase::Incoming) return .32f;
        if (Phase==EPhase::Aim) return Misses>=3 ? .5f : .185f+.092f*Misses;
        const float Base=Rival==4 ? .225f : .175f;
        return Base+.04f*(Retries>2 ? 2 : Retries);
    }
    bool Inside() const
    {
        const float Delta=Cursor()-Center();
        return Delta>=-Radius()-1.e-5f && Delta<=Radius()+1.e-5f;
    }
    void Hit()
    {
        if (Phase==EPhase::Retry)
        {
            const int RetryCount=Retries+1, Opponent=Rival;
            *this=Classic();
            Rival=Opponent;
            Retries=RetryCount;
        }
        else if (Phase==EPhase::Strike) { bHit=Inside(); if (bHit) --Guard; Enter(EPhase::Clash); }
        else if (Phase==EPhase::Aim) { bHit=Inside(); Enter(EPhase::Flight); }
    }
    void Dodge()
    {
        if (Phase!=EPhase::Incoming) return;
        if (!Inside()) { bEarly=true; return; }
        Deflection=Progress()*Progress();
        bDodged=true;
        Enter(EPhase::Return);
    }
    void Tick(float Dt)
    {
        if (Dt<=0.f || Phase==EPhase::Done || Phase==EPhase::Retry) return;
        Elapsed+=Dt>.12f ? .12f : Dt;
        if (Phase==EPhase::Strike || Phase==EPhase::Aim)
        {
            if (Elapsed>=2.f*Span()) Elapsed-=2.f*Span();
            return;
        }
        if (Elapsed<Duration()) return;
        switch (Phase)
        {
        case EPhase::Clash: Enter(Guard ? EPhase::Incoming : EPhase::Aim); break;
        case EPhase::Incoming: --Hearts; bDodged=false; Enter(EPhase::Return); break;
        case EPhase::Return: ++Turn; Enter(Hearts ? EPhase::Strike : EPhase::Retry); break;
        case EPhase::Flight: if (!bHit) ++Misses; Enter(bHit ? EPhase::Catch : EPhase::Miss); break;
        case EPhase::Catch: Enter(EPhase::Done); break;
        case EPhase::Miss: Enter(EPhase::Aim); break;
        default: break;
        }
    }
};

static unsigned Roll(unsigned& Seed)
{
    Seed=Seed*1664525u+1013904223u;
    return Seed>>9;
}

static void Unchanged(int Rival,int Party,unsigned Seed)
{
    constexpr float Steps[]={1.f/120.f,1.f/60.f,1.f/30.f,1.f/11.f,.4f};
    FRound Game;
    Classic Base;
    Game.Rival=Base.Rival=Rival;
    Game.Party=Party;
    // How careful this player is, from button mashing to nearly perfect.
    const unsigned Skill=Seed%5;
    for (int i=0; i<9000; ++i)
    {
        assert(Game.Phase==Base.Phase && Game.Guard==Base.Guard && Game.Hearts==Base.Hearts);
        assert(Game.Turn==Base.Turn && Game.Misses==Base.Misses && Game.Retries==Base.Retries);
        assert(Game.Elapsed==Base.Elapsed && Game.Deflection==Base.Deflection);
        assert(Game.bHit==Base.bHit && Game.bDodged==Base.bDodged && Game.bEarly==Base.bEarly);
        assert(Game.Cursor()==Base.Cursor() && Game.Center()==Base.Center() && Game.Radius()==Base.Radius());
        // The celebration after a catch runs longer now. It happens once the
        // duel is decided, so both sides skip ahead to the end of it.
        if (Base.Phase==EPhase::Catch)
        {
            assert(Game.Duration()>=Base.Duration() && Game.Duration()<4.f);
            while (Game.Phase==EPhase::Catch) { Game.Hit(); Game.Dodge(); Game.Tick(.1f); }
            while (Base.Phase==EPhase::Catch) Base.Tick(.1f);
            assert(Game.Phase==EPhase::Done && Base.Phase==EPhase::Done);
            return;
        }
        assert(Game.Duration()==Base.Duration() && Game.Inside()==Base.Inside());
        assert(Game.Calls==0 && Game.Phase!=EPhase::Assist);
        if (Base.Phase==EPhase::Done) return;
        const unsigned R=Roll(Seed);
        const bool bPress=R%16==0 && (Base.Inside() || Skill==0 || R/16%(Skill*3)==0);
        if (bPress) { Game.Hit(); Base.Hit(); }
        if (R%19==0) { Game.Dodge(); Base.Dodge(); }
        if (R%23==0) Game.Swap(R%2 ? 1 : -1);
        if (R%29==0) Game.Pick(int(R/29%6)-1);
        const float Dt=Steps[R/64%5];
        Game.Tick(Dt);
        Base.Tick(Dt);
    }
}

static void Sane(const FRound& Game)
{
    assert(Game.Hearts>=0 && Game.Hearts<=3 && Game.Guard>=0 && Game.Guard<=3);
    assert(Game.Meter>=0 && Game.Meter<=FullMeter);
    assert(Game.Slow>=0 && Game.Slow<=2 && Game.Ward>=0 && Game.Ward<=1);
    assert(Game.Trance>=0 && Game.Trance<=2 && Game.Duration()>0.f);
    assert(Game.Queued==Nobody || (Game.Joined(Game.Queued) && Game.Meter==FullMeter));
    if (Game.Party) assert(Game.Joined(Game.Pet));
    if (Game.Phase==EPhase::Strike) assert(Game.Guard>0 && Game.Hearts>0);
    if (Game.Phase==EPhase::Aim) assert(Game.Guard==0 && Game.Hearts>0);
    if (Game.Phase==EPhase::Assist) assert(Game.Joined(Game.Helper));
    if (Game.Live())
    {
        assert(Game.Queued==Nobody || Game.Phase==EPhase::Incoming);
        assert(Game.Cursor()>=0.f && Game.Cursor()<=1.f);
        assert(Game.Radius()>.1f && Game.SweetRadius()<Game.Radius() && Game.SweetRadius()<=.055f);
        assert(Game.Center()-Game.Radius()>=-1.e-6f && Game.Center()+Game.Radius()<=1.f+1.e-6f);
    }
}

// Follow every meaningful decision from every distinct state: a perfect, good
// or bad press, every dodge, and a call from each pet at every kind of moment.
struct Explorer
{
    std::set<std::string> Seen;
    size_t Finished=0, Assists[PetCount]={}, Blocks=0, Fetches=0;

    // Leave out flags that nothing reads until they are next written, and the
    // chosen pet, since a visit tries all four.
    static std::string Key(const FRound& G)
    {
        const EPhase P=G.Phase;
        const bool bHelp=P==EPhase::Assist;
        char Text[128];
        std::snprintf(Text,sizeof(Text),"%d %d %d %d %d %d %d %d %d %d %d %d %d%d%d%d%d%d %.3f",
            int(P),G.Guard,G.Hearts,G.Turn%6,G.Misses>3?3:G.Misses,G.Retries>2?2:G.Retries,G.Meter,
            G.Queued,bHelp?G.Helper:0,G.Slow,G.Ward,G.Trance,P==EPhase::Flight && G.bHit,G.bWide,G.bFetch,
            bHelp && G.bWeak,P==EPhase::Return && G.bBlocked,P==EPhase::Miss && G.bFetched,G.Elapsed);
        return Text;
    }

    // Coarse but complete: walk a live prompt until its cursor reaches the
    // wanted part of the track, or give up after two full sweeps.
    static bool Seek(FRound& G,int Quality)
    {
        const EPhase From=G.Phase;
        for (int i=0; i<500; ++i)
        {
            if (G.Phase!=From) return false;
            const bool Match=Quality==2 ? G.Sweet() : Quality==1 ? G.Inside() && !G.Sweet() : !G.Inside();
            if (Match) return true;
            G.Tick(1.f/45.f);
            Sane(G);
        }
        return false;
    }

    std::vector<FRound> Next;
    void Run(const FRound& Start)
    {
        Next.push_back(Start);
        while (!Next.empty())
        {
            const FRound G=Next.back();
            Next.pop_back();
            Visit(G);
        }
    }

    void Visit(FRound G)
    {
        Sane(G);
        if (G.Phase==EPhase::Done) { assert(G.bHit && G.Guard==0); ++Finished; return; }
        if (!Seen.insert(Key(G)).second) return;
        // A call never touches anything but the meter until the pet lands.
        for (int Who=0; Who<PetCount; ++Who)
        {
            if (!G.Joined(Who)) { FRound N=G; N.Pick(Who); assert(N.Pet==G.Pet); continue; }
            FRound N=G;
            N.Pick(Who);
            const bool Was=N.Ready();
            if (!N.Call()) { assert(!Was || N.Phase==G.Phase); continue; }
            assert(Was && N.Phase!=EPhase::Catch && N.Phase!=EPhase::Flight && N.Phase!=EPhase::Done);
            if (N.Queued==Nobody) { assert(N.Meter==0); ++Assists[Who]; }
            assert(!N.Call()); // One meter, one visit.
            Next.push_back(N);
        }
        if (G.Phase==EPhase::Retry) { G.Hit(); assert(G.Phase==EPhase::Strike && G.Hearts==3); Next.push_back(G); return; }
        if (!G.Live())
        {
            const EPhase From=G.Phase;
            const FRound Old=G;
            G.Hit();
            G.Dodge(); // Mashing through an animation changes nothing.
            assert(G.Phase==From && G.Guard==Old.Guard && G.Hearts==Old.Hearts);
            for (int i=0; i<400 && G.Phase==From; ++i) G.Tick(1.f/45.f);
            assert(G.Phase!=From);
            if (From==EPhase::Assist) assert(G.Phase==EPhase::Strike || G.Phase==EPhase::Aim);
            if (G.Phase==EPhase::Catch) assert(From==EPhase::Flight && Old.bHit);
            if (G.Phase==EPhase::Miss && G.bFetched) ++Fetches;
            Next.push_back(G);
            return;
        }
        for (int Quality=0; Quality<3; ++Quality)
        {
            FRound N=G;
            if (!Seek(N,Quality)) continue;
            const int Meter=N.Meter;
            if (N.Phase==EPhase::Incoming)
            {
                N.Dodge();
                assert((N.Phase==EPhase::Return)==(Quality>0));
                assert(Quality==0 || N.Meter>Meter || Meter==FullMeter);
                if (Quality==0) continue;
            }
            else
            {
                const bool bThrow=N.Phase==EPhase::Aim;
                N.Hit();
                assert(N.bHit==(Quality>0) && N.bPerfect==(Quality==2));
                assert(N.Phase==(bThrow ? EPhase::Flight : EPhase::Clash));
            }
            Next.push_back(N);
        }
        if (G.Phase==EPhase::Incoming)
        {
            const int Hearts=G.Hearts, Ward=G.Ward;
            while (G.Phase==EPhase::Incoming) G.Tick(1.f/45.f);
            assert(G.Phase==EPhase::Return && G.bBlocked==(Ward>0) && G.Hearts==Hearts-(Ward ? 0 : 1));
            Blocks+=G.bBlocked;
            Next.push_back(G);
        }
    }
};

// From any state a pet can leave behind, sensible play still reaches Done.
static void AlwaysFinishes(int Rival,int Party,unsigned Seed)
{
    FRound Game;
    Game.Rival=Rival;
    Game.Party=Party;
    if (!Game.Joined(Game.Pet)) Game.Swap(1);
    int i=0;
    for (; i<60000 && Game.Phase!=EPhase::Done; ++i)
    {
        Sane(Game);
        const unsigned R=Roll(Seed);
        const EPhase Before=Game.Phase;
        if (R%37==0) Game.Swap(R%2 ? 1 : -1);
        if (R%11==0) Game.Call();
        // Two calls in a row can never skip the throw.
        assert(Game.Phase==Before || Game.Phase==EPhase::Assist);
        if (Game.Phase==EPhase::Retry || (R%5==0 && Game.Inside()) || R%97==0) Game.Hit();
        if (R%7==0) Game.Dodge();
        Game.Tick(1.f/60.f);
    }
    assert(Game.Phase==EPhase::Done && Game.bHit);
}

static FRound Primed(int Rival,int Who)
{
    FRound Game;
    Game.Rival=Rival;
    Game.Party=15;
    Game.Pick(Who);
    Game.Meter=FullMeter;
    return Game;
}

static void Assists()
{
    constexpr float Dt=1.f/60.f;
    int Fans[PetCount]={};
    for (int Rival=0; Rival<6; ++Rival)
    {
        ++Fans[Weakness(Rival)];
        FRound Game=Primed(Rival,Fleur);
        const float Stripe=Game.Radius();
        assert(Game.Call() && Game.Phase==EPhase::Assist && Game.Meter==0);
        WaitFor(Game,EPhase::Strike,Dt);
        assert(Game.Guard==(Weakness(Rival)==Fleur ? 1 : 2) && Game.Radius()>Stripe && Game.Hearts==3);
        HitTarget(Game,Dt);
        assert(!Game.bWide);

        Game=Primed(Rival,Molly);
        const float Pace=Game.Span();
        Game.Call();
        WaitFor(Game,EPhase::Strike,Dt);
        assert(Game.Span()>1.5f*Pace && Game.Guard==3);
        HitTarget(Game,Dt);
        WaitFor(Game,EPhase::Incoming,Dt);
        assert(Game.Slow);
        WaitFor(Game,EPhase::Strike,Dt);
        assert((Game.Slow>0)==(Weakness(Rival)==Molly));

        // Called while the attack is already on its way.
        Game=Primed(Rival,Ada);
        Game.Hit();
        WaitFor(Game,EPhase::Incoming,Dt);
        for (int i=0; i<20; ++i) Game.Tick(Dt);
        const float When=Game.Elapsed;
        assert(Game.Call() && Game.Phase==EPhase::Incoming && Game.Elapsed==When);
        WaitFor(Game,EPhase::Return,Dt);
        assert(Game.bBlocked && Game.Hearts==3 && !Game.Ward);
        const int Guard=Game.Guard;
        WaitFor(Game,EPhase::Strike,Dt);
        WaitFor(Game,EPhase::Strike,Dt);
        Game.Hit();
        if (Game.bHit) assert(Game.Guard==Guard-1);
        WaitFor(Game,EPhase::Incoming,Dt);
        WaitFor(Game,EPhase::Return,Dt);
        assert(!Game.bBlocked && Game.Hearts==2);

        // The same visit also brings back one loose throw.
        Game=Primed(Rival,Ada);
        Game.Guard=0;
        Game.Enter(EPhase::Aim);
        const float Throw=Game.Radius();
        Game.Call();
        WaitFor(Game,EPhase::Aim,Dt);
        assert(Game.Radius()==Throw && !Game.Inside());
        Game.Hit();
        WaitFor(Game,EPhase::Miss,Dt);
        assert(Game.bFetched && Game.Duration()<.7f);
        WaitFor(Game,EPhase::Aim,Dt);
        assert(Game.Radius()>Throw+.18f && !Game.bFetch);

        Game=Primed(Rival,Spook);
        Game.Guard=0;
        Game.Enter(EPhase::Aim);
        Game.Call();
        WaitFor(Game,EPhase::Aim,Dt);
        float Low=1.f, High=0.f;
        for (int i=0; i<120; ++i)
        {
            Low=Game.Radius()<Low ? Game.Radius() : Low;
            High=Game.Radius()>High ? Game.Radius() : High;
            Game.Tick(Dt);
        }
        assert(Low>=Throw+.08f && High>Low+.03f && High<=.5f);
        assert((Low>Throw+.13f)==(Weakness(Rival)==Spook));
    }
    assert(Fans[Fleur] && Fans[Molly] && Fans[Ada] && Fans[Spook]);

    // A call during an animation waits for the next prompt and is not lost.
    FRound Game=Primed(0,Molly);
    Game.Hit();
    assert(Game.Phase==EPhase::Clash && Game.Call() && Game.Queued==Molly);
    Game.Pick(Fleur);
    WaitFor(Game,EPhase::Assist,Dt);
    assert(Game.Helper==Molly && Game.Pet==Fleur && Game.Turn==1);

    // Nobody sets out once the last heart is gone, whether she calls before
    // the hit lands or after it. The full meter is there for the next try.
    for (const bool bLate : {false,true})
    {
        Game=Primed(0,Molly);
        Game.Hearts=1;
        Game.Hit();
        WaitFor(Game,EPhase::Incoming,Dt);
        if (!bLate) assert(Game.Call() && Game.Queued==Molly);
        WaitFor(Game,EPhase::Return,Dt);
        assert(!Game.Hearts && Game.Queued==Nobody);
        if (bLate) assert(!Game.Call());
        WaitFor(Game,EPhase::Retry,Dt);
        assert(Game.Queued==Nobody && Game.Ready() && !Game.Call());
        Game.Hit();
        assert(Game.Phase==EPhase::Strike && Game.Ready() && Game.Call() && Game.Helper==Molly);
    }

    // Two good exchanges, or three quick perfect moments, earn one visit.
    Game=FRound();
    Game.Party=3;
    HitTarget(Game,Dt);
    WaitFor(Game,EPhase::Incoming,Dt);
    while (!Game.Inside()) Game.Tick(Dt);
    Game.Dodge();
    WaitFor(Game,EPhase::Strike,Dt);
    assert(!Game.Ready());
    HitTarget(Game,Dt);
    WaitFor(Game,EPhase::Incoming,Dt);
    while (!Game.Inside()) Game.Tick(Dt);
    Game.Dodge();
    WaitFor(Game,EPhase::Strike,Dt);
    assert(Game.Ready());

    // What the pets earned survives a free rematch.
    Game.Hearts=0;
    Game.Enter(EPhase::Retry);
    Game.Hit();
    assert(Game.Ready() && Game.Party==3 && Game.Hearts==3 && Game.Guard==3);

    // Nobody turns up uninvited.
    Game.Party=1<<Ada;
    Game.Pet=Fleur;
    assert(!Game.Ready() && !Game.Call());
    Game.Swap(1);
    assert(Game.Pet==Ada && Game.Ready());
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
        for (int Party=0; Party<16; ++Party)
            for (unsigned Seed=1; Seed<=60; ++Seed)
            {
                Unchanged(i,Party,Seed*7919u+unsigned(Party));
                AlwaysFinishes(i,Party,Seed*104729u+unsigned(Party));
            }
    }
    Assists();
    for (int i : {0,2,4,5}) // One for each pet's soft spot.
    {
        Explorer Every;
        FRound Game;
        Game.Rival=i;
        Game.Party=15;
        Every.Run(Game);
        for (size_t Count : Every.Assists) assert(Count>0);
        assert(Every.Finished>0 && Every.Blocks>0 && Every.Fetches>0);
        std::printf("Opponent %d: %zu states, %zu endings, assists %zu/%zu/%zu/%zu.\n",i+1,Every.Seen.size(),
            Every.Finished,Every.Assists[Fleur],Every.Assists[Molly],Every.Assists[Ada],Every.Assists[Spook]);
    }
}
