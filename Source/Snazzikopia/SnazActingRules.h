#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// Curves and timetables for every performer, free of engine types so that
// tests/snaz_acting.cpp can sample them. Angles are degrees, lengths are
// centimetres, and everyone faces -X with armL and left on the -Y side.
// A negative pitch lifts a hanging hand or foot forwards and tips a head up.
// A positive roll sends armL outwards and armR across the chest.
namespace SnazActing
{
    constexpr double Pi=3.14159265358979323846;
    constexpr double Most=.04; // squash and stretch, either way
    constexpr double Neck=.35; // share of a body turn that reaches the head

    inline double Clamp(double V,double Low,double High) { return std::min(High,std::max(Low,V)); }
    inline double Lerp(double A,double B,double T) { return A+(B-A)*T; }
    inline double Smooth(double V,double From=0.,double To=1.)
    {
        V=Clamp((V-From)/(To-From),0.,1.);
        return V*V*(3.-2.*V);
    }
    // Up between A and B, down again between C and D.
    inline double Window(double V,double A,double B,double C,double D)
    {
        return Smooth(V,A,B)*(1.-Smooth(V,C,D));
    }
    inline double Wrap(double Degrees) { return Degrees-360.*std::floor((Degrees+180.)/360.); }
    // The share of a gap closed in Dt. Two half steps equal one whole step.
    inline double Decay(double Rate,double Dt) { return 1.-std::exp(-Rate*Dt); }
    inline double Random(uint32_t Seed,uint32_t Draw)
    {
        uint32_t H=Seed*0x9E3779B1u^(Draw+1u)*0x85EBCA77u;
        H^=H>>15; H*=0x2C1B3C6Du; H^=H>>12; H*=0x297A2D39u; H^=H>>15;
        return H/4294967296.;
    }

    // Solved exactly, so the overshoot is the same at 20 and at 120 fps.
    struct FSpring
    {
        double X=0., V=0.;
        double Step(double Goal,double Hertz,double Damping,double Dt)
        {
            const double W=2.*Pi*Hertz, D=std::min(Damping,.995), Wd=W*std::sqrt(1.-D*D);
            const double Y=X-Goal, E=std::exp(-D*W*Dt), C=std::cos(Wd*Dt), S=std::sin(Wd*Dt)/Wd;
            X=Goal+E*(Y*C+(V+D*W*Y)*S);
            V=E*(V*C-(W*W*Y+D*W*V)*S);
            return X;
        }
        void Limit(double Reach)
        {
            if (std::abs(X)<=Reach) return;
            X=X<0. ? -Reach : Reach;
            if (V*X>0.) V=0.;
        }
    };

    // Whatever hangs from a turning head arrives late and swings past it.
    struct FLag
    {
        FSpring Pitch,Yaw,Roll;
        void Step(double DPitch,double DYaw,double DRoll,double Hertz,double Damping,double Dt)
        {
            Pitch.X-=DPitch; Yaw.X-=DYaw; Roll.X-=DRoll;
            for (FSpring* S : {&Pitch,&Yaw,&Roll}) { S->Limit(24.); S->Step(0.,Hertz,Damping,Dt); }
        }
    };

    // 90 to 140 ms blinks at uneven intervals, sometimes two in a row.
    struct FBlink
    {
        uint32_t Seed=0, Draw=0;
        double Wait=-1., Shut=0.;
        bool bTwice=false;
        void Start(uint32_t InSeed) { *this=FBlink{}; Seed=InSeed; Wait=.3+4.6*Random(Seed,Draw++); }
        // Whether to draw the lids this frame. A squint holds them down and
        // puts off the next blink, so the eyes do not flutter as it ends.
        bool Step(double Dt,double Squint=0.)
        {
            Dt=std::min(Dt,1.);
            if (Squint>.6) { Shut=0.; Wait=std::max(Wait,.9); return true; }
            bool bWhole=false;
            while (Dt>0.)
            {
                double& Left=Shut>0. ? Shut : Wait;
                const bool bClosed=Shut>0.;
                const double Used=std::min(Dt,Left);
                Left-=Used; Dt-=Used;
                if (Left>1.e-9) break;
                if (bClosed)
                {
                    Shut=0.;
                    bWhole=true;
                    bTwice=!bTwice && Random(Seed,Draw++)<.17;
                    const double Skew=Random(Seed,Draw++);
                    Wait=bTwice ? .10+.07*Skew : 1.5+5.4*Skew*std::sqrt(Skew);
                }
                else { Wait=0.; Shut=.09+.05*Random(Seed,Draw++); bWhole=false; }
            }
            return Shut>0. || bWhole;
        }
    };

    // Which mouth and which eyes are on show. There is one of each at any time.
    // An expression stays for a quarter of a second at least, so that a face
    // never flickers. Only a mouth that is talking may change faster.
    enum EMouth { Resting, Grinning, Gasping };
    struct FFace
    {
        static constexpr double Least=.25;
        int Mouth=Resting;
        bool bHappy=false, bLids=false, bSpoke=false;
        double Mouthed=Least, Eyed=Least;
        // Happy eyes are closed already, so nobody blinks through them.
        void Step(double Dt,int WantMouth,bool bWantHappy,bool bBlink,bool bTalking)
        {
            Mouthed+=Dt; Eyed+=Dt;
            if (WantMouth!=Mouth && (bTalking || bSpoke || Mouthed>=Least-1.e-9)) { Mouth=WantMouth; Mouthed=0.; }
            if (bWantHappy!=bHappy && Eyed>=Least-1.e-9) { bHappy=bWantHappy; Eyed=0.; }
            bLids=bBlink && !bHappy;
            bSpoke=bTalking;
        }
    };

