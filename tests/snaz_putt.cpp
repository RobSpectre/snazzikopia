// g++ -std=c++17 -Wall -Wextra -pedantic tests/snaz_putt.cpp -o /tmp/snaz-putt && /tmp/snaz-putt
#include "../Source/Snazzikopia/SnazPutt.h"
#include <cassert>
#include <cstdio>

using namespace SnazPutt;

static void Play(Ball& B, const Course& Green, Point Aim)
{
    assert(B.Strike(Aim));
    assert(!B.Strike(Aim));
    int Limit = 500;
    while (B.Moving())
    {
        B.Step(Green);
        assert(--Limit > 0);
        assert(std::abs(B.Position.X) <= HalfX - Radius + 1.e-6);
        assert(std::abs(B.Position.Y) <= HalfY - Radius + 1.e-6);
        for (const auto& Obstacle : Green.Hazards)
        {
            const Point Offset = B.Position - Obstacle.Center;
            const Point Nearest{std::clamp(Offset.X,-Obstacle.Half.X,Obstacle.Half.X),
                                std::clamp(Offset.Y,-Obstacle.Half.Y,Obstacle.Half.Y)};
            assert((Offset - Nearest).Length() >= Radius - 1.e-6);
        }
    }
}

int main()
{
    for (int I = 0; I < 3; ++I)
    {
        const Course Green = Hole(I);
        Ball B{Green.Tee, {}};
        assert(!B.Strike(Green.Tee));
        Play(B, Green, Green.Cup);
        assert(!B.Sunk); // obstacles prevent an effortless straight-line putt
        for (int X = -1000; X <= 1000; X += 71)
        for (int Y = -1450; Y <= 1450; Y += 83)
        {
            B = {Green.Tee, {}};
            if ((B.Position - Point{double(X), double(Y)}).Length() >= Radius)
                Play(B, Green, {double(X), double(Y)});
        }
    }
    const std::vector<std::vector<Point>> Solutions{
        {{415,-305}},
        {{-500,-350}, {-175,-150}, {500,380}},
        {{-260,-355}, {300,-216}}
    };
    for (int I = 0; I < 3; ++I)
    {
        auto Green = Hole(I);
        Ball B{Green.Tee, {}};
        for (Point Aim : Solutions[I])
        {
            Play(B, Green, Aim);
            assert((B.Position - Aim).Length() < 0.0001);
        }
        Play(B, Green, Green.Cup);
        assert(B.Sunk);
        assert(!B.Strike(Green.Tee));
    }
    std::puts("SnazPutt passed: all three courses playable, rails and hazards solid.");
}
