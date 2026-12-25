// g++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/snaz_companions.cpp -o /tmp/snaz-companions && /tmp/snaz-companions
#include "../Source/Snazzikopia/SnazCompanions.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace SnazCompanions;

struct Block { double X0, Y0, X1, Y1, Top; };
struct World
{
    std::vector<Block> Blocks;
    double Edge = 1.e9;
    mutable long Asked = 0;
    // The same capsule the pawn uses: 29 cm wide, blocked below each roof.
    bool Fits(double X, double Y, double Z, double R) const
    {
        if (Z < 0. || std::abs(X) > Edge || std::abs(Y) > Edge) return false;
        for (const Block& B : Blocks)
        {
            if (Z >= B.Top) continue;
            const double Dx = X-std::clamp(X, B.X0, B.X1), Dy = Y-std::clamp(Y, B.Y0, B.Y1);
            if (Dx*Dx+Dy*Dy < R*R) return false;
        }
        return true;
    }
    bool operator()(double X, double Y, double Z) const { ++Asked; return Fits(X, Y, Z, 29.); }
};

struct Walk
{
    World City;
    Pack Group;
    Point Her;
    double Yaw = 0;
    double Dt = 1./30.;
    bool Track = true, Hold = false, Air = false;
    static inline double Fastest = 0, Sharpest = 0;

    void Start(std::initializer_list<int> Who)
    {
        Group.Step(Dt, Her, Yaw, false, true, false, City);
        for (int I : Who) Group.Join(I, Her, Yaw, City);
    }
    // Move like the pawn, one axis at a time, so she slides along walls.
    void Tick(double Vx, double Vy)
    {
        for (int I = 0; I < 4; ++I)
        {
            const double Step = Dt/4.;
            if (City.Fits(Her.X+Vx*Step, Her.Y, Her.Z, 29.)) Her.X += Vx*Step;
            if (City.Fits(Her.X, Her.Y+Vy*Step, Her.Z, 29.)) Her.Y += Vy*Step;
        }
        if (Vx || Vy) Yaw = Bearing(Vx, Vy);
        Follower Was[Count];
        std::copy(Group.Pets, Group.Pets+Count, Was);
        Group.Step(Dt, Her, Yaw, Air, Track, Hold, City);
        for (int I = 0; I < Count; ++I)
        {
            // Quick, but never a jump, and no whipping round on the spot.
            const Follower &A = Was[I], &B = Group.Pets[I];
            if (!A.Active || A.Pops != B.Pops) continue;
            Fastest = std::max(Fastest, Range(A.At, B.At)/Dt);
            Sharpest = std::max(Sharpest, std::abs(Turn(A.Yaw, B.Yaw))/Dt);
        }
    }
    void Check() const
    {
        for (const Follower& P : Group.Pets) if (P.Active)
        {
            assert(std::isfinite(P.At.X+P.At.Y+P.At.Z+P.Yaw+P.Phase+P.Pace));
            // Corners cut one crumb. Nobody's body ever ends up inside a wall.
            assert(City.Fits(P.At.X, P.At.Y, P.At.Z+52., 20.));
            assert(P.Motion >= 0. && P.Motion <= 1. && P.Gallop >= 0. && P.Gallop <= 1.);
            assert(P.Appear <= 1. && P.Skid >= 0. && P.Skid <= 1.);
            for (double W : {P.Pose.Sit, P.Pose.Lie, P.Pose.Bow, P.Pose.Crouch, P.Pose.Leap, P.Pose.Shake, P.Pose.Paw, P.Pose.Shut, P.Pose.Jaw})
                assert(W >= -.001 && W <= 1.001);
            assert(std::abs(P.Pose.Look) <= 40. && std::abs(P.Pose.Glance) <= 45.);
        }
    }
};

// Weave through a street grid at a walk and a run. Everyone keeps up without
// touching a storefront, and nobody has to be teleported to manage it.
static void Streets(double Dt, double Speed)
{
    Walk W;
    W.Dt = Dt;
    for (int I = -4; I <= 4; ++I) for (int J = -4; J <= 4; ++J)
        W.City.Blocks.push_back({I*600.-190., J*600.-190., I*600.+190., J*600.+190., 900.});
    W.City.Edge = 2690.;
    W.Her = {300., 300., 0.};
    W.Start({Fleur, Molly, Ada, Spook});
    for (int I = 0; I < 40; ++I) W.Tick(0, 0);
    int Pops[Count];
    for (int I = 0; I < Count; ++I) Pops[I] = W.Group.Pets[I].Pops;
    const double Dirs[][2] = {{1,0},{0,1},{1,0},{0,-1},{0,-1},{-1,0},{-1,0},{0,1}};
    double Gap[Count] = {}, Together = 0., Frames = 0.;
    W.City.Asked = 0;
    for (int Leg = 0; Leg < 60; ++Leg)
    {
        const double* D = Dirs[Leg%8];
        const double Time = 600./Speed;
        const Point Corner{W.Her.X+D[0]*600., W.Her.Y+D[1]*600., 0.};
        for (double T = 0.; T < Time*3. && Range(W.Her, Corner) > Speed*Dt; T += Dt)
        {
            W.Tick(D[0]*Speed, D[1]*Speed);
            W.Check();
            ++Frames;
            for (int I = 0; I < Count; ++I)
            {
                Gap[I] = std::max(Gap[I], Range(W.Group.Pets[I].At, W.Her));
                for (int J = 0; J < I; ++J) Together += Range(W.Group.Pets[I].At, W.Group.Pets[J].At) < 22.;
            }
        }
        W.Her = Corner;
        if (Leg%7 == 3) for (int I = 0; I < int(3.5/Dt); ++I) { W.Tick(0, 0); W.Check(); }
    }
    for (int I = 0; I < Count; ++I)
    {
        assert(W.Group.Pets[I].Pops == Pops[I]);
        assert(Gap[I] < 1000.);
    }
    assert(Together/Frames < .12);
    assert(double(W.City.Asked)/Frames < 12.);
}

