// c++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/snaz_acting.cpp -o /tmp/snaz-acting && /tmp/snaz-acting
// Samples every pose curve the way the game does, at several frame rates.
#include "../Source/Snazzikopia/SnazActingRules.h"
#include <cassert>
#include <cstdio>
#include <functional>
#include <vector>

using namespace SnazActing;

static std::vector<double> Fields(const FPose& P)
{
    std::vector<double> V;
    for (const FTurn& T : {P.Body,P.Head,P.Left,P.Right,P.Tail}) { V.push_back(T.Pitch); V.push_back(T.Yaw); V.push_back(T.Roll); }
    for (double N : {P.X,P.Y,P.Z,P.Hips,P.HipTurn,P.LegL,P.LegR,P.LiftL,P.LiftR,P.Splay,P.Ears,P.Brow*10.,P.Jaw*10.,P.Smile*10.,P.Stretch*100.}) V.push_back(N);
    return V;
}
static double Gap(const FPose& A,const FPose& B)
{
    const auto X=Fields(A), Y=Fields(B);
    double Most=0.;
    for (size_t I=0; I<X.size(); ++I) Most=std::max(Most,std::abs(X[I]-Y[I]));
    return Most;
}
static bool Failed=false;
#define EXPECT(Condition,...) do { if (!(Condition)) { Failed=true; std::printf("line %d: ",__LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// No teleporting limbs, no overstretching, nothing that is not a number.
static void Watch(const char* Name,const std::function<FPose(double)>& At,double Length,double Fastest=1500.)
{
    constexpr double Dt=1./480.;
    FPose Was=At(0.);
    double Speed=0., When=0.;
    for (double T=Dt; T<=Length; T+=Dt)
    {
        const FPose P=At(T);
        for (double V : Fields(P)) EXPECT(std::isfinite(V) && std::abs(V)<190.,"%s leaves the sensible range at %.3f",Name,T);
        EXPECT(std::abs(P.Stretch)<=Most+1.e-9,"%s stretches by %.3f at %.2f",Name,P.Stretch,T);
        const double Now=Gap(P,Was)/Dt;
        if (Now>Speed) { Speed=Now; When=T; }
        Was=P;
    }
    std::printf("%-14s fastest %5.0f per second at %.2f\n",Name,Speed,When);
    EXPECT(Speed<Fastest,"%s snaps",Name);
}

struct V3 { double X,Y,Z; };
// The same convention as an engine rotator, for a point in front of -X.
static V3 Turn(const FTurn& R,V3 P)
{
    const double K=Pi/180., Sr=std::sin(R.Roll*K), Cr=std::cos(R.Roll*K), Sp=std::sin(R.Pitch*K), Cp=std::cos(R.Pitch*K), Sy=std::sin(R.Yaw*K), Cy=std::cos(R.Yaw*K);
    P={P.X,P.Y*Cr+P.Z*Sr,-P.Y*Sr+P.Z*Cr};
    P={P.X*Cp-P.Z*Sp,P.Y,P.X*Sp+P.Z*Cp};
    return {P.X*Cy-P.Y*Sy,P.X*Sy+P.Y*Cy,P.Z};
}
// Palms hang this far below the shoulder and a little outside it.
static V3 Palm(const FPose& P,double Side,double ShoulderY,double ShoulderZ,double Arm,double Out,double HipZ)
{
    V3 H=Turn(Side<0. ? P.Left : P.Right,{-4.,Side*Out,-Arm});
    H={H.X,H.Y+Side*ShoulderY,H.Z+ShoulderZ-HipZ};
    H=Turn(P.Body,H);
    return {H.X+P.X,H.Y+P.Y,H.Z+HipZ+P.Z+P.Hips};
}

