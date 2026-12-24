// From the project root, run
// g++ -std=c++17 -Wall -Wextra -pedantic tests/snaz_grid.cpp -o /tmp/snaz-grid && /tmp/snaz-grid
#include "../Source/Snazzikopia/SnazGrid.h"

#include <array>
#include <cassert>
#include <cstdio>

using V = std::array<double, 3>;

static void TestBuilder()
{
    using namespace SnazGrid;
    static_assert(Rise * 2 == Width);
    assert(Snap(-150.01) == -2);
    assert(Snap(-50.01) == -1);
    assert(Snap(-50) == 0);
    assert(Snap(49.99) == 0);
    assert(Snap(50) == 1);
    int North = 2, East = -1;
    RotateOffset(North, East, 1);
    assert(North == 1 && East == 2);
    RotateOffset(North, East, 3);
    assert(North == 2 && East == -1);

    const V Low{-50,-50,0}, High{50,50,100};
    double Distance = 1000;
    int Axis = -1;
    int Side = 0;
    // Hit the top of a cube, then the closer half-slab, independent of iteration order.
    assert(RayBox(V{0,0,500}, V{0,0,-1}, Low, High, Distance, Axis, Side));
    assert(Axis == 2 && Side == 1 && Distance == 400);
    assert(RayBox(V{0,0,500}, V{0,0,-1}, V{-50,-50,100}, V{50,50,150}, Distance, Axis, Side));
    assert(Axis == 2 && Side == 1 && Distance == 350);
    assert(!RayBox(V{0,0,500}, V{0,0,-1}, Low, High, Distance, Axis, Side));
    assert(Distance == 350);
    assert(!RayBox(V{51,0,500}, V{0,0,-1}, Low, High, Distance, Axis, Side));
    assert(!RayBox(V{0,0,150}, V{0,0,1}, Low, High, Distance, Axis, Side));

    // An isometric ray crosses both the upper half-slab and the cube beneath.
    // Slide it across the slab's edge to switch from a top hit to a side hit.
    for (bool Top : {true, false})
    for (int First : {0, 1})
    {
        const V Origin{Top ? 475.0 : 505.0, -480, 600}, Direction{-1,1,-1};
        Distance = 600; // Ground plane.
        int Picked = -1;
        for (int Layer : {First, 1 - First})
        {
            const V Min = Layer ? V{-50,-50,100} : Low;
            const V Max = Layer ? V{50,50,150} : High;
            if (RayBox(Origin, Direction, Min, Max, Distance, Axis, Side))
                Picked = Layer;
        }
        assert(Picked == 1 && Distance == (Top ? 450 : 455));
        assert(Axis == (Top ? 2 : 0) && Side == 1);
    }

    // An orthographic ray through each side should snap to its outside neighbor.
    for (int I : {0,1})
    for (int Sign : {-1,1})
    {
        V Origin{0,0,180}, Direction{0,0,-0.8};
        Origin[I] = Sign * 200;
        Direction[I] = -Sign;
        Distance = 1000;
        assert(RayBox(Origin, Direction, Low, High, Distance, Axis, Side));
        assert(Side == Sign && Axis == I && Distance == 150);
    }

    // Landing on a surface and walking past its corners should not stick.
    assert(!TouchesPlayer(V{0,0,100}, 29, 166, Low, High));
    assert(TouchesPlayer(V{0,0,99}, 29, 166, Low, High));
    assert(!TouchesPlayer(V{79,0,0}, 29, 166, Low, High));
    assert(TouchesPlayer(V{78,0,0}, 29, 166, Low, High));
    assert(!TouchesPlayer(V{71,71,0}, 29, 166, Low, High));
    assert(TouchesPlayer(V{70,70,0}, 29, 166, Low, High));
}