static void Formation()
{
    Walk W;
    W.Start({Fleur, Molly, Ada, Spook});
    double Behind[Count] = {};
    int Laps = 0, N = 0, Roomy = 0;
    double Bow = 0., Gallop = 0.;
    bool Ahead = false, Late = false;
    for (int I = 0; I < 30*40; ++I)
    {
        W.Tick(420., 0.);
        W.Check();
        if (I < 90) continue;
        ++N;
        for (int J = 0; J < Count; ++J) Behind[J] += W.Her.X-W.Group.Pets[J].At.X;
        Laps += W.Her.X < W.Group.Pets[Ada].At.X;
        Roomy += std::min(W.Group.Pets[Fleur].At.X, W.Group.Pets[Molly].At.X)-W.Group.Pets[Ada].At.X > 110.;
        Gallop = std::max(Gallop, W.Group.Pets[Ada].Gallop);
        Ahead |= W.Group.Pets[Molly].At.X > W.Her.X+60.;
        Late |= W.Her.X-W.Group.Pets[Molly].At.X > 250.;
        assert(std::abs(W.Group.Pets[Fleur].At.Y) < 110.);
    }
    // Between antics Ada runs well clear of the cats, or the view piles them up.
    assert(Roomy > N/3);
    // Fleur keeps closest and Spookerton always comes last.
    assert(Behind[Fleur]/N > 40. && Behind[Fleur]/N < 160.);
    assert(Behind[Spook] > Behind[Molly] && Behind[Spook] > Behind[Fleur] && Behind[Spook]/N < 420.);
    assert(Laps > 30 && Gallop > .8 && Ahead && Late);

    // She stops. Ada runs on past and skids, then all of them find a seat.
    double Past = -1.e9, Skid = 0.;
    for (int I = 0; I < 30*60; ++I)
    {
        W.Tick(0., 0.);
        W.Check();
        if (I < 40)
        {
            Past = std::max(Past, W.Group.Pets[Ada].At.X-W.Her.X);
            Skid = std::max(Skid, W.Group.Pets[Ada].Skid);
        }
        Bow = std::max(Bow, W.Group.Pets[Ada].Pose.Bow);
    }
    assert(Past > 60. && Skid > .3 && Bow > .8);
    for (const auto& P : W.Group.Pets)
    {
        assert(Range(P.At, W.Her) > 38. && Range(P.At, W.Her) < 330.);
    }
}

// They gather beside and behind her, where they never cover her or whoever she
// is facing. Between two walls they squeeze in once and then sit still.
static void Gathering()
{
    for (const double Room : {1.e6, 75., 45.})
    {
        Walk W;
        W.City.Blocks = {{-500., -Room-300., 9000., -Room, 300.}, {-500., Room, 9000., Room+300., 300.}};
        W.Start({Fleur, Molly, Ada, Spook});
        for (int I = 0; I < 200; ++I) { W.Tick(420., 0.); W.Check(); }
        for (int I = 0; I < 150; ++I) { W.Tick(0., 0.); W.Check(); }
        double Fuss[Count] = {};
        bool Wove[Count] = {};
        for (int I = 0; I < 300; ++I)
        {
            Point Was[Count];
            for (int J = 0; J < Count; ++J) Was[J] = W.Group.Pets[J].At;
            W.Tick(0., 0.);
            W.Check();
            for (int J = 0; J < Count; ++J)
            {
                const auto& P = W.Group.Pets[J];
                Wove[J] |= P.Doing == Idle::Weave;
                if (Wove[J]) continue;
                Fuss[J] += Range(Was[J], P.At);
                assert(P.At.X < W.Her.X+(Room < 100. ? 60. : 10.));
                for (int K = 0; K < J; ++K)
                    assert(Wove[K] || Room < 100. || Range(P.At, W.Group.Pets[K].At) > 65.);
            }
        }
        for (int J = 0; J < Count; ++J) assert(Fuss[J] < 60.);
    }
}

