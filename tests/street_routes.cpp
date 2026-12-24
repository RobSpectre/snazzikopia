#include "../Source/Snazzikopia/SnazStreetMap.h"
#include "../Source/Snazzikopia/SnazStreetPeopleRoutes.h"
#include <iostream>
#include <set>
using namespace SnazStreetMap;

struct Box { Point Center,Extent; };
std::vector<Box> Ground, Walls;
bool Dry(Point P)
{
    for (auto B : Ground)
        if (std::abs(P.East-B.Center.East)<=B.Extent.East && std::abs(P.South-B.Center.South)<=B.Extent.South) return true;
    return false;
}
bool Clear(Point P,Point U,double A,double B,std::set<int>& Hits)
{
    const Point V{-U.South,U.East};
    const double X=std::abs(U.East),Y=std::abs(U.South);
    for (int I=-1;I<=1;++I)
        for (int J=-1;J<=1;++J)
            if (!Dry(P+U*(I*A)+V*(J*B))) Hits.insert(-1);
    int I=0;
    for (const auto& W : Walls)
    {
        ++I;
        const Point D=W.Center-P,H=W.Extent;
        if (std::abs(D.East)>=H.East+A*X+B*Y || std::abs(D.South)>=H.South+B*X+A*Y) continue;
        if (std::abs(D.East*U.East+D.South*U.South)>=A+H.East*X+H.South*Y) continue;
        if (std::abs(D.East*V.East+D.South*V.South)>=B+H.East*Y+H.South*X) continue;
        Hits.insert(I);
    }
    return Hits.empty();
}
int Failures=0;
void Sweep(const Path& Road,double A,double B,int Index)
{
    std::set<int> Hits;
    for (double D=0; D<Road.Total(); D+=.08) Clear(Road.At(D),Road.Facing(D),A,B,Hits);
    Clear(Road.At(Road.Total()),Road.Facing(Road.Total()),A,B,Hits);
    if (!Hits.empty())
    {
        ++Failures;
        std::cerr<<Index<<" hits";
        for (int I:Hits)
        {
            if (I<0) std::cerr<<" water";
            else { const auto W=Walls[I-1];std::cerr<<" ("<<W.Center.East<<","<<W.Center.South<<" +"<<W.Extent.East<<","<<W.Extent.South<<")"; }
        }
        std::cerr<<"\n";
    }
}