    // Seconds a line on screen keeps its speaker's mouth moving.
    inline double Speech(int Letters) { return std::min(3.,.045*Letters); }
    // Whether that mouth is open at T, in uneven bursts with room for a word
    // to end now and then. It is shut before the line and when it is over.
    inline bool Syllable(double T,double Length,uint32_t Seed)
    {
        if (T<0. || T>=Length) return false;
        double At=0.;
        bool bOpen=true;
        for (uint32_t N=0; At<Length; ++N,bOpen=!bOpen)
        {
            At+=.09+.07*Random(Seed,N)+(!bOpen && Random(Seed,N+500)<.18 ? .11 : 0.);
            if (T<At) return bOpen && At<Length;
        }
        return false;
    }

    // A rare piece of business while nobody needs the performer. It never
    // repeats itself twice running and drops everything when interrupted.
    struct FHabit
    {
        uint32_t Seed=0, Draw=0;
        double Wait=0., Time=0., Weight=0.;
        int Act=-1, Last=-1;
        bool bCut=false;
        void Start(uint32_t InSeed,double Least,double Longest)
        {
            *this=FHabit{};
            Seed=InSeed;
            Wait=Lerp(Least,Longest,Random(Seed,Draw++))*.7;
        }
        void Step(double Dt,bool bFree,int Acts,const double* Lengths,double Least,double Longest)
        {
            if (Act<0)
            {
                Weight=0.;
                // Coming to a halt always buys a moment of plain standing.
                if (!bFree) { Wait=std::max(Wait,.55*Least); return; }
                Wait-=Dt;
                if (Wait>0.) return;
                const int Pick=int(Random(Seed,Draw++)*(Last<0 || Acts<2 ? Acts : Acts-1));
                Act=Last>=0 && Acts>1 && Pick>=Last ? Pick+1 : Pick;
                Last=Act; Time=0.; bCut=false;
                return;
            }
            bCut|=!bFree;
            Time+=Dt;
            Weight+=((bCut ? 0. : 1.)-Weight)*Decay(bCut ? 30. : 14.,Dt);
            if (Time<Lengths[Act] && !(bCut && Weight<.02)) return;
            Act=-1; Weight=0.;
            Wait=Lerp(Least,Longest,Random(Seed,Draw++));
        }
        double Along(const double* Lengths) const { return Act<0 ? 0. : Clamp(Time/Lengths[Act],0.,1.); }
    };

    // Eyes rest on one thing, then on another. -1..1.
    inline double Glance(double Time,double Every,uint32_t Seed)
    {
        const double Turn=std::floor(Time/Every);
        const auto At=[Seed](double N){return 2.*Random(Seed,uint32_t(int64_t(N)&0xffffff))-1.;};
        return Lerp(At(Turn-1.),At(Turn),Smooth(Time/Every-Turn,0.,.16));
    }

    // A quick twitch once in every stretch of time, never at the same point.
    inline double Flick(double Time,double Every,double Length,uint32_t Seed)
    {
        const double Turn=std::floor(Time/Every);
        const double Start=(Every-Length)*Random(Seed,uint32_t(int64_t(Turn)&0xffffff));
        const double U=(Time-Turn*Every-Start)/Length;
        return U>0. && U<1. ? std::sin(Pi*U) : 0.;
    }

    struct FTurn
    {
        double Pitch=0., Yaw=0., Roll=0.;
        FTurn operator*(double K) const { return {Pitch*K,Yaw*K,Roll*K}; }
        FTurn operator+(const FTurn& O) const { return {Pitch+O.Pitch,Yaw+O.Yaw,Roll+O.Roll}; }
    };

    // Body turns the torso, arms and tail about the hips. The head goes along
    // with a third of it. X, Y and Z move the torso over planted feet, and Hips
    // carries the legs up and down too. A Lift picks up one foot.
    struct FPose
    {
        FTurn Body,Head,Left,Right,Tail;
        double X=0., Y=0., Z=0., Hips=0., HipTurn=0.;
        double LegL=0., LegR=0., LiftL=0., LiftR=0., Splay=0.;
        double Stretch=0., Ears=0., Brow=0., Jaw=0., Smile=0.;

        void Add(const FPose& O,double W=1.)
        {
            Body=Body+O.Body*W; Head=Head+O.Head*W; Left=Left+O.Left*W; Right=Right+O.Right*W; Tail=Tail+O.Tail*W;
            X+=O.X*W; Y+=O.Y*W; Z+=O.Z*W; Hips+=O.Hips*W; HipTurn+=O.HipTurn*W;
            LegL+=O.LegL*W; LegR+=O.LegR*W; LiftL+=O.LiftL*W; LiftR+=O.LiftR*W; Splay+=O.Splay*W;
            Stretch+=O.Stretch*W; Ears+=O.Ears*W; Brow+=O.Brow*W; Jaw+=O.Jaw*W; Smile+=O.Smile*W;
        }
        FPose operator*(double W) const { FPose P; P.Add(*this,W); return P; }
        void Blend(const FPose& O,double W) { *this=*this*(1.-W); Add(O,W); }
    };

    // ---- Snazzica -------------------------------------------------------

    constexpr double StepLength=148.; // the pawn plays a footstep this often

