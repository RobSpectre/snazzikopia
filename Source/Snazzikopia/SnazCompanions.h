#pragma once

#include <algorithm>
#include <cmath>

// Four very different animals walking the same date. Centimetres, seconds and
// degrees on the game's axes, without Unreal types so the rules also compile
// in tests/snaz_companions.cpp. Pets travel along the breadcrumbs Snazzica
// leaves behind, so any wall, stair or bridge she got past is safe for them.
// Free(X,Y,Z) answers whether feet fit there. It is only asked on a step.
namespace SnazCompanions
{
    enum Pet { Fleur, Molly, Ada, Spook, Count };
    enum class Idle { Stand, Sit, Groom, Swish, Pounce, Bow, Shake, LookUp, Yawn, Doze, Weave, Blink, Eat, Bask, Sneeze, Heed, Boot };

    struct Point { double X = 0, Y = 0, Z = 0; };

    inline double Range(const Point& A, const Point& B) { return std::hypot(A.X-B.X, A.Y-B.Y); }
    inline double Ease(double T) { T = std::clamp(T, 0., 1.); return T*T*(3.-2.*T); }
    inline double Turn(double From, double To) { return std::remainder(To-From, 360.); }
    inline double Bearing(double X, double Y) { return std::atan2(Y, X)*57.29577951308232; }
    inline double Blend(double Rate, double Dt) { return 1.-std::exp(-Rate*Dt); }

    // A place in her house that a pet has opinions about. Seat is where the
    // paws go and Door the floor in front of it, open if nothing stands there.
    enum class Den { Sill, Perch, Cushion, Bed, Beside, Kennel, Cave, Rock, Hearth, Couch, Arm, Floor, Dish, Door };
    struct Berth
    {
        Point Seat, Door;
        double Yaw = 0;      // the way to look once settled
        Den Kind = Den::Cushion;
        int Owner = -1;      // whose name is on it, or nobody's
        int Key = 0;         // never 0, and the same for as long as it stands
        bool Open = true;
    };
    inline bool OnCouch(Den Kind) { return Kind == Den::Couch || Kind == Den::Arm || Kind == Den::Floor; }

    // How much each of them wants it. 0 is best and below 0 is beneath them.
    // Once she sits on the couch, everybody would like to be on the couch.
    inline int Rank(int Who, const Berth& B, bool Together)
    {
        //                                   Sill Perch Cushion Bed Beside Kennel Cave Rock Hearth Couch Arm Floor Dish Door
        static constexpr int Wishes[Count][14] = {
            {0, 4, 3, 5, -1, -1, -1, -1, 7, -1, 6, -1, -1, -1},     // Fleur
            {0, 3, 4, 5, -1, -1, -1, -1, 6, -1, 7, -1, -1, -1},     // Molly
            {-1, -1, -1, -1, 5, 4, -1, -1, 7, 6, -1, 8, 1, 0},      // Ada
            {-1, -1, -1, -1, -1, -1, 4, 0, 3, -1, -1, 6, -1, -1}    // Spookerton
        };
        int Wish = Wishes[Who][int(B.Kind)];
        if (Wish < 0) return -1;
        // Nobody sleeps on Fleur's sill but Fleur. Molly lends hers.
        if (B.Owner >= 0 && B.Owner != Who) return Who == Fleur && B.Owner == Molly ? 9 : -1;
        if (!Together || B.Kind == Den::Dish || B.Kind == Den::Door) return Wish;
        return OnCouch(B.Kind) ? (B.Kind == Den::Floor && Who == Ada ? 2 : 0) : Wish+4;
    }

    // The best place left for this pet, or -1. Taken holds the key each pet
    // has now, 0 for none. Last is one it has had enough of for the moment.
    // Far limits it to places near Her. Her own sill counts from twice that,
    // so the cats are at home on them by the time Snazzica is at the gate.
    inline int Choose(int Who, const Berth* List, int Num, const int* Taken, int Last,
        bool Together = false, Point From = {}, Point Her = {}, double Far = 1.e9)
    {
        int Best = -1;
        double Least = 1.e12;
        for (int I = 0; I < Num; ++I)
        {
            const Berth& B = List[I];
            const int Wish = B.Key == Last ? -1 : Rank(Who, B, Together);
            if (Wish < 0) continue;
            bool Free = Range(B.Seat, Her) <= Far*(B.Owner == Who ? 2. : 1.);
            for (int J = 0; J < Count; ++J) if (J != Who && Taken[J] == B.Key) Free = false;
            // Fleur only borrows Molly's sill while Molly is settled elsewhere.
            if (B.Owner >= 0 && B.Owner != Who && !Taken[B.Owner]) Free = false;
            const double Cost = Wish*10000.+Range(From, B.Seat);
            if (Free && Cost < Least) { Least = Cost; Best = I; }
        }
        return Best;
    }

    struct Trail
    {
        static constexpr int Size = 192;
        static constexpr double Step = 16.;
        struct Crumb { Point P; double S = 0; bool Air = false; };
        // Top is the higher end of a step, where there is room for feet.
        struct Sample { Point P; double Top = 0, Tx = 1, Ty = 0; bool Air = false; };

        void Reset(Point P)
        {
            First = 0;
            Num = 1;
            Crumbs[0] = {P, 0., false};
        }

        // The last crumb is always under her feet. False means she arrived by
        // some other way than walking, and the trail has to be laid again.
        bool Push(Point P, bool Air)
        {
            if (!Num) { Reset(P); return true; }
            if (Range(P, Get(Num-1).P) > 260.) return false;
            if (Num > 1)
            {
                const Crumb& Before = Get(Num-2);
                const double Travel = Range(P, Before.P);
                Crumb& Live = Mine(Num-1);
                Live = {P, Before.S+Travel, Air};
                if (Travel < Step) return true;
            }
            else if (Range(P, Get(0).P) < .01) { Mine(0).P.Z = P.Z; return true; }
            const double S = Get(Num-1).S+(Num == 1 ? Range(P, Get(0).P) : 0.);
            if (Num == Size) First = (First+1)%Size;
            else ++Num;
            Mine(Num-1) = {P, S, Air};
            return true;
        }

        double Head() const { return Num ? Get(Num-1).S : 0.; }
        double Tail() const { return Num ? Get(0).S : 0.; }
        int Length() const { return Num; }
        const Crumb& Get(int I) const { return Crumbs[(First+I)%Size]; }

        int Find(double S) const
        {
            int Low = 0, High = std::max(0, Num-2);
            while (Low < High)
            {
                const int Mid = (Low+High+1)/2;
                if (Get(Mid).S <= S) Low = Mid;
                else High = Mid-1;
            }
            return Low;
        }

        // Hint walks along with a caller reading many samples in order.
        Sample At(double S, int Hint = -1) const
        {
            Sample R;
            if (Num < 2) { R.P = Num ? Get(0).P : Point{}; R.Top = R.P.Z; return R; }
            const int I = Hint >= 0 ? Hint : Find(S);
            const Crumb &A = Get(I), &B = Get(I+1);
            const double D = std::max(.001, B.S-A.S), U = std::clamp((S-A.S)/D, 0., 1.);
            R.P = {A.P.X+(B.P.X-A.P.X)*U, A.P.Y+(B.P.Y-A.P.Y)*U, A.P.Z+(B.P.Z-A.P.Z)*U};
            R.Top = std::max(A.P.Z, B.P.Z);
            R.Air = A.Air || B.Air;
            // Average over neighbouring crumbs. A single short segment turns
            // abruptly where she slid along a wall.
            const Crumb &C = Get(std::max(0, I-2)), &E = Get(std::min(Num-1, I+3));
            const double L = std::max(.001, Range(C.P, E.P));
            R.Tx = (E.P.X-C.P.X)/L;
            R.Ty = (E.P.Y-C.P.Y)/L;
            return R;
        }

        // Nobody can sit halfway through her jump. Prefer the take-off.
        double Ground(double S) const
        {
            if (Num < 2) return Head();
            int I = Find(S);
            if (!Get(I).Air && !Get(I+1).Air) return S;
            for (int J = I; J > 0; --J) if (!Get(J).Air && !Get(J-1).Air) return Get(J).S;
            for (int J = I+1; J < Num-1; ++J) if (!Get(J).Air && !Get(J+1).Air) return Get(J).S;
            return S;
        }

        double Landing(double S) const
        {
            const int I = Find(S);
            for (int J = I; J < Num-1; ++J) if (!Get(J+1).Air) return Get(J+1).S+.01;
            // She never came down. Back to where she took off.
            for (int J = I; Num && J >= 0; --J) if (!Get(J).Air) return Get(J).S;
            return S;
        }

