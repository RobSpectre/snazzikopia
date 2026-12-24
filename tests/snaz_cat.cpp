// g++ -std=c++17 -Wall -Wextra -pedantic tests/snaz_cat.cpp -o /tmp/snaz-cat && /tmp/snaz-cat
#include "../Source/Snazzikopia/SnazCat.h"
#include <cassert>
#include <cstdio>
#include <limits>

using SnazCat::State;

static void Check(const State& Cat, bool Molly)
{
    assert(std::abs(Cat.X) <= 75 && std::abs(Cat.Y) <= 60);
    if (Cat.ToHero) assert((Molly ? Cat.Y : -Cat.Y) >= 42);
    assert(Cat.Speed > 0 && Cat.Speed <= 50);
    assert(Cat.Crouch >= 0 && Cat.Crouch <= 1);
    assert(Cat.Cuddle >= 0 && Cat.Cuddle <= 1);
    assert(std::abs(Cat.Wag) <= 1 && std::abs(Cat.Tilt) <= 1);
}

// Approximate the caller's constant speed movement with the two real home offsets.
struct Walker
{
    bool Molly;
    State Cat{};
    double X = Molly ? 49.0 : 0.0, Y = Molly ? 100.0 : -115.0;
    bool Arrived = true;

    void Tick(double Dt, bool Near, bool Still)
    {
        Cat.Step(Dt, Molly, Near, Still, Arrived);
        Check(Cat, Molly);
        const double Dx = Cat.X + (Cat.ToHero ? 0 : Molly ? 49 : 0) - X;
        const double Dy = Cat.Y + (Cat.ToHero ? 0 : Molly ? 100 : -115) - Y;
        const double D = std::hypot(Dx, Dy);
        const double Travel = std::min(D, Cat.Speed * std::min(Dt, 0.25));
        if (D > 0)
        {
            X += Dx * Travel / D;
            Y += Dy * Travel / D;
        }
        Arrived = D - Travel < 14;
    }
};

static void Visit(int Hz)
{
    Walker Cats[2] = {{false}, {true}};
    int Visits[2] = {}, Sniffs[2] = {}, First[2] = {};
    bool Forward[2] = {}, Back[2] = {};
    for (int Frame = 0; Frame < 120 * Hz; ++Frame)
    {
        const bool Near = Frame >= 20 * Hz;
        const bool Still = Frame < 20 * Hz || Frame >= 30 * Hz;
        for (int I = 0; I < 2; ++I)
        {
            Walker& W = Cats[I];
            const State Before = W.Cat;
            W.Tick(Frame % 1291 == 3 ? 4.0 : 1.0 / Hz, Near, Still);
            const State& C = W.Cat;
            if (!Near || !Still) assert(!C.ToHero && C.Cuddle == 0);
            if (!Near && C.Crouch > 0.5 && Before.Crouch <= 0.5) ++Sniffs[I];
            if (C.ToHero && !Before.ToHero)
            {
                if (++Visits[I] == 1) First[I] = Frame;
            }
            if (C.ToHero && C.Cuddle > 0.8)
            {
                assert(std::hypot(C.X - W.X, C.Y - W.Y) < 15);
                Forward[I] |= W.X > 15;
                Back[I] |= W.X < -15;
            }
        }
        assert(Cats[1].Y - Cats[0].Y >= 80);
    }
    assert(First[0] < First[1]);
    for (int I = 0; I < 2; ++I)
    {
        assert(Visits[I] >= 3 && Visits[I] <= 7);
        assert(Sniffs[I] >= 2 && Forward[I] && Back[I]);
    }
}

int main()
{
    for (int Hz : {10, 30, 60, 144}) Visit(Hz);
    for (bool Molly : {false, true})
    {
        State Cat;
        for (double Dt : {-1.0, 0.0, std::numeric_limits<double>::infinity(),
                          std::numeric_limits<double>::quiet_NaN()})
            Cat.Step(Dt, Molly, true, true, true);
        assert(Cat.X == 0 && Cat.Y == 0 && !Cat.ToHero);
        Cat.Step(600, Molly, true, true, true);
        assert(!Cat.ToHero);
        // Even a permanently obstructed path must eventually release the target.
        bool Tried = false;
        for (int I = 0; I < 60; ++I)
        {
            Cat.Step(0.25, Molly, true, true, false);
            Tried |= Cat.ToHero;
            assert(Cat.Cuddle == 0);
        }
        assert(Tried && !Cat.ToHero);
        for (bool Moved : {false, true})
        {
            Walker W{Molly};
            for (int I = 0; I < 150 && W.Cat.Cuddle < 0.9; ++I) W.Tick(0.1, true, true);
            assert(W.Cat.Cuddle >= 0.9);
            W.Tick(0.1, Moved, !Moved);
            assert(!W.Cat.ToHero && W.Cat.Cuddle > 0);
            for (int I = 0; I < 16; ++I) W.Tick(0.1, true, true);
            assert(!W.Cat.ToHero && W.Cat.Cuddle < 0.01);
        }
    }
    std::puts("Fleur and Molly passed wander, approach, rub, interruption and frame gap checks.");
}