    // One leg of a stride. Contact is at 0, the foot is down until Down.
    inline double Swing(double Phase,double Reach,double Down)
    {
        Phase-=std::floor(Phase);
        if (Phase<Down) return Lerp(-Reach,Reach,Phase/Down);
        const double U=(Phase-Down)/(1.-Down);
        // The foot trails a little, passes quickly and reaches for the ground.
        return Reach*std::cos(Pi*Smooth(U))+5.*std::sin(Pi*U)*(1.-U);
    }
    inline double Clear(double Phase,double Height,double Down)
    {
        Phase-=std::floor(Phase);
        return Phase<Down ? 0. : Height*std::sin(Pi*(Phase-Down)/(1.-Down));
    }
    // How far the lowest corner of a boot is below the hip. A trailing toe and
    // a leading heel both reach further down than the ankle.
    inline double Sole(double Angle,double Leg)
    {
        const double A=Angle*Pi/180.;
        return Leg*std::cos(A)+std::max(22.*std::sin(A),-12.*std::sin(A));
    }
    // The left foot lands at 0 and the right at .5. Run goes from 0 to 1.
    inline FPose Stride(double Phase,double Run,double Leg=63.)
    {
        Phase-=std::floor(Phase);
        const double Down=Lerp(.54,.37,Run), Reach=Lerp(27.,40.,Run), Turn=2.*Pi*Phase;
        FPose P;
        P.LegL=Swing(Phase,Reach,Down);
        P.LegR=Swing(Phase+.5,Reach,Down);
        P.LiftL=Clear(Phase,Lerp(6.,13.,Run),Down);
        P.LiftR=Clear(Phase+.5,Lerp(6.,13.,Run),Down);
        // Walking vaults over a straight leg, lowest with both feet down. A
        // run is the other way up: deepest in mid-stance, highest in the air.
        const double Half=2.*Phase-std::floor(2.*Phase);
        const double Vault=-.55*Leg*(1.-std::cos(Pi/180.*Reach*(1.-2.*Half)*.94));
        const double Bound=9.5*(.5-.5*std::cos(2.*Pi*(Half-Down)));
        P.Hips=Lerp(Vault,Bound,Run);
        // She has no knees. Whatever would sink into the snow is drawn up
        // under the skirt instead, which looks like bending one.
        P.LiftL=std::max(P.LiftL,Sole(P.LegL,Leg)-Leg-P.Hips);
        P.LiftR=std::max(P.LiftR,Sole(P.LegR,Leg)-Leg-P.Hips);
        // Over the standing foot, with hips and shoulders turning against
        // each other. The head cancels both and keeps looking ahead.
        const double Over=std::cos(Turn-Pi*Down);
        P.Y=-Lerp(2.6,1.2,Run)*Over;
        P.Body={Lerp(5.,12.,Run)+1.4*std::cos(2.*Turn-1.1),Lerp(6.5,10.,Run)*std::cos(Turn-.2),Lerp(2.2,1.6,Run)*Over};
        P.HipTurn=-Lerp(7.,9.,Run)*std::cos(Turn);
        P.Head={-.2*P.Body.Pitch+1.5*std::cos(2.*Turn-2.),-Neck*P.Body.Yaw,-Neck*P.Body.Roll};
        const double Arm=Lerp(25.,44.,Run)*std::cos(Turn+Pi*(.5-Down)-.15);
        P.Left={Arm-Lerp(5.,20.,Run),0.,Lerp(6.,13.,Run)};
        P.Right={-Arm-Lerp(5.,20.,Run),0.,-Lerp(6.,13.,Run)};
        P.Stretch=Run*.022*std::sin(2.*Pi*(Half-Down)-.6);
        P.Smile=.2*Run;
        return P;
    }
    // Hip is -1 with her weight over the left leg and 1 over the right. One hand
    // rests by the strap of her bag and the other hangs, so she never stands
    // like a boxed doll. The free arm relaxes as the hip comes over to it.
    inline FPose Stand(double Time,double Hip)
    {
        const double Breath=std::sin(1.65*Time), Later=std::sin(1.65*Time-.8);
        FPose P;
        P.Y=3.2*Hip;
        P.Z=.75*Breath;
        P.Body={-.7*Breath,1.5*Hip,-2.*Hip};
        P.Head={2.-.9*Later,0.,2.6*Hip};
        const double Lazy=1.-.4*(.5-.5*Hip);
        P.Left={5.*Lazy-2.*Hip,0.,9.*Lazy+1.4*Later};
        P.Right={-26.+2.*Hip,0.,8.-1.*Later};
        // The idle knee softens and that boot drifts forwards.
        P.LegL=-6.*std::max(0.,Hip);
        P.LegR=-6.*std::max(0.,-Hip);
        P.Splay=1.6;
        P.Stretch=.004*Breath;
        return P;
    }
    // PeekPet comes last: without a pet at her feet it is not on the list.
    enum { Snowflake, BootTap, PurseCheck, TongueFlake, FixBun, OneBeat, PeekPet, HeroActs };
    inline constexpr double HeroTimes[HeroActs]={2.9,3.9,3.1,3.,2.8,2.4,3.2};
    inline FPose HeroAct(int Act,double U)
    {
        FPose P;
        const double T=U*HeroTimes[Act<0 || Act>=HeroActs ? 0 : Act];
        if (Act==Snowflake)
        {
            // It lands. She goes cross-eyed at it, then one careful nudge.
            const double See=Window(U,.02,.16,.60,.74), Hand=Window(U,.27,.44,.63,.80);
            const double Poke=Window(U,.46,.50,.51,.57), Pleased=Window(U,.62,.70,.88,.98);
            P.Head={-7.*See+6.*Poke-5.*Pleased,-3.*See,5.*See-7.*Pleased};
            P.Right={-112.*Hand-9.*Poke,0.,39.*Hand};
            P.Body={-2.*See+2.5*Poke,3.*Hand,0.};
            P.Brow=See+.6*Pleased; P.Smile=.95*Pleased;
        }
        else if (Act==BootTap)
        {
            // Five taps to music nobody else hears, then the shoulders join in.
            const double On=Window(U,.03,.12,.84,.97), More=Window(U,.42,.56,.84,.95);
            const double Beat=2.*Pi*2.05*T, Tap=.5-.5*std::cos(Beat);
            P.LegR=-9.*On; P.LiftR=5.*On*Tap*Tap;
            P.Y=-2.4*On;
            P.Head={(3.+6.5*std::cos(Beat-.5))*On,-7.*More*std::sin(.5*Beat),6.*More*std::sin(.5*Beat)};
            P.Body={0.,4.5*More*std::sin(.5*Beat),-2.6*More*std::sin(.5*Beat)};
            P.Z=-1.3*On*Tap;
            P.Left={-14.*More-7.*More*std::cos(Beat),0.,9.*More};
            P.Right={-14.*More+7.*More*std::cos(Beat),0.,-9.*More};
            P.Smile=.9*Window(U,.58,.66,.80,.88);
        }
        else if (Act==PurseCheck)
        {
            // The bag hangs by her right hand's side of the screen, at +Y.
            const double Look=Window(U,.04,.18,.56,.61), Open=Window(U,.20,.30,.555,.595);
            const double Guilty=Window(U,.60,.66,.88,.99), Peer=Window(U,.32,.42,.52,.56);
            P.Head={24.*Look+5.*Peer-3.*Guilty,-24.*Look+26.*Guilty*std::sin(2.*Pi*Smooth(U,.62,.95)),-6.*Look};
            P.Right={-27.*Open+8.*Window(U,.56,.585,.60,.66),0.,14.*Open};
            P.Left={-34.*Open,-24.*Open,-16.*Open};
            P.Body={7.*Look+3.*Peer,-7.*Look,2.5*Look};
            P.Brow=.8*Peer+Guilty;
            P.Stretch=.02*Window(U,.56,.60,.62,.70);
        }
        else if (Act==TongueFlake)
        {
            // This one she follows all the way down with her mouth open.
            const double Up=Window(U,.03,.16,.58,.68), Got=Window(U,.62,.70,.90,.99);
            const double Drift=std::sin(3.*Pi*Smooth(U,.14,.60)), Bounce=Window(U,.68,.75,.76,.85);
            P.Head={-16.*Up+7.*Window(U,.58,.64,.66,.76),8.*Up*Drift,-3.*Up*Drift+6.*Got};
            P.Body={-4.*Up,2.*Up*Drift,0.};
            P.Y=1.6*Up*Drift;
            P.Left={9.*Up-7.*Got,0.,17.*Up+6.*Got};
            P.Right={9.*Up-7.*Got,0.,-17.*Up-6.*Got};
            P.Z=2.4*Bounce; P.LegR=-9.*Bounce; P.LiftR=4.5*Bounce;
            P.Brow=.9*Up; P.Smile=.95*Got;
        }
        else if (Act==FixBun)
        {
            // Her own left bun, from below and in front, with her head tipped into the hand.
            // Two pats, then a small shake to see whether it holds.
            const double Hand=Window(U,.06,.24,.60,.78);
            const double Pat=Window(U,.30,.345,.355,.40)+Window(U,.43,.475,.485,.53);
            P.Head={6.*Hand+3.*Pat,-6.*Hand+5.*Window(U,.70,.75,.88,.97)*std::sin(2.*Pi*3.*T),-24.*Hand+3.*Pat};
            P.Left={(20.-3.*Pat)*Hand,0.,(130.+7.*Pat)*Hand};
            P.Right={4.*Hand,0.,-3.*Hand};
            P.Body={0.,0.,2.*Hand};
            P.Y=2.*Hand; P.Z=2.*Hand+1.4*Pat;
            P.Smile=.9*Window(U,.72,.79,.88,.95);
        }
        else if (Act==OneBeat)
        {
            // Hip, hip, clap, hold it. Then nothing happened.
            const double One=Window(U,.03,.10,.15,.23), Two=Window(U,.19,.26,.31,.39);
            const double Up=Window(U,.31,.45,.68,.79), Clap=Window(U,.46,.50,.68,.76), Side=One-Two;
            P.Y=4.2*Side;
            P.Body={2.*Up,3.*Side,-5.*Side};
            P.HipTurn=-6.*Side;
            P.Head={-5.*Clap,-4.*Side,6.*Side+7.*Clap};
            P.Left={-14.*(One+Two)-86.*Up,0.,12.*(One+Two)-24.*Up-22.*Clap};
            P.Right={-14.*(One+Two)-86.*Up,0.,-12.*(One+Two)+24.*Up+22.*Clap};
            P.Z=-1.4*(One+Two)+1.5*Clap;
            P.Smile=.95*Window(U,.08,.14,.66,.70);
        }
        else if (Act==PeekPet)
        {
            // Down to somebody's level, hands on her knees. The game turns
            // this towards whoever it is.
            const double Lean=Window(U,.05,.20,.74,.92), Coo=Window(U,.22,.30,.66,.74);
            P.Body={16.*Lean,0.,0.};
            P.Head={-7.*Lean,0.,8.*Coo*std::sin(2.*Pi*1.1*T)};
            P.Left={-32.*Lean,0.,-22.*Lean};
            P.Right={-32.*Lean,0.,22.*Lean};
            P.Z=-2.*Lean;
            P.Brow=.7*Coo; P.Smile=.9*Window(U,.40,.46,.62,.70);
        }
        return P;
    }
    // Which mouth goes with it, so that a snowflake can land in it.
    inline int HeroMouth(int Act,double U)
    {
        if (Act==TongueFlake) return U>.08 && U<.61 ? Gasping : U>.66 && U<.93 ? Grinning : Resting;
        if (Act==PeekPet) return U>.20 && U<.78 ? Grinning : Resting;
        return Resting;
    }
    // Both fists up, one bounce a beat, buns and hips a little behind.
    // Beat is in radians and lands on every multiple of a full turn.
    inline FPose Groove(double Beat)
    {
        const double U=Beat/(2.*Pi)-std::floor(Beat/(2.*Pi)), Side=std::sin(.5*Beat), Late=std::sin(.5*Beat-.5);
        const double Air=4.*U*(1.-U), Hit=1.-Smooth(std::min(U,1.-U),0.,.15);
        FPose P;
        P.Hips=15.*Air;
        P.Y=3.4*Late;
        P.Body={3.-3.*Hit,6.*Late,-5.*Late};
        P.Head={-6.+13.*Hit,-5.*Late,7.*Side};
        P.Left={-10.+13.*Side,0.,112.+20.*std::cos(Beat-.4)};
        P.Right={-10.-13.*Side,0.,-112.-20.*std::cos(Beat-.4)};
        P.LegL=-15.*Side*Air; P.LegR=15.*Side*Air;
        P.Splay=5.*Air;
        P.Stretch=-Most*Hit+.03*Air*(1.-Hit);
        // Lost in the music for a bar and a half out of every four.
        const double Phrase=Beat/(32.*Pi)-std::floor(Beat/(32.*Pi));
        P.Smile=.95*Window(Phrase,.80,.81,.92,.93); P.Brow=.5;
        return P;
    }
    // Rising is 1 on the way up and -1 on the way down.
    inline FPose Leap(double Rising)
    {
        const double Fall=.5-.5*Rising;
        FPose P;
        P.Body.Pitch=Lerp(7.,-2.,Fall);
        P.Head.Pitch=Lerp(-9.,10.,Fall);
        P.Left={Lerp(-38.,8.,Fall),0.,Lerp(34.,82.,Fall)};
        P.Right={Lerp(18.,8.,Fall),0.,-Lerp(34.,82.,Fall)};
        P.LegL=Lerp(-30.,-13.,Fall); P.LegR=Lerp(27.,9.,Fall);
        P.LiftL=Lerp(9.,3.,Fall); P.LiftR=Lerp(4.,3.,Fall);
        P.Splay=5.*Fall;
        P.Brow=Fall; P.Smile=.5;
        return P;
    }
    // Arms out like wings, exactly as wide as they have always been.
    inline FPose Glide(double Time,double Speed)
    {
        const double Drift=std::sin(2.1*Time), Kick=std::sin(6.4*Time);
        FPose P;
        P.Hips=1.6*(1.+Drift);
        P.Body={13.*Speed,0.,0.};
        P.Head={-9.*Speed+2.*Drift,0.,0.};
        P.Left={-5.*Drift+9.*Speed,0.,65.+3.*Drift};
        P.Right={5.*Drift+9.*Speed,0.,-65.-3.*Drift};
        P.LegL=21.*Speed+(3.+5.*Speed)*Kick*Speed+4.*Drift*(1.-Speed);
        P.LegR=21.*Speed-(3.+5.*Speed)*Kick*Speed-4.*Drift*(1.-Speed);
        return P;
    }

