#include "../Source/Snazzikopia/SnazLifeRules.h"

#include <cassert>
#include <cstdio>

using namespace SnazLife;

int main()
{
    // Fans keep their feet on the ground and their heads on straight.
    for (int Kind=0; Kind<3; ++Kind) for (double Rate : {30.,60.,120.})
    {
        double Live=0., Cheer=0.;
        Hop Last=Dance(0.,0.,.3,0.,0.,Kind==1,Kind==2);
        for (int I=1; I<int(30*Rate); ++I)
        {
            const double T=I/Rate, Ease=1.-std::exp(-5./Rate);
            Live+=((T>4. && T<20. ? 1. : 0.)-Live)*Ease;
            Cheer+=((T>18. && T<21. ? 1. : 0.)-Cheer)*Ease;
            const Hop H=Dance(T,T*84./60.,.3,Live,Cheer,Kind==1,Kind==2);
            assert(H.Lift>=0. && H.Lift<=14.01 && std::fabs(H.Lift-Last.Lift)*Rate<95.);
            assert(std::fabs(H.Roll-Last.Roll)*Rate<70. && std::fabs(H.Roll)<9. && std::fabs(H.Turn-Last.Turn)*Rate<130.);
            assert(H.Tall>.88 && H.Tall<1.07 && std::fabs(H.Tall-Last.Tall)*Rate<3. && std::fabs(H.Nod-Last.Nod)*Rate<25.);
            if (Kind==1) assert(H.Lift==0. && H.Roll==0.);
            Last=H;
        }
    }
    assert(Duck(-1.)==1. && Duck(7.55)<.81 && Duck(8.6)==1. && Duck(20.)==1.);

    // Twelve gulls and a sandwich, for ten minutes, with somebody who keeps
    // running at them, two dogs' worth of pets and a wall on one side.
    const auto Free=[](double,double Y){return Y>-520.;};
    for (int Kind=0; Kind<2; ++Kind) for (double Rate : {30.,60.,120.})
    {
        Flock<12> Birds;
        Birds.Kind=Kind ? Pigeon : Gull;
        Birds.bTarget=!Kind;
        Birds.Target={-10.,-560.};
        Birds.Home={0.,-300.};
        Birds.Radius=Kind ? 420. : 240.;
        const int Count=Kind ? 5 : 12;
        for (int I=0; I<Count; ++I) Birds.Add(140.*std::cos(I*2.4)*(1.+I*.12),-300.+110.*std::sin(I*2.4)*(1.+I*.12),I*40.);
        double Away=0., Closest=1.e9, First=0.;
        for (int I=0; I<Count; ++I) First+=Gap(Birds.Birds[I].X,Birds.Birds[I].Y,-10.,-560.);
        int Startled=0;
        for (int Frame=0; Frame<int(600*Rate); ++Frame)
        {
            const double T=Frame/Rate, Lap=std::fmod(T,40.);
            // Half the time she is among them, then a long way off.
            const bool bNear=Lap<16.;
            const Threat Threats[2]={{bNear ? 260.*std::sin(T*1.1) : 3000.,bNear ? -300.+240.*std::cos(T*.7) : 0.,180.},
                {bNear ? 200.*std::sin(T*.9+2.) : 3000.,bNear ? -300. : 200.,120.}};
            Bird Was[12];
            for (int I=0; I<Count; ++I) Was[I]=Birds.Birds[I];
            Startled+=Birds.Tick(1./Rate,Threats,2,false,Free);
            Away=bNear ? 0. : Away+1./Rate;
            for (int I=0; I<Count; ++I)
            {
                const Bird& B=Birds.Birds[I];
                assert(std::isfinite(B.X+B.Y+B.Z+B.Yaw+B.Bank) && B.Z>=0. && B.Z<500. && std::fabs(B.Wing)<=1.);
                // Nobody teleports.
                assert(std::hypot(Gap(B.X,B.Y,Was[I].X,Was[I].Y),B.Z-Was[I].Z)<2800./Rate+1.);
                if (B.Down())
                {
                    // Never on another bird, never on the bread, never at her feet.
                    for (int J=0; J<I; ++J)
                        assert(Gap(B.GroundX,B.GroundY,Birds.Birds[J].GroundX,Birds.Birds[J].GroundY)>=Birds.Kind.Room-1.e-6);
                    if (!Kind) { const double D=Gap(B.X,B.Y,-10.,-560.); assert(D>45.); Closest=std::min(Closest,D); }
                    if (!Was[I].Down())
                        for (const Threat& T2 : Threats) assert(Gap(B.X,B.Y,T2.X,T2.Y)>=T2.Range-1.);
                }
                // Once she has gone they are all back within six seconds, and
                // pigeons, who hold a grudge, within twelve.
                if (Away>(Kind ? 12. : 6.)) assert(B.Down());
            }
        }
        assert(Startled>20 || Kind);
        assert(Startled>5);
        double Final=0.;
        for (int I=0; I<Count; ++I) Final+=Gap(Birds.Birds[I].X,Birds.Birds[I].Y,-10.,-560.);
        if (!Kind) assert(Final<First && Closest<150.);
        // A calm city startles nobody.
        const Threat Here={Birds.Birds[0].X,Birds.Birds[0].Y,300.};
        assert(!Birds.Tick(1./Rate,&Here,1,true,Free) && Birds.Birds[0].Down());
    }

    // He is up while she is near, down before she can take the bagel, and
    // comes up again with something else.
    for (double Rate : {30.,60.,120.})
    {
        Tenant Him;
        const auto Stay=[&](double Range,double Seconds)
        {
            int Risen=0;
            for (int I=0; I<int(Seconds*Rate); ++I)
            {
                const double Was=Him.Rise;
                Risen+=Him.Tick(1./Rate,Range,false);
                assert(Him.Rise>=0. && Him.Rise<1.35 && std::fabs(Him.Rise-Was)*Rate<9.);
            }
            return Risen;
        };
        assert(Stay(900.,2.)==0 && Him.Rise==0.);
        assert(Stay(300.,2.)==1 && std::fabs(Him.Rise-1.)<.03 && Him.Offers==1);
        assert(Stay(110.,1.)==0 && Him.Rise==0.);
        assert(Stay(300.,2.)==1 && Him.Offers==2);
        assert(Stay(400.,2.)==0 && Him.bUp);
        assert(Stay(600.,1.)==0 && Him.Rise==0.);
        assert(!Him.Tick(1./Rate,300.,true) && !Him.bUp);
    }

    // The snowman.
    Watcher Man;
    for (int I=0; I<600; ++I) assert(!Man.Tick(1./60.,true,600.,120.) && Man.Yaw==0.);
    for (int I=0; I<60; ++I) assert(!Man.Tick(1./60.,false,1500.,120.));
    assert(std::fabs(Man.Yaw-40.)<.01);
    for (int I=0; I<600; ++I) Man.Tick(1./60.,false,1500.,120.);
    assert(std::fabs(Man.Yaw-120.)<.01);
    assert(!Man.Tick(1./60.,true,1000.,0.) && Man.Tick(1./60.,true,420.,0.) && !Man.Tick(1./60.,true,420.,0.));
    assert(Man.Yaw==120. || std::fabs(Man.Yaw-120.)<.01);
    // Far away he has nothing to prove.
    const double Then=Man.Yaw;
    for (int I=0; I<60; ++I) Man.Tick(1./60.,false,9000.,0.);
    assert(Man.Yaw==Then);
    assert(Turn(170.,-170.)==20. && Turn(-170.,170.)==-20. && Turn(0.,720.)==0.);

    assert(Shake(-1.)==0. && Shake(2.)==0.);
    for (double T=0.; T<1.8; T+=1./60.) assert(std::fabs(Shake(T))<=7. && std::fabs(Shake(T+1./60.)-Shake(T))<2.1);
    std::puts("life ok");
}
