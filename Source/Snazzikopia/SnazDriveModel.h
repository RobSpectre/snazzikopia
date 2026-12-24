#pragma once

#include <algorithm>
#include <cmath>

// Planar vehicle simulation in centimetres, seconds and degrees. Yaw increases
// from +X to +Y, and the right-hand tire is on the car's local +Y side.
namespace SnazDriveModel
{
    constexpr double Radians = 0.017453292519943295;

    struct Vec
    {
        double X = 0., Y = 0.;
        double Length() const { return std::hypot(X,Y); }
        double Angle() const { return std::atan2(Y,X)/Radians; }
        Vec operator*(double Scale) const { return {X*Scale,Y*Scale}; }
    };

    inline Vec Forward(double Yaw)
    {
        return {std::cos(Yaw*Radians),std::sin(Yaw*Radians)};
    }

    inline double Wrap(double Degrees) { return std::remainder(Degrees,360.); }
    inline double Unit(double V) { return std::clamp(V,0.,1.); }
    inline double Approach(double V,double Target,double MaxChange)
    {
        return V+std::clamp(Target-V,-MaxChange,MaxChange);
    }

    enum class Trick { None, Burnout, Donut, Drift };

    // A row of overlapping circles approximates an enclosed car, with a
    // little give at the bumpers and mirrors for turning beside parked cars.
    // Unlike a single bounding circle, the limo still fits on a narrow road.
    struct Hull
    {
        double Radius=68., Offset=52., Height=126.;
        int Pairs=1;

        void Configure(double Length,double Width,double Roof)
        {
            Radius=std::clamp(Width*.45,64.,75.);
            Offset=std::max(0.,Length*.425-Radius);
            Height=Roof;
            Pairs=static_cast<int>(std::ceil(Offset/Radius));
        }

        template<class Test>
        bool Clearance(double Yaw,Test Check) const
        {
            if (Check(Vec{},Radius,Height)) return true;
            const Vec Nose=Forward(Yaw);
            for (int I=1; I<=Pairs; ++I)
            {
                const Vec Delta=Nose*(Offset*I/Pairs);
                if (Check(Delta,Radius,Height) || Check(Delta*(-1.),Radius,Height))
                    return true;
            }
            return false;
        }
    };

    struct Input
    {
        Vec Direction;       // Camera-relative controls converted to a world vector.
        Vec Stick;           // Raw left/right and forward/back for handbrake tricks.
        bool Boost = false;
        bool Handbrake = false;
        bool Following = false;
    };

    struct State
    {
        double Rate = 0.;            // Yaw velocity, retained between steering inputs.
        double SlipAngle = 0.;       // Body yaw minus direction of travel.
        double Slip = 0.;            // Skid intensity, including a stationary burnout.
        double Spin = 0.;            // Extra rear wheel tread speed.
        double Charge = 0.;          // Stored wheelspin for a short launch on release.
        double Arc = 0.;             // Signed rotation during a tight power slide.
        Trick Action = Trick::None;

