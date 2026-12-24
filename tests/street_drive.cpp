// c++ -std=c++17 -O2 -Wall -Wextra -pedantic tests/street_drive.cpp -o /tmp/snaz-street-drive
#include "../Source/Snazzikopia/SnazDriveModel.h"
#include <cassert>
#include <cstdio>

namespace
{
    using namespace SnazDriveModel;
    const Input Straight{{1.,0.},{0.,1.}};
    const Input Burn{{1.,0.},{0.,1.},false,true};
    const Input Right{{.707,.707},{.707,.707},false,true};
    const Input Left{{.707,-.707},{-.707,.707},false,true};

    struct Car
    {
        Vec Position,Velocity;
        State Body;
        double Heading=0.,Wheelbase=104.,Rotation=0.;

        void Run(const Input& Controls,double Seconds,int Hz=100)
        {
            const double Dt=1./Hz;
            for(int I=0;I<std::lround(Seconds*Hz);++I)
            {
                const double Old=Heading;
                Heading=Body.Step(Dt,Controls,Heading,Velocity,Wheelbase);
                Rotation+=Wrap(Heading-Old);
                Position.X+=Velocity.X*Dt;
                Position.Y+=Velocity.Y*Dt;
                assert(std::isfinite(Heading) && std::abs(Heading)<=180.);
                assert(std::abs(Body.Rate)<580.);
                assert(Velocity.Length()<=1450.001 && Body.Slip>=0. && Body.Slip<=1.);
            }
        }
    };

    void Road()
    {
        Car Kart,Bus;
        Bus.Wheelbase=332.;
        Kart.Run(Straight,.25);
        Bus.Run(Straight,.25);
        assert(Kart.Velocity.X>450. && Kart.Velocity.X<760.);
        assert(Bus.Velocity.X<Kart.Velocity.X);
        Kart.Run(Straight,.6);
        assert(std::abs(Kart.Velocity.X-960.)<.01 && Kart.Body.Slip==0.);
        Kart.Run({{1.,0.},{0.,1.},true},.5);
        assert(std::abs(Kart.Velocity.X-1450.)<.01);
        Car Coast=Kart;
        Kart.Run({{},{},false,true},.55);
        Coast.Run({},.55);
        assert(Kart.Velocity.Length()==0. && Coast.Velocity.X>200.);
        assert(Kart.Position.X<Coast.Position.X && Kart.Body.Action==Trick::None);
        Coast.Run({},.3);
        assert(Coast.Velocity.Length()==0.);

        // A 90 degree change of input cannot instantly redirect momentum.
        Kart.Run(Straight,.8);
        const Input East{{0.,1.},{1.,0.}};
        Kart.Run(East,.08);
        assert(Kart.Heading>1. && Kart.Heading<35.);
        assert(Kart.Velocity.X>600. && Kart.Velocity.Y>0.);
        Kart.Run(East,.84);
        assert(std::abs(Kart.Heading-90.)<1. && Kart.Velocity.Y>950.);
        Kart.Run({{0.,-1.},{-1.,0.}},1.2);
        assert(Kart.Velocity.Y<-950. && std::abs(Kart.Heading+90.)<1.);
        Kart.Run({{0.,-.35},{-.35,0.}},.6);
        assert(std::abs(Kart.Velocity.Y+336.)<.01);
    }

    void Grip()
    {
        Car Kart,Control;
        Kart.Run(Burn,1.);
        assert(Kart.Body.Action==Trick::Burnout && Kart.Body.Spin>800.);
        assert(Kart.Body.Slip>.9 && Kart.Position.Length()<.01);
        Kart.Run(Straight,.15);
        Control.Run(Straight,.15);
        assert(Kart.Velocity.X>Control.Velocity.X*1.4);
        Kart.Run(Straight,.65);
        assert(Kart.Body.Spin==0. && Kart.Body.Slip<.01);

        Kart.Run(Right,.42);
        assert(Kart.Body.Action==Trick::Drift && Kart.Body.Rate>180.);
        assert(Kart.Body.SlipAngle>28. && Kart.Body.SlipAngle<70.);
        assert(Kart.Body.Slip>.8 && Kart.Velocity.Length()>580.);
        const double OldRate=Kart.Body.Rate;
        Kart.Run(Left,.01);
        assert(Kart.Body.Rate>0. && Kart.Body.Rate<OldRate);
        Kart.Run(Left,.4);
        assert(Kart.Body.Rate<-100. && Kart.Body.SlipAngle<-12.);
        Kart.Run(Straight,1.);
        assert(Kart.Body.Slip<.01 && Kart.Body.Action==Trick::None);
        assert(std::abs(Kart.Velocity.Y)<8. && Kart.Velocity.X>950.);
    }

