#pragma once

// Pure timing rules shared by live input, the demo and the standalone tests.
// Only a committed strike starts the opponent's turn. Reading a prompt, pausing
// on a throw, or putting the controller down never costs a heart.
namespace SnazDuel
{
    enum class EPhase { Strike, Clash, Incoming, Return, Aim, Flight, Catch, Miss, Retry, Done };

    struct FRound
    {
        EPhase Phase=EPhase::Strike;
        int Rival=0, Guard=3, Hearts=3, Turn=0, Misses=0, Retries=0;
        float Elapsed=0.f, Deflection=0.f;
        bool bHit=false, bDodged=false, bEarly=false;

        void Enter(EPhase Next)
        {
            Phase=Next;
            Elapsed=0.f;
            bEarly=false;
        }

        float Duration() const
        {
            // Boaty opens the date with a particularly slow, legible wave.
            static constexpr float Threat[]={1.14f,1.3f,1.25f,1.16f,1.65f,1.22f};
            switch (Phase)
            {
            case EPhase::Clash: return .48f;
            case EPhase::Incoming: return Threat[Rival]+(Turn%2 ? .12f : 0.f);
            case EPhase::Return: return .45f;
            case EPhase::Flight: return .69f;
            case EPhase::Catch: return 1.85f;
            case EPhase::Miss: return .7f;
            default: return 1.f;
            }
        }

        float Progress() const
        {
            const float T=Elapsed/Duration();
            return T>1.f ? 1.f : T;
        }

        float Span() const
        {
            static constexpr float Speeds[]={1.48f,1.68f,1.63f,1.57f,1.85f,1.54f};
            return Phase==EPhase::Aim ? 1.83f : Speeds[Rival]+(Turn%2 ? .12f : 0.f);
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
            // Wider on every loose throw, guaranteed after three near misses.
            if (Phase==EPhase::Aim) return Misses>=3 ? .5f : .185f+.092f*Misses;
            const float Base=Rival==4 ? .225f : .175f;
            return Base+.04f*(Retries>2 ? 2 : Retries);
        }

        bool Inside() const
        {
            const float Delta=Cursor()-Center();
            return Delta>=-Radius()-1.e-5f && Delta<=Radius()+1.e-5f;
        }

        void Hit()
        {
            if (Phase==EPhase::Retry)
            {
                const int RetryCount=Retries+1;
                const int Opponent=Rival;
                *this=FRound();
                Rival=Opponent;
                Retries=RetryCount;
            }
            else if (Phase==EPhase::Strike)
            {
                bHit=Inside();
                if (bHit) --Guard;
                Enter(EPhase::Clash);
            }
            else if (Phase==EPhase::Aim)
            {
                bHit=Inside();
                Enter(EPhase::Flight);
            }
        }

        void Dodge()
        {
            if (Phase!=EPhase::Incoming) return;
            if (!Inside()) { bEarly=true; return; }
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
                --Hearts;
                bDodged=false;
                Enter(EPhase::Return);
                break;
            case EPhase::Return:
                ++Turn;
                Enter(Hearts ? EPhase::Strike : EPhase::Retry);
                break;
            case EPhase::Flight:
                if (!bHit) ++Misses;
                Enter(bHit ? EPhase::Catch : EPhase::Miss);
                break;
            case EPhase::Catch: Enter(EPhase::Done); break;
            case EPhase::Miss: Enter(EPhase::Aim); break;
            default: break;
            }
        }
    };
}