        // Long-wheelbase vehicles have a slower turn-in and a wider donut.
        // The existing navigation code computes its last stride using these
        // two cruising speeds, so path input must preserve its exact length.
        double Step(double Dt, const Input& In, double Yaw, Vec& Velocity, double Wheelbase=110.)
        {
            if (Dt<=0.) return Yaw;
            const double Agility=std::clamp(std::sqrt(110./std::max(70.,Wheelbase)),.68,1.1);
            const double Limit=In.Boost?1450.:960.;
            const double Request=Unit(In.Direction.Length());
            const bool Driving=Request>.001;
            const bool Locked=In.Handbrake && !In.Following;
            const double Turn=std::copysign(Unit((std::abs(In.Stick.X)-.09)/.60),In.Stick.X);
            const double Power=Unit((std::abs(In.Stick.Y)-.09)/.60);
            double Speed=Velocity.Length();
            double Travel=Speed>1.?Velocity.Angle():Yaw;
            const double Error=Driving?Wrap(In.Direction.Angle()-Yaw):0.;
            const double Pace=Unit(Speed/1450.);

            // The brake frees the rear axle. With the wheels held straight
            // the front tires pin the car; turning lets the tail swing out.
            double TargetRate=0.;
            if (Locked)
            {
                const double Grip=Unit((Speed+Power*210.)/210.);
                TargetRate=Turn*(298.-115.*Pace)*Agility*Grip;
            }
            else if (Driving)
            {
                const double Cap=(520.-300.*Pace)*Agility;
                TargetRate=std::clamp(Error*7.2,-Cap,Cap);
            }
            const double Response=(Locked?9.:22.)*Agility;
            Rate+=(TargetRate-Rate)*(1.-std::exp(-Response*Dt));
            Yaw=Wrap(Yaw+Rate*Dt);
            if (std::abs(Rate)<.01) Rate=0.;

            Action=Trick::None;
            if (In.Following)
            {
                Velocity=In.Direction*Limit;
                Slip=Spin=Charge=Arc=SlipAngle=0.;
                return Yaw;
            }
            if (Locked)
            {
                const double Gas=Power*(In.Boost?1.15:1.);
                const double PivotSpeed=(In.Boost?510.:390.)*Power*std::abs(Turn);
                // Hard braking scrubs speed quickly; steering and throttle
                // keep a slide alive until it settles onto a small circle.
                const double Drag=2700.-1950.*std::abs(Turn)*(.62+.38*Power);
                Speed=Approach(Speed,PivotSpeed,(Speed>PivotSpeed?Drag:1260.)*Dt);
                const double Wheelspin=Gas*(In.Boost?1290.:925.);
                Spin=Approach(Spin,Wheelspin,Dt*4700.);
                if (Speed<90. && Power>.1)
                {
                    Charge=Unit(Charge+Dt*Power*1.7);
                    if (std::abs(Turn)<.12) Action=Trick::Burnout;
                }
                else Charge=std::max(0.,Charge-Dt*.8);
                if (Speed>20. && std::abs(Rate)>45.)
                {
                    Arc=Speed<600. && Power>.15 ? Arc+Rate*Dt : 0.;
                    Action=std::abs(Arc)>=135.?Trick::Donut:Trick::Drift;
                }
                else Arc=0.;

                // Let the velocity lag the body. The countersteer comes
                // from changing the signed yaw torque, not snapping heading.
                const double Grip=(4.6-1.6*Pace)*Agility;
                Travel+=Wrap(Yaw-Travel)*(1.-std::exp(-Grip*Dt));
            }
            else
            {
                Arc=0.;
                Spin=Approach(Spin,0.,Dt*4200.);
                // Coasting still travels a short distance. Braking into a
                // reversal sheds speed before the car changes direction.
                // Turn the wheels before pulling away from a curb. In
                // particular a parked car facing the opposite direction
                // should not lurch through the curb while the yaw catches up.
                const double Alignment=Speed<1. && std::abs(Error)>48.
                    ? 0. : Unit((138.-std::abs(Error))/90.);
                const double Target=Driving?Limit*Request*Alignment:0.;
                const double Thrust=(In.Boost?2870.:2210.)*Agility+Charge*3400.;
                const double Drag=Driving?4250.:2100.;
                Speed=Approach(Speed,Target,(Speed<Target?Thrust:Drag)*Dt);
                Charge=std::max(0.,Charge-Dt*3.4);
                if (Driving)
                {
                    // At parking speeds the front tires can steer through a
                    // tight angle. At speed the chassis leads and lateral
                    // grip bounds how fast the velocity can change direction.
                    const double Lock=1.-Unit((Speed-210.)/340.);
                    const double Aim=Yaw+std::clamp(Wrap(In.Direction.Angle()-Yaw),-52.,52.)*Lock;
                    if (Speed<35.) Travel=Aim;
                    else
                    {
                        const double Grip=4800.*Agility/(Speed*Radians);
                        const double Angle=Wrap(Aim-Travel)*(1.-std::exp(-(25.-8.*Pace)*Dt));
                        Travel+=std::clamp(Angle,-Grip*Dt,Grip*Dt);
                    }
                }
                else Travel+=Wrap(Yaw-Travel)*(1.-std::exp(-6.*Dt));
            }
            Velocity=Forward(Travel)*Speed;
            SlipAngle=Speed>12.?Wrap(Yaw-Travel):0.;
            const double Lateral=Speed*std::abs(std::sin(SlipAngle*Radians));
            const double Skid=std::max(Unit((Lateral-155.)/425.),Unit(Spin/850.));
            Slip+=(Skid-Slip)*(1.-std::exp(-(Skid>Slip?22.:9.)*Dt));
            if (!Locked && Slip>.46 && Lateral>275.) Action=Trick::Drift;
            if (Speed<1. && !Locked)
            {
                Velocity={};
                Slip=0.;
            }
            return Yaw;
        }

        // The pawn resolves X and Y separately against existing city hulls.
        // Discard momentum along a blocked axis, preserving the free axis.
        void Resolve(Vec& Velocity, Vec Travel, double Dt)
        {
            if (Dt<=0.) return;
            if (std::abs(Velocity.X*Dt-Travel.X)>.01) Velocity.X=0.;
            if (std::abs(Velocity.Y*Dt-Travel.Y)>.01) Velocity.Y=0.;
        }
    };
}