int main()
{
    // Springs and easing land in the same place at any frame rate.
    for (int Rate : {10,24,30,60,120})
    {
        FSpring S, Fine; double E=0., F=0.;
        S.V=Fine.V=-3.;
        for (int I=0; I<Rate; ++I) { S.Step(1.,2.3,.4,1./Rate); E+=(1.-E)*Decay(9.,1./Rate); }
        for (int I=0; I<4800; ++I) { Fine.Step(1.,2.3,.4,1./4800.); F+=(1.-F)*Decay(9.,1./4800.); }
        EXPECT(std::abs(S.X-Fine.X)<1.e-9 && std::abs(S.V-Fine.V)<1.e-8 && std::abs(E-F)<1.e-9,"spring differs at %d fps",Rate);
    }
    {
        FSpring S; double Peak=0.;
        for (int I=0; I<600; ++I) Peak=std::max(Peak,S.Step(1.,2.3,.4,1./60.));
        EXPECT(Peak>1.15 && Peak<1.35 && std::abs(S.X-1.)<1.e-6,"overshoot %.3f",Peak);
        FLag L;
        for (int I=0; I<200; ++I) { L.Step(20.,-20.,9.,2.7,.3,1./30.); assert(std::abs(L.Pitch.X)<=24. && std::isfinite(L.Yaw.V)); }
    }

    // Blinks: natural lengths and gaps, some doubles, and nobody in unison.
    constexpr int Cast=29;
    std::vector<std::vector<bool>> Shut(Cast);
    int Doubles=0, Blinks=0;
    for (int Who=0; Who<Cast; ++Who)
    {
        FBlink B;
        B.Start(uint32_t(Who)*7919u+17u);
        constexpr double Dt=.001;
        double Down=0., Up=0.; int Mine=0;
        for (int I=0; I<300000; ++I)
        {
            const bool bNow=B.Step(Dt);
            if (I%16==0) Shut[Who].push_back(bNow);
            if (bNow) { if (Down==0. && Mine>0) { EXPECT(Up>.09 && Up<7.2,"gap %.3f",Up); Doubles+=Up<.2; } Down+=Dt; Up=0.; }
            else { if (Down>0.) { ++Mine; EXPECT(Down>.087 && Down<.144,"blink lasts %.3f",Down); } Down=0.; Up+=Dt; }
        }
        EXPECT(Mine>50 && Mine<130,"performer %d blinks %d times in five minutes",Who,Mine);
        Blinks+=Mine;
    }
    EXPECT(Doubles>Blinks/20 && Doubles<Blinks/4,"%d doubles in %d",Doubles,Blinks);
    for (int A=0; A<Cast; ++A) for (int B=A+1; B<Cast; ++B)
    {
        int Both=0, One=0;
        for (size_t I=0; I<Shut[A].size(); ++I) { Both+=Shut[A][I] && Shut[B][I]; One+=Shut[A][I]; }
        EXPECT(Both<One/4,"performers %d and %d blink together",A,B);
    }
    for (int Rate : {8,30,60})
    {
        // Even a frame longer than the blink shows it once.
        FBlink B; B.Start(5);
        int Seen=0; bool bWas=false;
        for (int I=0; I<Rate*300; ++I) { const bool bNow=B.Step(1./Rate); Seen+=bNow && !bWas; bWas=bNow; }
        EXPECT(Seen>45 && Seen<130,"%d blinks at %d fps",Seen,Rate);
    }
    {
        FBlink B; B.Start(3);
        for (int I=0; I<60; ++I) EXPECT(B.Step(1./60.,.9),"squint opens");
        for (int I=0; I<50; ++I) EXPECT(!B.Step(1./60.),"flutter after a squint");
    }

    // Faces: however wildly the scene asks, there is one mouth and one pair of
    // eyes, and an expression lasts a quarter of a second unless she is talking.
    for (int Rate : {24,30,60,120})
    {
        FFace F; FBlink B; B.Start(11);
        const double Dt=1./Rate;
        int Was=F.Mouth, Grins=0; bool bWas=false;
        double Mouth=9., Eyes=9., T=0.;
        for (int I=0; I<Rate*240; ++I,T+=Dt)
        {
            const uint32_t Turn=uint32_t(T/.11);
            const bool bTalking=std::fmod(T,20.)<3.;
            const int Want=bTalking ? (Syllable(std::fmod(T,20.),3.,5) ? Gasping : Resting) : int(Random(3,Turn)*3.);
            F.Step(Dt,Want,!bTalking && Random(4,Turn)>.5,B.Step(Dt,F.bHappy ? 1. : 0.),bTalking);
            Mouth+=Dt; Eyes+=Dt;
            const bool bSpeech=std::fmod(T,20.)<3.+Dt*1.5;
            if (F.Mouth!=Was) { EXPECT(bSpeech || Mouth>=.25-1.e-6,"a mouth lasts %.3f at %d fps",Mouth,Rate); Mouth=0.; Grins+=F.Mouth==Grinning; }
            if (F.bHappy!=bWas) { EXPECT(Eyes>=.25-1.e-6,"happy eyes last %.3f at %d fps",Eyes,Rate); Eyes=0.; }
            EXPECT(F.Mouth==Resting || F.Mouth==Grinning || F.Mouth==Gasping,"no mouth");
            EXPECT(!(F.bLids && F.bHappy),"two pairs of eyes");
            Was=F.Mouth; bWas=F.bHappy;
        }
        EXPECT(Grins>50,"she hardly smiles: %d",Grins);
    }
    // Talking: shut before and after, never past three seconds, uneven bursts.
    for (int Letters : {4,20,45,90,400})
    {
        const double Length=Speech(Letters);
        EXPECT(Length<=3. && !Syllable(-.1,Length,7) && !Syllable(Length,Length,7) && !Syllable(9.,Length,7),"a mouth hangs open");
        int Bursts=0; double Held=0., Short=9., Long=0.; bool bWas=false;
        for (double T=0.; T<=Length+.2; T+=.001)
        {
            const bool bOpen=Syllable(T,Length,uint32_t(Letters));
            if (bOpen!=bWas)
            {
                if (bWas) { Short=std::min(Short,Held); Long=std::max(Long,Held); ++Bursts; }
                Held=0.;
            }
            Held+=.001; bWas=bOpen;
        }
        EXPECT(!bWas,"line of %d ends with an open mouth",Letters);
        if (!Bursts) continue;
        EXPECT(Short>.085 && Long<.165,"bursts from %.3f to %.3f",Short,Long);
        std::printf("%3d letters: %.2f s, %d open mouths, %.0f to %.0f ms\n",Letters,Length,Bursts,1000.*Short,1000.*Long);
    }

    // Business: waits its turn, varies, and stops within a tenth of a second.
    {
        FHabit H; H.Start(9,7.,15.);
        int Last=-1, Count=0; double Quiet=0.;
        for (int I=0; I<60*1200; ++I)
        {
            const int Was=H.Act;
            H.Step(1./60.,true,HeroActs,HeroTimes,7.,15.);
            if (H.Act>=0 && Was<0) { EXPECT(H.Act!=Last && H.Act<HeroActs,"repeat"); EXPECT(!Count || Quiet>6.9,"only %.1f s apart",Quiet); Last=H.Act; ++Count; }
            Quiet=H.Act<0 ? Quiet+1./60. : 0.;
        }
        EXPECT(Count>60 && Count<130,"%d acts in twenty minutes",Count);
        while (H.Act<0 || H.Weight<.9) H.Step(1./60.,true,HeroActs,HeroTimes,7.,15.);
        for (int I=0; I<6; ++I) H.Step(1./60.,false,HeroActs,HeroTimes,7.,15.);
        EXPECT(H.Weight<.06,"still acting while walking: %.3f",H.Weight);
        // Without a pet at her feet nobody gets leaned over at.
        H.Start(4,7.,15.);
        for (int I=0; I<60*1200; ++I) { H.Step(1./60.,true,PeekPet,HeroTimes,7.,15.); EXPECT(H.Act<PeekPet,"she coos at nobody"); }
        for (int I=0; I<6000; ++I) { H.Step(1./60.,false,HeroActs,HeroTimes,7.,15.); if (I>30) assert(H.Act<0); }
    }

    // The stride: no boot under the snow, one always near it while walking,
    // each side the mirror of the other.
    for (double Run : {0.,.5,1.})
    {
        double Low=99., High=-99., Hover=0.;
        for (int I=0; I<=2000; ++I)
        {
            const double U=I/2000.; const FPose P=Stride(U,Run), Q=Stride(U+.5,Run);
            const double L=P.Hips+P.LiftL+63.-Sole(P.LegL,63.), R=P.Hips+P.LiftR+63.-Sole(P.LegR,63.);
            const double Nearest=std::min(L,R);
            Low=std::min(Low,Nearest); High=std::max(High,P.Hips); Hover=std::max(Hover,Nearest);
            EXPECT(std::abs(P.LegL-Q.LegR)<1.e-9 && std::abs(P.Left.Pitch-Q.Right.Pitch)<1.e-9 && std::abs(P.Body.Roll+Q.Body.Roll)<1.e-9,"lopsided at %.2f",U);
            // Opposite arm and leg, once the swing is under way.
            if (std::abs(P.LegL)>20.) EXPECT(P.LegL*(P.Left.Pitch-P.Right.Pitch)<0.,"ambling like a camel at %.2f, run %.1f",U,Run);
        }
        std::printf("stride %.1f: lowest boot %.2f, highest hips %.2f, longest float %.2f\n",Run,Low,High,Hover);
        EXPECT(Low>-1.e-9,"a boot sinks %.2f",Low);
        EXPECT(Run>.4 || Hover<1.8,"she floats %.2f while walking",Hover);
        Watch("stride",[Run](double T){return Stride(T*Lerp(1.42,2.74,Run),Run);},2.);
    }
    Watch("stand",[](double T){return Stand(T,std::sin(.4*T));},20.,60.);
    // Standing still: one hand by the strap, the other hanging clear of the
    // skirt, and never a mirror image, wherever her weight is.
    for (double Hip=-1.; Hip<=1.; Hip+=.05) for (double T=0.; T<4.; T+=.2)
    {
        const FPose P=Stand(T,Hip);
        const V3 R=Palm(P,1.,26.3,106.3,37.5,12.6,63.), L=Palm(P,-1.,26.3,106.3,37.5,12.6,63.);
        EXPECT(std::hypot(R.X+22.,R.Y-33.,R.Z-73.)<9.,"the strap hand is at %.0f %.0f %.0f",R.X,R.Y,R.Z);
        EXPECT(L.Y<-36.,"an arm in the skirt: %.1f",L.Y);
        EXPECT(std::abs(P.Left.Pitch-P.Right.Pitch)>15.,"a boxed doll");
    }
    for (int Act=0; Act<HeroActs; ++Act)
    {
        static const char* Names[]={"snowflake","boot tap","purse check","tongue flake","fix bun","one beat","peek pet"};
        static_assert(sizeof(Names)/sizeof(*Names)==HeroActs,"an act without a name");
        Watch(Names[Act],[Act](double T){return HeroAct(Act,T/HeroTimes[Act]);},HeroTimes[Act]);
        EXPECT(Gap(HeroAct(Act,0.),FPose{})<1.e-9 && Gap(HeroAct(Act,1.),FPose{})<.3,"%s does not end at rest: %.2f",Names[Act],Gap(HeroAct(Act,1.),FPose{}));
    }
    // Her mouth is her own again well before an act is over, at any frame rate.
    for (int Act=0; Act<HeroActs; ++Act) EXPECT(HeroMouth(Act,0.)==Resting && HeroMouth(Act,.95)==Resting && HeroMouth(Act,1.)==Resting,"act %d keeps pulling a face",Act);
    EXPECT(HeroMouth(TongueFlake,.4)==Gasping && HeroMouth(TongueFlake,.8)==Grinning && HeroMouth(PeekPet,.5)==Grinning,"nothing on her face");
    // One beat ends flat: by nine tenths she has never danced in her life.
    EXPECT(Gap(HeroAct(OneBeat,.9),FPose{})<.01,"she is still at it");
    // The clap is a clap, and both hands get to it.
    {
        const V3 L=Palm(HeroAct(OneBeat,.55),-1.,26.3,106.3,44.,7.8,63.), R=Palm(HeroAct(OneBeat,.55),1.,26.3,106.3,44.,7.8,63.);
        const double D=std::sqrt((L.X-R.X)*(L.X-R.X)+(L.Y-R.Y)*(L.Y-R.Y)+(L.Z-R.Z)*(L.Z-R.Z));
        std::printf("clap: hands %.1f cm apart at %.0f\n",D,L.Z);
        EXPECT(D<9. && L.X<-25.,"she claps past herself by %.1f",D);
    }
    Watch("groove",[](double T){return Groove(T*2.*Pi*1.7);},6.);
    Watch("leap",[](double T){return Leap(1.-T);},2.);
    Watch("glide",[](double T){return Glide(T,.5-.5*std::cos(T));},8.);
    for (int Who=0; Who<CastCount; ++Who)
    {
        static const char* Names[]={"Raveesonic","Abracodex","Beeteljim","Basquiatrix","Boaty","Stankman","Spookerton"};
        Watch(Names[Who],[Who](double T){return Perform(ECast(Who),T);},30.);
        Watch("   emote",[Who](double T){return Emote(ECast(Who),T/EmoteTimes[Who]);},EmoteTimes[Who]);
        EXPECT(Gap(Emote(ECast(Who),0.),FPose{})<.3 && Gap(Emote(ECast(Who),1.),FPose{})<.3,"%s does not come home: %.2f %.2f",Names[Who],
            Gap(Emote(ECast(Who),0.),FPose{}),Gap(Emote(ECast(Who),1.),FPose{}));
        for (int Other=0; Other<Who; ++Other)
        {
            double Apart=0.;
            for (int I=0; I<=50; ++I) Apart=std::max(Apart,Gap(Emote(ECast(Who),I/50.),Emote(ECast(Other),I/50.)));
            EXPECT(Apart>15.,"%s copies %s",Names[Who],Names[Other]);
        }
    }
    for (int Who=0; Who<3; ++Who)
    {
        Watch("warm-up",[Who](double T){return Warmup(EPlayer(Who),T/IdleTimes[Who]);},IdleTimes[Who]);
        EXPECT(Gap(Warmup(EPlayer(Who),1.),FPose{})<.3,"warm-up %d hangs",Who);
        Watch("diva",[Who](double T){return DivaAct(Who,T/DivaTimes[Who]);},DivaTimes[Who]);
        EXPECT(Gap(DivaAct(Who,0.),FPose{})<.3 && Gap(DivaAct(Who,1.),FPose{})<.3,"diva %d hangs %.2f",Who,Gap(DivaAct(Who,1.),FPose{}));
    }
    for (int Band=0; Band<6; ++Band)
        Watch("quirk",[Band](double T){FPose P; P.Head=Quirk(EBand(Band),T); return P;},60.,400.);
    for (int I=0; I<=1000; ++I)
    {
        const double A=2.*Pi*I/1000.;
        EXPECT(std::abs(Spring(A))<=Most+1.e-9 && std::abs(Spring(A)-Spring(-A))<1.e-9,"spring %.3f",Spring(A));
        if (std::abs(std::cos(A))<.02) EXPECT(Spring(A)<-.02,"no crouch before the leap");
    }

    // Hands that have somewhere to be.
    const auto Tell=[](const char* What,V3 At,V3 Goal,double Slack)
    {
        const double D=std::sqrt((At.X-Goal.X)*(At.X-Goal.X)+(At.Y-Goal.Y)*(At.Y-Goal.Y)+(At.Z-Goal.Z)*(At.Z-Goal.Z));
        std::printf("%-22s hand %.0f %.0f %.0f, %.1f cm away\n",What,At.X,At.Y,At.Z,D);
        EXPECT(D<Slack,"%s misses",What);
    };
    Tell("snowflake on the nose",Palm(HeroAct(Snowflake,.505),1.,26.3,106.3,44.,7.8,63.),{-32.,2.,131.},9.);
    Tell("bag clasp",Palm(HeroAct(PurseCheck,.45),1.,26.3,106.3,44.,7.8,63.),{-20.,28.,70.},10.);
    {
        // Her bun is out of reach, so it comes down to the hand.
        const FPose P=HeroAct(FixBun,.35);
        V3 Bun=Turn(P.Head+P.Body*Neck,{5.5,-31.8,70.5});
        const V3 At=Turn(P.Body,{0.,0.,54.7});
        Bun={Bun.X+At.X+P.X,Bun.Y+At.Y+P.Y,Bun.Z+At.Z+63.+P.Z+P.Hips};
        // From the middle of the bun to a palm under its front: 15 of hair and
        // 8 of fingers. In front, or her own head is in the way of the view.
        std::printf("bun at %.0f %.0f %.0f\n",Bun.X,Bun.Y,Bun.Z);
        Tell("her left bun",Palm(P,-1.,26.3,106.3,44.,7.8,63.),{Bun.X-14.,Bun.Y,Bun.Z-22.},13.);
    }
    Tell("coin behind the ear",Palm(Emote(Abracodex,.82),1.,20.4,117.3,46.,6.,71.6),{8.,20.,160.},14.);
    Tell("prescription, eaten",Palm(Emote(Stankman,.765),1.,32.3,106.7,42.,6.,58.5),{-32.,6.,122.},9.);
    Tell("collar",Palm(Emote(Beeteljim,.21),1.,48.1,104.3,44.,6.,59.8),{-20.,24.,118.},16.);

    if (Failed) return 1;
    std::puts("snaz_acting passed");
}