static void Acts()
{
    // Each pet gets through a varied, repeatable list while she stands still.
    unsigned Seen[2][Count] = {};
    for (int Run = 0; Run < 2; ++Run)
    {
        Walk W;
        W.Start({Fleur, Molly, Ada, Spook});
        double Close = 1.e9, Around = 0., Last = 0.;
        for (int I = 0; I < 30*150; ++I)
        {
            W.Tick(0., 0.);
            W.Check();
            for (int J = 0; J < Count; ++J) Seen[Run][J] |= 1u << int(W.Group.Pets[J].Doing);
            const auto& Cat = W.Group.Pets[Fleur];
            if (Cat.Doing != Idle::Weave) { Last = 0.; continue; }
            Close = std::min(Close, Range(Cat.At, W.Her));
            const double A = Bearing(Cat.At.X, Cat.At.Y);
            if (Last != 0.) Around += std::abs(Turn(Last, A));
            Last = A;
        }
        assert(Close > 30. && Close < 62. && Around > 300.);
    }
    for (int J = 0; J < Count; ++J)
    {
        int Different = 0;
        for (int I = 1; I <= int(Idle::Weave); ++I) Different += Seen[0][J]>>I&1u;
        assert(Seen[0][J] == Seen[1][J] && Different >= 4);
    }
    for (int Who = 0; Who < Count; ++Who) for (int A = 0; A <= int(Idle::Boot); ++A)
    {
        // Acts begin and end near a plain pose, so any two can follow on.
        const Idle Kind = Idle(A);
        for (double T : {0., Length(Kind)})
        {
            const Figure F = Act(Who, Kind, T);
            assert(F.Lie < .02 && F.Bow < .02 && F.Leap < .02 && F.Paw < .02 && F.Jaw < .02 && F.Shake < .02);
        }
    }
}

static void Waiting()
{
    Walk W;
    W.Start({Fleur, Molly, Ada, Spook});
    for (int I = 0; I < 120; ++I) W.Tick(300., 40.);
    for (int I = 0; I < 90; ++I) W.Tick(0., 0.);
    W.Hold = true;
    Point Mark[Count];
    int Pops[Count];
    for (int I = 0; I < Count; ++I) { Mark[I] = W.Group.Pets[I].At; Pops[I] = W.Group.Pets[I].Pops; }
    for (int I = 0; I < 200; ++I)
    {
        W.Tick(I < 100 ? 260. : -80., 0.);
        for (int J = 0; J < Count; ++J) assert(Range(Mark[J], W.Group.Pets[J].At) < 45.);
    }
    // Build a wall straight over Molly. She finds herself somewhere better.
    const Point M = W.Group.Pets[Molly].At;
    W.City.Blocks.push_back({M.X-50., M.Y-50., M.X+50., M.Y+50., 200.});
    for (int I = 0; I < 60; ++I) W.Tick(0., 0.);
    W.Check();
    W.Hold = false;
    for (int I = 0; I < 150; ++I) { W.Tick(0., 0.); W.Check(); }
    for (int J = 0; J < Count; ++J) assert(Range(W.Group.Pets[J].At, W.Her) < 340.);
    assert(W.Group.Pets[Molly].Pops <= Pops[Molly]+1 && W.Group.Pets[Fleur].Pops == Pops[Fleur]);

    // Fly, drive or take a train for a kilometre. They pop in once, in turn.
    for (int J = 0; J < Count; ++J) Pops[J] = W.Group.Pets[J].Pops;
    W.Track = false;
    W.Hold = true;
    for (int I = 0; I < 100; ++I) { W.Her.X += 40.; W.Her.Z = 300.; W.Group.Step(W.Dt, W.Her, 0., false, false, true, W.City); }
    W.Her.Z = 0.;
    W.Track = true;
    W.Hold = false;
    W.Tick(0., 0.);
    assert(W.Group.Pets[Fleur].Appear > W.Group.Pets[Spook].Appear);
    for (int I = 0; I < 40; ++I) { W.Tick(0., 0.); W.Check(); }
    for (int J = 0; J < Count; ++J)
    {
        assert(W.Group.Pets[J].Pops == Pops[J]+1 && W.Group.Pets[J].Appear == 1.);
        assert(Range(W.Group.Pets[J].At, W.Her) < 340.);
    }
    // Building her way down forty metres of street moves nobody. Once she is
    // done they come and find her.
    W.Tick(300., 0.);
    for (int I = 0; I < 90; ++I) W.Tick(0., 0.);
    W.Hold = true;
    W.Tick(0., 0.);
    for (int J = 0; J < Count; ++J) { Mark[J] = W.Group.Pets[J].At; Pops[J] = W.Group.Pets[J].Pops; }
    for (int I = 0; I < 300; ++I)
    {
        W.Tick(400., 0.);
        for (int J = 0; J < Count; ++J) assert(Range(Mark[J], W.Group.Pets[J].At) < 1.);
    }
    W.Hold = false;
    for (int I = 0; I < 60; ++I) { W.Tick(0., 0.); W.Check(); }
    for (int J = 0; J < Count; ++J)
        assert(W.Group.Pets[J].Pops == Pops[J]+1 && Range(W.Group.Pets[J].At, W.Her) < 340.);

    // Building in one place they watch. Carrying blocks across town they come.
    for (int I = 0; I < 90; ++I) W.Tick(0., 0.);
    for (int J = 0; J < Count; ++J) { Mark[J] = W.Group.Pets[J].At; Pops[J] = W.Group.Pets[J].Pops; }
    for (int I = 0; I < 240; ++I)
    {
        W.Hold = W.Group.Watching(true, W.Her);
        W.Tick(I/20%2 ? 300. : -300., 0.);
        assert(W.Hold);
        for (int J = 0; J < Count; ++J) assert(Range(Mark[J], W.Group.Pets[J].At) < 1.);
    }
    for (int I = 0; I < 300; ++I)
    {
        W.Hold = W.Group.Watching(true, W.Her);
        W.Tick(400., 0.);
        W.Check();
        for (int J = 0; J < Count; ++J) assert(Range(W.Group.Pets[J].At, W.Her) < 1100.);
    }
    for (int I = 0; I < 90; ++I) { W.Hold = W.Group.Watching(true, W.Her); W.Tick(0., 0.); }
    assert(W.Hold && !W.Group.Watching(false, W.Her));
    W.Hold = false;
    for (int J = 0; J < Count; ++J) assert(Range(W.Group.Pets[J].At, W.Her) < 340.);
    for (int J = 0; J < Count; ++J) Pops[J] = W.Group.Pets[J].Pops;

    // A teleport into a dead end still gives them all somewhere to stand.
    W.Her = {9000., 0., 0.};
    W.City.Blocks.push_back({8900., -400., 8950., 400., 500.});
    W.City.Blocks.push_back({9060., -400., 9110., 400., 500.});
    W.City.Blocks.push_back({8900., 60., 9110., 100., 500.});
    for (int I = 0; I < 60; ++I) { W.Tick(0., 0.); W.Check(); }
    for (int J = 0; J < Count; ++J) assert(W.Group.Pets[J].Pops == Pops[J]+1);
}