        // After a trip there is no path to follow, so walk one backwards out
        // of the landing spot in the clearest direction, starting behind her.
        template<class F> void Lay(Point P, double Yaw, F&& Free)
        {
            constexpr int Longest = 18;
            double Best = Yaw+180.;
            int Most = -1;
            for (double Swing : {0., 35., -35., 70., -70., 110., -110., 150., -150., 180.})
            {
                const double A = (Yaw+180.+Swing)/57.29577951308232;
                int N = 0;
                while (N < Longest && Free(P.X+std::cos(A)*Step*(N+1), P.Y+std::sin(A)*Step*(N+1), P.Z)
                    && (P.Z < 2. || !Free(P.X+std::cos(A)*Step*(N+1), P.Y+std::sin(A)*Step*(N+1), P.Z-2.))) ++N;
                if (N > Most) { Most = N; Best = A; }
                if (N == Longest) break;
            }
            First = 0;
            Num = Most+1;
            for (int I = 0; I <= Most; ++I)
                Crumbs[I] = {{P.X+std::cos(Best)*Step*(Most-I), P.Y+std::sin(Best)*Step*(Most-I), P.Z}, I*Step, false};
            if (Num == 1) Crumbs[0] = {P, 0., false};
        }

    private:
        Crumb Crumbs[Size];
        int First = 0, Num = 0;
        Crumb& Mine(int I) { return Crumbs[(First+I)%Size]; }
    };

    // Back and Side are a place in the formation, Top is a flat-out sprint.
    // Fan and Out are where they gather when she stops: degrees from the way
    // she faces and centimetres, always beside or behind her.
    // Lag is extra room while they run. The view squashes the ground to about
    // half, so Ada needs it to stay clear of the cats. They close up as she
    // stops, before anybody turns in from behind a corner.
    struct Nature { double Back, Side, Top, Accel, Turn, Body, Stride, Fan, Out, Lag; };
    inline const Nature& Of(int Who)
    {
        static constexpr Nature Natures[Count] = {
            {82., -78., 1060., 2100., 11., 34., 46., -97., 112., 0.},   // Fleur, at heel. She was going this way anyway.
            {110., 78., 1120., 2600., 13., 34., 44., 91., 118., 28.},   // Molly, on the other side until something moves.
            {186., -62., 1330., 3300., 15., 44., 74., -133., 200., 76.},  // Ada, everywhere.
            {258., 46., 1010., 1500., 7., 60., 60., 131., 212., 94.}     // Spookerton brings up the rear.
        };
        return Natures[Who];
    }

    // Repeatable per pet and per turn, whatever the frame rate.
    inline unsigned Roll(int Who, unsigned N)
    {
        unsigned H = (N+1u)*2654435761u ^ (unsigned(Who)+11u)*2246822519u;
        H ^= H >> 15; H *= 3266489917u; H ^= H >> 13;
        return H;
    }

    inline double Length(Idle Act)
    {
        switch (Act)
        {
        case Idle::Groom: return 4.4;
        case Idle::Swish: return 2.7;
        case Idle::Pounce: return 1.9;
        case Idle::Bow: return 2.1;
        case Idle::Shake: return 1.15;
        case Idle::LookUp: return 3.1;
        case Idle::Yawn: return 2.2;
        case Idle::Doze: return 9.5;
        case Idle::Weave: return 5.4;
        case Idle::Blink: return 4.2;
        case Idle::Eat: return 4.;
        case Idle::Bask: return 7.5;
        case Idle::Sneeze: return 1.8;
        case Idle::Heed: return 1.7;
        case Idle::Boot: return 5.;
        default: return 3.6;
        }
    }

    inline Idle Pick(int Who, unsigned N, double Settled)
    {
        using I = Idle;
        static constexpr Idle Lists[Count][8] = {
            {I::Groom, I::Sit, I::Weave, I::Swish, I::Groom, I::LookUp, I::Yawn, I::Doze},
            {I::Pounce, I::LookUp, I::Weave, I::Groom, I::Pounce, I::Shake, I::Swish, I::Sit},
            {I::Bow, I::Shake, I::LookUp, I::Bow, I::Swish, I::Sit, I::Yawn, I::Doze},
            {I::Doze, I::LookUp, I::Swish, I::Sit, I::Doze, I::Yawn, I::LookUp, I::Swish}
        };
        // The first thing each of them does when she stops is the most them.
        if (N%16u == 0u) return Who == Molly ? I::LookUp : Who == Ada ? I::Bow : I::Sit;
        const Idle Act = Lists[Who][Roll(Who, N)%8u];
        return Act == I::Doze && Settled < 11. ? I::Sit : Act;
    }

    // Settled in the house. No pouncing on a windowsill.
    inline Idle Lounge(int Who, Den Kind, unsigned N, double Settled)
    {
        using I = Idle;
        static constexpr Idle Lists[Count][8] = {
            {I::Sit, I::Groom, I::Swish, I::Doze, I::Blink, I::LookUp, I::Yawn, I::Doze},
            {I::LookUp, I::Swish, I::Doze, I::Groom, I::Blink, I::Sit, I::Doze, I::Yawn},
            {I::Doze, I::Swish, I::Sit, I::LookUp, I::Doze, I::Yawn, I::Doze, I::Sit},
            {I::Bask, I::Doze, I::LookUp, I::Bask, I::Doze, I::Yawn, I::Bask, I::Swish}
        };
        if (Kind == Den::Dish) return I::Eat;
        if (Kind == Den::Door) return I::Swish;
        if (Kind == Den::Couch && Who == Ada) return N%3u == 2u ? I::LookUp : I::Doze;
        const Idle Act = Lists[Who][Roll(Who, N)%8u];
        return Act == I::Doze && Settled < 9. ? Who == Spook ? I::Bask : I::Sit : Act;
    }

    // Amounts, blended every frame. The host adds the wobble, so an act can be
    // cut short at any moment without a snap.
    struct Figure
    {
        double Sit = 0, Lie = 0, Bow = 0, Crouch = 0, Leap = 0, Wiggle = 0, Shake = 0;
        double Look = 0, Glance = 0, Tilt = 0, Paw = 0, Shut = 0, Jaw = 0, Pant = 0, Wag = 1;

        void Toward(const Figure& B, double K)
        {
            double* const A = &Sit;
            const double* const G = &B.Sit;
            for (int I = 0; I < 15; ++I) A[I] += (G[I]-A[I])*K;
        }
    };
    static_assert(sizeof(Figure) == 15*sizeof(double), "Figure is blended as an array");

    // The moment it leaves the nose.
    inline constexpr double SneezeAt = 1.2;