    // ---- The Snazzimon --------------------------------------------------

    enum ECast { Raveesonic, Abracodex, Beeteljim, Basquiatrix, Boaty, Stankman, Spookerton, CastCount };

    // Each keeps the tempo and the gesture it is known for. The body goes
    // first, the hands follow and ears, tails and hats come after on springs.
    inline FPose Perform(ECast Who,double T)
    {
        FPose P;
        P.Tail={5.*std::sin(2.6*T),0.,4.*std::cos(3.1*T)};
        if (Who==Raveesonic)
        {
            // Alternate the wrist speakers, keeping their cones facing out.
            const double Beat=std::sin(6.*T), Drop=std::max(0.,std::sin(6.*T-.9)), Sway=std::sin(3.*T-.4);
            P.Head={10.*Beat,4.*Beat,8.*std::sin(3.*T)};
            P.Left={-14.-12.*Beat,0.,12.+9.*Beat};
            P.Right={-14.+12.*Beat,0.,-12.+9.*Beat};
            P.Body={2.5*Drop,5.*Sway,-3.5*Sway};
            P.Y=2.8*Sway; P.Z=-2.4*Drop;
            P.Stretch=.022*std::cos(6.*T);
            P.LiftL=2.5*std::max(0.,std::sin(3.*T)); P.LiftR=2.5*std::max(0.,-std::sin(3.*T));
        }
        else if (Who==Abracodex)
        {
            // Raise the wand in the right glove and present the other palm.
            const double Reveal=.5+.5*std::sin(2.55*T), Before=.5+.5*std::sin(2.55*T+.7);
            P.Head={8.-14.*Reveal,-11.*Reveal,-6.};
            P.Left={-32.*Reveal,0.,20.*Reveal};
            P.Right={-9.-20.*Reveal,-6.,-9.+10.*std::sin(5.1*T)};
            P.Body={5.-9.*Before,-6.*Before,1.8*std::sin(2.55*T)};
            P.Z=2.2*Before-1.1; P.X=1.6*Before;
            P.Stretch=.024*std::sin(2.55*T+.5);
            P.Brow=Reveal;
        }
        else if (Who==Beeteljim)
        {
            // Sink, spring out of the coat, and enjoy the effect.
            const double Wave=std::sin(2.25*T), Boo=std::pow(std::max(0.,Wave),2.);
            const double Hide=std::pow(std::max(0.,-std::sin(2.25*T+.35)),2.);
            P.Head={7.-22.*Boo+7.*Hide,0.,14.*std::cos(2.25*T)};
            P.Left={-11.-34.*Boo,0.,19.*Boo};
            P.Right={-7.-38.*Boo,0.,-19.*Boo};
            P.Body={8.*Hide-6.*Boo,4.*std::cos(2.25*T),2.5*std::cos(2.25*T)};
            P.Z=-3.6*Hide+2.4*Boo;
            P.Stretch=.034*(Boo-Hide);
            P.Brow=Boo; P.Smile=.7*Boo;
        }
        else if (Who==Basquiatrix)
        {
            // Pass the imaginary tickets from one side to the other.
            const double Toss=std::sin(3.7*T), Lead=std::sin(3.7*T+.5);
            P.Head={5.*std::cos(7.4*T),10.*Toss,-12.*Toss};
            P.Left={-23.-20.*Toss,0.,12.+10.*Toss};
            P.Right={-23.+20.*Toss,0.,-12.+10.*Toss};
            P.Body={2.,7.*Lead,-4.5*Lead};
            P.Y=4.2*Lead; P.Z=1.2*std::cos(7.4*T);
            P.LegL=-9.*std::max(0.,Lead); P.LegR=-9.*std::max(0.,-Lead);
            P.LiftL=4.5*std::max(0.,Lead); P.LiftR=4.5*std::max(0.,-Lead);
            P.Stretch=.02*std::cos(7.4*T);
            P.Smile=.5;
        }
        else if (Who==Boaty)
        {
            // The bridge scans the horizon over a hull that never quite lands.
            const double Tide=std::sin(2.2*T);
            P.Head={1.8*Tide,12.*std::sin(1.3*T),2.4*std::cos(2.2*T)};
            P.Body={2.2*std::sin(2.2*T-.7),1.5*std::sin(1.1*T),3.2*std::cos(1.1*T)};
            P.Z=1.6+1.6*std::sin(2.2*T+.4);
            P.Stretch=.014*Tide;
            P.LiftL=std::max(0.,Tide); P.LiftR=std::max(0.,-Tide);
        }
        else if (Who==Stankman)
        {
            // Snap to attention, salute the emergency, vibrate with joy.
            const double Signal=Clamp(.65+std::sin(1.85*T),0.,1.), Before=Clamp(.65+std::sin(1.85*T+.35),0.,1.);
            P.Head={7.*std::sin(3.7*T),13.*Signal,4.};
            P.Left={-12.,0.,9.};
            P.Right={-56.*Signal,0.,-15.*Signal};
            P.Body={3.-6.*Before,5.*Before,1.4*std::sin(3.7*T)};
            P.Z=1.8*Before-.9+.35*Signal*std::sin(22.*T);
            P.Stretch=.024*(2.*Before-1.);
            P.Ears=-6.*Signal; P.Brow=Signal;
        }
        return P;
    }

