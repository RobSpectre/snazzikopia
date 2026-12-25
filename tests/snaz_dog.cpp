// g++ -std=c++17 -Wall -Wextra -pedantic tests/snaz_dog.cpp -o /tmp/snaz-dog && /tmp/snaz-dog
#include "../Source/Snazzikopia/SnazDog.h"
#include <cassert>
#include <cstdio>

using SnazDog::State;

static void Check(const State& D)
{
    assert(std::abs(D.X) <= 110. && std::abs(D.Y) <= 200.);
    assert(std::abs(D.BallX) <= 110. && std::abs(D.BallY) <= 200.);
    assert(std::hypot(D.BallX+20., D.BallY+117.) >= 75.);
    assert(D.BallZ >= 10. && D.BallZ < 65.);
    for (double Weight : {D.Hug, D.Sit, D.Scratch}) assert(Weight >= 0. && Weight <= 1.);
    if (!D.ToHero) assert(!D.Waiting && D.Hug == 0. && D.Sit == 0. && D.Scratch == 0. && D.Speed > 0.);
    if (D.Waiting) assert(D.Sit == 1. && D.Speed == 0. && D.Scratch == 0.);
}

static void Play(double Dt)
{
    State D;
    double X = 0., Y = 0., Peak = 10.;
    int Kicks = 0;
    for (double T = 0.; T < 15.; T += Dt)
    {
        const double Distance = std::hypot(D.X-X, D.Y-Y);
        const double Fraction = Distance > 0. ? std::min(1., Dt*D.Speed/Distance) : 0.;
        X += (D.X-X)*Fraction;
        Y += (D.Y-Y)*Fraction;
        const double OldX = D.X;
        D.Step(Dt, T > 7., false, Distance < 20., false);
        Check(D);
        assert(!D.ToHero && std::hypot(X+20., Y+117.) > 65.);
        if (OldX != D.X) ++Kicks;
        Peak = std::max(Peak, D.BallZ);
    }
    assert(Kicks > 12 && Peak > 21.);
}

static void Greeting(double Dt)
{
    State D;
    for (double T = 0.; T < .8; T += Dt) D.Step(Dt, true, true, false, false);
    assert(D.ToHero && D.Speed > 0.);
    for (double T = 0.; T < 3.; T += Dt) D.Step(Dt, true, true, false, true);
    assert(!D.Waiting && D.Hug == 0. && D.Scratch == 0.);
    D.Step(Dt, true, true, true, true); // Only one arrival signal.
    double Paw = 0.;
    for (double T = 0.; T < 12.; T += Dt)
    {
        D.Step(Dt, true, true, false, true); // Holding through arrival cannot pet.
        Check(D);
        assert(D.ToHero && D.Scratch == 0.);
        Paw = std::max(Paw, D.Hug);
        if (T > 1.1) assert(D.Waiting);
    }
    assert(Paw == 1. && D.Waiting);
    D.Step(Dt, true, true, true, false);
    D.Step(Dt, true, true, true, true);
    assert(!D.Waiting && D.Scratch > 0.);
    double Duration = 0.;
    while (D.ToHero && Duration < 4.)
    {
        Check(D);
        assert(D.Scratch > 0.);
        D.Step(Dt, true, true, true, false);
        Duration += Dt;
    }
    assert(!D.ToHero && std::abs(Duration-2.55) < Dt+.001);
    for (double T = 0.; T < 3.; T += Dt)
    {
        D.Step(Dt, true, true, true, false);
        Check(D);
        assert(!D.ToHero);
    }
    for (double T = 0.; T < 2.; T += Dt) D.Step(Dt, true, true, true, false);
    assert(D.Waiting);
}

static void Cancel()
{
    for (int Phase = 0; Phase < 4; ++Phase)
    {
        State D;
        D.Step(.4,true,true,false,false);
        if (Phase >= 1) D.Step(.01,true,true,true,false);
        if (Phase >= 2) D.Step(1.,true,true,false,false);
        if (Phase >= 3) D.Step(.02,true,true,false,true);
        assert(D.ToHero);
        State Walking = D;
        Walking.Step(.01,true,false,true,true);
        D.Step(.01,false,true,true,true);
        assert(!D.ToHero && !Walking.ToHero);
        Check(D);
        Check(Walking);
    }
    State D;
    D.Step(.17,false,false,true,false);
    D.Step(.08,true,true,false,false);
    assert(D.BallZ > 10.);
    D.Step(.33,true,true,false,false);
    assert(D.ToHero);
    D.Step(.3,true,true,false,false);
    assert(D.BallZ == 10. && D.BallX == D.X && D.BallY == D.Y);
}

static void OnAWalk()
{
    // She waits a little longer, sits without a second hug and rests after.
    State D;
    D.Patience = 1.7;
    D.Rest = 11.;
    D.Calm = true;
    for (int I = 0; I < 50; ++I) D.Step(1./30., true, true, false, false);
    assert(!D.ToHero);
    for (int I = 0; I < 3; ++I) D.Step(1./30., true, true, false, false);
    assert(D.ToHero && !D.Waiting);
    D.Step(1./30., true, true, true, false);
    Check(D);
    assert(D.Waiting && D.Hug == 0.);
    D.Step(1./30., true, true, true, true);
    assert(D.Scratch > 0.);
    for (int I = 0; I < 30*12; ++I) D.Step(1./30., true, true, true, false);
    assert(!D.ToHero);
    for (int I = 0; I < 60; ++I) D.Step(1./30., true, true, true, false);
    assert(D.Waiting);
}

int main()
{
    for (double Dt : {1./24., 1./60., 1./144., .1})
    {
        Play(Dt);
        Greeting(Dt);
    }
    Cancel();
    OnAWalk();
    std::puts("SnazDog passed. Ball chase, greetings, pet input, cooldown and cancellation verified.");
}