    inline Figure Act(int Who, Idle What, double T)
    {
        Figure F;
        const double U = T/Length(What), Bell = Ease(U*6.)*Ease((1.-U)*6.);
        const bool Dog = Who == Ada;
        F.Pant = Dog ? .6 : 0.;
        switch (What)
        {
        case Idle::Stand: break;
        case Idle::Sit:
            F.Sit = 1.;
            // Fleur has noticed you looking. She will not be looking back.
            F.Glance = Who == Fleur ? 24.*std::sin(T*1.1) : 13.*std::sin(T*1.7);
            F.Look = Who == Fleur ? -7. : -3.;
            break;
        case Idle::Groom:
            F.Sit = 1.;
            F.Paw = Bell;
            F.Look = 17.*Bell;
            F.Glance = 11.*Bell;
            F.Tilt = 12.*Bell;
            F.Shut = .8*Bell;
            F.Wag = .4;
            break;
        case Idle::Swish:
            F.Sit = Dog ? 0. : 1.;
            F.Wag = 1.9;
            F.Tilt = 9.*std::sin(T*2.2);
            break;
        case Idle::Pounce:
            // Track a snowflake down, wiggle, and land on nothing at all.
            F.Crouch = Ease(U*7.)*Ease((.52-U)*16.);
            F.Wiggle = F.Crouch*Ease((U-.2)*8.);
            F.Leap = U > .5 && U < .78 ? std::sin((U-.5)/.28*3.14159265) : 0.;
            F.Look = U < .5 ? -24.+46.*Ease(U*2.2) : U < .8 ? -6. : 24.*Ease((1.-U)*8.);
            F.Tilt = U > .8 ? 16.*Ease((1.-U)*8.) : 0.;
            F.Wag = 1.4;
            break;
        case Idle::Bow:
            F.Bow = Bell;
            F.Wiggle = .7*Bell;
            F.Look = -22.*Bell;
            F.Wag = 2.;
            F.Pant = 1.;
            break;
        case Idle::Shake:
            F.Shake = Ease(U*5.)*Ease((1.-U)*3.);
            F.Shut = F.Shake;
            break;
        case Idle::LookUp:
            F.Sit = 1.;
            F.Look = -25.*Bell;
            F.Tilt = (Who == Molly ? 17. : 10.)*Bell*std::sin(T*1.6);
            F.Wag = 1.3;
            break;
        case Idle::Yawn:
            F.Sit = 1.;
            F.Jaw = Ease(U*3.4)*Ease((.86-U)*6.);
            F.Look = -21.*F.Jaw;
            F.Shut = F.Jaw;
            F.Pant = 0.;
            F.Wag = .3;
            break;
        case Idle::Doze:
            F.Lie = Bell;
            F.Look = 13.*Bell;
            F.Tilt = 7.*Bell;
            F.Shut = Ease(U*5.-.6)*Ease((1.-U)*8.);
            F.Pant = 0.;
            F.Wag = .22;
            break;
        case Idle::Weave:
            F.Tilt = 14.*Bell;
            F.Look = -13.*Bell;
            F.Shut = .5*Bell;
            F.Wag = 1.2;
            break;
        case Idle::Blink:
            // Slowly, and on purpose. From a cat there is no higher praise.
            // The follower turns the head to her while it lasts.
            F.Sit = 1.;
            F.Look = -5.*Bell;
            F.Tilt = (Who == Fleur ? -4. : 7.)*Bell;
            F.Shut = Ease((T-1.05)/.55)*Ease((3.05-T)/.6);
            F.Wag = .5;
            break;
        case Idle::Eat:
            F.Bow = .5*Bell;
            F.Look = 25.*Bell+3.*Bell*std::sin(T*9.);
            F.Jaw = Bell*(.35+.35*std::sin(T*15.));
            F.Pant = 0.;
            F.Wag = 1.8;
            break;
        case Idle::Bask:
            F.Sit = 1.;
            F.Shut = Ease(U*7.)*Ease((1.-U)*7.);
            F.Look = -9.*F.Shut;
            F.Glance = 9.*std::sin(T*.7);
            F.Wag = .3;
            break;
        case Idle::Sneeze:
        {
            // A flake on the nose. Cross-eyed at it, three small breaths in,
            // each a little higher than the last, and then all of it at once.
            const double In = Ease((T-.50)*9.)+Ease((T-.72)*9.)+Ease((T-.94)*9.), Out = Ease((T-SneezeAt)*16.);
            F.Look = 6.*Ease(T*5.)*(1.-Ease((T-.42)*8.))-7.*In*(1.-Out)+26.*Out*Ease((1.62-T)*5.);
            F.Shut = Ease((T-.94)*7.)*Ease((1.66-T)*6.);
            F.Jaw = .45*Out*Ease((1.38-T)*9.);
            F.Shake = .5*Ease((T-1.34)*8.)*Ease((1.74-T)*8.);
            F.Pant = 0.;
            F.Wag = .4;
            break;
        }
        case Idle::Heed:
            // Who was that. The follower turns the head.
            F.Sit = Dog ? 0. : 1.;
            F.Wag = .3;
            F.Tilt = 6.*Bell;
            F.Pant = 0.;
            break;
        case Idle::Boot:
            // On her foot, on purpose. It is a very good foot.
            F.Sit = Bell;
            F.Tilt = 8.*Bell;
            F.Look = -13.*Bell;
            F.Pant = 1.;
            F.Wag = 1.6;
            break;
        }
        return F;
    }

    struct Follower
    {
        // The host reads these.
        Point At;
        double Yaw = 0;          // the way she walks, not the way the mesh was modelled
        double Pace = 0;         // measured ground speed, cm/s
        double Phase = 0, Motion = 0, Gallop = 0, Wag = 0, Skid = 0;
        double Appear = 1;       // scale after a pop. Not here yet at zero.
        double Hop = 0;
        int Pops = 0;
        double S = 0;            // distance along the trail
        Figure Pose;
        Idle Doing = Idle::Stand;
        bool Active = false, Staged = false;
        bool Gone = false;       // out of the way until she is back on foot

        // In her house. A pet walks to the door of its berth, thinks about the
        // jump, jumps, turns round and stays there while she builds.
        enum Lodge { Out, Going, Poised, Rising, In, Falling };
        Lodge Stay = Out;
        Berth Nest;
        double Nested = 0;       // seconds since the last change of Stay
        bool Lodged() const { return Stay != Out; }
        bool Nestled() const { return Stay == In; }
        bool Aloft() const { return Stay == Rising || Stay == Falling; }

        // The host may call one pet to a spot, such as Ada to her leg.
        bool Called = false;
        Point Spot;
        bool Reached() const { return Called && Range(At, Spot) < 11.; }
        int Sneezes = 0;         // counts up as each one goes off
        Point Bound() const { return Mark; } // where a staged pet is on its way to

    private:
        friend struct Pack;
        Point Mark;
        double MarkYaw = 0;
        double Speed = 0, OffX = 0, OffY = 0, Tight = 0;
        double Age = 0, Settled = 0, ActAge = 0, Around = 0, Checked = 0, Looked = 0;
        double Antic = 0, AnticAge = 0, Next = 2.6, Start = 0, Cheering = 0, Rush = 0;
        int Whim = 0;            // 0 none, 1 ahead or around, 2 distracted
        bool WasGoing = false, Coast = false, Content = false;
        unsigned Turn = 0, Whims = 0;
        Point Asked;
        bool HasAsked = false;
        Point Leapt;
        double Restless = 0, Tried = 0, Stuck = 0;
        bool Evicted = false, Patient = false;
        int Bored = 0;           // the key of the last berth it left by choice
    };

    struct Pack
    {
        Follower Pets[Count];
        Trail Path;
        static constexpr double Lost = 1400.;
        // Set while there is nowhere for a pet to be: she is in a car, on the
        // bus or a ride, playing golf or sharing the lot with Rob. They slip
        // away and turn up beside her afterwards.
        bool Hide = false;
        // A conversation is filmed with Snazzica in the middle and the other
        // speaker on her right. Everyone else finds a seat on the left, close
        // enough to listen and clear of each other. +X is away from the lens.
        bool Seated = false;
        static constexpr double Seats[Count][2] = {{-14., -104.}, {-58., -186.}, {78., -150.}, {62., -258.}};

        // Bring a pet into the group from wherever it already stands.
        template<class F> void Join(int Who, Point From, double Yaw, F&& Free)
        {
            Follower& P = Pets[Who];
            const int Pops = P.Pops;
            const unsigned Next = P.Turn;
            P = Follower{};
            P.Pops = Pops;
            P.Turn = Next;
            P.At = From;
            P.Yaw = Yaw;
            P.Active = true;
            // Off her feet, or before her first step, the next Step decides.
            if (!Broken && Path.Length() && !Connect(Who, Free)) Pop(Who, Who*.09);
        }
        void Leave(int Who) { Pets[Who].Active = false; }

        // Sit is for waiting somewhere nicely instead of standing ready.
        void Stage(int Who, Point Mark, double Yaw, bool Sit = false)
        {
            Follower& P = Pets[Who];
            if (!P.Active) return;
            P.Stay = Follower::Out;
            P.Patient = Sit;
            if (P.Gone || (!P.Staged && Range(P.At, Mark) > 720.))
            {
                P.At = Mark;
                P.Yaw = Yaw;
                P.Appear = -.08*Who;
                P.Gone = false;
                ++P.Pops;
            }
            P.Staged = true;
            P.Mark = Mark;
            P.MarkYaw = Yaw;
        }
        template<class F> void Release(F&& Free)
        {
            for (int I = 0; I < Count; ++I) if (Pets[I].Active && Pets[I].Staged)
            {
                Pets[I].Staged = false;
                if (!Broken && !Connect(I, Free)) Pop(I, I*.09);
            }
        }
        void Cheer(int Who) { Pets[Who].Cheering = 1.15; }

        // While she builds they sit and watch. If she wanders off with the
        // blocks still in hand they tag along until she settles again.
        bool Watching(bool Building, Point Her)
        {
            if (!Building || Quiet > 1.2) Along = false;
            else for (const Follower& P : Pets)
                if (P.Active && !P.Staged && !P.Gone && !P.Lodged() && Range(P.At, Her) > 640.) Along = true;
            return Building && !Along;
        }