    inline constexpr double EmoteTimes[CastCount]={3.6,4.4,3.8,4.6,3.7,4.2,5.2};
    inline FPose Emote(ECast Who,double U)
    {
        FPose P;
        const double T=U*EmoteTimes[Who], On=Window(U,.02,.10,.88,.99);
        if (Who==Raveesonic)
        {
            // Off the beat, mortified, back on it. Would you like an earcup?
            const double Lost=Window(U,.02,.08,.30,.34), Freeze=Window(U,.33,.36,.44,.50), Offer=Window(U,.50,.62,.86,.98);
            P.Head={Lost*13.*std::sin(9.3*T+.8)-10.*Freeze+4.*Offer,-6.*Offer,Lost*6.*std::sin(4.1*T)+13.*Offer};
            P.Right={-78.*Offer,0.,-6.*Offer};
            P.Left={-9.*Freeze,0.,14.*Freeze};
            P.Body={9.*Offer-5.*Freeze,7.*Offer,2.*Offer};
            P.X=-3.*Offer; P.Z=-2.*Lost*std::max(0.,std::sin(9.3*T));
            P.Stretch=.034*Freeze-.012*Offer;
            P.Ears=-14.*Freeze; P.Brow=Freeze+.6*Offer; P.Smile=.95*Window(U,.66,.72,.82,.88);
        }
        else if (Who==Abracodex)
        {
            // The coin walks his knuckles, vanishes for real, and turns up
            // behind his own ear.
            const double Roll=Window(U,.03,.12,.28,.32), Gone=Window(U,.29,.33,.38,.42);
            const double Panic=Window(U,.40,.45,.62,.67), Found=Window(U,.66,.76,.88,.98);
            P.Left={-58.*Roll-66.*Gone-30.*Panic,0.,4.*Roll+7.*Roll*std::sin(13.*T)+26.*Gone+Panic*14.*std::sin(17.*T)};
            P.Right={-24.*Panic-172.*Found,0.,-Panic*14.*std::sin(17.*T+1.4)+7.*Found};
            P.Head={12.*Roll-9.*Gone+17.*Panic-6.*Found,-12.*Roll+Panic*24.*std::sin(8.5*T),-6.*Found};
            P.Body={3.*Roll-5.*Gone+7.*Panic-4.*Found,Panic*7.*std::sin(8.5*T-.5),2.*Found};
            P.Z=-1.8*Panic+1.5*Found;
            P.Stretch=.03*Gone-.024*Panic+.022*Found;
            P.Ears=10.*Panic; P.Brow=Gone+Panic; P.Smile=.95*Window(U,.76,.81,.88,.93);
        }
        else if (Who==Beeteljim)
        {
            // Pop the collar. Something flutters out. Wave to it.
            const double Reach=Window(U,.02,.12,.24,.33), Pop=Window(U,.16,.20,.23,.30), Watch=Window(U,.28,.38,.84,.97);
            const double Wave=Window(U,.46,.56,.84,.96), Moth=Smooth(U,.30,.80);
            P.Left={-104.*Reach-8.*Pop,0.,-35.*Reach+136.*Wave+15.*Wave*std::sin(11.*T)};
            P.Right={-104.*Reach-8.*Pop,0.,35.*Reach};
            P.Head={5.*Reach-Watch*(12.+14.*Moth)+3.*Watch*std::sin(7.*T),Watch*(40.*Moth-8.),-9.*Watch*Moth};
            P.Body={5.*Reach-7.*Pop-4.*Watch*Moth,9.*Watch*Moth,0.};
            P.Z=-1.5*Reach+3.*Pop;
            P.Stretch=-.018*Reach+.05*Pop;
            P.Brow=Pop+Watch; P.Smile=.95*Window(U,.70,.75,.84,.90);
        }
        else if (Who==Basquiatrix)
        {
            // Frame the subject, add one dot, step back to admire it.
            const double Frame=Window(U,.03,.13,.32,.40), Dot=Window(U,.42,.49,.56,.62), Poke=Window(U,.50,.52,.53,.56);
            const double Admire=Window(U,.60,.70,.88,.98);
            P.Left={-88.*Frame-22.*Admire,0.,-13.*Frame+19.*Admire};
            P.Right={-88.*Frame-100.*Dot-9.*Poke-34.*Admire,0.,13.*Frame-24.*Admire};
            P.Head={3.*Frame-7.*Admire,Frame*7.*std::sin(3.1*T),Frame*10.*std::sin(3.1*T+.6)+16.*Admire};
            P.Body={6.*Frame+7.*Dot+5.*Poke-8.*Admire,4.*Dot,3.*Admire};
            P.X=-2.*Dot-3.*Poke+7.*Admire; P.Y=2.*Frame*std::sin(3.1*T);
            P.LegL=-7.*Admire; P.LiftL=4.*Window(U,.59,.63,.65,.69); P.LiftR=4.*Window(U,.64,.68,.70,.74);
            P.Stretch=.02*Admire-.014*Dot;
            P.Brow=Frame+Admire; P.Smile=.95*Window(U,.74,.79,.88,.93);
        }
        else if (Who==Boaty)
        {
            // Afloat, then one enormous toot, then hoping nobody heard.
            const double Rock=Window(U,.02,.10,.34,.42), In=Window(U,.36,.44,.46,.49), Toot=Window(U,.465,.50,.60,.66);
            const double Shy=Window(U,.66,.76,.89,.99);
            P.Body={5.*In-7.*Toot+4.*Shy,-9.*Shy,Rock*6.*std::sin(3.4*T)};
            P.Head={7.*In-15.*Toot+13.*Shy,Shy*(-19.+9.*std::sin(5.*T)),Rock*-4.*std::sin(3.4*T-.6)};
            P.Z=-2.4*In+3.*Toot+Toot*.6*std::sin(44.*T)-1.2*Shy;
            P.Stretch=-.036*In+.036*Toot-.016*Shy;
            P.Ears=-13.*Toot+27.*Shy; // the deck guns
            P.Brow=Toot; P.Jaw=Toot; P.Smile=.95*Window(U,.76,.80,.88,.93);
            P.LiftL=Rock*std::max(0.,std::sin(3.4*T)); P.LiftR=Rock*std::max(0.,-std::sin(3.4*T));
        }
        else if (Who==Stankman)
        {
            // Three sniffs, a diagnosis, a prescription. Delicious.
            const double Sniff=Window(U,.02,.08,.26,.32), Write=Window(U,.33,.41,.60,.66), Eat=Window(U,.65,.73,.80,.87);
            const double Chew=Window(U,.76,.80,.92,.98);
            P.Head={-13.*Sniff-4.*Sniff*std::sin(19.*T)+15.*Write-9.*Eat+Chew*5.*std::sin(15.*T),
                Sniff*17.*std::sin(3.*T),-5.*Write+5.*Chew};
            P.Left={-57.*Write,-17.*Write,-7.*Write};
            P.Right={-61.*Write+Write*4.*std::sin(23.*T)-104.*Eat,11.*Write,9.*Write+Write*7.*std::sin(17.*T)+37.*Eat};
            P.Body={-4.*Sniff+7.*Write-2.*Eat,0.,1.5*Chew*std::sin(7.5*T)};
            P.Z=1.5*Sniff;
            P.Stretch=.012*Sniff+.016*Chew*std::sin(15.*T);
            P.Ears=-9.*Sniff+5.*Chew*std::sin(15.*T); P.Brow=Sniff+Eat; P.Jaw=Eat+.6*Chew*(.5+.5*std::sin(15.*T));
            P.Smile=.95*Window(U,.84,.88,.93,.96);
        }
        else if (Who==Spookerton)
        {
            // He meets his own tail, approves of it, then yawns like a duke.
            const double Meet=Window(U,.03,.17,.42,.52), Double=Window(U,.24,.29,.32,.38), Yawn=Window(U,.55,.67,.80,.90);
            const double Regal=Window(U,.88,.92,.94,.99);
            P.Head={19.*Meet-8.*Double-23.*Yawn+7.*Regal,46.*Meet-9.*Double,10.*Meet+5.*Yawn};
            P.Jaw=Yawn; P.Brow=Double-.4*Yawn;
            P.Smile=.95*std::max(Window(U,.62,.68,.80,.86),Regal);
        }
        P.Tail=P.Tail+FTurn{0.,On*9.*std::sin(5.*T),0.};
        return P;
    }

