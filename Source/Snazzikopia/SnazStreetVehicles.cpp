#include "SnazStreetVehicles.h"
#include "SnazShopKarts.h"

namespace SnazStreetVehicles
{
    namespace Detail
    {
        struct FDimensions
        {
            const TCHAR* Label;
            double Length, Width, Height;
            double HalfWheelbase, Tire;
        };

        // Dimensions include the mirrors and bumpers. The last three roofs
        // are open, so allow for the seated driver when checking headroom.
        static constexpr FDimensions Fleet[] = {
            {TEXT("Sedan"),         282,152,126,  86,24},
            {TEXT("SUV"),           306,166,145,  97,29},
            {TEXT("Hatchback"),     236,146,114,  70,22},
            {TEXT("Stretch limo"),  420,166,129, 151,25},
            {TEXT("Patrol car"),    298,160,144,  94,27},
            {TEXT("M14 city bus"),  540,208,230, 166,33},
            {nullptr,               190,136, 77,   0, 0},
            {nullptr,               190,136, 72,   0, 0},
            {nullptr,               190,136,113,   0, 0}
        };
        static_assert(UE_ARRAY_COUNT(Fleet) == Count);

        constexpr uint32 Ink=0x11192c, Tire=0x15151e, Chrome=0xc8dfef, Brass=0xffc06b;
        constexpr uint32 Glass=0x18304b, Sky=0x416689, Ice=0xc8fbff, Red=0xff2549;
        constexpr uint32 Gold=0xffad25, Ivory=0xfff5dc, Blue=0x1457b0, Teal=0x12cbba;
        constexpr uint8 Tube=2, Rounded=3;

        // The imported kart axles sit at different offsets from their fenders.
        static double HubWidth(int32 Kind)
        {
            if (Kind==Combine) return 44.;
            return IsKart(Kind) ? 38. : 40.;
        }

        // Most parts are twelve-triangle panels. Keep the curved primitives
        // for the profile of the roof, lamp housings and radial features.
        struct FCoachwork
        {
            TArray<FSnazPart> Parts;

            FSnazPart& Add(uint32 RGB, double X, double Y, double Z, double L, double W, double H,
                           uint8 Shape=0, bool Glow=false)
            {
                FSnazPart& Part=Parts.Emplace_GetRef(FVector(X,Y,Z),FVector(L,W,H),
                    FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)),Glow);
                Part.Shape=Shape;
                return Part;
            }

            void Beam(uint32 Color, FVector A, FVector B, double Width, bool Glow=false)
            {
                const FVector Mid=(A+B)*.5;
                Add(Color,Mid.X,Mid.Y,Mid.Z,(A-B).Size()+.45*Width,Width,Width,0,Glow)
                    .Rotation=(B-A).Rotation().Quaternion();
            }

            // A full-width tilted panel, measured along the outside face.
            // Both endpoints are on the centerline, in increasing X order.
            void Windshield(double X0, double Z0, double X1, double Z1,
                            double Side, uint32 Post)
            {
                const FVector A(X0,0,Z0), B(X1,0,Z1);
                const FQuat Slope=(B-A).Rotation().Quaternion();
                const FVector Normal=Slope.GetAxisZ();
                const double Thickness=(X1-X0)*Normal.Z+3.;
                const FVector Mid=(A+B)*.5-Normal*(Thickness*.5);
                Add(Sky,Mid.X,0,Mid.Z,(B-A).Size(),Side*2,Thickness).Rotation=Slope;
                for (int32 S : {-1,1})
                {
                    const FVector Offset(0,S*Side,0);
                    Beam(Post,A+Offset,B+Offset,6);
                }
                const FVector Glint=A+(B-A)*.78+Normal*1.5;
                Add(0x7aa6c0,Glint.X,0,Glint.Z,3,2*Side-11,3).Rotation=Slope;
            }