        // Everywhere in her house that a pet might like, listed by the host
        // whenever a piece changes. Whoever loses a place hops down.
        static constexpr int Places = 64;
        static constexpr double Reach = 1000., Leash = 1300.;
        Berth Berths[Places];
        int NumBerths = 0;
        bool Welcome = false;    // they may use the house at all just now
        bool AtEase = false;     // she is standing still, sitting or building
        bool Together = false;   // she is on the couch
        bool Busy = false;       // sitting or building, so not one for cuddles
        void Furnish(const Berth* List, int Num)
        {
            NumBerths = std::clamp(Num, 0, int(Places));
            std::copy(List, List+NumBerths, Berths);
            for (Follower& P : Pets) if (P.Lodged())
            {
                const Berth* Still = nullptr;
                for (int I = 0; I < NumBerths; ++I) if (Berths[I].Key == P.Nest.Key) Still = Berths+I;
                if (Still && P.Stay != Follower::Falling) P.Nest = *Still;
                else if (!Still) P.Evicted = true;
            }
            for (Follower& P : Pets) P.Tried = 0.;
        }

        // Track is false whenever she is not on foot. Hold keeps everybody
        // where they are: building, talking, activities and rides.
        template<class F> void Step(double Dt, Point Her, double HerYaw, bool Air, bool Track, bool Hold, F&& Free)
        {
            if (!(Dt > 0) || !std::isfinite(Dt)) return;
            Dt = std::min(Dt, .1);
            const double Before = Path.Head();
            if (!Track) Broken = true;
            else if (Broken || !Path.Length() || !Path.Push(Her, Air))
            {
                Path.Lay(Her, HerYaw, Free);
                Broken = false;
                HerPace = Quiet = 0.;
                for (int I = 0; I < Count; ++I)
                    if (Pets[I].Active && !Pets[I].Staged && !Pets[I].Gone && !Pets[I].Lodged() && !Connect(I, Free)) Pop(I, I*.09);
            }
            else
            {
                const double Now = (Path.Head()-Before)/Dt;
                HerPace += (Now-HerPace)*Blend(10., Dt);
                Quiet = Now < 15. ? Quiet+Dt : 0.;
            }
            if (!Track) { HerPace = 0.; Quiet += Dt; }
            Strung += ((Quiet < .07 && HerPace > 60. ? 1. : 0.)-Strung)*Blend(Quiet < .07 ? 3. : 9., Dt);
            for (int I = 0; I < Count; ++I) if (Pets[I].Active && !Pets[I].Staged) MoveIn(I, Dt, Her, Free);
            for (int I = 0; I < Count; ++I)
            {
                Follower& P = Pets[I];
                if (Seated != WasSeated) P.Content = false;
                if (!P.Active || P.Staged || P.Lodged()) continue;
                if (Hide) P.Gone = true;
                else if (P.Gone && !Broken) { P.Gone = false; Pop(I, I*.09); }
            }
            WasSeated = Seated;
            for (int I = 0; I < Count; ++I) if (Pets[I].Active) Walk(I, Dt, Her, HerYaw, Track, Hold, Free);
            Company(Dt, Her, HerYaw, Track, Hold, Free);
        }

        double HerPace = 0, Quiet = 0;
        // Now and then two of them, or one of them and her boots, have some
        // business together. The first step she takes is the end of it.
        static constexpr double Gap = 14.;
        int Pairs = 0;

    private:
        double Since = 0, Coming = 0; // since the last one was over, and on her way to the next
        int Sneezer = -1, Sitter = -1;
        Point Boot;

        // Standing about on the ground with nothing on.
        bool Loose(int Who) const
        {
            const Follower& P = Pets[Who];
            return P.Active && !P.Staged && !P.Gone && !P.Lodged() && !P.Called && P.Appear >= 1. && P.Whim == 0 && P.Tight <= 0. &&
                P.Settled > 1.5 && P.Pace < 5. && P.Hop <= 0. && P.Doing != Idle::Weave && P.Doing != Idle::Pounce && P.Doing != Idle::Doze;
        }
        void Begin(int Who, Idle What, double Delay = 0.)
        {
            Pets[Who].Doing = What;
            Pets[Who].ActAge = -Delay;
        }
        template<class F> void Company(double Dt, const Point& Her, double HerYaw, bool Track, bool Hold, F&& Free)
        {
            const bool Fine = Track && !Hold && !Hide && !Seated && !Busy && Quiet > 4.;
            if (Sitter >= 0)
            {
                Follower& P = Pets[Sitter];
                // It starts once she is there and the right way round. If that
                // takes her too long, something is in the way.
                if (P.ActAge < .1 && (Range(P.At, Boot) > 8. || std::abs(Turn(P.Yaw, Bearing(Boot.X-Her.X, Boot.Y-Her.Y)-12.)) > 18.)) { P.ActAge = 0.; Coming += Dt; }
                const bool Over = P.Doing != Idle::Boot || Coming > 3.;
                if (Fine && !Over && P.Active && !P.Staged && !P.Gone && !P.Called && !P.Lodged()) return;
                if (P.Doing == Idle::Boot) { P.Doing = Idle::Stand; P.ActAge = 0.; }
                P.Content = false;
                Sitter = -1; Since = Coming = 0.;
                return;
            }
            if (Sneezer >= 0)
            {
                Follower& P = Pets[Sneezer];
                const bool Over = P.Doing != Idle::Sneeze || P.ActAge >= Length(Idle::Sneeze)-.01;
                if (P.Doing == Idle::Sneeze && P.ActAge >= SneezeAt && P.ActAge-Dt < SneezeAt)
                {
                    ++P.Sneezes;
                    // Everybody else has heard it, a fifth of a second later.
                    for (int I = 0; I < Count; ++I)
                        if (I != Sneezer && Pets[I].Active && !Pets[I].Staged && !Pets[I].Gone && !Pets[I].Lodged() && !Pets[I].Called && Pets[I].Pace < 24. &&
                            Pets[I].Settled > .5 && Pets[I].Doing != Idle::Weave && Pets[I].Doing != Idle::Doze && Pets[I].Whim == 0) Begin(I, Idle::Heed, .2);
                }
                if (!Over) return;
                Heard = Sneezer;
                // Until Ada joins, there is only one nose for it. It gets longer rests.
                Sneezer = -1; Since = Pets[Ada].Active ? 0. : -60.;
                return;
            }
            Since += Dt;
            // Ada coming over for a hug is company enough for a while.
            if (Pets[Ada].Called) Since = std::min(Since, 8.);
            if (!Fine || Since < Gap+Roll(6, unsigned(Pairs))%12u) return;
            // Ada's turn, then whoever has a nose for it.
            const unsigned R = Roll(5, unsigned(Pairs));
            if (Pairs%2 == 0 && Loose(Ada))
            {
                // Beside her right boot, tail end first.
                const double A = (HerYaw+90.)/57.29577951308232;
                Boot = {Her.X+46.*std::cos(A), Her.Y+46.*std::sin(A), Her.Z};
                const Point Rear{Her.X+92.*std::cos(A+1.57), Her.Y+92.*std::sin(A+1.57), Her.Z};
                // Only from behind or beside her. Nobody crosses in front.
                const double Off = Turn(HerYaw, Bearing(Pets[Ada].At.X-Her.X, Pets[Ada].At.Y-Her.Y));
                bool Room = std::abs(Off) > 80. && std::abs(Pets[Ada].At.Z-Her.Z) < 3. && Clear(Pets[Ada].At, Rear, Free) && Clear(Rear, Boot, Free);
                for (int I = 0; I < Count; ++I) if (I != Ada && Pets[I].Active && !Pets[I].Gone && (Pets[I].Doing == Idle::Weave || Range(Pets[I].At, Boot) < 66.)) Room = false;
                if (Room) { ++Pairs; Sitter = Ada; Begin(Ada, Idle::Boot); return; }
            }
            const int Who = R%2u && Loose(Molly) ? int(Molly) : Loose(Ada) ? int(Ada) : Loose(Molly) ? int(Molly) : -1;
            if (Who < 0) { Since = Gap-1.; return; }
            ++Pairs;
            Sneezer = Heard = Who;
            Begin(Who, Idle::Sneeze);
        }
        int Heard = -1;          // who they are all looking at

        bool Broken = false, Along = false, WasSeated = false;
        double Strung = 0;