    // ---- The bands ------------------------------------------------------

    // The house style of each stage while its band waits between songs.
    enum EBand { Irving, TownHall, Bowery, Poisson, Terminal, Carnegie };
    inline FTurn Quirk(EBand Band,double T)
    {
        switch (Band)
        {
        case Irving:    // Goblins, listening for trouble with a twitch.
        {
            const double Look=Glance(T,1.3,11);
            return {3.*Glance(T,.9,12),19.*Look,9.*Glance(T,1.3,13)};
        }
        case TownHall:  // Carollers humming something in three.
            return {3.*std::sin(3.2*T),7.*std::sin(1.6*T),7.*std::sin(1.6*T+.5)};
        case Bowery:    // Far too cool to hurry.
            return {4.+2.*std::sin(.7*T),15.*Glance(T,5.1,21),-7.};
        case Poisson:   // Counting to seven in even ticks.
        {
            const double Count=std::floor(2.4*T), Tick=Smooth(2.4*T-Count,0.,.3), Seven=std::fmod(Count,7.);
            const double From=Seven==0. ? 6. : Seven-1.;
            return {2.,Lerp(From,Seven,Tick)*5.-15.,3.*std::sin(.6*T)};
        }
        case Terminal:  // One smooth scan, a stop, and one smooth scan back.
            return {-3.,20.*Clamp(1.9*std::sin(.9*T),-1.,1.),6.*Clamp(3.*std::sin(.45*T),-1.,1.)};
        default:        // Somebody is still chewing the theatre's letter.
        {
            const double Chew=Smooth(std::sin(.8*T),-.2,.3);
            return {2.+3.5*Chew*std::sin(8.*T),6.*std::sin(.5*T),4.*Chew*std::sin(4.*T)};
        }
        }
    }
    enum EPlayer { Lead, Drummer, Rhythm };
    inline constexpr double IdleTimes[3]={3.2,3.4,4.0};
    // Head, body and arms as usual. Tail.Roll lifts the neck of the guitar.
    inline FPose Warmup(EPlayer Who,double U)
    {
        FPose P;
        const double T=U*IdleTimes[Who];
        if (Who==Lead)
        {
            // Wind up, one silent windmill of a chord, let it ring.
            const double Wind=Window(U,.04,.24,.27,.33), Hit=Window(U,.29,.34,.40,.56), Ring=Window(U,.34,.42,.80,.98);
            P.Body={-6.*Wind+6.*Hit,5.*Wind-4.*Ring,0.};
            P.Head={-12.*Wind+17.*Hit-6.*Ring,-8.*Ring,8.*Ring+3.*Ring*std::sin(9.*T)};
            P.Left={-21.*Wind+11.*Hit,0.,17.*Wind};
            P.Tail.Roll=-6.*Wind+4.*Hit;
            P.Stretch=.03*Wind-.034*Hit;
            P.Brow=Wind; P.Smile=.95*Window(U,.46,.52,.76,.84);
        }
        else if (Who==Drummer)
        {
            // Four clicks overhead, the whole count-in, for nobody.
            const double Up=Window(U,.05,.20,.72,.90), Click=std::pow(std::max(0.,std::sin(2.*Pi*2.4*T)),2.);
            P.Left={-132.*Up,0.,(9.-13.*Click)*Up};
            P.Right={-132.*Up,0.,-(9.-13.*Click)*Up};
            P.Head={-9.*Up+7.*Click*Up,0.,Up*6.*std::sin(Pi*2.4*T)};
            P.Stretch=.022*Up-.02*Click*Up;
            P.Brow=Up; P.Smile=.95*Window(U,.76,.80,.88,.94);
        }
        else
        {
            // Ear to the neck, turn a peg, wince, turn it back, nod.
            const double Lean=Window(U,.04,.18,.68,.82), Sour=Window(U,.38,.42,.47,.54), Good=Window(U,.72,.78,.90,.99);
            P.Tail.Roll=7.*Lean;
            P.Head={5.*Lean+6.*Sour+Good*6.*std::sin(9.*T),23.*Lean,15.*Lean-7.*Sour};
            P.Right={6.*Lean,0.,3.*Lean*std::sin(5.*T)};
            P.Left={Lean*4.*std::max(0.,std::sin(6.5*T)),0.,0.};
            P.Body={2.*Lean,4.*Lean,0.};
            P.Stretch=-.016*Sour;
            P.Brow=Lean-1.4*Sour; P.Smile=.95*std::max(Sour,Window(U,.76,.80,.90,.96));
        }
        return P;
    }
    // The leaps are the fourth power of a cosine. Crouch on either side of
    // one and stretch along the way up and down.
    inline double Accent(double Angle)
    {
        const double Peak=std::max(0.,std::cos(Angle));
        return Peak*Peak*Peak*Peak;
    }
    inline double Spring(double Angle)
    {
        const double C=std::cos(Angle), Up=std::max(0.,C);
        return Most*(3.05*Up*Up*Up*std::abs(std::sin(Angle))-.95*Window(C,-.55,-.12,.0,.34));
    }

