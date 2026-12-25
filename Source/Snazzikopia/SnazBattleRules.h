#pragma once

// Pure timing rules shared by live input, the demo and the standalone tests.
// Only a committed strike starts the opponent's turn. Reading a prompt, pausing
// on a throw, or putting the controller down never costs a heart.
//
// The pets are a bonus on top. A full Paw Meter buys one assist, which can
// soften a rival or forgive a mistake. Only a thrown Snazziball can catch.
namespace SnazDuel
{
    enum class EPhase { Strike, Clash, Incoming, Return, Aim, Flight, Catch, Miss, Retry, Done, Assist };
    enum EPet : int { Nobody=-1, Fleur, Molly, Ada, Spook, PetCount };

    static constexpr int FullMeter=100;

    // Rave's lasers and Abra's cards belong to Fleur. Ada takes the pumpkin
    // for a ball, Molly stirs up paint and harbors, and Spook sees the doctor.
    constexpr int Weakness(int Rival)
    {
        return Rival<2 ? Fleur : Rival==2 ? Ada : Rival<5 ? Molly : Spook;
    }

    struct FRound
    {
        EPhase Phase=EPhase::Strike;
        int Rival=0, Guard=3, Hearts=3, Turn=0, Misses=0, Retries=0;
        float Elapsed=0.f, Deflection=0.f;
        bool bHit=false, bDodged=false, bEarly=false;

        // Party is a bit per pet who has joined. A call made between prompts
        // waits in Queued until it is Snazzica's turn again.
        int Party=0, Pet=Fleur, Meter=0, Queued=Nobody, Helper=Nobody, Calls=0;
        int Slow=0, Ward=0, Trance=0;
        bool bPerfect=false, bWide=false, bFetch=false;
        bool bWeak=false, bBlocked=false, bFetched=false;
        EPhase Resume=EPhase::Strike;

        void Enter(EPhase Next)
        {
            Phase=Next;
            Elapsed=0.f;
            bEarly=false;
            if (Live()) bPerfect=bBlocked=false;
        }

        bool Live() const { return Phase==EPhase::Strike || Phase==EPhase::Incoming || Phase==EPhase::Aim; }
        bool Joined(int Who) const { return Who>=0 && Who<PetCount && (Party>>Who&1); }
        bool Ready() const { return Meter>=FullMeter && Queued==Nobody && Joined(Pet); }

        float Duration() const
        {
            // Boaty opens the date with a particularly slow, legible wave.
            static constexpr float Threat[]={1.14f,1.3f,1.25f,1.16f,1.65f,1.22f};
            static constexpr float Help[]={1.6f,1.9f,1.35f,1.95f};
            switch (Phase)
            {
            case EPhase::Clash: return .48f;
            case EPhase::Incoming: return (Threat[Rival]+(Turn%2 ? .12f : 0.f))*Drag();
            case EPhase::Return: return bBlocked ? 1.1f : .45f;
            case EPhase::Flight: return .69f;
            // Three rocks and a click, then two whole seconds of celebration.
            case EPhase::Catch: return 3.6f;
            case EPhase::Miss: return bFetched ? .62f : .7f;
            case EPhase::Assist: return Joined(Helper) ? Help[Helper] : 1.f;
            default: return 1.f;
            }
        }

        float Progress() const
        {
            const float T=Elapsed/Duration();
            return T>1.f ? 1.f : T;
        }

        // Zoomies make everything else on the street look slow.
        float Drag() const { return Slow ? 1.55f : 1.f; }

        float Span() const
        {
            static constexpr float Speeds[]={1.48f,1.68f,1.63f,1.57f,1.85f,1.54f};
            return (Phase==EPhase::Aim ? 1.83f : Speeds[Rival]+(Turn%2 ? .12f : 0.f))*Drag();
        }

        float Cursor() const
        {
            if (Phase==EPhase::Incoming) return Progress();
            const float T=Elapsed/Span();
            return T<1.f ? T : 2.f-T;
        }

        float Center() const
        {
            static constexpr float Patterns[6][3]={
                {.33f,.67f,.33f}, {.63f,.34f,.54f}, {.32f,.57f,.68f},
                {.52f,.68f,.33f}, {.46f,.59f,.48f}, {.58f,.36f,.65f}};
            if (Phase==EPhase::Incoming) return .68f;
            if (Phase==EPhase::Aim) return .5f;
            return Patterns[Rival][Turn%3];
        }

        float Radius() const
        {
            if (Phase==EPhase::Incoming) return .32f;
            float R=.5f;
            // Wider on every loose throw, guaranteed after three near misses.
            if (Phase==EPhase::Aim)
            {
                if (Misses<3) R=.185f+.092f*Misses;
                if (Trance) R+=.04f+.05f*Trance+.045f*Pulse();
            }
            else R=(Rival==4 ? .225f : .175f)+.04f*(Retries>2 ? 2 : Retries);
            if (bWide) R+=.07f;
            // A helped stripe still has to fit between the ends of the track.
            const float Side=Center()<.5f ? Center() : 1.f-Center();
            return R<Side ? R : Side;
        }

        // Spook's eyes. Only ever adds to the target.
        float Pulse() const
        {
            const float Beat=Elapsed*1.4f, U=Beat-float(int(Beat));
            return U<.5f ? 2.f*U : 2.f-2.f*U;
        }

        bool Inside() const
        {
            const float Delta=Cursor()-Center();
            return Delta>=-Radius()-1.e-5f && Delta<=Radius()+1.e-5f;
        }