// The largest curbside car is a 2.82 by 1.52 m sedan. Reserve an SUV-sized
// bay plus a little clearance so a paint or model swap won't clip a wall.
void CheckParking(const std::vector<Point>& Arrivals)
{
    using namespace SnazStreetPeople;
    for (const auto& Space : Parking)
    {
        const Point P=Space.Spot;
        const double Yaw=Space.Yaw*3.141592653589793/180.;
        const Point U{std::sin(Yaw),-std::cos(Yaw)}, V{-U.South,U.East};
        constexpr double Length=1.60, Width=.90;
        auto Fail=[&](const char* Reason)
        {
            ++Failures;
            std::cerr<<"Parking ("<<P.East<<","<<P.South<<"): "<<Reason<<"\n";
        };
        std::set<int> Hits;
        if (!Clear(P,U,Length,Width,Hits)) Fail("obstruction or water");
        // Room to approach from at least one side of the car.
        Hits.clear();
        if (!Clear(P+V*1.35,U,.34,.34,Hits))
        {
            Hits.clear();
            if (!Clear(P-V*1.35,U,.34,.34,Hits)) Fail("no door access");
        }
        for (Point Goal : Arrivals)
            if ((Goal-P).Size()<4.75) Fail("date or shop entrance");
        // Yaws are cardinal, so this is the exact axis-aligned bay. Include
        // the parked fleet in the moving traffic and bus sweeps that follow.
        const Point Half{Length*std::abs(U.East)+Width*std::abs(U.South),
                         Width*std::abs(U.East)+Length*std::abs(U.South)};
        auto CheckWalk=[&](FCorner A,FCorner B)
        {
            const Point Start{A.East,A.South}, End{B.East,B.South};
            const Point D=End-Start;
            for (double T=0.;T<=D.Size();T+=.08)
            {
                const Point Delta=Start+D.Unit()*T-P;
                if (std::abs(Delta.East)<Half.East+.36 && std::abs(Delta.South)<Half.South+.36)
                {
                    Fail("pedestrian route");
                    break;
                }
            }
        };
        for (const auto& Route : Walks)
        {
            CheckWalk(Route.A,Route.Stop);
            CheckWalk(Route.Stop,Route.B);
        }
        Walls.push_back({P,Half});
    }
}
int main()
{
    static_assert(std::size(Lanes)==10 && std::size(Stops)==8 && std::size(Parking)>=6);
    int G,W,N;
    if (!(std::cin>>G>>W>>N)) return 1;
    for (int I=0; I<G; ++I)
    {
        double X,Y,A,B;
        std::cin>>X>>Y>>A>>B;
        Ground.push_back({{(B+Y)/200,-(A+X)/200},{(B-Y)/200,(A-X)/200}});
    }
    for (int I=0; I<W; ++I)
    {
        double X,Y,Z,A,B,C;
        std::cin>>X>>Y>>Z>>A>>B>>C;
        if (Z-C/2.<230. && Z+C/2.>0) Walls.push_back({{Y/100.,-X/100.},{B/200.,A/200.}});
    }
    std::vector<Point> Arrivals;
    for(int I=0; I<N; ++I)
    {
        double X,Y;
        if (!(std::cin>>X>>Y)) return 1;
        Arrivals.push_back({Y/100.,-X/100.});
    }
    CheckParking(Arrivals);
    for(int I=0; I<8; ++I)
    {
        Path Pole; Pole.Add(Stops[I].Pole); Pole.Add(Stops[I].Pole+Point{.01,0});
        Sweep(Pole,.35,.35,100+I);
        Path Curb; Curb.Add(Landing(I)); Curb.Add(Landing(I)+Point{.01,0});
        Sweep(Curb,.35,.35,300+I);
        Walls.push_back({Landing(I),{.35,.35}});
        for(int J=0; J<8; ++J) if (J!=I)
        {
            const auto Route=BusRoute(I,J);
            if ((Route.At(0)-Stops[I].Road).Size()>.001 || (Route.At(Route.Total())-Stops[J].Road).Size()>.001) return 2;
            Sweep(Route,2.7,1.04,200+10*I+J);
        }
    }
    // A car may stop at any point for a crossing player. Keep the full
    // swept bounds of separate loops apart even when traffic gets backed up.
    std::vector<Box> Traffic;
    for(int I=0; I<int(std::size(Lanes)); ++I)
    {
        const Path Road=Circuit(I);
        const double A=I==5?2.7:2.1, B=I==5?1.04:.83;
        Sweep(Road,A,B,I);
        Point Low{1000,1000},High{-1000,-1000};
        for (double D=0;D<Road.Total();D+=.02)
        {
            const Point P=Road.At(D), U=Road.Facing(D);
            const double X=std::abs(U.East)*A+std::abs(U.South)*B;
            const double Y=std::abs(U.South)*A+std::abs(U.East)*B;
            Low={std::min(Low.East,P.East-X),std::min(Low.South,P.South-Y)};
            High={std::max(High.East,P.East+X),std::max(High.South,P.South+Y)};
        }
        const Box Zone{(Low+High)*.5,(High-Low)*.5};
        for (const auto& Other : Traffic)
        {
            const Point Delta=Zone.Center-Other.Center, Span=Zone.Extent+Other.Extent;
            if (std::abs(Delta.East)<Span.East && std::abs(Delta.South)<Span.South)
            {
                std::cerr<<"Overlapping traffic at lane "<<I<<"\n";
                ++Failures;
            }
        }
        Traffic.push_back(Zone);
    }
    return Failures?3:0;
}