    // ---- Obsidian -------------------------------------------------------

    inline constexpr double DivaTimes[3]={4.4,3.6,3.8};
    inline FPose DivaAct(int Act,double U)
    {
        FPose P;
        const double T=U*DivaTimes[Act<0 || Act>2 ? 0 : Act];
        if (Act==0)
        {
            // Let the light run down each row of scales.
            const double Look=Window(U,.05,.20,.78,.94), Down=Smooth(U,.16,.70);
            P.Head={Look*(8.+15.*Down),Look*(17.-10.*Down),-6.*Look};
            P.Body={-2.*Look,Look*(9.*std::sin(2.6*T)),2.6*Look*std::sin(2.6*T+.5)};
            P.Left={-9.*Look,0.,24.*Look}; P.Right={-9.*Look,0.,-24.*Look};
            P.Y=2.6*Look*std::sin(2.6*T);
            P.Smile=.95*Window(U,.70,.76,.88,.94);
        }
        else if (Act==1)
        {
            // One finger, one glove, one very small tug.
            const double Hold=Window(U,.06,.22,.72,.90), Tug=Window(U,.42,.47,.49,.58)+Window(U,.60,.64,.66,.72);
            P.Left={-66.*Hold,0.,2.*Hold};
            P.Right={-60.*Hold+7.*Tug,-14.*Hold,31.*Hold-9.*Tug};
            P.Head={15.*Hold-4.*Tug,-9.*Hold,7.*Hold};
            P.Body={2.*Hold,-3.*Hold,0.};
            P.Brow=Hold;
        }
        else
        {
            // A full sweep of the arm, chin up, and hold for applause.
            const double Sweep=Smooth(U,.06,.36), Hold=Window(U,.02,.12,.80,.98), Arrive=Window(U,.30,.40,.80,.96);
            P.Right={-34.*Hold,0.,Hold*Lerp(28.,-118.,Sweep)};
            P.Left={-8.*Hold,0.,34.*Hold*Sweep};
            P.Head={-13.*Arrive,Hold*Lerp(-15.,19.,Sweep),-5.*Arrive};
            P.Body={-4.*Arrive,Hold*Lerp(-6.,7.,Sweep),0.};
            P.Stretch=.022*Arrive;
            P.Brow=Arrive; P.Smile=.95*Window(U,.46,.52,.74,.82);
        }
        return P;
    }
}