            void RollingStock(int32 Kind);
            void Car(int32 Kind, int32 Paint);
            void Checker(double Side);
            void Interceptor(double End, double Side);
            void RouteNumber(double Face, double CenterY, double Z, double Scale);
            void Destination();
            void Transit();
        };

        void FCoachwork::RollingStock(int32 Kind)
        {
            const double R=Radius(Kind);
            const double W=HubWidth(Kind);
            const uint32 Metal=Kind==Hatch ? Brass : Chrome;
            // Step the tire, rim, brake rotor and spokes out in 2–3 cm
            // increments. This also keeps the reverse side readable in turns.
            Add(Tire,0,0,0,2*R,W-20,2*R,Tube);
            Add(Metal,0,0,0,1.46*R,W-14,1.46*R,Tube);
            if (Kind==Bus || Kind==Combine)
            {
                Add(Kind==Bus ? 0x566982 : Red,0,0,0,1.19*R,W-8,1.19*R,Tube);
                for (int32 I=0; I<5; ++I)
                {
                    const double A=2.*UE_DOUBLE_PI*I/5.;
                    Add(Chrome,.38*R*FMath::Sin(A),0,.38*R*FMath::Cos(A),.19*R,W,.19*R,Tube);
                }
                return;
            }
            Add(Ink,0,0,0,1.18*R,W-9,1.18*R,Tube);
            const int32 Spokes=Kind==Limo ? 8 : Kind==SUV ? 6 : 5;
            for (int32 I=0; I<Spokes; ++I)
            {
                const double A=2.*UE_DOUBLE_PI*I/Spokes;
                Add(Metal,.36*R*FMath::Sin(A),0,.36*R*FMath::Cos(A),
                    (Kind==SUV ? .235 : .165)*R,W-4,.53*R).Rotation=FQuat(FVector::RightVector,A);
            }
            Add(Kind==Police ? Blue : Kind==Limo ? Brass : Metal,0,0,0,.46*R,W,.46*R,Tube);
        }

        void FCoachwork::Checker(double Side)
        {
            // Sunday Service Kart's yellow cab, with a two-row checker stripe.
            Add(Ink,0,0,114,24,67,14);
            Add(Ivory,0,0,119,26,59,14,0,true);
            for (int32 J=-2; J<=2; ++J)
                Add(Ink,0,J*10,119+(J%2 ? 3 : -3),30,9,6);
            for (int32 S : {-1,1})
                for (int32 J=0; J<12; ++J)
                    Add(Ink,J*9-49.5,S*(Side+1.5),41+(J%2 ? 4 : -4),9,3,8);
        }

        void FCoachwork::Interceptor(double End, double Side)
        {
            // The two colored lenses stay visible even when the flasher is off.
            Add(Ink,8,0,128,22,104,9);
            Add(Chrome,8,0,136,17,23,9);
            for (int32 S : {-1,1})
            {
                Add(S<0 ? Red : 0x287eff,8,S*31,138,18,40,12,0,true);
                Add(Blue,0,S*(Side+1),48,126,4,15);
                Add(Blue,0,S*(Side+1),62,254,4,5);
                // Gold-edged badge on the front door, below the window.
                Add(Brass,32,S*(Side+4),49,25,4,25,Tube);
                Add(Blue,32,S*(Side+6),49,19,5,19,Tube);
                Add(Ivory,32,S*(Side+8),49,8,5,8,Tube);
                Add(Ink,End+5,S*26,40,6,7,46);
            }
            Add(Ink,End+4,0,38,6,61,6);
        }

        void FCoachwork::Car(int32 Kind, int32 Paint)
        {
            const bool Tall=Kind==SUV || Kind==Police;
            const bool Long=Kind==Limo;
            const bool Compact=Kind==Hatch;
            const bool Cab=Kind==Sedan && Paint==5;
            static constexpr uint32 Colors[]={0xda2841,0x3189cf,0x168575,0xe5d8c5,0x8242ac,0xffbf06};
            static constexpr uint32 Lacquer[]={0x171825,0x202b48,0x143739,0xede4d7,0x562243,0x431c2c};
            const uint32 Body=Long ? Lacquer[Paint] : Kind==Police ? 0xf2f6ff : Colors[Paint];
            const uint32 Trim=Long ? Brass : Compact ? Ivory : Chrome;
            const uint32 Roof=Compact ? Ivory : Body;
            const auto& Spec=Fleet[Kind];
            const double End=Spec.Length*.5-8, Side=Spec.Width*.5-11, Ax=Spec.HalfWheelbase;
            const double Low=2*Spec.Tire+2;
            const double Belt=Tall ? 80 : Long ? 72 : Compact ? 65 : 67;
            const double Top=Tall ? 125 : Long ? 119 : Compact ? 110 : 108;
            const double Front=Long ? 132 : Compact ? 68 : 82;
            const double Back=Long ? -159 : Tall ? -124 : Compact ? -98 : -101;
            const double Fore=Front-(Tall ? 29 : Compact ? 32 : 40);
            const double Aft=Back+(Tall || Compact ? 13 : 36);
            const double Middle=(Fore+Aft)*.5, Span=Fore-Aft;
            const double Pane=Side-9;
            const double Arch=Spec.Tire+2;

            // Sills stop short of the wheels. A recessed underbody shows
            // through all four openings when the front wheels steer.
            Add(Ink,0,0,Low*.5+6,2*End-6,2*Side-36,Low-12);
            Add(Body,0,0,(Low+14)*.5,2*(Ax-Arch),2*Side,Low-14);
            Add(Tall ? Ink : Trim,0,0,15,2*(Ax-Arch),2*Side+6,7);
            Add(Body,0,0,(Belt+Low)*.5,2*End,2*Side,Belt-Low);
            for (int32 S : {-1,1})
            {
                const double Overhang=End-Ax-Arch;
                Add(Body,S*(End-Overhang*.5),0,(Low+15)*.5,Overhang,2*Side,Low-15);
                Add(Tall ? Ink : Body,S*End,0,24,12,2*Side+2,17,Rounded);
                Add(Trim,S*(End+5),0,24,5,2*Side-16,5);
            }

            // The side glass, windshield and rear glass form a continuous
            // canopy. A short upright rear window gives the hatch its profile.
            Add(Long ? Ink : Glass,Middle,0,(Top+Belt-5)*.5,Span,2*Pane+2,Top-Belt-5);
            Windshield(Back,Belt,Aft,Top-4,Pane,Body);
            Windshield(Fore,Top-4,Front,Belt,Pane,Body);
            Add(Roof,Middle,0,Top-4,Span+13,2*Pane+13,8,Rounded);
            for (int32 S : {-1,1})
            {
                const double Y=Side*S, PostY=(Pane+2)*S;
                Add(Long ? Trim : Ink,Fore-47,PostY,(Top+Belt-4)*.5,6,6,Top-Belt-4);
                Add(Trim,(Front+Back)*.5,Y,Belt-3,Front-Back,4,4);
                Add(Chrome,Fore-33,Y,Belt-11,14,5,4);
                if (!Compact) Add(Chrome,Aft+13,Y,Belt-11,13,5,4);
                Add(Ink,Front-12,Y,Belt+7,12,21,10,Rounded);
                Add(Chrome,Front-18,Y,Belt+7,4,16,6);
                // Tinted corners, stacked tail lamps, warm sidelights.
                const double LampY=S*(Side-17);
                Add(Ink,End,LampY,Belt-14,8,32,18);
                Add(Ice,End+5,LampY,Belt-12,5,27,9,0,true);
                Add(Gold,End+4,S*(Side-4),Belt-20,6,6,5,0,true);
                Add(0x771936,-End,LampY,Belt-15,9,32,21);
                Add(Red,-End-5,LampY,Belt-12,5,27,10,0,true);
                Add(Ivory,-End-5,LampY,Belt-21,5,20,4);
                if (Tall || Compact)
                    Add(Red,-End+5,S*Side,Belt-11,12,4,20,0,true);
                if (Long || Tall)
                {
                    Add(Long ? Trim : Ink,Aft+46,PostY,(Top+Belt-4)*.5,6,6,Top-Belt-4);
                    Add(Chrome,0,Y,25,2*(Ax-Arch),4,4);
                }
            }
            Add(Ink,End,0,Belt-20,8,Compact ? 48 : 58,Long ? 30 : 22);
            Add(Trim,End+5,0,Belt-17,5,Compact ? 44 : 55,4);
            Add(Ink,-End,0,Belt-22,7,39,17);
            Add(Brass,-End-5,0,Belt-22,5,29,12);
            Add(Blue,-End-7,0,Belt-18,2,27,3);
            Add(Red,Back-2,0,Belt+3,6,31,5,0,true);

            if (Cab) Checker(Side);
            else if (Kind==Police) Interceptor(End,Side);
            else if (Long)
            {
                // Extended dark panoramic roof and a coachbuilt fluted grille.
                Add(Brass,Middle,0,Top+1,118,87,5);
                Add(Glass,Middle,0,Top+4,112,81,5);
                Add(Sky,Middle+41,0,Top+7,10,76,4);
                for (int32 J=-4; J<=4; ++J) Add(Brass,End+5,J*6,Belt-20,5,2,27);
                Add(Brass,End-9,0,Belt+5,4,5,12);
            }
            else if (Tall)
            {
                for (int32 S : {-1,1})
                {
                    Add(Ink,Middle,S*(Pane-9),Top+4,Span-8,7,12);
                    Add(Chrome,Middle+S*44,0,Top+11,8,2*Pane-9,6);
                }
                Add(Ink,Middle,0,Top+14,102,78,7);
                Add(Sky,Middle,0,Top+18,95,70,4);
            }
            else if (Compact)
            {
                // White bonnet stripes and a kick-up over the rear window.
                for (int32 S : {-1,1})
                    Add(Ivory,(End+Front)*.5,S*11,Belt+1,End-Front-4,12,4);
                Add(Body,Aft-10,0,Top-1,23,2*Pane+4,9);
            }
            else
            {
                Add(Glass,Middle,0,Top+1,58,76,6);
                Add(Sky,Middle+20,0,Top+5,8,68,4);
            }
        }

        void FCoachwork::RouteNumber(double Face, double CenterY, double Z, double Scale)
        {
            // The reader's right points down local -Y on the front face.
            // Reverse it on the back of a stop so both sides read M14.
            const double Across=Face>0 ? -Scale : Scale;
            auto Stroke=[&](double X0,double Y0,double X1,double Y1)
            {
                Beam(Gold,FVector(Face,CenterY+Across*X0,Z+Y0),
                          FVector(Face,CenterY+Across*X1,Z+Y1),3.6,true);
            };
            Stroke(-30,-11,-30,11); Stroke(-30,11,-20,0);
            Stroke(-20,0,-10,11);   Stroke(-10,11,-10,-11);
            Stroke(-1,6,4,11);      Stroke(4,11,4,-11);
            Stroke(27,-11,27,11);   Stroke(27,11,14,-4); Stroke(14,-4,31,-4);
        }

        void FCoachwork::Destination()
        {
            // M14 EAST in amber LED strokes. The number is taller than the text.
            Add(Ink,260,0,178,7,170,34);
            RouteNumber(265,43,178,1.);
            auto Stroke=[&](double X0,double Y0,double X1,double Y1)
            {
                Beam(Gold,FVector(265,-X0,178+Y0),FVector(265,-X1,178+Y1),3.6,true);
            };
            Stroke(2,-9,2,9);
            for (int32 I : {-9,0,9}) Stroke(2,I,14,I);
            Stroke(20,-9,27,9); Stroke(27,9,34,-9); Stroke(23,-3,31,-3);
            for (int32 I : {-9,0,9}) Stroke(41,I,53,I);
            Stroke(41,0,41,9); Stroke(53,0,53,-9);
            Stroke(60,9,74,9); Stroke(67,9,67,-9);
        }

        void FCoachwork::Transit()
        {
            constexpr uint32 Navy=0x122b5a, Marine=0x185bab;
            // Low floor, two wheel cutouts on each side, a navy rocker and
            // a continuous ribbon of windows under a warm white roof cap.
            Add(Ink,0,0,45,507,142,48);
            Add(Marine,0,0,44,260,179,54);
            Add(Navy,0,0,20,260,183,11);
            Add(Marine,0,0,75,516,180,14);
            Add(Navy,0,0,88,516,182,12);
            Add(Glass,0,0,142,516,178,96);
            Add(Ivory,0,0,195,518,181,13);
            Add(Ivory,0,0,201,526,186,13,Rounded);
            for (int32 S : {-1,1})
            {
                Add(Marine,S*230,0,43,56,180,54);
                Add(Ink,S*263,0,28,14,181,17);
                Add(Chrome,S*265,0,33,9,166,4);
                const double Y=S*90.;
                // Each pillar interrupts one long band of reflected sky.
                Add(Sky,0,Y,164,501,4,8);
                for (int32 J=0; J<7; ++J)
                    Add(Ink,-222+J*68,Y,141,5,8,96);
                Add(Teal,0,Y,83,515,7,8);
                Add(Gold,0,Y,95,514,4,4);
                Add(Ivory,-86,Y,44,83,6,7);
                Beam(Teal,FVector(-59,Y,45),FVector(-5,Y,71),8);
                // Raised mirrors and the two blades of the split windscreen.
                Add(Ink,248,96*S,159,9,16,7);
                Add(Navy,253,98*S,147,12,12,29);
                Add(Chrome,246,98*S,147,4,10,22);
                Beam(Ink,FVector(264,S*14,91),FVector(264,S*63,114),4);
                Add(Ice,260,S*62,56,9,34,13,0,true);
                Add(Gold,262,S*79,69,7,9,6,0,true);
                Add(Red,-259,S*77,65,8,13,37,0,true);
                Add(Gold,-262,S*77,100,6,12,10,0,true);
                Add(Gold,242,Y,181,11,6,5,0,true);
                Add(Gold,-242,Y,181,11,6,5,0,true);
            }
            Add(Sky,258,0,124,6,166,71);
            Add(Ink,261,0,123,6,6,74);
            Add(Teal,259,0,81,6,169,7);
            Add(Brass,260,0,46,7,34,13);
            Destination();

            // Curbside only. Each pair of door leaves has separate glazed
            // panels and a safety-yellow handrail inside the center seam.
            for (int32 X : {-52,226})
            {
                Add(Ink,X,92,98,53,6,160);
                for (int32 S : {-1,1})
                {
                    Add(Glass,X+S*12,95,111,19,4,116);
                    Add(Gold,X+S*5,98,107,3,3,66);
                }
                Add(Chrome,X,96,22,53,6,5);
            }
            Add(Ink,-259,0,142,7,120,68);
            for (int32 J=0; J<5; ++J) Add(Navy,-263,0,118+J*12,5,112,5);
            Add(Brass,-260,0,54,7,32,13);

            // The isometric camera sees the battery housing and radiator fans.
            Add(Navy,32,0,211,315,127,15);
            Add(Ivory,64,0,222,240,120,16);
            for (int32 I=0; I<2; ++I)
            {
                const double X=-189+I*92;
                Add(Navy,X,0,213,87,84,13);
                Add(Ink,X,0,220,69,8,69,Tube).Rotation=FQuat(FVector::ForwardVector,UE_DOUBLE_PI*.5);
                for (int32 J=0; J<3; ++J)
                    Add(Chrome,X,0,224,57,6,4).Rotation=FQuat(FVector::UpVector,J*UE_DOUBLE_PI/3.);
            }
        }
    }

    const TCHAR* Name(int32 Kind)
    {
        if (Kind<0 || Kind>=Count) return TEXT("");
        return IsKart(Kind) ? SnazShopKarts::Name(Kind-Prius) : Detail::Fleet[Kind].Label;
    }

    TArray<FSnazPart> StopPole()
    {
        using namespace Detail;
        FCoachwork Sign;
        Sign.Parts.Reserve(38);
        Sign.Add(Ink,0,0,4,28,28,8);
        Sign.Add(Blue,0,0,13,19,19,13);
        Sign.Add(Ink,0,0,91,11,11,149);
        Sign.Add(Teal,0,0,37,13,13,8,0,true);
        Sign.Add(Teal,0,0,146,13,13,13,0,true);
        Sign.Add(Chrome,0,0,161,14,18,7);
        // The bus pictogram uses through-parts for the two identical faces.
        Sign.Add(Blue,0,0,209,8,64,92);
        Sign.Add(Ink,0,0,233,12,62,38);
        Sign.Add(Ivory,0,0,211,13,64,4);
        Sign.Add(Ice,0,0,257,13,64,6,0,true);
        Sign.Add(Ivory,0,0,190,14,37,29,Rounded);
        Sign.Add(Glass,0,0,193,18,29,12);
        Sign.Add(Ice,0,0,202,18,20,3,0,true);
        for (int32 S : {-1,1})
        {
            Sign.Add(Gold,0,S*11,182,18,5,4,0,true);
            Sign.Add(Ivory,0,S*11,174,13,6,8);
            Sign.RouteNumber(S*8,0,233,.84);
        }
        return MoveTemp(Sign.Parts);
    }

    FVector Size(int32 Kind)
    {
        if (Kind<0 || Kind>=Count) return FVector::ZeroVector;
        const auto& D=Detail::Fleet[Kind];
        return FVector(D.Length,D.Width,D.Height);
    }

    double Radius(int32 Kind)
    {
        if (Kind<0 || Kind>=Count) return 0.;
        return IsKart(Kind) ? SnazShopKarts::Radius(Kind-Prius) : Detail::Fleet[Kind].Tire;
    }

    FVector Axle(int32 Kind, int32 Corner)
    {
        if (Kind<0 || Kind>=Count || Corner<0 || Corner>=4) return FVector::ZeroVector;
        if (IsKart(Kind)) return SnazShopKarts::Axle(Kind-Prius,Corner);
        const auto& D=Detail::Fleet[Kind];
        return FVector((Corner<2 ? 1. : -1.)*D.HalfWheelbase,
                       (Corner%2 ? 1. : -1.)*(D.Width*.5-20.),D.Tire);
    }

    TArray<FSnazPart> Wheel(int32 Kind)
    {
        if (Kind<0 || Kind>=Count) return {};
        Detail::FCoachwork Rim;
        Rim.Parts.Reserve(12);
        Rim.RollingStock(Kind);
        return MoveTemp(Rim.Parts);
    }

    TArray<FSnazPart> Model(int32 Kind, int32 Paint, bool bWheels)
    {
        if (Kind<0 || Kind>=Count) return {};
        Detail::FCoachwork Body;
        if (IsKart(Kind)) Body.Parts=SnazShopKarts::Model(Kind-Prius);
        else
        {
            Body.Parts.Reserve(156);
            if (Kind==Bus) Body.Transit();
            else Body.Car(Kind,(Paint%6+6)%6);
        }
        if (bWheels)
        {
            // One mesh for parked and passing traffic. Replace the spinning
            // spokes with a polished hubcap, retaining the same footprint.
            const double R=Radius(Kind);
            const double Width=Detail::HubWidth(Kind);
            Body.Parts.Reserve(Body.Parts.Num()+12);
            for (int32 I=0; I<4; ++I)
            {
                const FVector P=Axle(Kind,I);
                Body.Add(Detail::Tire,P.X,P.Y,P.Z,2*R,Width-18,2*R,Detail::Tube);
                Body.Add(Kind==Hatch ? Detail::Brass : Detail::Chrome,
                    P.X,P.Y,P.Z,1.35*R,Width-10,1.35*R,Detail::Tube);
                Body.Add(Kind==Combine ? Detail::Red : Detail::Ink,
                    P.X,P.Y,P.Z,.74*R,Width,.74*R,Detail::Tube);
            }
        }
        return MoveTemp(Body.Parts);
    }
}