// In a car, on a ride, playing golf or building with Rob there are no pets
// about at all. They cost nothing meanwhile and each comes back exactly once.
static void Away()
{
    for (const bool OnFoot : {false, true})
    {
        Walk W;
        W.Start({Fleur, Molly, Ada, Spook});
        for (int I = 0; I < 90; ++I) W.Tick(300., 0.);
        int Pops[Count];
        Point Mark[Count];
        for (int J = 0; J < Count; ++J) { Pops[J] = W.Group.Pets[J].Pops; Mark[J] = W.Group.Pets[J].At; }
        W.Track = OnFoot;
        W.Hold = W.Group.Hide = true;
        double Last[Count];
        for (int J = 0; J < Count; ++J) Last[J] = W.Group.Pets[J].Appear;
        for (int I = 0; I < 400; ++I)
        {
            if (I == 20) W.City.Asked = 0;
            W.Tick(900., 0.);
            for (int J = 0; J < Count; ++J)
            {
                const auto& P = W.Group.Pets[J];
                assert(P.Gone && P.Appear <= Last[J] && Range(P.At, Mark[J]) < 1.);
                assert(I < 15 || P.Appear == 0.);
                Last[J] = P.Appear;
            }
        }
        assert(W.City.Asked == 0);
        W.Track = true;
        W.Hold = W.Group.Hide = false;
        for (int I = 0; I < 45; ++I) { W.Tick(0., 0.); W.Check(); }
        for (int J = 0; J < Count; ++J)
        {
            const auto& P = W.Group.Pets[J];
            assert(!P.Gone && P.Appear == 1. && P.Pops == Pops[J]+1 && Range(P.At, W.Her) < 340.);
        }

        // An encounter straight after a ride finds them on their marks.
        W.Hold = W.Group.Hide = true;
        for (int I = 0; I < 30; ++I) W.Tick(0., 0.);
        W.Group.Hide = false;
        const Point Post{W.Her.X-40., W.Her.Y-90., 0.};
        W.Group.Stage(Molly, Post, 0.);
        for (int I = 0; I < 30; ++I) W.Tick(0., 0.);
        assert(W.Group.Pets[Molly].Appear == 1. && Range(W.Group.Pets[Molly].At, Post) < 1.);
    }
}

static void Stairs()
{
    // Up two half-block steps, over a gap in one bound and down again.
    Walk W;
    W.City.Blocks = {{400., -300., 1000., 300., 50.}, {600., -300., 1000., 300., 100.}, {1200., -300., 1700., 300., 100.}};
    W.Start({Fleur, Molly, Ada, Spook});
    double Top = 0.;
    auto Height = [&](double X)
    {
        double Z = 0.;
        for (const auto& B : W.City.Blocks) if (X > B.X0-29. && X < B.X1+29.) Z = std::max(Z, B.Top);
        return Z;
    };
    auto Go = [&](double V)
    {
        const double X = W.Her.X+V*W.Dt;
        W.Air = X > 1029. && X < 1171.;
        W.Her.X = X;
        W.Her.Z = W.Air ? 100.+110.*std::sin((X-1029.)/142.*3.14159265) : Height(X);
        W.Yaw = 0.;
        W.Group.Step(W.Dt, W.Her, W.Yaw, W.Air, true, false, W.City);
        for (const auto& P : W.Group.Pets) Top = std::max(Top, P.At.Z);
    };
    while (W.Her.X < 1240.) Go(420.);
    // Stop just past the gap. Nobody may hang in the air over it.
    for (int I = 0; I < 120; ++I) Go(0.);
    for (const auto& P : W.Group.Pets)
    {
        assert(P.At.X < 1030. || P.At.X > 1170.);
        assert(std::abs(P.At.Z-Height(P.At.X)) < 2.);
    }
    while (W.Her.X < 2600.) Go(420.);
    for (int I = 0; I < 90; ++I) Go(0.);
    for (const auto& P : W.Group.Pets) assert(P.At.Z < 2. && P.Pops == 0);
    assert(Top > 180.);
}