        // The bright heart of the stripe, about a tenth of a second either way.
        float SweetRadius() const
        {
            const float R=.3f*Radius();
            return R<.055f ? R : .055f;
        }

        bool Sweet() const
        {
            const float Delta=Cursor()-Center();
            return Delta>=-SweetRadius() && Delta<=SweetRadius();
        }

        void Fill(int Amount) { Meter=Meter+Amount>FullMeter ? FullMeter : Meter+Amount; }

        void Pick(int Who) { if (Joined(Who)) Pet=Who; }

        void Swap(int Step)
        {
            for (int I=1; I<=PetCount; ++I)
            {
                const int Who=((Pet+(Step<0 ? -I : I))%PetCount+PetCount)%PetCount;
                if (Joined(Who)) { Pet=Who; return; }
            }
        }

        // One full meter buys one visit. Between prompts the pet waits for
        // the next one, except Ada, who will chase a throw already in the air.
        bool Call()
        {
            // Nobody sets out for a round that is already lost.
            if (!Ready() || !Hearts) return false;
            switch (Phase)
            {
            case EPhase::Strike: case EPhase::Aim: Start(Pet); return true;
            case EPhase::Incoming:
                if (Pet!=Ada) { Queued=Pet; return true; }
                Start(Ada);
                return true;
            case EPhase::Clash: case EPhase::Return: case EPhase::Miss: Queued=Pet; return true;
            default: return false;
            }
        }

        void Hit()
        {
            if (Phase==EPhase::Retry)
            {
                // The pets remember what they earned in the last attempt.
                FRound Next;
                Next.Rival=Rival;
                Next.Retries=Retries+1;
                Next.Party=Party;
                Next.Pet=Pet;
                Next.Meter=Meter;
                Next.Calls=Calls;
                *this=Next;
            }
            else if (Phase==EPhase::Strike)
            {
                bHit=Inside();
                bPerfect=bHit && Sweet();
                if (bHit)
                {
                    --Guard;
                    Fill(bPerfect ? 45 : 30);
                }
                bWide=false;
                Enter(EPhase::Clash);
            }
            else if (Phase==EPhase::Aim)
            {
                bHit=Inside();
                bPerfect=bHit && Sweet();
                bWide=bFetched=false;
                Enter(EPhase::Flight);
            }
        }

        void Dodge()
        {
            if (Phase!=EPhase::Incoming) return;
            if (!Inside()) { bEarly=true; return; }
            bPerfect=Sweet();
            Fill(bPerfect ? 40 : 25);
            Deflection=Progress()*Progress();
            bDodged=true;
            Enter(EPhase::Return);
        }

        void Tick(float Dt)
        {
            if (Dt<=0.f || Phase==EPhase::Done || Phase==EPhase::Retry) return;
            // Never skip an entire timing window on a shader or disk hitch.
            Elapsed+=Dt>.12f ? .12f : Dt;
            if (Phase==EPhase::Strike || Phase==EPhase::Aim)
            {
                if (Elapsed>=2.f*Span()) Elapsed-=2.f*Span();
                return;
            }
            if (Elapsed<Duration()) return;
            switch (Phase)
            {
            case EPhase::Clash: Enter(Guard ? EPhase::Incoming : EPhase::Aim); break;
            case EPhase::Incoming:
                bDodged=bBlocked=Ward>0;
                if (bBlocked)
                {
                    // Straight back where it came from. Beeteljim's own
                    // pumpkin is the one that knocks a guard loose.
                    --Ward;
                    Deflection=1.f;
                    if (Weakness(Rival)==Ada) --Guard;
                }
                // The meter was never spent, so it is there for the next try.
                else if (!--Hearts) Queued=Nobody;
                Enter(EPhase::Return);
                break;
            case EPhase::Return:
                ++Turn;
                if (Slow) --Slow;
                Enter(!Hearts ? EPhase::Retry : Guard ? EPhase::Strike : EPhase::Aim);
                break;
            case EPhase::Flight:
                if (Slow) --Slow;
                if (!bHit)
                {
                    ++Misses;
                    bFetched=bFetch;
                    if (bFetch) ++Misses;
                    bFetch=false;
                }
                Enter(bHit ? EPhase::Catch : EPhase::Miss);
                break;
            case EPhase::Catch: Enter(EPhase::Done); break;
            case EPhase::Miss: Enter(EPhase::Aim); break;
            case EPhase::Assist: Land(); break;
            default: break;
            }
            if (Queued!=Nobody && (Phase==EPhase::Strike || Phase==EPhase::Aim)) Start(Queued);
        }

    private:
        void Start(int Who)
        {
            Meter=0;
            Queued=Nobody;
            Helper=Who;
            bWeak=Weakness(Rival)==Who;
            ++Calls;
            Resume=Phase;
            // The ball is in the air. Ada leaves now and catches it on time.
            if (Phase==EPhase::Incoming) Help();
            else Enter(EPhase::Assist);
        }

        void Help()
        {
            switch (Helper)
            {
            case Fleur:
                Guard-=bWeak && Guard>1 ? 2 : Guard ? 1 : 0;
                bWide=true;
                break;
            case Molly: Slow=bWeak ? 2 : 1; break;
            case Ada: Ward=1; bFetch=true; break;
            case Spook: Trance=bWeak ? 2 : 1; break;
            default: break;
            }
        }

        void Land()
        {
            Help();
            Enter(Guard ? Resume : EPhase::Aim);
        }
    };
}