    void Circles()
    {
        for (double Wheelbase : {76.,104.,114.,140.,172.,188.,194.,302.,332.})
        {
            Car Clockwise,Anti;
            Clockwise.Wheelbase=Anti.Wheelbase=Wheelbase;
            Clockwise.Run(Right,2.);
            Anti.Run(Left,2.);
            assert(Clockwise.Body.Action==Trick::Donut && Anti.Body.Action==Trick::Donut);
            const double Rate=Clockwise.Body.Rate;
            const double Radius=Clockwise.Velocity.Length()/(Rate*Radians);
            assert(Radius>55. && Radius<160.);
            const double X=Clockwise.Position.X, Y=Clockwise.Position.Y;
            Clockwise.Run(Right,360./Rate);
            assert(std::hypot(Clockwise.Position.X-X,Clockwise.Position.Y-Y)<8.);
            assert(std::abs(X-Anti.Position.X)<.01 && std::abs(Y+Anti.Position.Y)<.01);
            assert(std::abs(Rate+Anti.Body.Rate)<.01 && Anti.Rotation<-300.);
        }
    }

    void Route()
    {
        // Smoke-check route from Sunday Service towards the bridge. This is
        // the controller's camera-relative stick vector at the default yaw.
        const double S=std::sqrt(.5);
        const Input Bridge{{(.645-.764)*S,(.645+.764)*S},{.645,-.764}};
        for(int Yaw=-180;Yaw<180;Yaw+=15)
        {
            Car CarAtGarage;
            CarAtGarage.Heading=Yaw;
            for(int I=0;I<250;I++)
            {
                CarAtGarage.Run(Bridge,.01);
                const double X=CarAtGarage.Position.X;
                assert(X<33. && X>-400.);
            }
            assert(CarAtGarage.Position.Y>1800.);
        }

        // Click-to-drive is exact, including the final fractional stride of
        // an angled waypoint. Cancelling or hitting a wall can't add motion.
        State Auto;
        Vec V{760.,400.};
        Auto.Step(.01,{{.3,.4},{},false,false,true},75.,V);
        assert(std::abs(V.X-288.)<.001 && std::abs(V.Y-384.)<.001);
        Auto.Resolve(V,{0.,3.84},.01);
        assert(V.X==0. && std::abs(V.Y-384.)<.001);
        Auto.Resolve(V,{},.01);
        assert(V.Length()==0.);
        Auto.Step(.01,{{.12,0.},{},true,false,true},90.,V);
        assert(std::abs(V.X-174.)<.001 && V.Y==0.);
    }

    void Clearance()
    {
        Hull Limo;
        Limo.Configure(420.,166.,129.);
        auto Hits=[&](double Yaw,Vec Pole,double Base)
        {
            return Limo.Clearance(Yaw,[&](Vec P,double Radius,double Height)
            {
                return Base<Height && std::hypot(P.X-Pole.X,P.Y-Pole.Y)<Radius;
            });
        };
        assert(Hits(0.,{176.,0.},0.) && Hits(0.,{-176.,0.},0.));
        assert(!Hits(0.,{181.,0.},0.));
        assert(!Hits(90.,{176.,0.},0.) && Hits(90.,{0.,176.},0.));
        assert(Hits(45.,{120.,120.},0.) && Hits(-45.,{-120.,120.},0.));
        assert(!Hits(0.,{0.,0.},130.) && Hits(0.,{0.,0.},128.));
        for(int X=-100; X<=100; ++X)
        {
            // No holes along the cabin. Leave the lane beside it passable.
            assert(Hits(0.,{double(X),64.},0.));
            assert(!Hits(0.,{double(X),76.},0.));
        }
        // Changing from a limo to a hatch must release the old body length.
        Limo.Configure(236.,146.,114.);
        assert(!Hits(0.,{120.,0.},0.) && Hits(0.,{99.,0.},0.));
        int Calls=0;
        assert(Limo.Clearance(0.,[&](Vec,double,double){++Calls;return true;}));
        assert(Calls==1);
    }

    void Timesteps()
    {
        Car A,B;
        for (int I=0;I<3;++I)
        {
            const Input Controls=I==0?Straight:(I==1?Right:Left);
            A.Run(Controls,.8,100);
            B.Run(Controls,.8,200);
        }
        assert(std::abs(A.Rotation-B.Rotation)<3.);
        assert(std::hypot(A.Position.X-B.Position.X,A.Position.Y-B.Position.Y)<24.);
        assert(std::abs(A.Body.SlipAngle-B.Body.SlipAngle)<3.);
    }
}

int main()
{
    Road();
    Grip();
    Circles();
    Route();
    Clearance();
    Timesteps();
    std::puts("street drive: road, grip, burnouts, donuts, countersteer, route, clearance and substep checks passed");
}
