#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

// The aim preview and live ball advance through exactly the same simulation.
// Distances are centimetres, time is seconds, +X points up the putting green.
namespace SnazPutt
{
    constexpr double HalfX = 635;
    constexpr double HalfY = 1070;
    constexpr double Radius = 21;
    constexpr double CupRadius = 46;
    constexpr double Deceleration = 490;
    constexpr double TimeStep = 1.0 / 120.0;
    constexpr double Bounce = 0.79;

    struct Point
    {
        double X = 0;
        double Y = 0;
        Point operator+(Point B) const { return {X + B.X, Y + B.Y}; }
        Point operator-(Point B) const { return {X - B.X, Y - B.Y}; }
        Point operator*(double K) const { return {X * K, Y * K}; }
        double Dot(Point B) const { return X * B.X + Y * B.Y; }
        double Length() const { return std::sqrt(Dot(*this)); }
    };

    enum class Kind { Amp, Toilet, Rail };
    struct Hazard
    {
        Kind Type;
        Point Center, Half;
    };

    struct Course
    {
        Point Tee, Cup;
        int Par;
        std::vector<Hazard> Hazards;
    };

    inline Course Hole(int Index)
    {
        if (Index == 0)
        {
            return {{-435,-840}, {405,810}, 2, {
                {Kind::Toilet, {0,0}, {150,135}},
                {Kind::Amp, {-505,540}, {130,120}},
                {Kind::Amp, {505,-540}, {130,120}}
            }};
        }
        if (Index == 1)
        {
            return {{405,-825}, {-405,825}, 4, {
                {Kind::Rail, {275,-345}, {360,44}},
                {Kind::Amp, {-85,-345}, {115,105}},
                {Kind::Rail, {-275,345}, {360,44}},
                {Kind::Amp, {85,345}, {115,105}}
            }};
        }
        return {{-410,-845}, {-410,845}, 3, {
            {Kind::Toilet, {-390,0}, {150,135}},
            {Kind::Rail, {-115,0}, {145,44}},
            {Kind::Amp, {465,-460}, {125,125}},
            {Kind::Amp, {465,460}, {125,125}},
            {Kind::Rail, {0,-760}, {42,310}},
            {Kind::Rail, {0,760}, {42,310}}
        }};
    }

    struct Ball
    {
        Point Position, Velocity;
        bool Sunk = false;

        bool Moving() const { return Velocity.Dot(Velocity) > 0; }

        bool Strike(Point Aim)
        {
            const Point Delta = Aim - Position;
            const double Length = Delta.Length();
            if (Sunk || Moving() || Length < Radius) return false;
            // With constant rolling resistance the unobstructed stop is exactly
            // the selected point. A long click at a rail gives a bank shot.
            const double Speed = std::sqrt(2 * Deceleration * std::min(2600.0, Length));
            Velocity = Delta * (Speed / Length);
            return true;
        }

        void Reflect(Point Normal, double Depth)
        {
            if (Depth <= 0) return;
            Position = Position + Normal * Depth;
            const double IntoSurface = Velocity.Dot(Normal);
            if (IntoSurface < 0) Velocity = Velocity - Normal * ((1 + Bounce) * IntoSurface);
        }

        void Step(const Course& Green)
        {
            if (!Moving()) return;
            const double Speed = Velocity.Length();
            const double Dt = std::min(TimeStep, Speed / Deceleration);
            const double Remaining = std::max(0.0, Speed - Deceleration * Dt);
            Position = Position + Velocity * (Dt * (Speed + Remaining) / (2 * Speed));
            Velocity = Remaining < 0.01 ? Point{} : Velocity * (Remaining / Speed);

            Reflect({-1,0}, Position.X + Radius - HalfX);
            Reflect({1,0}, -Position.X + Radius - HalfX);
            Reflect({0,-1}, Position.Y + Radius - HalfY);
            Reflect({0,1}, -Position.Y + Radius - HalfY);
            for (const Hazard& H : Green.Hazards)
            {
                const Point Offset = Position - H.Center;
                const Point Nearest{std::clamp(Offset.X, -H.Half.X, H.Half.X),
                                    std::clamp(Offset.Y, -H.Half.Y, H.Half.Y)};
                const Point Normal = Offset - Nearest;
                const double D = Normal.Length();
                if (D < Radius && D > 0) Reflect(Normal * (1 / D), Radius - D);
            }
            // Hard shots skim over the cup. A soft finish drops cleanly.
            if (Remaining <= 525 && (Position - Green.Cup).Length() < CupRadius)
            {
                Position = Green.Cup;
                Velocity = {};
                Sunk = true;
            }
        }
    };
}