        double Behind(int Who) const { return Of(Who).Back+Of(Who).Lag*Strung; }
        double Slot(int Who) const
        {
            return std::max(Path.Tail(), Path.Ground(Path.Head()-Behind(Who)));
        }
        void Pop(int Who, double Delay, double S = -1.)
        {
            Follower& P = Pets[Who];
            P.S = S < 0. ? Slot(Who) : S;
            const auto Place = Path.At(P.S);
            P.At = Place.P;
            P.Yaw = Bearing(Place.Tx, Place.Ty);
            P.OffX = P.OffY = P.Speed = P.Pace = P.Motion = P.Settled = 0.;
            P.Tight = 0.;
            P.Appear = -Delay;
            P.Whim = 0;
            P.Doing = Idle::Stand;
            P.HasAsked = false;
            ++P.Pops;
        }
        template<class F> bool Clear(const Point& A, const Point& B, F&& Free) const
        {
            if (std::abs(A.Z-B.Z) > 30.) return false;
            const int N = 1+int(Range(A, B)/32.);
            for (int I = 0; I <= N; ++I)
            {
                const double U = double(I)/N;
                if (!Free(A.X+(B.X-A.X)*U, A.Y+(B.Y-A.Y)*U, std::max(A.Z, B.Z))) return false;
            }
            return true;
        }
        // Walk over in a straight line if there is one, to the pet's place or
        // to the closest part of her path.
        template<class F> bool Connect(int Who, F&& Free)
        {
            Follower& P = Pets[Who];
            double S = Slot(Who);
            if (Range(P.At, Path.At(S).P) > 620. || !Clear(P.At, Path.At(S).P, Free))
            {
                double Best = 420.;
                S = -1.;
                for (int I = 0; I < Path.Length(); I += 2)
                {
                    const auto& C = Path.Get(I);
                    const double D = Range(P.At, C.P);
                    if (!C.Air && D < Best) { Best = D; S = C.S; }
                }
                if (S < 0. || Path.Head()-S > Lost || !Clear(P.At, Path.At(S).P, Free)) return false;
            }
            const Point To = Path.At(S).P;
            P.S = S;
            P.OffX = P.At.X-To.X;
            P.OffY = P.At.Y-To.Y;
            P.HasAsked = false;
            return true;
        }

        void Enter(Follower& P, Follower::Lodge Stay)
        {
            P.Stay = Stay;
            P.Evicted = false;
            P.Nested = 0.;
            P.Leapt = P.At;
        }
        // Straight onto the seat in a puff, when there is no way to walk.
        void Appear(int Who, double Delay)
        {
            Follower& P = Pets[Who];
            P.At = P.Nest.Seat;
            P.Yaw = P.Nest.Yaw;
            P.Speed = P.Pace = P.Motion = P.Settled = P.ActAge = 0.;
            P.Appear = -Delay;
            P.Gone = false;
            P.Doing = Idle::Stand;
            ++P.Pops;
            Enter(P, Follower::In);
        }
        template<class F> void MoveOut(int Who, F&& Free)
        {
            Follower& P = Pets[Who];
            if (P.Stay == Follower::Falling) return;
            // Anybody up on something jumps down first.
            const double Floor = P.Nest.Door.Z;
            const bool Up = P.Stay == Follower::Rising || (P.Stay == Follower::In && P.At.Z > Floor+12.);
            if (Up && P.Nest.Open && !Hide) { Enter(P, Follower::Falling); return; }
            P.Stay = Follower::Out;
            P.Doing = Idle::Stand;
            P.Settled = P.ActAge = 0.;
            P.Tried = 1.5;
            if (Hide || Broken) return;
            if (Up || !Connect(Who, Free)) Pop(Who, 0.);
        }
        // Who lives where. Asked about three times a second at the most.
        template<class F> void MoveIn(int Who, double Dt, const Point& Her, F&& Free)
        {
            Follower& P = Pets[Who];
            P.Nested += Dt;
            if (P.Lodged())
            {
                if (P.Evicted || !Welcome || Range(P.Nest.Seat, Her) > Leash*(P.Nest.Owner == Who ? 2. : 1.) || P.Called ||
                    (Quiet > .8 && P.Nested > 1. && Close(Who, P.Nest, Her)))
                {
                    P.Evicted = false;
                    MoveOut(Who, Free);
                    return;
                }
            }
            if (!Welcome || !AtEase || !NumBerths || P.Called || P.Aloft() || P.Stay == Follower::Poised) return;
            if ((P.Tried -= Dt) > 0.) return;
            P.Tried = .35+.11*Who;
            if (P.Stay == Follower::In) P.Restless -= P.Tried;
            if (!P.Lodged()) { Seek(Who, Her); return; }
            // Her own sill is her own sill. Anywhere else gets old in a minute.
            const int Now = Rank(Who, P.Nest, Together);
            const bool Stale = P.Stay == Follower::In && Now > 0 && P.Restless < 1.;
            const int Next = Suits(Who, Her, Stale ? P.Nest.Key : P.Bored);
            if (Stale) P.Restless = 40.+Roll(Who, P.Turn)%30u;
            if (Next < 0 || Berths[Next].Key == P.Nest.Key) return;
            const int Wish = Rank(Who, Berths[Next], Together);
            if (!(Wish+2 < Now) && !(Stale && Wish <= Now+3)) return;
            // Down first, and the floor is where the next one is chosen.
            if (Now > 0) P.Bored = P.Nest.Key;
            const bool Up = P.Stay == Follower::In && P.At.Z > P.Nest.Door.Z+12. && P.Nest.Open;
            if (Up) Enter(P, Follower::Falling);
            else Seek(Who, Her);
        }
        // Ada would rather be wherever Snazzica stands with her hands free.
        bool Close(int Who, const Berth& B, const Point& Her) const
        {
            return Who == Ada && !Busy && B.Kind != Den::Dish && B.Kind != Den::Door && Range(B.Seat, Her) < 240.;
        }
        int Suits(int Who, const Point& Her, int Last) const
        {
            int Taken[Count] = {};
            for (int I = 0; I < Count; ++I) if (Pets[I].Active && Pets[I].Lodged()) Taken[I] = Pets[I].Nest.Key;
            const int Best = Choose(Who, Berths, NumBerths, Taken, Last, Together, Pets[Who].At, Her, Reach);
            return Best >= 0 && !Close(Who, Berths[Best], Her) ? Best : -1;
        }
        bool Seek(int Who, const Point& Her)
        {
            Follower& P = Pets[Who];
            int Next = Suits(Who, Her, P.Bored);
            if (Next < 0 && P.Bored) Next = Suits(Who, Her, 0);
            P.Bored = 0;
            if (Next < 0) return false;
            P.Nest = Berths[Next];
            P.Restless = 41.+Roll(Who, P.Turn)%30u;
            P.Whim = 0;
            P.Tight = P.Stuck = P.Speed = 0.;
            if (P.Gone || Hide) Appear(Who, .12*Who);
            else Enter(P, Follower::Going);
            return true;
        }
        // One step of a pet on its way in, up, or down again.
        template<class F> void Lodge(int Who, double Dt, const Point& Her, F&& Free)
        {
            Follower& P = Pets[Who];
            const Nature& N = Of(Who);
            const Berth& B = P.Nest;
            const bool Climb = B.Seat.Z > B.Door.Z+12.;
            if (P.Stay == Follower::Going)
            {
                const Point To = Climb ? B.Door : B.Seat;
                const double D = Range(P.At, To);
                // He has to gather himself up before he can go anywhere.
                if (Who == Spook && P.Nested < .9) return;
                if (P.Nested > 11. || (Climb && !B.Open) || P.Stuck > .7 || std::abs(To.Z-P.At.Z) > 60. ||
                    (Climb && Range(B.Door, B.Seat) > 145.)) { Appear(Who, 0.); return; }
                if (D < 7.)
                {
                    Enter(P, Climb ? Follower::Poised : Follower::In);
                    P.Settled = P.ActAge = 0.;
                    P.Doing = Idle::Stand;
                    return;
                }
                const bool Eager = Who == Ada && (B.Kind == Den::Dish || B.Kind == Den::Door);
                const double Fast = std::min(N.Top*(Eager ? .62 : .27), 70.+3.6*D), Step = std::min(D, Fast*Dt);
                const double Way = std::atan2(To.Y-P.At.Y, To.X-P.At.X);
                bool Moved = false;
                for (double Swing : {0., .5, -.5, 1., -1., 1.5, -1.5})
                {
                    // Keep to one side of an obstacle until it is behind them.
                    const double A = Way+(P.Stuck < 0. ? -Swing : Swing);
                    const Point Try{P.At.X+Step*std::cos(A), P.At.Y+Step*std::sin(A), P.At.Z};
                    if (D > 40. && !Free(Try.X+9.*std::cos(A), Try.Y+9.*std::sin(A), std::max(P.At.Z, To.Z)+.1)) continue;
                    P.At.X = Try.X;
                    P.At.Y = Try.Y;
                    Moved = true;
                    break;
                }
                P.Stuck = Moved && Range(P.At, To) < D-Step*.05 ? 0. : P.Stuck+Dt;
                P.At.Z += (To.Z-P.At.Z)*Blend(9., Dt);
                return;
            }
            if (P.Stay == Follower::Poised)
            {
                P.At.Z += (B.Door.Z-P.At.Z)*Blend(17., Dt);
                if (P.Nested > (Who == Fleur ? .75 : .6)) Enter(P, Follower::Rising);
                return;
            }
            if (P.Aloft())
            {
                const bool Down = P.Stay == Follower::Falling;
                const Point& To = Down ? B.Door : B.Seat;
                const double U = std::min(1., P.Nested/.42);
                // Up before over, so that nobody goes through the edge of a sill.
                const double Go = Down ? 1.-std::pow(1.-U, 1.7) : std::pow(U, 1.7);
                P.At.X = P.Leapt.X+(To.X-P.Leapt.X)*Go;
                P.At.Y = P.Leapt.Y+(To.Y-P.Leapt.Y)*Go;
                P.At.Z = P.Leapt.Z+(To.Z-P.Leapt.Z)*U+(Down ? 16. : 24.+.3*std::max(0., To.Z-P.Leapt.Z))*4.*U*(1.-U);
                if (U < 1.) return;
                P.At = To;
                if (!Down) { Enter(P, Follower::In); P.Settled = P.ActAge = 0.; P.Doing = Idle::Stand; return; }
                P.Stay = Follower::Out;
                P.Settled = P.ActAge = 0.;
                P.Doing = Idle::Stand;
                if (Welcome && AtEase && Seek(Who, Her)) return;
                P.Tried = 1.5;
                if (!Broken && !Hide && !Connect(Who, Free)) Pop(Who, .1);
                return;
            }
            // In. The seat may have been moved a little by a new neighbour.
            const double K = Blend(12., Dt);
            P.At.X += (B.Seat.X-P.At.X)*K;
            P.At.Y += (B.Seat.Y-P.At.Y)*K;
            P.At.Z += (B.Seat.Z-P.At.Z)*K;
        }
        void Recline(int Who, double Dt, bool Facing)
        {
            Follower& P = Pets[Who];
            P.Settled += Dt;
            P.ActAge += Dt;
            // Up, all the way round, and only then down.
            if (P.Doing == Idle::Stand && (!Facing || P.Settled < .3)) { P.ActAge = 0.; return; }
            if (P.Doing != Idle::Stand && P.ActAge < Length(P.Doing)) return;
            const bool First = P.Doing == Idle::Stand && P.Settled < 3.;
            P.ActAge = 0.;
            P.Doing = Lounge(Who, P.Nest.Kind, P.Turn++, P.Settled);
            if (!First || Who > Molly || P.Nest.Owner != Who) return;
            // A windowsill with her name on it. If the other one has hers too,
            // they both say thank you.
            P.Doing = Idle::Blink;
            Follower& Other = Pets[Who == Fleur ? Molly : Fleur];
            if (Other.Active && Other.Nestled() && Other.Nest.Owner == (Who == Fleur ? Molly : Fleur) && Other.Settled > 3.)
            {
                Other.Doing = Idle::Blink;
                Other.ActAge = -.35;
            }
        }

