#pragma once

#include <algorithm>
#include <cmath>

// Local boardwalk coordinates in centimetres. The host moves Ada toward X,Y
// or Snazzica's leg and reports arrival at the previous frame's target.
namespace SnazDog
{
    struct State
    {
        double X = 26., Y = 26., Speed = 355.;
        double BallX = X, BallY = Y, BallZ = 10.;
        double Hug = 0., Sit = 0., Scratch = 0.;
        bool ToHero = false, Waiting = false;
        // Out on a walk she gives Snazzica longer before coming over, and a
        // Calm Ada skips the hug and goes straight to sitting by her leg.
        double Patience = .4, Rest = 3.2;
        bool Calm = false;

        void Step(double Dt, bool Near, bool Still, bool Reached, bool PetPressed)
        {
            if (!std::isfinite(Dt) || Dt < 0.) return;
            const bool Press = PetPressed && !Held;
            Held = PetPressed;
            AdvanceBall(Dt);
            Age += Dt;
            Quiet = Near && Still ? Quiet + Dt : 0.;
            Cooldown = std::max(0., Cooldown - Dt);

            if (Mode != Phase::Play && (!Near || !Still))
            {
                // An arrival report for the leg cannot also count as reaching
                // the ball. The toy finishes its bounce even if Ada runs off.
                Resume(.35);
            }
            else if (Mode == Phase::Play)
            {
                if (Quiet >= Patience && Cooldown == 0.) Enter(Phase::Approach);
                else
                {
                    if (Reached) AtBall = true;
                    if (AtBall && Flight == 0.)
                    {
                        Crouch += Dt;
                        if (Crouch >= .16) Kick();
                    }
                }
            }
            else if (Mode == Phase::Approach)
            {
                if (Reached) Enter(Calm ? Phase::Ask : Phase::Embrace);
            }
            else if (Mode == Phase::Embrace)
            {
                if (Age >= .98) Enter(Phase::Ask);
            }
            else if (Mode == Phase::Ask)
            {
                if (Press)
                {
                    Enter(Phase::Pet);
                    Age = Dt;
                }
            }
            else if (Age >= 2.55) Resume(Rest);

            ToHero = Mode != Phase::Play;
            Waiting = Mode == Phase::Ask;
            Speed = Mode == Phase::Approach ? 470. : Mode == Phase::Play ? ChaseSpeed : 0.;
            Hug = Mode == Phase::Embrace ? Ease(Age / .22) * Ease((.93 - Age) / .30) : 0.;
            Sit = Waiting ? 1. : Mode == Phase::Embrace ? Ease((Age - .62) / .36)
                    : Mode == Phase::Pet ? Ease((2.55 - Age) / .32) : 0.;
            Scratch = Mode == Phase::Pet ? Ease(Age / .18) * Ease((2.55 - Age) / .35) : 0.;
        }

    private:
        enum class Phase { Play, Approach, Embrace, Ask, Pet };
        Phase Mode = Phase::Play;
        double Age = 0., Quiet = 0., Cooldown = 0., Crouch = 0.;
        bool Held = false, AtBall = false;
        int Stop = 0;
        double FromX = 0., FromY = 0., Flight = 0., Elapsed = 0., ChaseSpeed = 355.;

        static double Ease(double T)
        {
            T = std::clamp(T, 0., 1.);
            return T * T * (3. - 2. * T);
        }

        void Enter(Phase Next)
        {
            Mode = Next;
            Age = Crouch = 0.;
            AtBall = false;
        }

        void Resume(double Delay)
        {
            Enter(Phase::Play);
            Cooldown = Delay;
            Quiet = 0.;
        }

        void Kick()
        {
            // The fast cross-boardwalk runs and shorter sidesteps all skirt
            // the player's usual arrival point at (-20,-117), even in transit.
            constexpr double Route[][2] = {
                {91.,160.}, {-70.,174.}, {-101.,-14.}, {87.,-30.}, {90.,-177.},
                {98.,-15.}, {-90.,126.}, {28.,174.}, {-84.,-18.}, {26.,26.}
            };
            FromX = BallX;
            FromY = BallY;
            X = Route[Stop][0];
            Y = Route[Stop][1];
            Stop = (Stop + 1) % int(sizeof(Route) / sizeof(Route[0]));
            ChaseSpeed = Stop % 3 == 0 ? 445. : 365.;
            Flight = .17 + std::hypot(X-FromX, Y-FromY) / 460.;
            Elapsed = Crouch = 0.;
            AtBall = false;
        }

        void AdvanceBall(double Dt)
        {
            if (Flight <= 0.) return;
            Elapsed += Dt;
            if (Elapsed >= Flight)
            {
                BallX = X;
                BallY = Y;
                BallZ = 10.;
                Flight = 0.;
                return;
            }
            const double T = Elapsed / Flight;
            const double Roll = T * (1.32 - .32 * T);
            BallX = FromX + Roll * (X - FromX);
            BallY = FromY + Roll * (Y - FromY);
            // Each rebound has less air time. The ball's centre rests 10 cm up.
            const double Begin = T < .6 ? 0. : T < .88 ? .6 : .88;
            const double End = T < .6 ? .6 : T < .88 ? .88 : 1.;
            BallZ = 10. + 490.5 * Flight * Flight * (T - Begin) * (End - T);
        }
    };
}