// Sample at 1 cm intervals, finer than the router's own clearance probes.
template <class CanStand>
static void CheckRoute(SnazGrid::Point Previous, SnazGrid::Point Goal,
    const std::vector<SnazGrid::Point>& Path, CanStand Clear)
{
    assert(!Path.empty() && Path.back().X == Goal.X && Path.back().Y == Goal.Y);
    for (const auto P : Path)
    {
        const double DX = P.X - Previous.X, DY = P.Y - Previous.Y;
        const int Steps = 1 + static_cast<int>(std::hypot(DX, DY));
        for (int I = 0; I <= Steps; ++I)
            assert(Clear(Previous.X + DX * I / Steps, Previous.Y + DY * I / Steps));
        Previous = P;
    }
}

static void TestWalk()
{
    using namespace SnazGrid;
    const Point Start{0,0};
    const Point Goal{428,7};
    auto Open = [](double, double) { return true; };
    auto Direct = Route(Start, Goal, Open);
    assert(Direct.size() == 1 && Direct[0].X == Goal.X && Direct[0].Y == Goal.Y);

    // A solid rectangle crossing the route should trigger a detour.
    auto Wall = [](double X, double Y)
    {
        return X < 100 || X > 300 || std::abs(Y) > 200;
    };
    auto Detour = Route(Start, Goal, Wall);
    assert(Detour.size() >= 3 && Detour.size() < 10);
    CheckRoute(Start, Goal, Detour, Wall);

    // The shortcut to Bowery skims the northeast corner of a street prop.
    // Its collision falls between two 20 cm line-of-sight samples.
    const Point Magic{-230,2185}, Bowery{20,2035};
    auto Street = [](double X, double Y)
    {
        return !TouchesPlayer(V{X,Y,0}, 29, 166, V{-233,1886,43}, V{-167,2114,57});
    };
    assert(!Street(-153.729, 2139.24));
    const auto Around = Route(Magic, Bowery, Street);
    assert(Around.size() >= 2 && Around.size() < 5);
    CheckRoute(Magic, Bowery, Around, Street);

    // A completely surrounded pawn can't escape through diagonal corners.
    auto Corners = [](double X, double Y)
    {
        return !((std::abs(X) < 30 && std::abs(Y) >= 30) ||
                 (std::abs(Y) < 30 && std::abs(X) >= 30));
    };
    assert(Route(Start, {80,400}, Corners).empty());

    // Off-map clicks return the nearest reachable spot, without unbounded search.
    int Samples = 0;
    auto Shore = [&Samples](double X, double) { ++Samples; return X <= 260; };
    auto Almost = Route(Start, {5000,0}, Shore);
    assert(!Almost.empty() && Almost.back().X == 250);
    assert(Samples < 50000);
}

static void TestBuiltCorridor()
{
    using namespace SnazGrid;
    // A single block wide with four right-angle bends over 44 metres.
    // The player's cylinder has just 21 cm of clearance on each side.
    std::vector<Point> Blocks;
    for (int X = -19; X <= 19; ++X)
    for (int Y = -1; Y <= 5; ++Y)
    {
        const bool Outer = Y == 0 && std::abs(X) >= 6 && std::abs(X) <= 18;
        const bool Inner = Y == 4 && std::abs(X) <= 6;
        const bool Turn = std::abs(X) == 6 && Y >= 0 && Y <= 4;
        if (!Outer && !Inner && !Turn)
            Blocks.push_back({double(X * Width), double(Y * Width)});
    }
    auto Clear = [&](double X, double Y)
    {
        for (const Point B : Blocks)
            if (TouchesPlayer(V{X,Y,0}, 29, 166, V{B.X-50,B.Y-50,0}, V{B.X+50,B.Y+50,100}))
                return false;
        return true;
    };
    const Point Start{-1800,0};
    const Point Goal{1800,0};
    const auto Path = Route(Start, Goal, Clear);
    assert(Path.size() >= 5 && Path.size() <= 10);
    CheckRoute(Start, Goal, Path, Clear);
}

int main()
{
    TestBuilder();
    TestWalk();
    TestBuiltCorridor();
    std::puts("SnazGrid passed: snap, stacking, picking, collision and navigation.");
}