// She jumps with the pawn's own numbers and flies off just after landing, or
// before she ever lands. Whoever was still copying the jump comes down too.
static void Takeoff()
{
    double Highest = 0.;
    for (const double Dt : {1./30., 1./60., 1./144.}) for (double Wait = -.5; Wait <= .8; Wait += .05)
    {
        Walk W;
        W.Dt = Dt;
        W.Start({Fleur, Molly, Ada, Spook});
        while (W.Her.X < 1200.) W.Tick(420., 0.);
        double Lift = 765., Since = -2.*765./2300.;
        for (; Since < Wait; Since += Dt)
        {
            W.Her.Z = std::max(0., W.Her.Z+Lift*Dt);
            Lift -= 2300.*Dt;
            W.Air = W.Her.Z > 0.;
            W.Tick(420., 0.);
        }
        for (const auto& P : W.Group.Pets) Highest = std::max(Highest, P.At.Z);
        W.Track = W.Air = false;
        W.Hold = true;
        for (double T = 0.; T < 1.; T += Dt) { W.Her.Z += 200.*Dt; W.Tick(600., 0.); W.Check(); }
        Point Mark[Count];
        for (int I = 0; I < Count; ++I)
        {
            Mark[I] = W.Group.Pets[I].At;
            assert(std::abs(Mark[I].Z) < 1.);
        }
        for (double T = 0.; T < 3.; T += Dt) W.Tick(600., 0.);
        for (int I = 0; I < Count; ++I) assert(Range(Mark[I], W.Group.Pets[I].At) < 1. && W.Group.Pets[I].Pops == 0);
    }
    assert(Highest > 100.);
}

static void Showdown()
{
    Walk W;
    W.Start({Fleur, Molly, Ada, Spook});
    for (int I = 0; I < 90; ++I) W.Tick(200., 0.);
    const int Before = W.Group.Pets[Ada].Pops;
    W.Hold = true;
    const Point Mark{W.Her.X+90., W.Her.Y-160., 0.};
    W.Group.Stage(Ada, Mark, 90.);
    for (int I = 0; I < 60; ++I) W.Tick(0., 0.);
    assert(Range(W.Group.Pets[Ada].At, Mark) < 1. && std::abs(Turn(W.Group.Pets[Ada].Yaw, 90.)) < 3.);
    W.Group.Cheer(Ada);
    double Hop = 0.;
    for (int I = 0; I < 50; ++I) { W.Tick(0., 0.); Hop = std::max(Hop, W.Group.Pets[Ada].Hop); }
    assert(Hop > 20. && W.Group.Pets[Ada].Hop == 0.);
    W.Group.Release(W.City);
    W.Hold = false;
    for (int I = 0; I < 90; ++I) { W.Tick(0., 0.); W.Check(); }
    assert(Range(W.Group.Pets[Ada].At, W.Her) < 260. && W.Group.Pets[Ada].Pops == Before);

    // Ada comes when she is called, and stays by the leg until let go.
    auto& Dog = W.Group.Pets[Ada];
    Dog.Called = true;
    Dog.Spot = {W.Her.X-48., W.Her.Y+20., 0.};
    for (int I = 0; I < 45; ++I) W.Tick(0., 0.);
    assert(Dog.Reached());
    Dog.Called = false;
    for (int I = 0; I < 60; ++I) W.Tick(420., 0.);
    assert(!Dog.Reached() && Range(Dog.At, W.Her) < 420.);
}

// She travels straight to a conversation, with everybody in a heap behind
// her. They take their seats on her left, apart from each other, and stay.
static void Listening()
{
    Walk W;
    W.Start({Fleur, Molly, Ada, Spook});
    for (int I = 0; I < 12; ++I) W.Tick(0., 0.);
    W.Hold = W.Group.Seated = true;
    for (int I = 0; I < 75; ++I) { W.Tick(0., 0.); W.Check(); }
    for (int I = 0; I < Count; ++I)
    {
        const Point& P = W.Group.Pets[I].At;
        assert(Range(P, {W.Her.X+Pack::Seats[I][0], W.Her.Y+Pack::Seats[I][1]}) < 25.);
        for (int J = 0; J < I; ++J) assert(Range(P, W.Group.Pets[J].At) > 60.);
    }
    // However long it takes, nobody yawns, naps or washes while they listen.
    for (int I = 0; I < 1800; ++I)
    {
        W.Tick(0., 0.);
        for (const Follower& P : W.Group.Pets)
        {
            assert(P.Doing == Idle::Stand || P.Doing == Idle::Sit || P.Doing == Idle::Swish);
            assert(P.Pose.Jaw < .01 && P.Pose.Lie < .01 && P.Pose.Shut < .01);
        }
    }
    W.Hold = W.Group.Seated = false;
    for (int I = 0; I < 60; ++I) { W.Tick(300., 0.); W.Check(); }
    for (const Follower& P : W.Group.Pets) assert(Range(P.At, W.Her) < 520.);
}

// Her house: two sills on a wall, a cushion, a dish and a fire. Everybody
// finds a place of their own, and gives it back when it goes away.
static Berth Ledge(double X, double Y, Den Kind, int Owner, int Key, double High = 94.)
{
    Berth B;
    B.Seat = {X, Y, High};
    B.Door = {X-95., Y, 0.};
    B.Yaw = 180.;
    B.Kind = Kind;
    B.Owner = Owner;
    B.Key = Key;
    return B;
}

