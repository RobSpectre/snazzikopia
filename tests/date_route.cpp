// Run via node --test tests/date_route.test.js, which feeds the baked city.
#include "../Source/Snazzikopia/SnazGrid.h"
#include <iostream>
#include <string>

struct Rect { double MinX, MinY, MaxX, MaxY; };

int main()
{
    using SnazGrid::Point;
    int Areas, Solids, Clicks;
    if (!(std::cin >> Areas >> Solids >> Clicks) || Clicks < 2) return 1;
    std::vector<Rect> Land(Areas), Walls;
    for (auto& R : Land)
        std::cin >> R.MinX >> R.MinY >> R.MaxX >> R.MaxY;
    // ASnazPawn::Blocked on a fresh save, with the player's feet at ground level.
    constexpr double Radius = 29, Height = 166;
    for (int I = 0; I < Solids; ++I)
    {
        double X, Y, Z, W, D, H;
        if (!(std::cin >> X >> Y >> Z >> W >> D >> H)) return 1;
        if (Z + H/2 > 0 && Z - H/2 < Height)
            Walls.push_back({X-W/2, Y-D/2, X+W/2, Y+D/2});
    }
    auto Clear = [&](double X, double Y)
    {
        for (const auto& R : Walls)
        {
            const double DX = X - std::clamp(X, R.MinX, R.MaxX);
            const double DY = Y - std::clamp(Y, R.MinY, R.MaxY);
            if (DX*DX + DY*DY < Radius*Radius) return false;
        }
        return std::any_of(Land.begin(), Land.end(), [&](const Rect& R) {
            return R.MinX <= X && X <= R.MaxX && R.MinY <= Y && Y <= R.MaxY;
        });
    };

    Point Feet{};
    for (int I = 0; I < Clicks; ++I)
    {
        std::string Stop;
        Point Goal;
        if (!(std::cin >> Stop >> Goal.X >> Goal.Y)) return 1;
        if (!I) Feet = Goal;
        const auto Path = SnazGrid::Route(Feet, Goal, Clear);
        // The router may return a partial path for an unreachable target.
        if (Path.empty() || Path.back().X != Goal.X || Path.back().Y != Goal.Y)
        {
            std::cerr << "Cannot reach " << Stop << " at " << Goal.X << ", " << Goal.Y
                      << " from " << Feet.X << ", " << Feet.Y << '\n';
            return 1;
        }
        for (const Point P : Path)
        {
            const double DX = P.X - Feet.X, DY = P.Y - Feet.Y;
            // A clear waypoint can still lead the player through a corner.
            // Check the smoothed segments at finer spacing than the router.
            const int Steps = 1 + int(std::hypot(DX, DY) / 2.5);
            for (int J = 0; J <= Steps; ++J)
            {
                const double X = Feet.X + DX*J/Steps, Y = Feet.Y + DY*J/Steps;
                if (!Clear(X, Y))
                {
                    std::cerr << "Blocked en route to " << Stop << " at " << X << ", " << Y << '\n';
                    return 1;
                }
            }
            Feet = P;
        }
    }
}
