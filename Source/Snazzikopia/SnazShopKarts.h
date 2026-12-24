#pragma once

#include "SnazCity.h"

// Sunday Service Kart (models.js, vehicles 3, 2, 0), recut for Snazzica's
// 63 cm hip pivot. Local +X is the nose, +Y is right, Z=0 is the road.
namespace SnazShopKarts
{
    inline const TCHAR* Name(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("Toyota Prius");
        case 1: return TEXT("Mercedes E63 AMG");
        case 2: return TEXT("Massey Ferguson Combine");
        default: return TEXT("");
        }
    }

    inline double Radius(int32 Index) { return Index == 0 ? 17. : Index == 1 ? 18. : 23.; }

    // Front left, front right, rear left, rear right.
    inline FVector Axle(int32 Index, int32 Corner)
    {
        const double Span = Index == 0 ? 52. : Index == 1 ? 57. : 38.;
        return FVector((Corner < 2 ? Span : -Span) - (Index == 2 ? 9. : 0.),
                       (Corner % 2 ? 1. : -1.) * (Index == 2 ? 46. : 47.), Radius(Index));
    }

    constexpr uint32 Ink = 0x111827, Steel = 0xc3d5e3, Glass = 0x19334c, Ice = 0xd4faff;
    constexpr uint32 Ruby = 0xff2340, Scarlet = 0xda1826, Mint = 0x06e2c3;

    struct FBody
    {
        TArray<FSnazPart> Parts;

        FSnazPart& Add(uint32 RGB, double X, double Y, double Z, double L, double W, double H,
                       uint8 Shape = 0, bool Glow = false)
        {
            Parts.Emplace(FVector(X,Y,Z), FVector(L,W,H),
                          FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)), Glow);
            Parts.Last().Shape = Shape;
            return Parts.Last();
        }

        void Bar(uint32 RGB, FVector A, FVector B, double Width, bool Glow = false)
        {
            const FVector Mid = (A+B)*.5;
            Add(RGB, Mid.X, Mid.Y, Mid.Z, (A-B).Size()+Width*.4, Width, Width, 0, Glow)
                .Rotation = (B-A).Rotation().Quaternion();
        }

        // Jess's little mint dashboard companion, with six coral gills.
        void Mascot()
        {
            Add(Ink, 48,34,51, 15,15,5,3);
            Add(Mint, 48,34,58, 11,12,12,1);
            Add(0xfff8e8, 52,34,58, 5,9,9,1);
            Add(Mint, 48,34,65, 14,19,15,1);
            for (int32 S : {-1,1})
            {
                for (int32 J=-1; J<=1; ++J)
                    Bar(0xff8a29, {48.,34.+7*S,65.+2*J}, {48.,34.+13*S,65.+5*J}, 2.7);
                Add(Ink, 54,34+S*4,66, 3,3.5,4,1);
                Add(Ice, 55.5,34+S*4,67, 1,1,1,1,true);
                Add(0xff5273, 53,34+S*6,63, 2,3,1.6,1);
            }
            Add(0xbfff30, 48,35,73, 4,4,7,1).Rotation=FRotator(0.,0.,-32.).Quaternion();
        }

        void Cockpit(uint32 Accent)
        {
            Add(0x312438, 0,0,36, 47,66,10,3);
            Add(0x312438, -22,0,45, 11,60,21,3);
            for (int32 S : {-1,1})
                Add(Accent, -20,S*26,46, 11,9,19,3);
            // Flattened racing yoke with grips at the seated hand positions.
            Bar(Ink, {53,0,34}, {32,0,61}, 7);
            Bar(Steel, {32,-31,61}, {32,31,61}, 3.8);
            Add(Ink, 32,0,61, 9,18,12,3);
            Add(Accent, 27.5,0,61, 2,8,5,3);
            for (int32 S : {-1,1})
                Add(Ink, 32,S*31,61, 7,7,22,3);
        }

        void Roadster(bool AMG)
        {
            const double End = AMG ? 86. : 80.;
            const uint32 Paint = AMG ? 0x686b70 : 0x10101a;
            const uint32 Trim = AMG ? 0xf53524 : 0x57cfec;
            Add(Ink, 0,0,14, End*2,81,12,3);
            // Keep the center pan below the cushion. Only the door sills
            // rise to waist height on either side of the open cockpit.
            Add(Paint, 0,0,24, End*2,82,24,3);
            Add(Paint, 0,0,24, 64,98,24,3);
            for (int32 S : {-1,1})
            {
                Add(Paint, 0,S*42,32, 64,14,21,3);
                Add(Paint, S*(End-15),0,30, 31,94,28,3);
                Add(Ink, S*(End-6),0,14, 13,93,8,3);
                Add(Paint, 0,S*43,40, End*1.84,14,8,3);
                Add(Steel, 0,S*48,43, 65,2,2);
                Add(Trim, 0,S*49,16, 65,2,2);
                Add(Steel, -17,S*49,35, 11,2,2.4,3);
                Bar(Ink, {27,42.*S,42}, {31,52.*S,51}, 3);
                Add(Paint, 31,54*S,51, 10,16,8,1);
                Add(Steel, 28,54*S,51, 6,13,6,1);
                // Swept headlights and taillights wrapping into each fender.
                Bar(Ink, {End,20.*S,31}, {End-5,43.*S,36}, 8);
                Bar(Ice, {End+3,20.*S,32}, {End-2,43.*S,37}, 3,true);
                Bar(0x880e2e, {-End,17.*S,34}, {-End+4,42.*S,38}, 8);
                Bar(Ruby, {-End-3,17.*S,35}, {-End+1,42.*S,39}, 3.5,true);
                Add(Ink, End,32*S,21, 6,19,7,3);
                if (AMG)
                {
                    for (int32 J : {-1,1})
                    {
                        Add(Steel, End+3,32*S,21+J*1.7, 1,14,1);
                        Add(Steel, -End-1,31*S+J*4,15, 6,7,5,3);
                        Add(Ink, -End-4,31*S+J*4,15, 2,5,3,3);
                    }
                    for (int32 J=0; J<3; ++J)
                        Add(Ink, 50+J*4,28*S,46-J*.6, 2,11,1.8);
                }
                else
                {
                    Bar(Ice, {End+3,20.*S,32}, {End-2,21.*S,40}, 2,true);
                    Bar(Ice, {End-2,21.*S,40}, {End-11,36.*S,44}, 2,true);
                    Bar(Ruby, {-End+1,42.*S,39}, {-End+3,42.*S,24}, 3.5,true);
                    Bar(Ruby, {-End+3,42.*S,24}, {-End,35.*S,18}, 3.5,true);
                    Add(Ice, End+3,33*S,21, 3,5,5,1,true);
                }
            }
            Add(Paint, 57,0,41, 46,82,9,3).Rotation = FRotator(-8.,0.,0.).Quaternion();
            Add(Glass, 42,0,46, 11,77,11,3).Rotation = FRotator(28.,0.,0.).Quaternion();
            Add(Paint, -52,0,38, 51,82,12,3);
            // Copper locks fall 43 cm behind the driver in the sitting pose.
            Add(Glass, AMG?-55:-59,0,49, AMG?18:26,77,22,3);
            Add(Paint, AMG?-54:-56,0,60, AMG?16:20,78,6,3);
            Add(Ruby, AMG?-62:-66,0,59, 3,26,2,0,true);
            Add(Ink, -End,0,24, 5,28,10,3);
            Add(Trim, -End-2.5,0,24, 1,21,5);
            Add(Ink, End,0,28, 5,43,AMG?20:14,3);
            if (AMG)
            {
                Add(Ink, -End+5,0,45, 9,74,4,3);
                for (int32 J=-5; J<=5; ++J) Add(Steel, End+2.5,J*3.6,28, 1,1.4,15);
                Add(Steel, End+3,0,28, 3,16,16,1);
                Add(Ink, End+4,0,28, 3,13,13,1);
                for (int32 J=0; J<3; ++J)
                {
                    const double A=J*2.*UE_DOUBLE_PI/3.;
                    Bar(Steel, {End+6,0,28}, {End+6,7*FMath::Sin(A),28+7*FMath::Cos(A)}, 1.6);
                }
            }
            else
            {
                Add(Steel, End+2,0,37, 4,13,9,1);
                Add(Glass, End+3,0,37, 4,10,6,1);
                Add(Trim, End+5,0,37, 1,3,6,1);
                Bar(Ink, {-71,11,51}, {-71,-16,54}, 2);
                Mascot();
            }
            Cockpit(Trim);
        }

        void Combine()
        {
            // Grain hopper, two amber beacons, exhaust and folding unloading auger.
            Add(Ink, -15,0,25, 133,73,18,3);
            Add(Scarlet, -12,0,32, 137,74,12,3);
            Add(Scarlet, 46,0,40, 23,74,25,3);
            Add(Scarlet, -65,0,64, 37,88,56,3);
            Add(0x323842, -65,0,89, 38,92,9,3);
            Add(0x242739, -54,37,77, 9,40,9,2);
            Bar(Ink, {-54,56,77}, {-54,56,64}, 10);
            Add(Scarlet, -54,56,63, 11,11,4);
            Bar(Ink, {-54,-35,86}, {-54,-35,109}, 7);
            Add(Steel, -54,-35,104, 9,9,3);
            Add(Ink, -54,-35,110, 10,10,5);
            for (int32 S : {-1,1})
            {
                Add(Scarlet, -65,22*S,94, 33,32,4);
                for (int32 K=0; K<6; ++K)
                {
                    Add(Ink, -78+K*5,22*S,96, 3,23,1);
                    Add(Ink, -76+K*4,S*44,75, 2,2,10);
                }
                Add(Steel, -65,S*44,61, 30,2,6);
                Add(Ink, -74,34*S,97, 10,10,6,3);
                Add(0xff9900, -74,34*S,102, 8,8,8,3,true);
                Add(Ruby, -82,29*S,66, 6,14,6,3,true);
                Add(Ice, 56,25*S,44, 7,16,8,3,true);
                Add(0x394153, 57,S*33,23, 34,6,8);
                Add(Scarlet, 74,57*S,20, 36,5,29,3);
                Add(Steel, 74,60*S,22, 10,4,10,2);
            }
            Add(Steel, 54,0,36, 8,73,5);
            // The transverse pickup reel and individual cutter fingers.
            Add(Scarlet, 72,0,9, 32,113,7);
            Add(Ink, 74,0,22, 10,113,10,2);
            for (int32 J=0; J<6; ++J)
            {
                const double A=J*UE_DOUBLE_PI/3.;
                const double X=74+12*FMath::Sin(A), Z=22+12*FMath::Cos(A);
                Add(0x333b49, X,0,Z, 3,111,3,2);
                for (int32 Y : {-47,0,47})
                    Bar(Steel, {74,double(Y),22}, {X,double(Y),Z}, 2.4);
            }
            for (int32 J=-7; J<=7; ++J)
                Add(Steel, 87,7.4*J,7, 14,5,2).Rotation=FRotator(-12.,0.,0.).Quaternion();
            Cockpit(Scarlet);
        }
    };

    inline TArray<FSnazPart> Model(int32 Index)
    {
        if (Index<0 || Index>2) return {};
        FBody Body;
        Body.Parts.Reserve(110);
        if (Index==2) Body.Combine();
        else Body.Roadster(Index==1);
        return MoveTemp(Body.Parts);
    }

    inline TArray<FSnazPart> Wheel(int32 Index)
    {
        if (Index<0 || Index>2) return {};
        // Symmetric faces so one part list works for both sides and spins
        // about its local Y axis. The combine gets lugged tractor tyres.
        FBody Rim;
        Rim.Parts.Reserve(40);
        const bool Farm=Index==2;
        const double R=Radius(Index), Half=Farm ? 10. : 7.;
        const double D=Farm ? 2*R-3 : 2*R;
        Rim.Add(0x151925, 0,0,0, D,2*Half,D,2);
        if (Farm)
        {
            for (int32 J=0; J<16; ++J)
            {
                const double A=J*UE_DOUBLE_PI/8.;
                Rim.Add(0x2c3442, (R-1.5)*FMath::Sin(A),0,(R-1.5)*FMath::Cos(A), 5,23,3)
                    .Rotation=FQuat(FVector::RightVector,A);
            }
        }
        for (int32 S : {-1,1})
        {
            Rim.Add(Steel, 0,S*(Half+1),0, R*1.44,4,R*1.44,2);
            Rim.Add(Farm?Scarlet:Ink, 0,S*(Half+4),0, R*1.25,4,R*1.25,2);
            const int32 Spokes = Farm ? 6 : (Index==0 ? 10 : 5);
            for (int32 J=0; J<Spokes; ++J)
            {
                const double A=J*2.*UE_DOUBLE_PI/Spokes;
                const double X=R*.36*FMath::Sin(A), Z=R*.36*FMath::Cos(A);
                const double Y=S*(Half+7);
                if (Farm) Rim.Add(Ink, X,Y,Z, 3,4,3,2);
                else
                {
                    Rim.Add(Steel, X,Y,Z, 1.6,4,R*.67).Rotation=FQuat(FVector::RightVector,A);
                    if (Index==1)
                        Rim.Add(Steel, X,Y,Z, 1.6,4,R*.66).Rotation=FQuat(FVector::RightVector,A+.45);
                }
            }
            Rim.Add(Steel, 0,S*(Half+10),0, R*.43,4,R*.43,2);
        }
        return MoveTemp(Rim.Parts);
    }
}