        template<class F> void Walk(int Who, double Dt, const Point& Her, double HerYaw, bool Track, bool Hold, F&& Free)
        {
            Follower& P = Pets[Who];
            const Nature& N = Of(Who);
            P.Age += Dt;
            if (P.Gone)
            {
                P.Appear = std::max(0., P.Appear-Dt*(4.2-.4*Who));
                P.Speed = P.Pace = P.Hop = P.Cheering = 0.;
                return;
            }
            P.Appear = std::min(1., P.Appear+Dt*(P.Appear < 0. ? 1. : 2.9));
            P.Cheering = std::max(0., P.Cheering-Dt);
            const double Jump = P.Cheering > 0. ? std::sin(P.Cheering/1.15*3.*3.14159265) : 0.;
            P.Hop = std::abs(Jump)*(Who == Spook ? 12. : 27.);
            // A sneeze takes all four feet off the ground.
            if (P.Doing == Idle::Sneeze && P.ActAge > SneezeAt && P.ActAge < SneezeAt+.26)
                P.Hop = std::max(P.Hop, 9.*std::sin((P.ActAge-SneezeAt)/.26*3.14159265));
            const Point Last = P.At;
            const bool Lodged = P.Lodged();
            const bool Going = !Hold && !P.Staged && !Lodged && Quiet < .07;
            double Face = P.Yaw, SkidGoal = 0.;
            bool Facing = false;

            if (P.Staged)
            {
                const double D = Range(P.At, P.Mark);
                const double Step = std::min(D, std::min(N.Top*.8, 90.+6.*D)*Dt);
                if (D > .01)
                {
                    P.At.X += (P.Mark.X-P.At.X)*Step/D;
                    P.At.Y += (P.Mark.Y-P.At.Y)*Step/D;
                }
                P.At.Z += (P.Mark.Z-P.At.Z)*Blend(17., Dt);
                Face = P.MarkYaw;
                Facing = D < 26.;
            }
            else if (Lodged)
            {
                Lodge(Who, Dt, Her, Free);
                if (P.Stay == Follower::Poised || P.Aloft())
                {
                    const Point& To = P.Stay == Follower::Falling ? P.Nest.Door : P.Nest.Seat;
                    Face = Bearing(To.X-P.At.X, To.Y-P.At.Y);
                    Facing = Range(P.At, To) > 8.;
                }
                else if (P.Stay == Follower::In)
                {
                    Face = P.Nest.Yaw;
                    // A nap on a ledge is taken lengthways.
                    // Ada's ends with her chin as near to a lap as it will go.
                    if (P.Doing == Idle::Doze && (P.Nest.Kind == Den::Sill || P.Nest.Kind == Den::Couch))
                        Face += Who == Ada ? std::clamp(Turn(Face, Bearing(Her.X-P.At.X, Her.Y-P.At.Y)), -88., 88.) : Who == Molly ? 82. : -82.;
                    Facing = true;
                }
            }
            else if (Broken)
            {
                // She flew off while a pet was still copying her last jump.
                // It finishes the jump and waits with its paws in the snow.
                auto Place = Path.At(P.S);
                if (Range(P.At, {Place.P.X+P.OffX, Place.P.Y+P.OffY}) < 60.)
                {
                    if (Place.Air)
                    {
                        const double Far = std::max(P.Speed, 330.)*Dt;
                        P.S += std::clamp(Path.Landing(P.S)-P.S, -Far, Far);
                        Place = Path.At(P.S);
                        Settle(P, Place, P.OffX, P.OffY, false, Dt, Free);
                    }
                    P.At.Z += (Place.P.Z-P.At.Z)*Blend(Place.Air ? 30. : 17., Dt);
                }
            }
            // Told to wait, a pet stays put even once her trail has moved on.
            else if (!(Hold && P.S < Path.Tail()-1.))
            {
                Antics(Who, Dt, Going);
                const double Head = Path.Head();
                if (!Hold && Track && (Head-P.S > Lost || P.S < Path.Tail()-1.)) Pop(Who, 0.);
                double Goal = Slot(Who);
                // Speed up with the gap, and coast into place when she stops.
                double Want = Going ? HerPace+2.7*(Goal-P.S) : 3.4*(Goal-P.S);
                if (Hold || P.Whim == 2 || P.Start > 0. || std::abs(Goal-P.S) < (Going ? 0. : 5.)) Want = 0.;
                const bool Aloft = Path.At(P.S).Air;
                if (Aloft)
                {
                    // Once a pet has jumped after her it has to come down.
                    Goal = std::max(Goal, Path.Landing(P.S));
                    if (Goal > P.S) Want = std::max(Want, 330.);
                }
                Want = std::clamp(Want, 0., N.Top);
                if (Aloft) P.Speed = std::max(P.Speed, Want);
                P.Speed += std::clamp(Want-P.Speed, -N.Accel*1.8*Dt, N.Accel*Dt);
                P.S = std::min(P.S+P.Speed*Dt, std::max(P.S, Goal));
                Shortcut(P, Goal, Going, Free);
                auto Place = Path.At(P.S);

                double X = -Place.Ty*N.Side, Y = Place.Tx*N.Side, Cap = Going ? 210. : 165.;
                if (P.Called) { X = P.Spot.X-Place.P.X; Y = P.Spot.Y-Place.P.Y; Cap = 470.; }
                else if (P.Whim == 1 && !Hold)
                {
                    const double U = P.AnticAge/P.Antic, A = HerYaw/57.29577951308232;
                    double Fx, Fy;
                    if (Who == Ada && Going && HerPace < 620.)
                    {
                        // A whole lap of her favourite person.
                        const double B = A+3.14159265+6.2831853*Ease(U);
                        Fx = 148.*std::cos(B);
                        Fy = 148.*std::sin(B);
                    }
                    else
                    {
                        const double Out = (Who == Ada ? 178. : 150.)*Ease(U*3.4)*Ease((1.-U)*3.);
                        const double Wide = Who == Ada ? -46. : 70.;
                        Fx = Out*std::cos(A)-Wide*std::sin(A);
                        Fy = Out*std::sin(A)+Wide*std::cos(A);
                        if (Who == Ada && !Going) SkidGoal = U < .62 ? 1. : 0.;
                    }
                    X = Her.X+Fx-Place.P.X;
                    Y = Her.Y+Fy-Place.P.Y;
                    Cap = 1150.;
                }
                else if (P.Doing == Idle::Boot && !Hold)
                {
                    // Round the back of her, never through her legs.
                    const double Now = Bearing(P.At.X-Her.X, P.At.Y-Her.Y), Left = Turn(Now, Bearing(Boot.X-Her.X, Boot.Y-Her.Y));
                    Point To = Boot;
                    if (std::abs(Left) > 55.)
                    {
                        const double A = (Now+std::copysign(48., Left))/57.29577951308232;
                        To = {Her.X+92.*std::cos(A), Her.Y+92.*std::sin(A), Her.Z};
                    }
                    X = To.X-Place.P.X;
                    Y = To.Y-Place.P.Y;
                    Cap = std::abs(Left) > 55. ? 190. : 130.;
                }
                else if (P.Doing == Idle::Weave && !Hold)
                {
                    const double Side = Who == Fleur ? -1. : 1.;
                    const double A = P.Around+Side*6.2831853*1.25*Ease(P.ActAge/Length(Idle::Weave));
                    X = Her.X+49.*std::cos(A)-Place.P.X;
                    Y = Her.Y+49.*std::sin(A)-Place.P.Y;
                    Cap = 120.;
                }
                else
                {
                    if (Seated)
                    {
                        X = Her.X+Seats[Who][0]-Place.P.X;
                        Y = Her.Y+Seats[Who][1]-Place.P.Y;
                        Cap = 250.;
                    }
                    else if (!Going && Quiet > .45)
                    {
                        const double A = (HerYaw+N.Fan)/57.29577951308232;
                        X = Her.X+N.Out*std::cos(A)-Place.P.X;
                        Y = Her.Y+N.Out*std::sin(A)-Place.P.Y;
                    }
                    Apart(Who, Her, X, Y);
                    // As close as the walls allow. No use shuffling about.
                    if (Going) P.Content = false;
                    else if (P.Content) { X = P.OffX; Y = P.OffY; }
                }
                P.Tight = std::max(0., P.Tight-Dt);
                if (P.Tight > 0. && !P.Called) { X = Y = 0.; Cap = 260.; }
                if (Hold && !Seated) { X = P.OffX; Y = P.OffY; }
                const double Dx = X-P.OffX, Dy = Y-P.OffY, D = std::hypot(Dx, Dy);
                const double OldX = P.OffX, OldY = P.OffY;
                const double Slide = std::min(D*Blend(P.Whim == 1 ? 11. : 6.5, Dt), Cap*Dt);
                if (D > .5 || P.Called) { P.OffX += Dx*Slide/std::max(D, .001); P.OffY += Dy*Slide/std::max(D, .001); }
                Settle(P, Place, OldX, OldY, Going, Dt, Free);
                P.At.Z += (Place.P.Z-P.At.Z)*Blend(Place.Air ? 30. : 17., Dt);
            }

            const double Vx = (P.At.X-Last.X)/Dt, Vy = (P.At.Y-Last.Y)/Dt;
            const double V = P.Appear < 0. ? 0. : std::min(1500., std::hypot(Vx, Vy));
            P.Pace += (V-P.Pace)*Blend(14., Dt);
            const bool Nestled = P.Stay == Follower::In;
            const bool Resting = Nestled || (!Going && !P.Lodged() && P.Pace < 24. && P.Whim == 0 && !P.Called);
            if (Nestled) Recline(Who, Dt, std::abs(Turn(P.Yaw, P.Nest.Yaw)) < 16.);
            else Rest(Who, Dt, Resting || (!Going && (P.Doing == Idle::Weave || P.Doing == Idle::Boot)), Hold, Her);
            if (P.Doing == Idle::Boot && Range(P.At, Boot) < 34.)
            {
                // Round she goes, and the last bit in reverse.
                Face = Bearing(Boot.X-Her.X, Boot.Y-Her.Y)-12.;
                Facing = true;
            }
            if (V > 26. && !Facing)
            {
                Face = Bearing(Vx, Vy);
                Facing = true;
            }
            else if (!Facing && Resting && P.Settled > .3 && P.Doing != Idle::Pounce)
            {
                // Everyone turns to her. Fleur stands guard, looking out.
                Face = Bearing(Her.X-P.At.X, Her.Y-P.At.Y)+(Who == Fleur && P.Doing != Idle::LookUp ? -118. : 0.);
                Facing = true;
            }
            const double Whip = 46.*N.Turn*Dt;
            const double Swing = Facing ? std::clamp(Turn(P.Yaw, Face)*Blend(V > 26. ? N.Turn : 4.2, Dt), -Whip, Whip) : 0.;
            P.Yaw = std::remainder(P.Yaw+Swing, 360.);

            // Longer strides at speed keep the paws readable at 30 frames.
            const double Reach = N.Stride+.24*P.Pace;
            const double Shuffle = std::abs(Swing)/Dt*.24;
            P.Phase = std::fmod(P.Phase+6.2831853*(V*Dt/Reach+Shuffle*Dt/N.Stride), 6283.1853);
            const double Feet = P.Aloft() ? 0. : P.Pace;
            P.Motion += (std::min(1., (Feet+Shuffle)/(Who == Ada ? 150. : 95.))-P.Motion)*Blend(12., Dt);
            P.Gallop += (Ease((Feet-(Who == Ada ? 230. : 290.))/190.)-P.Gallop)*Blend(8., Dt);
            P.Skid += (SkidGoal*Ease(P.Pace/180.)-P.Skid)*Blend(13., Dt);

            Figure Want = Resting || P.Doing == Idle::Weave || P.Doing == Idle::Boot ? Act(Who, P.Doing, P.ActAge) : Figure{};
            if (P.Staged && Facing) { Want = Figure{}; Want.Wag = 1.5; Want.Look = -5.; (P.Patient ? Want.Sit : Want.Crouch) = P.Patient ? 1. : .25; }
            if (P.Stay == Follower::Poised)
            {
                // Measure it twice. The back end decides when.
                Want.Crouch = .95;
                Want.Wiggle = Ease((P.Nested-.18)*7.);
                Want.Look = -19.;
                Want.Wag = 1.6;
            }
            else if (P.Aloft()) { Want.Leap = std::sin(std::min(1., P.Nested/.42)*3.14159265); Want.Look = P.Stay == Follower::Falling ? 14. : -12.; }
            else if (Nestled)
            {
                if (P.Nested < .24) { Want.Crouch = .9; Want.Look = 9.; }
                // Turn the head to her for as long as it means something.
                if (P.Doing == Idle::Blink)
                {
                    const double Side = Turn(P.Yaw, Bearing(Her.X-P.At.X, Her.Y-P.At.Y));
                    Want.Glance = (std::abs(Side) > 120. ? 0. : std::clamp(Side, -40., 40.))*Ease(P.ActAge*2.2)*Ease((Length(Idle::Blink)-P.ActAge)*2.4);
                }
            }
            // Everybody looks at whoever that was.
            if (P.Doing == Idle::Heed && Heard >= 0 && Heard != Who)
            {
                const double Side = Turn(P.Yaw, Bearing(Pets[Heard].At.X-P.At.X, Pets[Heard].At.Y-P.At.Y));
                Want.Glance = std::clamp(Side, -44., 44.)*Ease(P.ActAge*4.)*Ease((Length(Idle::Heed)-P.ActAge)*3.);
            }
            if (P.Whim == 2) { Want.Crouch = .45; Want.Look = 21.; Want.Wag = 1.3; }
            if (!Resting && Who == Ada) Want.Pant = 1.;
            if (!Resting && Who == Fleur && P.Whim == 0) Want.Glance = -11.;
            if (P.Cheering > 0.) { Want = Figure{}; Want.Wag = 2.2; Want.Look = -17.; Want.Pant = 1.; }
            P.Pose.Toward(Want, Blend(15., Dt));
            const double Rate = Who == Ada ? 15. : Who == Molly ? 5.4 : 3.6;
            P.Wag = std::fmod(P.Wag+Rate*(.6+.4*P.Pose.Wag)*Dt, 6283.1853);
        }

