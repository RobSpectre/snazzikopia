#pragma once

// How fans hop, birds scatter, a raccoon keeps shop and a snowman turns round
// when nobody is looking. No Unreal types, so tests/snaz_life.cpp can check
// it. Centimetres and degrees, x north and y east.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace SnazLife
{
    constexpr double Pi=3.14159265358979323846;
    inline double Clamp(double V,double Low,double High) { return std::min(High,std::max(Low,V)); }
    inline double Smooth(double T) { T=Clamp(T,0.,1.); return T*T*(3.-2.*T); }
    inline double Gap(double X,double Y,double U,double V) { return std::hypot(X-U,Y-V); }
    // The shortest way round from one heading to another.
    inline double Turn(double From,double To)
    {
        double D=std::fmod(To-From,360.);
        return D>180. ? D-360. : D<-180. ? D+360. : D;
    }
    struct Dice
    {
        uint32_t State=2463534242u;
        double Roll() { State^=State<<13; State^=State>>17; State^=State<<5; return (State&0xffffffu)/16777216.; }
        double Between(double Low,double High) { return Low+(High-Low)*Roll(); }
    };

    // ---- Fans ----------------------------------------------------------
    struct Hop { double Lift=0., Side=0., Roll=0., Nod=0., Turn=0., Tall=1.; };
    // Beats is counted from the band's own clock, so everybody is in time. A
    // fan has a share of a beat of their own. Live and Cheer run from 0 to 1.
    inline Hop Dance(double Time,double Beats,double Phase,double Live,double Cheer,bool bTall,bool bLooks)
    {
        Hop H;
        const double Idle=1.-std::max(Live,Cheer), Own=Phase*2.*Pi;
        H.Side=3.*Idle*std::sin(Time*1.3+Own);
        H.Roll=2.6*Idle*std::sin(Time*1.3+Own-.5);
        H.Turn=(bLooks ? 24. : 7.)*Idle*std::tanh(2.6*std::sin(Time*.53+Own*1.7));
        if (bTall)
        {
            // He is above all that. Once every four bars he agrees.
            H.Side=H.Roll=0.;
            H.Turn=0.;
            const double Bar=std::fmod(Beats+Phase,16.);
            H.Nod=8.*std::max(Live,Cheer)*(Bar<2. ? std::pow(std::sin(Bar*.5*Pi),2.) : 0.);
            return H;
        }
        const double Arc=std::fabs(std::sin((Beats+Phase)*Pi));
        const double High=5.*Live+(14.-5.*Live)*Cheer;
        H.Lift=High*Arc;
        H.Roll+=6.*std::max(Live,Cheer)*std::sin((Beats+Phase)*Pi);
        H.Tall=1.+std::max(Live,Cheer)*(.05*Arc-.09*std::pow(1.-Arc,5.));
        return H;
    }
    // The tide comes in three times in the second act. Everybody ducks.
    inline double Duck(double Show)
    {
        double Down=0.;
        for (double At : {7.3,9.9,12.6}) Down=std::max(Down,Smooth((Show-At)/.12)*(1.-Smooth((Show-At-.4)/.25)));
        return 1.-.2*Down;
    }

    // ---- Birds ---------------------------------------------------------
    struct Threat { double X, Y, Range; };
    struct Point { double X, Y; };
    enum EPose { Standing, Pecking, Flying };
    struct Nature
    {
        double Up, Down, Speed, Room;   // seconds up and down, cm per second, cm between birds
        double Least, Most;             // seconds in the air
        double Beat;                    // wing beats per second
        bool bBold;                     // comes back a little closer to the target
    };
    constexpr Nature Gull={.62,1.05,430.,40.,1.2,2.2,5.,true};
    constexpr Nature Pigeon={.5,1.15,560.,20.,5.5,8.,8.,false};

    struct Bird
    {
        double X=0., Y=0., Z=0., Yaw=0., Bank=0., Climb=0., Wing=1.;
        EPose Pose=Standing;
        // Where the feet are or will be, and how much of the bird is up there.
        double GroundX=0., GroundY=0., Rest=0., Air=0., Phase=0., Angle=0., Wide=1., High=1.;
        double Aloft=0., Wait=0., Hopping=0., HopX=0., HopY=0.;
        bool bUp=false, bRush=false;
        bool Down() const { return !bUp && Air<=0.; }
    };

    template<int Most> struct Flock
    {
        Nature Kind=Gull;
        Bird Birds[Most];
        Point Spots[Most];
        int Size=0;
        Point Home={0.,0.}, Target={0.,0.};
        bool bTarget=false;
        // The ring they wheel round while they wait for her to move on.
        double RingX=0., RingY=0., Radius=300., Height=260.;
        double Boldness=0.;
        // One of them prefers somebody's company to the bread, and stands a
        // step away looking up.
        int Admirer=-1;
        Point Idol={0.,0.};
        Dice Luck;

        void Add(double X,double Y,double Yaw)
        {
            if (Size>=Most) return;
            Spots[Size]={X,Y};
            Bird& B=Birds[Size++];
            B=Bird{};
            B.X=B.GroundX=X; B.Y=B.GroundY=Y; B.Yaw=B.Rest=Yaw;
            B.Phase=Luck.Roll();
            B.Wait=Luck.Between(.3,4.);
            B.Wide=Luck.Between(.78,1.22);
            B.High=Luck.Between(.82,1.2);
            B.Angle=Size*2.399;
        }
        // Everybody down, for when nobody is there to see it.
        void Settle()
        {
            for (int I=0; I<Size; ++I)
            {
                Bird& B=Birds[I];
                B.bUp=false; B.Air=0.; B.Z=0.; B.X=B.GroundX; B.Y=B.GroundY; B.Yaw=B.Rest; B.Bank=B.Climb=0.; B.Wing=1.; B.Hopping=0.;
                B.Pose=Standing;
            }
        }
        bool Aloft() const
        {
            for (int I=0; I<Size; ++I) if (!Birds[I].Down()) return true;
            return false;
        }
        // Clear of her, of the pets, of the other birds and of the furniture.
        template<class F> bool Open(int Who,double X,double Y,const Threat* Threats,int Count,double Margin,F&& Free) const
        {
            for (int I=0; I<Count; ++I) if (Gap(X,Y,Threats[I].X,Threats[I].Y)<Threats[I].Range+Margin) return false;
            for (int I=0; I<Size; ++I)
                if (I!=Who && Gap(X,Y,Birds[I].GroundX,Birds[I].GroundY)<Kind.Room) return false;
            return Free(X,Y);
        }
        template<class F> bool Choose(int Who,const Threat* Threats,int Count,F&& Free)
        {
            Bird& B=Birds[Who];
            double Best=1.e9, FoundX=0., FoundY=0.;
            const auto Try=[&](double X,double Y)
            {
                const double Score=Gap(X,Y,B.X,B.Y)+Luck.Between(0.,160.);
                if (Score<Best && Open(Who,X,Y,Threats,Count,45.,Free)) { Best=Score; FoundX=X; FoundY=Y; }
            };
            if (Who==Admirer)
                for (double A : {200.,165.,235.,130.,270.}) if (Best>1.e8) Try(Idol.X+78.*std::cos(A*Pi/180.),Idol.Y+78.*std::sin(A*Pi/180.));
            // A little closer to the bread than last time, then where they
            // stood before, then anywhere round about.
            for (double Bold : {Boldness,.5*Boldness,0.})
            {
                if (Best<1.e8) break;
                for (int I=0; I<Size; ++I)
                {
                    const double Far=Gap(Spots[I].X,Spots[I].Y,Target.X,Target.Y);
                    const double Keep=bTarget && Far>1. ? std::max(1.-Bold,std::min(1.,58./Far)) : 1.;
                    Try(Target.X+(Spots[I].X-Target.X)*Keep,Target.Y+(Spots[I].Y-Target.Y)*Keep);
                }
                if (!bTarget) break;
            }
            for (int I=0; I<30 && Best>1.e8; ++I)
                Try(Home.X+(70.+13.*I)*std::cos(I*2.399),Home.Y+(70.+13.*I)*std::sin(I*2.399));
            if (Best>1.e8) return false;
            B.GroundX=FoundX; B.GroundY=FoundY;
            return true;
        }
        void TakeOff(Bird& B,double Late)
        {
            if (B.bUp) return;
            B.bUp=true;
            B.Hopping=0.;
            B.Wait=Late;
            B.Aloft=Luck.Between(Kind.Least,Kind.Most);
            // Straight up to the near side of the ring, or carry on round it.
            B.bRush=B.Air<=0.;
            if (B.bRush) B.Angle=std::atan2(B.GroundY-RingY,B.GroundX-RingX)-.75+1.5*Luck.Roll();
        }
        // Returns true when somebody has just been startled. bCalm: nobody
        // reacts, and whoever is in the air comes down.
        template<class F> bool Tick(double Dt,const Threat* Threats,int Count,bool bCalm,F&& Free)
        {
            bool bStartled=false;
            for (int I=0; I<Size && !bCalm; ++I)
            {
                Bird& B=Birds[I];
                if (B.bUp && B.Air<=0.) continue;
                for (int J=0; J<Count; ++J)
                    if (Gap(B.GroundX,B.GroundY,Threats[J].X,Threats[J].Y)<Threats[J].Range)
                    {
                        if (B.bUp) break;
                        bStartled|=B.Air<=0.;
                        TakeOff(B,.04+.08*Luck.Roll());
                        break;
                    }
            }
            if (bStartled) Boldness=std::min(.62,Boldness+.05);
            for (int I=0; I<Size; ++I) Move(I,Dt,Threats,Count,Free);
            return bStartled;
        }
        template<class F> void Move(int Who,double Dt,const Threat* Threats,int Count,F&& Free)
        {
            Bird& B=Birds[Who];
            if (B.Down()) { Idle(Who,Dt,Threats,Count,Free); return; }
            if (B.bUp && B.Air<=0. && (B.Wait-=Dt)>0.) return;
            const double Wide=Radius*B.Wide;
            B.Angle+=Kind.Speed/Wide*Dt;
            if (B.bUp)
            {
                B.Air=std::min(1.,B.Air+Dt/(B.bRush ? Kind.Up : Kind.Down));
                // Down again as soon as there is somewhere to stand.
                if (B.Air>=1. && (B.Aloft-=Dt)<=0. && Choose(Who,Threats,Count,Free)) B.bUp=false;
            }
            else B.Air=std::max(0.,B.Air-Dt/Kind.Down);
            const double S=Smooth(B.Air);
            const double X=B.GroundX+(RingX+Wide*std::cos(B.Angle)-B.GroundX)*S;
            const double Y=B.GroundY+(RingY+Wide*std::sin(B.Angle)-B.GroundY)*S;
            const double Z=Height*B.High*S+14.*S*std::sin(B.Angle*3.+B.Phase*9.);
            const double DX=X-B.X, DY=Y-B.Y, Speed=std::hypot(DX,DY)/std::max(Dt,1.e-4);
            const double Rising=(Z-B.Z)/std::max(Dt,1.e-4);
            if (Speed>60.)
            {
                const double Want=std::atan2(DY,DX)*180./Pi, Off=Turn(B.Yaw,Want);
                const double Rate=(B.Air<.4 ? 900. : 620.)*Dt;
                B.Yaw+=Clamp(Off,-Rate,Rate);
                B.Bank+=(Clamp(Off*2.+16.*S,-34.,34.)-B.Bank)*std::min(1.,6.*Dt);
            }
            B.Climb+=(Clamp(std::atan2(Rising,std::max(Speed,120.))*40.,-24.,34.)-B.Climb)*std::min(1.,7.*Dt);
            B.X=X; B.Y=Y; B.Z=std::max(0.,Z);
            // Hard work going up, a glide on the way down with a flutter at the end.
            B.Phase+=Dt*Kind.Beat*(Rising>40. ? 1.35 : B.bUp ? 1. : B.Air<.45 ? 1.5 : .35);
            B.Wing=std::sin(B.Phase*2.*Pi);
            B.Pose=B.Air>0. ? Flying : Standing;
            if (B.Air>0.) return;
            B.X=B.GroundX; B.Y=B.GroundY; B.Z=0.; B.Bank=B.Climb=0.; B.Wing=1.;
            B.Rest=B.Yaw=Who==Admirer ? std::atan2(Idol.Y-B.Y,Idol.X-B.X)*180./Pi : Facing(B);
            B.Wait=Luck.Between(.4,1.6);
        }
        double Facing(const Bird& B)
        {
            if (!bTarget) return Luck.Between(-180.,180.);
            return std::atan2(Target.Y-B.GroundY,Target.X-B.GroundX)*180./Pi+Luck.Between(-28.,28.);
        }
        // Two centimetres at a time, looking somewhere else.
        template<class F> void Idle(int Who,double Dt,const Threat* Threats,int Count,F&& Free)
        {
            Bird& B=Birds[Who];
            if (B.Hopping>0.)
            {
                B.Hopping=std::max(0.,B.Hopping-Dt);
                const double Go=std::min(Dt,.6)/.6;
                const double X=B.GroundX+B.HopX*Go, Y=B.GroundY+B.HopY*Go;
                if (Open(Who,X,Y,Threats,Count,0.,Free)) { B.X=B.GroundX=X; B.Y=B.GroundY=Y; }
                else B.Hopping=0.;
                B.Z=B.Hopping>0. ? 1.6*std::fabs(std::sin(B.Hopping*Pi/.2)) : 0.;
                return;
            }
            if ((B.Wait-=Dt)>0.) return;
            if (Who==Admirer && Gap(B.X,B.Y,Idol.X,Idol.Y)<130.) { B.Pose=Standing; B.Wait=2.; return; }
            const double Roll=Luck.Roll();
            const double Far=bTarget ? Gap(B.GroundX,B.GroundY,Target.X,Target.Y) : 0.;
            if (B.Pose==Pecking) { B.Pose=Standing; B.Wait=Luck.Between(.5,3.2); }
            else if (Roll<.34) { B.Pose=Pecking; B.Wait=Luck.Between(.35,1.1); }
            else if (bTarget && Far>58.)
            {
                const double Go=std::min(8.,Far-56.);
                B.HopX=(Target.X-B.GroundX)/Far*Go; B.HopY=(Target.Y-B.GroundY)/Far*Go;
                B.Hopping=.6;
                B.Yaw=B.Rest=std::atan2(B.HopY,B.HopX)*180./Pi;
                B.Wait=Luck.Between(.8,3.6);
            }
            else
            {
                B.Yaw=B.Rest=B.Rest+Luck.Between(-52.,52.);
                B.Wait=Luck.Between(1.,4.);
            }
        }
    };

    // ---- The raccoon ---------------------------------------------------
    // Up while she is near enough to be interesting, down when she could reach
    // him. Offers counts how often he has come up, to pick what he holds.
    struct Tenant
    {
        double Rise=0., Speed=0.;
        int Offers=0;
        bool bUp=false;
        // Returns true at the moment he decides to come up.
        bool Tick(double Dt,double Range,bool bCalm)
        {
            const bool Was=bUp;
            if (bCalm) {}
            else if (bUp) bUp=Range>125. && Range<430.;
            else bUp=Range>165. && Range<350. && Rise<.02;
            if (bUp && !Was) ++Offers;
            // Out with a bounce, in without one.
            const double Goal=bUp ? 1. : 0., Pull=bUp ? 150. : 320., Drag=bUp ? 13. : 34.;
            for (double Left=std::min(Dt,.1); Left>0.;)
            {
                const double Step=std::min(Left,1./120.);
                Speed+=(Pull*(Goal-Rise)-Drag*Speed)*Step;
                Rise+=Speed*Step;
                Left-=Step;
            }
            if (Rise<=0.) { Rise=0.; Speed=std::max(0.,Speed); }
            if (!bUp && Rise<.004) Rise=Speed=0.;
            return bUp && !Was;
        }
    };

    // ---- Snowmen -------------------------------------------------------
    struct Watcher
    {
        double Yaw=0., Known=0.;
        bool bSeen=false, bKnown=false, bMet=false;
        // Turns only while nobody can see. Returns true when she comes back
        // to one who is facing another way than she remembers.
        bool Tick(double Dt,bool bInView,double Range,double Toward)
        {
            if (!bInView)
            {
                if (Range<2600.) Yaw+=Clamp(Turn(Yaw,Toward),-40.*Dt,40.*Dt);
                bSeen=false;
                return false;
            }
            const bool bBack=!bSeen && bKnown && std::fabs(Turn(Known,Yaw))>50.;
            // Close enough that it is clear which one she means.
            const bool bNear=Range<430.;
            if (!bBack || bNear) bSeen=true;
            if (bNear) bMet=true;
            if (bNear || (!bBack && Range<900.) || !bKnown) { Known=Yaw; bKnown=true; }
            return bBack && bNear;
        }
    };

    // ---- Trees ---------------------------------------------------------
    // Three swings and still again.
    inline double Shake(double Age) { return Age<0. || Age>1.8 ? 0. : 7.*std::exp(-1.9*Age)*std::sin(Age*2.*Pi*1.7)*Smooth((1.8-Age)/.4); }
}