static void Wishes()
{
    std::vector<Berth> Home = {Ledge(300., -100., Den::Sill, Fleur, 11), Ledge(300., 100., Den::Sill, Molly, 12),
        Ledge(300., 400., Den::Cushion, -1, 13, 25.), Ledge(300., 700., Den::Dish, -1, 14, 0.), Ledge(-300., 0., Den::Hearth, -1, 15, 0.)};
    const int None[Count] = {};
    const auto At = [&](int Who, const int* Taken, int Last = 0)
    {
        const int I = Choose(Who, Home.data(), int(Home.size()), Taken, Last);
        return I < 0 ? 0 : Home[I].Key;
    };
    assert(At(Fleur, None) == 11 && At(Molly, None) == 12 && At(Ada, None) == 14 && At(Spook, None) == 15);
    assert(At(Fleur, None, 11) == 13);
    // From the gate each cat still hears her own sill, and nothing else.
    assert(Choose(Molly, Home.data(), 5, None, 0, false, {}, {1900., 0., 0.}, 1000.) == 1);
    assert(Choose(Molly, Home.data(), 5, None, 12, false, {}, {1900., 0., 0.}, 1000.) == -1);
    assert(Choose(Ada, Home.data(), 5, None, 0, false, {}, {1900., 0., 0.}, 1000.) == -1);
    // Nobody but Fleur lies on Fleur's.
    const int Full[Count] = {0, 0, 13, 15};
    assert(At(Molly, Full, 12) == 0);
    // Molly's is Fleur's last resort, and only once Molly has settled elsewhere.
    assert(At(Fleur, Full, 11) == 0);
    const int Lent[Count] = {0, 13, 0, 15};
    assert(At(Fleur, Lent, 11) == 12);
}

static void Housewarming(double Dt)
{
    const std::vector<Berth> Home = {Ledge(300., -100., Den::Sill, Fleur, 11), Ledge(300., 100., Den::Sill, Molly, 12),
        Ledge(300., 380., Den::Cushion, -1, 13, 25.), Ledge(300., -380., Den::Dish, -1, 14, 0.), Ledge(-300., 0., Den::Hearth, -1, 15, 0.)};
    Walk W;
    W.Dt = Dt;
    // The wall behind the sills. Nobody is ever inside it.
    W.City.Blocks.push_back({350., -300., 450., 300., 300.});
    W.Start({Fleur, Molly, Ada, Spook});
    auto& G = W.Group;
    double Highest = 0.;
    const auto Run = [&](double Seconds)
    {
        for (double T = 0.; T < Seconds; T += Dt)
        {
            W.Tick(0., 0.);
            W.Check();
            Highest = std::max(Highest, G.Pets[Fleur].At.Z);
            for (int I = 0; I < Count; ++I) for (int J = 0; J < I; ++J)
                if (G.Pets[I].Lodged() && G.Pets[J].Lodged()) assert(G.Pets[I].Nest.Key != G.Pets[J].Nest.Key);
        }
    };
    const auto In = [&](int Who, int Key) { return G.Pets[Who].Nestled() && G.Pets[Who].Nest.Key == Key; };
    Run(.5);
    // She builds, so everybody holds still. That stops nobody from moving in.
    W.Hold = G.Welcome = G.AtEase = true;
    int Pops[Count];
    for (int I = 0; I < Count; ++I) Pops[I] = G.Pets[I].Pops;
    G.Furnish(Home.data(), 2);
    Run(9.);
    for (int I : {Fleur, Molly})
    {
        const Follower& P = G.Pets[I];
        assert(In(I, 11+I) && Range(P.At, Home[I].Seat) < 1. && std::abs(P.At.Z-94.) < 1.);
        // On her own four feet, not in a puff, and facing the room.
        assert(P.Pops == Pops[I] && (P.Doing == Idle::Doze || std::abs(Turn(P.Yaw, 180.)) < 10.));
    }
    assert(Highest > 100. && Highest < 150. && !G.Pets[Ada].Lodged() && !G.Pets[Spook].Lodged());
    // Two minutes later they are where they were, and behaving.
    for (int I = 0; I < 120; ++I)
    {
        Run(1.);
        for (int J : {Fleur, Molly})
            assert(In(J, 11+J) && G.Pets[J].Doing != Idle::Pounce && G.Pets[J].Doing != Idle::Bow && G.Pets[J].Doing != Idle::Weave);
    }
    // The rest of the furniture. Ada eats, and Spookerton takes the fire.
    G.Furnish(Home.data(), 5);
    Run(8.);
    assert(In(Ada, 14) && G.Pets[Ada].Doing == Idle::Eat && In(Spook, 15));
    // An empty dish is no reason to stay. Fleur has lost her sill as well.
    const std::vector<Berth> Fewer = {Home[1], Home[2], Home[4]};
    G.Furnish(Fewer.data(), 3);
    Run(.2);
    assert(!G.Pets[Fleur].Nestled() && In(Molly, 12) && !G.Pets[Ada].Nestled());
    Run(12.);
    assert(In(Fleur, 13));
    // It is back, and so is she.
    G.Furnish(Home.data(), 3);
    Run(14.);
    assert(In(Fleur, 11));
    // Everything goes while they sleep on it.
    G.Furnish(nullptr, 0);
    Run(4.);
    for (const Follower& P : G.Pets) assert(!P.Lodged() && P.At.Z < 1.);
    // Gone in the middle of the jump.
    G.Furnish(Home.data(), 2);
    for (double T = 0.; T < 9. && G.Pets[Fleur].Stay != Follower::Rising; T += Dt) W.Tick(0., 0.);
    assert(G.Pets[Fleur].Stay == Follower::Rising);
    W.Tick(0., 0.);
    G.Furnish(nullptr, 0);
    Run(3.);
    assert(!G.Pets[Fleur].Lodged() && G.Pets[Fleur].At.Z < 1.);
    // Rob joins. Whoever has a place stays in sight, and the rest slip away.
    G.Furnish(Home.data(), 2);
    Run(9.);
    G.Hide = true;
    Run(3.);
    assert(In(Fleur, 11) && In(Molly, 12) && G.Pets[Fleur].Appear >= 1. && G.Pets[Ada].Gone && G.Pets[Spook].Gone);
    // A dish filled while two people build brings her in for as long as it lasts.
    G.Furnish(Home.data(), 4);
    Run(3.);
    assert(In(Ada, 14) && !G.Pets[Ada].Gone && G.Pets[Ada].Appear >= 1.);
    G.Furnish(Home.data(), 2);
    Run(2.);
    assert(G.Pets[Ada].Gone && !G.Pets[Fleur].Gone);
    G.Hide = false;
    Run(2.);
    // She walks off, and everybody comes along.
    W.Hold = G.AtEase = false;
    for (double T = 0.; T < 14.; T += Dt) W.Tick(-300., 0.);
    for (const Follower& P : G.Pets) assert(!P.Lodged() && !P.Gone && Range(P.At, W.Her) < 520.);
}