        // Little departures from the formation, on each pet's own schedule.
        void Antics(int Who, double Dt, bool Going)
        {
            Follower& P = Pets[Who];
            const bool Stopped = P.WasGoing && !Going;
            const bool Started = !P.WasGoing && Going;
            P.WasGoing = Going;
            P.Start = std::max(0., P.Start-Dt);
            P.Rush = std::max(P.Pace, P.Rush*std::exp(-1.6*Dt));
            // Fleur finishes her thought before she deigns to come along.
            if (Started && P.Settled > 1. && (Who == Fleur || Who == Spook)) P.Start = Who == Fleur ? .42 : .3;
            if (P.Whim)
            {
                P.AnticAge += Dt;
                if (P.AnticAge >= P.Antic || (P.Whim == 2 && Path.Head()-P.S > 640.) || (!Going && !(Who == Ada && P.Coast)))
                {
                    P.Whim = 0;
                    P.Coast = false;
                    P.Next = 3.4+(Roll(Who, P.Whims)%100u)*.045;
                }
            }
            if (Who == Ada && Stopped && !P.Called && P.Rush > 150.)
            {
                // Her feet stop some time after she decides to.
                P.Whim = 1;
                P.Coast = true;
                P.AnticAge = 0.;
                P.Antic = .95;
                return;
            }
            if (P.Whim || !Going || Who == Fleur || Who == Spook || (P.Next -= Dt) > 0. || P.Tight > 0.) return;
            if (Path.Head()-P.S > Behind(Who)+130.) return;
            const unsigned R = Roll(Who, ++P.Whims);
            P.Whim = Who == Ada || R%3u ? 1 : 2;
            P.AnticAge = 0.;
            P.Antic = P.Whim == 2 ? 1.05+.01*(R%60u) : Who == Ada ? 1.9 : 1.7;
        }

