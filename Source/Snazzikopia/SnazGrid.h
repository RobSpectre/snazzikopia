#pragma once

// Pure geometry shared by the native pawn and the standalone regression tests.
#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

namespace SnazGrid
{
    // A grid address marks the middle of a block's base. Two vertical ticks fit
    // in a full block, so a pair of wood decks can sit flush with a stone cube.
    constexpr int Width = 100;
    constexpr int Rise = 50;
    constexpr int Ceiling = 4800;

    inline int Snap(double Value)
    {
        return static_cast<int>(std::floor(Value / Width + 0.5));
    }

    // A positive yaw turns north towards east. Level is independent of yaw.
    inline void RotateOffset(int& North, int& East, int Turns)
    {
        for (int I=0; I<Turns; ++I)
        {
            const int PreviousNorth=North;
            North=-East;
            East=PreviousNorth;
        }
    }

    // Only return an entering face closer than the previous hit. The direction
    // can be orthographic and perfectly axis aligned after rotating the camera.
    template <class Vector>
    bool RayBox(const Vector& Origin, const Vector& Direction, const Vector& Low,
        const Vector& High, double& Distance, int& Axis, int& Side)
    {
        double Enter = 0.0;
        double Leave = Distance;
        int Face = -1;
        for (int I = 0; I < 3; ++I)
        {
            if (std::abs(Direction[I]) < 1.e-9)
            {
                if (Origin[I] < Low[I] || Origin[I] > High[I]) return false;
                continue;
            }
            double A = (Low[I] - Origin[I]) / Direction[I];
            double B = (High[I] - Origin[I]) / Direction[I];
            if (A > B) std::swap(A, B);
            if (A >= Enter)
            {
                Enter = A;
                Face = I;
            }
            Leave = std::min(Leave, B);
            if (Enter >= Leave) return false;
        }
        if (Face < 0) return false;
        Distance = Enter;
        Axis = Face;
        Side = Direction[Face] > 0 ? -1 : 1;
        return true;
    }

    template <class Vector>
    bool TouchesPlayer(const Vector& Feet, double Radius, double Height,
        const Vector& Low, const Vector& High)
    {
        if (Feet[2] >= High[2] - 0.01 || Feet[2] + Height <= Low[2] + 0.01)
            return false;
        const double DX = Feet[0] - std::clamp(Feet[0], Low[0], High[0]);
        const double DY = Feet[1] - std::clamp(Feet[1], Low[1], High[1]);
        return DX * DX + DY * DY < Radius * Radius;
    }

    struct Point
    {
        double X;
        double Y;
    };

    // Click-to-walk takes a straight line whenever possible. For obstacles,
    // search a bounded local half-block grid anchored exactly on the player.
    // No baked navmesh is needed when the player changes the street layout.
    template <class CanStand>
    std::vector<Point> Route(Point Start, Point Goal, CanStand Clear)
    {
        // A grazing pass around a rounded collision corner can clip the
        // player's 29 cm radius for just a few centimetres.
        auto Visible = [&](Point A, Point B, double Spacing = 5.0)
        {
            const double DX = B.X - A.X;
            const double DY = B.Y - A.Y;
            const int Steps = 1 + static_cast<int>(std::hypot(DX, DY) / Spacing);
            for (int I = 1; I <= Steps; ++I)
                if (!Clear(A.X + DX * I / Steps, A.Y + DY * I / Steps)) return false;
            return true;
        };
        if (Visible(Start, Goal)) return {Goal};

        constexpr int Step = Width / 2;
        constexpr int Radius = 84;
        constexpr int Stride = 2 * Radius + 1;
        constexpr int Origin = Stride * Radius + Radius;
        struct Tile
        {
            int Parent = -1;
            int Cost = 1000000;
            int State = 0; // 0 unknown, 1 open, 2 obstructed or expanded
        };
        struct Entry
        {
            int Index;
            int Score;
            int Travel;
            bool operator<(const Entry& B) const
            {
                return Score != B.Score ? Score > B.Score : Travel < B.Travel;
            }
        };
        std::vector<Tile> Grid(Stride * Stride);
        std::priority_queue<Entry> Open;
        const int GX = static_cast<int>(std::round((Goal.X - Start.X) / Step));
        const int GY = static_cast<int>(std::round((Goal.Y - Start.Y) / Step));
        auto Position = [&](int I) -> Point
        {
            return {Start.X + (I % Stride - Radius) * Step, Start.Y + (I / Stride - Radius) * Step};
        };
        auto Remaining = [&](int I)
        {
            const int X = std::abs(I % Stride - Radius - GX);
            const int Y = std::abs(I / Stride - Radius - GY);
            return 10 * std::max(X, Y) + 4 * std::min(X, Y);
        };

        int Closest = Origin;
        Grid[Origin].Cost = 0;
        Open.push({Origin, Remaining(Origin), 0});
        for (int Budget = 3200; Budget > 0 && !Open.empty(); --Budget)
        {
            const Entry Top = Open.top();
            Open.pop();
            const int I = Top.Index;
            if (Grid[I].State == 2) continue;
            Grid[I].State = 2;
            if (Remaining(I) < Remaining(Closest)) Closest = I;
            if (Remaining(I) == 0) break;
            if (I % Stride == 0 || I % Stride == Stride - 1 ||
                I / Stride == 0 || I / Stride == Stride - 1) continue;

            for (int Delta : {1, -1, Stride, -Stride, Stride+1, Stride-1, -Stride+1, -Stride-1})
            {
                const int J = I + Delta;
                Tile& Next = Grid[J];
                const bool Diagonal = std::abs(Delta) != 1 && std::abs(Delta) != Stride;
                const int Cost = Top.Travel + (Diagonal ? 14 : 10);
                if (Next.State == 2 || Cost >= Next.Cost) continue;
                const Point A = Position(I);
                const Point B = Position(J);
                if (Next.State == 0 && !Clear(B.X, B.Y))
                {
                    Next.State = 2;
                    continue;
                }
                // Don't squeeze diagonally through the corners of two blocks.
                if (Diagonal && (!Clear(A.X, B.Y) || !Clear(B.X, A.Y))) continue;
                Next = {I, Cost, 1};
                Open.push({J, Cost + Remaining(J), Cost});
            }
        }

        std::vector<Point> Path;
        for (int I = Closest; I != Origin; I = Grid[I].Parent) Path.push_back(Position(I));
        std::reverse(Path.begin(), Path.end());
        if (Remaining(Closest) == 0 && Visible(Position(Closest), Goal))
        {
            if (Path.empty() || Path.back().X != Goal.X || Path.back().Y != Goal.Y)
                Path.push_back(Goal);
        }
        std::vector<Point> Smoothed;
        for (std::size_t I = 0; I < Path.size(); ++I)
        {
            // Probe possible shortcuts cheaply, then check the chosen segment
            // at full resolution. Back off one waypoint at a time if needed.
            const std::size_t First = I;
            while (I + 1 < Path.size() && Visible(Start, Path[I + 1], 20.0)) ++I;
            while (!Visible(Start, Path[I]))
            {
                if (I == First) return Smoothed;
                --I;
            }
            Start = Path[I];
            Smoothed.push_back(Start);
        }
        return Smoothed;
    }
}
