#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

// What hangs on what. A shop sign, an awning, the snow on a roof and the
// goods in a window are drawn apart from the wall that carries them, so when
// the wall steps aside for the camera they have to go with it. Centimetres,
// +Z up, no Unreal types: tests/cutaways.test.js runs these rules over the
// whole baked city.
namespace SnazCutaway
{
    struct Part
    {
        double Min[3], Max[3];
        int Slice; // -1 stays on the street whatever happens
        double Size() const { return (Max[0]-Min[0])*(Max[1]-Min[1])*(Max[2]-Min[2]); }
    };

    // One slice leans on another: when Host goes, Slice goes.
    struct Lean { int Slice, Host; };

    inline constexpr double Touch = 4., Reach = 50.;

    inline double Gap(const Part& A, const Part& B)
    {
        double Most = 0.;
        for (int K = 0; K < 3; ++K) Most = std::max({Most, A.Min[K]-B.Max[K], B.Min[K]-A.Max[K]});
        return Most;
    }

    // Parts within Near of each other, each pair once.
    template<class F> void Pairs(const std::vector<Part>& Parts, double Near, F&& Hit)
    {
        constexpr double Cell = 240.;
        const auto Low = [](double V) { return int(std::floor(V/Cell)); };
        std::unordered_map<std::int64_t, std::vector<int>> Bins;
        const auto Key = [](int X, int Y) { return std::int64_t(X)*1000003+Y; };
        for (int I = 0; I < int(Parts.size()); ++I)
            for (int X = Low(Parts[I].Min[0]-Near); X <= Low(Parts[I].Max[0]+Near); ++X)
                for (int Y = Low(Parts[I].Min[1]-Near); Y <= Low(Parts[I].Max[1]+Near); ++Y)
                    Bins[Key(X, Y)].push_back(I);
        for (const auto& Bin : Bins)
        {
            const auto& In = Bin.second;
            for (std::size_t I = 0; I < In.size(); ++I) for (std::size_t J = I+1; J < In.size(); ++J)
            {
                const Part &A = Parts[In[I]], &B = Parts[In[J]];
                if (Gap(A, B) > Near) continue;
                // Report a pair from the first bin both of them reach.
                const int X = std::max(Low(A.Min[0]-Near), Low(B.Min[0]-Near)), Y = std::max(Low(A.Min[1]-Near), Low(B.Min[1]-Near));
                if (Key(X, Y) == Bin.first) Hit(In[I], In[J]);
            }
        }
    }

    // Parts of one slice that touch make a clump. A clump with its feet on the
    // ground stands by itself. Any other is carried by the clump it touches
    // that leads down to the ground, or by one an arm's length away, as the
    // letters are by the board of a sign.
    inline std::vector<Lean> Hang(const std::vector<Part>& Parts, double Ground, std::vector<int>* Adrift = nullptr)
    {
        const int N = int(Parts.size());
        std::vector<int> Root(N);
        for (int I = 0; I < N; ++I) Root[I] = I;
        const auto Find = [&](int I) { while (Root[I] != I) I = Root[I] = Root[Root[I]]; return I; };
        std::vector<std::pair<int, int>> Across, Near;
        Pairs(Parts, Reach, [&](int I, int J)
        {
            const bool bTouch = Gap(Parts[I], Parts[J]) <= Touch;
            if (bTouch && Parts[I].Slice == Parts[J].Slice) Root[Find(I)] = Find(J);
            else (bTouch ? Across : Near).push_back({I, J});
        });
        std::vector<int> Depth(N, -1); // by clump: steps down to the ground
        std::vector<double> Bulk(N, 0.);
        std::vector<int> Host(N, -2);
        for (int I = 0; I < N; ++I)
        {
            const int R = Find(I);
            Bulk[R] = std::max(Bulk[R], Parts[I].Size());
            if (Parts[I].Min[2] <= Ground || Parts[I].Slice < 0) Depth[R] = 0;
        }
        const auto Climb = [&](const std::vector<std::pair<int, int>>& Links)
        {
            for (bool bMore = true; bMore;)
            {
                bMore = false;
                std::vector<int> Next(N, -1);
                for (const auto& Link : Links) for (int Side = 0; Side < 2; ++Side)
                {
                    const int A = Find(Side ? Link.second : Link.first), B = Find(Side ? Link.first : Link.second);
                    if (A == B || Depth[A] >= 0 || Depth[B] < 0) continue;
                    // The biggest neighbour is the wall, not the lamp on it.
                    if (Next[A] < 0 || Bulk[B] > Bulk[Next[A]]) Next[A] = B;
                }
                for (int I = 0; I < N; ++I) if (Next[I] >= 0) { Host[I] = Next[I]; Depth[I] = Depth[Next[I]]+1; bMore = true; }
            }
        };
        Climb(Across);
        Climb(Near);
        Climb(Across);
        // A house does not go away with the little tree outside it because one
        // bulb of its tile hangs there: what a slice has standing on the ground
        // must be smaller than whatever carries the rest.
        std::unordered_map<int, double> Stands;
        for (int I = 0; I < N; ++I) if (Find(I) == I && Depth[I] == 0) Stands[Parts[I].Slice] = std::max(Stands[Parts[I].Slice], Bulk[I]);
        std::vector<Lean> Leans;
        for (int I = 0; I < N; ++I)
        {
            if (Find(I) != I || Depth[I] == 0) continue;
            if (Host[I] < 0) { if (Adrift) for (int J = 0; J < N; ++J) if (Find(J) == I) Adrift->push_back(J); continue; }
            const int S = Parts[I].Slice, H = Parts[Host[I]].Slice;
            if (H >= 0 && H != S && Stands[S] < Bulk[Host[I]] && std::none_of(Leans.begin(), Leans.end(), [&](const Lean& L) { return L.Slice == S && L.Host == H; }))
                Leans.push_back({S, H});
        }
        return Leans;
    }
}