static void Couch()
{
    // A seat behind a wall is reached in a puff, and a scene calls her off it.
    Walk W;
    const Berth Sill = Ledge(300., -100., Den::Sill, Fleur, 11);
    W.City.Blocks.push_back({150., -4000., 200., 4000., 300.});
    W.Start({Fleur, Molly});
    W.Tick(0., 0.);
    W.Hold = W.Group.Welcome = W.Group.AtEase = true;
    const int Before = W.Group.Pets[Fleur].Pops;
    W.Group.Furnish(&Sill, 1);
    for (int I = 0; I < 300; ++I) W.Tick(0., 0.);
    assert(W.Group.Pets[Fleur].Nestled() && W.Group.Pets[Fleur].Pops == Before+1);
    W.Group.Stage(Fleur, {-200., 0., 0.}, 0.);
    assert(!W.Group.Pets[Fleur].Lodged() && W.Group.Pets[Fleur].Staged);

    // Five on a couch. She has the left end, and nobody else shares.
    Walk C;
    C.Start({Fleur, Molly, Ada, Spook});
    C.Tick(0., 0.);
    const std::vector<Berth> Sofa = {Ledge(300., 0., Den::Couch, -1, 21, 50.), Ledge(300., 100., Den::Couch, -1, 22, 50.),
        Ledge(300., -145., Den::Arm, -1, 23, 69.), Ledge(300., 145., Den::Arm, -1, 24, 69.), Ledge(200., 0., Den::Floor, -1, 25, 0.),
        Ledge(700., -100., Den::Sill, Fleur, 11), Ledge(700., 100., Den::Sill, Molly, 12)};
    C.Group.Furnish(Sofa.data(), int(Sofa.size()));
    C.Hold = C.Group.Welcome = C.Group.AtEase = C.Group.Together = C.Group.Busy = true;
    for (int I = 0; I < 400; ++I) C.Tick(0., 0.);
    for (int I = 0; I < Count; ++I)
    {
        assert(C.Group.Pets[I].Nestled() && OnCouch(C.Group.Pets[I].Nest.Kind));
        for (int J = 0; J < I; ++J) assert(C.Group.Pets[I].Nest.Key != C.Group.Pets[J].Nest.Key);
    }
    // She gets up, and the cats remember what is theirs.
    C.Group.Together = false;
    for (int I = 0; I < 500; ++I) C.Tick(0., 0.);
    assert(C.Group.Pets[Fleur].Nest.Key == 11 && C.Group.Pets[Molly].Nest.Key == 12);
}

