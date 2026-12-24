#pragma once

#include <algorithm>
#include <cmath>

namespace SnazCat
{
    // Targets are centimetres from the cat's home, or from Snazzica while visiting.
    // The caller moves the rig and reports arrival at the previous target.
    struct State
    {
        double X = 0, Y = 0, Speed = 35;
        double Cuddle = 0, Crouch = 0, Wag = 0, Tilt = 0;
        bool ToHero = false;

        void Step(double Dt, bool IsMolly, bool Near, bool Still, bool Reached)
        {
            if (!(Dt > 0) || !std::isfinite(Dt)) return;
            // A hitch must not skip the approach and start a rub in midair.
            Dt = std::min(Dt, 0.25);
            Time += Dt;
            const double Side = IsMolly ? 1.0 : -1.0;
            const double Beat = IsMolly ? Time * 0.87 + 2.3 : Time;
            const bool Invited = Near && Still;
            Waiting = Invited ? Waiting + Dt : 0;
            Cooldown -= Dt;
            Elapsed += Dt;

            if (ToHero)
            {
                if (!Invited || (Mode == Approach && Elapsed >= 9) ||
                    (Mode == Rub && Elapsed >= RubTime))
                {
                    Cooldown = (IsMolly ? 14 : 10) + 2.5 * std::sin(Beat);
                    Wander(IsMolly);
                }
                else if (Mode == Approach && Reached)
                {
                    Mode = Rub;
                    Elapsed = 0;
                    RubTime = IsMolly ? 5.8 : 4.7;
                }
            }
            else if (Cooldown <= 0 && Waiting >= (IsMolly ? 2.6 : 1.1))
            {
                ToHero = true;
                Mode = Approach;
                Elapsed = 0;
            }
            else if (Mode == Start || (Mode == Explore && Elapsed >= 8) ||
                     (Mode == Sniff && Elapsed >= Pause))
            {
                Wander(IsMolly);
            }
            else if (Mode == Explore && Reached)
            {
                Mode = Sniff;
                Elapsed = 0;
                Pause = (IsMolly ? 3.1 : 2.3) + 1.1 * std::sin(Beat);
            }

            if (ToHero)
            {
                // Follow the outside of one leg, brushing past it and back.
                const double Arc = Mode == Rub ? 6.283185307 * Elapsed / RubTime : 0;
                X = Side * 22 * std::cos(Arc);
                Y = Side * (47 + 4 * std::cos(2 * Arc));
                Speed = Mode == Rub ? 32 : (IsMolly ? 43 : 49);
            }
            const double Settle = Mode == Sniff ? 0.74 + 0.24 * std::sin(3 * Beat) :
                                  Mode == Rub ? 0.48 : 0.08;
            Cuddle += ((Mode == Rub ? 1.0 : 0.0) - Cuddle) * (1 - std::exp(-4 * Dt));
            Crouch += (Settle - Crouch) * (1 - std::exp(-3 * Dt));
            Wag = 0.65 * std::sin(1.8 * Beat) + 0.35 * std::sin(3.3 * Beat);
            Tilt = (1 - Cuddle) * (0.6 * std::sin(Beat) + 0.4 * std::sin(2.7 * Beat)) - Side * Cuddle;
        }

    private:
        enum Phase { Start, Explore, Sniff, Approach, Rub } Mode = Start;
        double Time = 0, Waiting = 0, Cooldown = 0, Elapsed = 0;
        double Pause = 0, RubTime = 1, Angle = 0;

        void Wander(bool IsMolly)
        {
            Mode = Explore;
            Elapsed = 0;
            ToHero = false;
            Angle += IsMolly ? 2.24 : -2.61;
            const double Radius = 0.76 + 0.24 * std::sin(2.4 * Angle);
            X = 73 * Radius * std::cos(Angle);
            Y = 56 * Radius * std::sin(Angle);
            Speed = (IsMolly ? 31 : 37) + 5 * std::cos(1.7 * Angle);
        }
    };
}
