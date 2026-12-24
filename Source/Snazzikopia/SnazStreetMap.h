#pragma once

// Street plans use the same east/south metres as src/world.js. Keep all route
// math independent of the renderer so the real swept footprints can be tested.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace SnazStreetMap
{
    struct Point
    {
        double East=0, South=0;
        Point operator+(Point B) const { return {East+B.East,South+B.South}; }
        Point operator-(Point B) const { return {East-B.East,South-B.South}; }
        Point operator*(double S) const { return {East*S,South*S}; }
        double Size() const { return std::hypot(East,South); }
        Point Unit() const { const double L=Size(); return L>.00001 ? *this*(1./L) : Point{}; }
    };

    struct Stop { Point Road, Pole; };
    inline constexpr Stop Stops[] = {
        {{-4,14},{-4,11.38}},      // Tribeca
        {{12,14},{12,11.35}},      // Lower East Side
        {{30,40},{30,42.95}},      // Coney Island
        {{-28,40},{-28,42.7}},     // Staten Island
        {{60,-7},{63,-7}},         // Queens
        {{18,-17.9},{18,-14.9}},   // East Village
        {{-13,-36},{-13,-33.5}},   // Midtown
        {{2,-54},{4.7,-54}}        // Central Park
    };
    // Step onto the sidewalk beside the sign, outside both traffic lanes.
    inline Point Landing(int Index)
    {
        constexpr Point Side[]={{1,0},{1,0},{1,0},{1,0},{0,1},{-1,0},{1,0},{0,1}};
        return Stops[Index].Pole+Side[Index];
    }
    // Junctions are shared. In particular, no diagonal cuts over the East
    // River: cross on the Brooklyn, Pulaski and Queensboro decks.
    inline constexpr Point Junctions[] = {
        {17,14}, {17,40}, {60,40}, {60,-28}, {29,-28}, {29,-37.35},
        {20,-37.35}, {15,-36}, {2,-36}, {3.42,-16.8}, {3.42,-26}, {2,-29}
    };
    inline constexpr int Parent[] = {1,8,10,9,11,17,16,16,9,2,4,12,13,14,15,16,-1,18,19,16};

    struct Path
    {
        std::vector<Point> Marks;
        std::vector<double> Length;
        double Total() const { return Length.empty()?0.:Length.back(); }

        void Add(Point P)
        {
            const double D=Marks.empty()?0.:(P-Marks.back()).Size();
            if (!Marks.empty() && D<.00001) return;
            Length.push_back(Total()+D);
            Marks.push_back(P);
        }
        Point At(double Distance) const
        {
            if (Marks.empty()) return {};
            if (Distance<=0.) return Marks.front();
            if (Distance>=Total()) return Marks.back();
            const auto I=std::upper_bound(Length.begin(),Length.end(),Distance)-Length.begin();
            const double T=(Distance-Length[I-1])/(Length[I]-Length[I-1]);
            return Marks[I-1]*(1.-T)+Marks[I]*T;
        }
        Point Facing(double Distance) const
        {
            return (At(Distance+.16)-At(Distance-.16)).Unit();
        }
        void Round(Point A,Point B,Point C,double Radius)
        {
            const double K=std::min(Radius,.48*std::min((B-A).Size(),(C-B).Size()));
            const Point Entry=B+(A-B).Unit()*K, Exit=B+(C-B).Unit()*K;
            Add(Entry);
            for (int I=1;I<=16;++I)
            {
                const double T=I/16., U=1.-T;
                Add(Entry*(U*U)+B*(2.*U*T)+Exit*(T*T));
            }
        }
    };

    inline Path BusRoute(int From,int To)
    {
        Path Road;
        if (From<0 || To<0 || From>=8 || To>=8 || From==To) return Road;
        std::vector<int> A,B;
        for (int I=From;I>=0;I=Parent[I]) A.push_back(I);
        for (int I=To;I>=0;I=Parent[I]) B.push_back(I);
        while (A.size()>1 && B.size()>1 && A[A.size()-2]==B[B.size()-2])
        {
            A.pop_back();
            B.pop_back();
        }
        B.pop_back();
        A.insert(A.end(),B.rbegin(),B.rend());
        auto Node=[](int I){return I<8 ? Stops[I].Road : Junctions[I-8];};
        Road.Add(Node(From));
        for (size_t I=1;I+1<A.size();++I)
            // Keep the rear corner clear of the lamp at (2,-21). Approach
            // the stop just south of the road centre to straighten out first.
            Road.Round(Node(A[I-1]),Node(A[I]),Node(A[I+1]),A[I]==17?1.6:3.45);
        Road.Add(Node(To));
        return Road;
    }

    struct Lane { Point Start,End; double Offset; };
    // Opposite lanes run on either side of the paint. The rounded endcaps
    // let the same cars circulate without popping in or reversing in place.
    inline constexpr Lane Lanes[] = {
        {{-11,14},{27.8,14},1.03},
        {{-28,-18},{19.4,-18},1.0},
        {{-17,-36.2},{20,-36.2},.91},
        {{1.5,-28.6},{1.5,-24.5},.92},
        {{60,-30},{60,33.4},1.2},
        {{-22.4,40},{67,40},1.18},
        {{17,21.5},{17,33.45},1.05},
        {{29,-53},{29,-26},1.02},
        {{35,-28},{54,-28},1.13},
        {{2,-62},{2,-43},1.05}
    };
    struct Stall { Point Spot; double Yaw; };
    inline constexpr Stall Parking[] = {
        {{6.25,9.25},90},     // Tribeca
        {{22.6,-12.88},-90},  // East Village
        {{56.6,-11},0},       // Queens
        {{24.8,36.48},90},    // Surf Avenue
        {{-1.6,-39.55},-90},  // Midtown
        {{23,9.25},-90}       // Lower East Side
    };
    inline Path Circuit(int Index)
    {
        const Lane& L=Lanes[Index];
        const Point Unit=(L.End-L.Start).Unit();
        const Point Right{-Unit.South,Unit.East};
        Path Road;
        for (int Side : {1,-1})
        {
            const Point Center=Side==1?L.End:L.Start;
            for (int I=0;I<=28;++I)
            {
                const double R=3.141592653589793*I/28.;
                Road.Add(Center+(Right*std::cos(R)+Unit*std::sin(R))*(Side*L.Offset));
            }
        }
        Road.Add(Road.Marks.front());
        return Road;
    }
}