// She stands about for a while, and they find something to do together: Ada
// on her boot, or a sneeze that everybody has to look at.
static void Company(double Dt)
{
    Walk W;
    W.Dt = Dt;
    W.Start({Fleur, Molly, Ada, Spook});
    auto& G = W.Group;
    for (double T = 0.; T < 3.; T += Dt) W.Tick(300., 0.);
    int Boots = 0, Sneezes = 0, Went[Count] = {}, Pairs = 0;
    double Last = -1.e9, Sat = 0., Hop = 0., Begun = 0., Looked[Count] = {};
    bool Was = false;
    for (double T = 0.; T < 400.; T += Dt)
    {
        W.Tick(0., 0.);
        W.Check();
        const Follower& Dog = G.Pets[Ada];
        int Sneezer = -1;
        for (int I = 0; I < Count; ++I) if (G.Pets[I].Doing == Idle::Sneeze) { assert(Sneezer < 0 && I != Fleur && I != Spook); Sneezer = I; }
        const bool Now = Dog.Doing == Idle::Boot || Sneezer >= 0;
        assert(!(Dog.Doing == Idle::Boot && Sneezer >= 0));
        if (Now && !Was)
        {
            assert(T-Last > Pack::Gap-Dt*2. && G.Quiet > 4.);
            ++(Sneezer >= 0 ? Sneezes : Boots);
            ++Pairs;
            Begun = T;
        }
        if (Now) Last = T;
        Was = Now;
        if (Dog.Doing == Idle::Boot) assert(Range(Dog.At, W.Her) > 36.);
        // She may have been sitting already. She gets up for this first.
        if (Dog.Doing == Idle::Boot && Dog.Pose.Sit > .9 && T-Begun > .5)
        {
            // On the ground beside her, tail end on the boot, looking out.
            Sat += Dt;
            const double Out = Bearing(Dog.At.X-W.Her.X, Dog.At.Y-W.Her.Y);
            assert(Range(Dog.At, W.Her) > 36. && Range(Dog.At, W.Her) < 56. && std::abs(Turn(Dog.Yaw, Out)) < 34.);
            for (int I = 0; I < Count; ++I) if (I != Ada) assert(Range(Dog.At, G.Pets[I].At) > 60. || G.Pets[I].Doing == Idle::Weave);
        }
        for (int I = 0; I < Count; ++I)
        {
            const Follower& P = G.Pets[I];
            if (P.Sneezes != Went[I]) { assert(P.Sneezes == Went[I]+1 && I == Sneezer); ++Went[I]; }
            if (I == Sneezer) Hop = std::max(Hop, P.Hop);
            if (P.Doing == Idle::Heed) Looked[I] = std::max(Looked[I], std::abs(P.Pose.Glance));
        }
    }
    assert(G.Pairs == Pairs && Boots >= 4 && Sneezes >= 4 && Went[Molly]+Went[Ada] == Sneezes && Went[Molly] && Went[Ada]);
    assert(Sat > Boots*3. && Sat < Boots*5.2 && Hop > 6. && Hop < 9.01);
    assert(Looked[Fleur] > 4. && Looked[Spook] > 4.);

    // Whatever it is, her first step is the end of it, and they come along.
    for (const Idle What : {Idle::Boot, Idle::Sneeze}) for (const double After : {0., .3, .9, 1.25, 2.5, 4.})
    {
        if (What == Idle::Sneeze && After > 1.5) continue;
        Walk V;
        V.Dt = Dt;
        V.Start({Fleur, Molly, Ada, Spook});
        const auto Doing = [&] { bool B = false; for (const Follower& P : V.Group.Pets) B |= P.Doing == What; return B; };
        double T = 0.;
        for (; T < 120. && !Doing(); T += Dt) V.Tick(0., 0.);
        assert(Doing());
        for (double S = 0.; S < After; S += Dt) V.Tick(0., 0.);
        for (double S = 0.; S < .15; S += Dt) V.Tick(420., 0.);
        assert(!Doing());
        for (double S = 0.; S < 3.; S += Dt) { V.Tick(420., 0.); V.Check(); assert(!Doing()); }
        for (const Follower& P : V.Group.Pets) assert(Range(P.At, V.Her) < 520. && P.Pops == 0);
    }
    // A hug is company as well. Nobody sits on a boot or sneezes right after one.
    Walk L;
    L.Dt = Dt;
    L.Start({Fleur, Molly, Ada, Spook});
    for (int Hug = 0; Hug < 4; ++Hug)
    {
        auto& Dog = L.Group.Pets[Ada];
        for (double T = 0.; T < 20.; T += Dt) L.Tick(0., 0.);
        Dog.Called = true;
        Dog.Spot = {L.Her.X-48., L.Her.Y+20., 0.};
        const int Before = L.Group.Pairs;
        for (double T = 0.; T < 6.; T += Dt) L.Tick(0., 0.);
        Dog.Called = false;
        for (double T = 0.; T < Pack::Gap-8.5; T += Dt) { L.Tick(0., 0.); L.Check(); assert(Dog.Doing != Idle::Boot); }
        assert(L.Group.Pairs == Before);
    }
    // Holding still for her does not count, and neither does a wall in the way.
    Walk H;
    H.Dt = Dt;
    H.Start({Fleur, Molly, Ada, Spook});
    H.Hold = true;
    for (double T = 0.; T < 60.; T += Dt) H.Tick(0., 0.);
    assert(H.Group.Pairs == 0);
    Walk N;
    N.Dt = Dt;
    N.City.Blocks = {{-900., -400., 900., -62., 300.}};
    N.Start({Fleur, Molly, Ada, Spook});
    for (double T = 0.; T < 120.; T += Dt) { N.Tick(0., 0.); N.Check(); assert(N.Group.Pets[Ada].Doing != Idle::Boot || N.Group.Pets[Ada].Pose.Sit < 2.); }
}

int main()
{
    for (double Dt : {1./20., 1./30., 1./60., 1./120.}) Company(Dt);
    for (double Dt : {1./20., 1./30., 1./60., 1./144.}) for (double Speed : {420., 810.}) Streets(Dt, Speed);
    Formation();
    Gathering();
    Acts();
    Waiting();
    Away();
    Stairs();
    Takeoff();
    Showdown();
    Listening();
    Wishes();
    for (double Dt : {1./20., 1./60., 1./144.}) Housewarming(Dt);
    Couch();

    Walk W;
    W.Dt = 1./60.;
    W.Start({Fleur, Molly, Ada, Spook});
    assert(Walk::Fastest < 2100. && Walk::Sharpest < 700.);
    const auto Begin = std::chrono::steady_clock::now();
    constexpr int Frames = 200000;
    for (int I = 0; I < Frames; ++I) W.Tick(I/300%2 ? 420. : 0., I/700%2 ? 200. : 0.);
    const double Each = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now()-Begin).count()/Frames;
    assert(Each < 60.);
    std::printf("Four companions kept formation, manners and their footing. %.2f us a frame.\n", Each);
}