        // When she doubles back, skip the part of the trail that loops round.
        template<class F> void Shortcut(Follower& P, double Goal, bool Going, F&& Free)
        {
            if (!Going || Goal-P.S < 190. || P.Age < P.Looked+.2) return;
            P.Looked = P.Age;
            for (int I = Path.Length()-1; I >= 0; I -= 3)
            {
                const auto& C = Path.Get(I);
                if (C.S > Goal) continue;
                if (C.S < P.S+170.) return;
                if (C.Air || Range(C.P, P.At) > 78. || !Clear(P.At, C.P, Free)) continue;
                P.S = C.S;
                P.OffX = P.At.X-C.P.X;
                P.OffY = P.At.Y-C.P.Y;
                return;
            }
        }

        void Apart(int Who, const Point& Her, double& X, double& Y) const
        {
            const Follower& P = Pets[Who];
            auto Push = [&](const Point& O, double Room, double Share)
            {
                const double Dx = P.At.X-O.X, Dy = P.At.Y-O.Y, D = std::hypot(Dx, Dy);
                if (D >= Room) return;
                // Two in exactly the same place part along a pet's own heading.
                const double Ux = D > 1. ? Dx/D : Who%2 ? 1. : -1., Uy = D > 1. ? Dy/D : Who < 2 ? 1. : -1.;
                X += Ux*(Room-D)*Share;
                Y += Uy*(Room-D)*Share;
            };
            Push(Her, Of(Who).Body+34., 1.5);
            for (int I = 0; I < Count; ++I)
                if (I != Who && Pets[I].Active && Pets[I].Appear > 0. && std::abs(Pets[I].At.Z-P.At.Z) < 40.) Push(Pets[I].At, Of(Who).Body+Of(I).Body, .8);
        }

        // Settle on trail plus offset. Stop short of a wall, or pull the offset
        // in as far as it takes to fit, and skip ahead if she has built across
        // her own footsteps.
        template<class F> void Settle(Follower& P, const Trail::Sample& T, double OldX, double OldY, bool Going, double Dt, F&& Free)
        {
            Point Next{T.P.X+P.OffX, T.P.Y+P.OffY, T.Top};
            if (!P.HasAsked || Range(Next, P.Asked) > 2.5 || std::abs(Next.Z-P.Asked.Z) > 2. || P.Age > P.Checked+.5)
            {
                P.Checked = P.Age;
                auto Fits = [&](double K)
                {
                    const double X = T.P.X+OldX*K, Y = T.P.Y+OldY*K;
                    return Free(X, Y, T.Top+.1) && (T.Air || T.Top < 2. || !Free(X, Y, T.Top-2.));
                };
                double K = 1.;
                std::swap(OldX, P.OffX);
                std::swap(OldY, P.OffY);
                if (Fits(1.)) { P.OffX = OldX; P.OffY = OldY; }
                else
                {
                    OldX = P.OffX;
                    OldY = P.OffY;
                    if (!Fits(1.)) K = Fits(.55) ? .55 : Fits(.25) ? .25 : 0.;
                    if (Going || K < 1.) P.Tight = .5;
                    else P.Content = true;
                    P.OffX *= K;
                    P.OffY *= K;
                }
                Next = {T.P.X+P.OffX, T.P.Y+P.OffY, T.Top};
                P.Asked = Next;
                P.HasAsked = true;
                if (K == 0. && !Free(T.P.X, T.P.Y, T.Top+.1))
                {
                    // Rounding a corner clips one crumb. A wall is much wider.
                    const auto On = Path.At(P.S+20.);
                    if (!Free(On.P.X, On.P.Y, On.Top+.1) && Skip(P, Free)) return;
                }
            }
            // Being pulled in is a quick sidestep, not a jump.
            const double D = Range(P.At, Next), U = std::min(1., (P.Speed+760.)*Dt/std::max(D, .001));
            P.At.X += (Next.X-P.At.X)*U;
            P.At.Y += (Next.Y-P.At.Y)*U;
        }
        template<class F> bool Skip(Follower& P, F&& Free)
        {
            const int Who = int(&P-Pets);
            for (int Way : {1, -1})
                for (double S = P.S; S >= Path.Tail() && S <= Path.Head(); S += Way*22.)
                {
                    const auto T = Path.At(S);
                    if (!T.Air && Free(T.P.X, T.P.Y, T.Top+.1)) { Pop(Who, .05, S); return true; }
                }
            return false;
        }

        void Rest(int Who, double Dt, bool Resting, bool Hold, const Point& Her)
        {
            Follower& P = Pets[Who];
            if (!Resting)
            {
                P.Settled = P.ActAge = 0.;
                P.Doing = Idle::Stand;
                return;
            }
            P.Settled += Dt;
            P.ActAge += Dt;
            // Nobody yawns, naps or washes while somebody is telling them something.
            const auto Polite = [&]
            {
                const bool Fine = P.Doing == Idle::Stand || P.Doing == Idle::Sit || P.Doing == Idle::Swish;
                if (Seated && !Fine) { P.Doing = Idle::Sit; P.ActAge = 0.; }
            };
            Polite();
            if (P.Settled < .35+.3*Who) { P.ActAge = 0.; return; }
            if (P.Doing != Idle::Stand && P.ActAge < Length(P.Doing)) return;
            P.Doing = Pick(Who, P.Turn++, P.Settled);
            // There is only room round her ankles for one cat at a time.
            if (P.Doing == Idle::Weave && (Hold || P.Staged || Quiet < 1. || Range(P.At, Her) > 190. ||
                Pets[Who == Fleur ? Molly : Fleur].Doing == Idle::Weave || Pets[Ada].Called || Sitter >= 0)) P.Doing = Idle::Swish;
            P.ActAge = 0.;
            Polite();
            P.Around = std::atan2(P.At.Y-Her.Y, P.At.X-Her.X);
        }
    };
}
