#pragma once

#include "SnazCity.h"

// Rob faces -X in the bind pose. Attach each Prop(Model(Id), Pivot(Id))
// directly to the same feet root, keeping its relative transform.
namespace SnazPartner
{
    inline FVector Pivot(FName Part)
    {
        if (Part == TEXT("head")) return FVector(0,0,123);
        if (Part == TEXT("armL")) return FVector(0,-32,109);
        if (Part == TEXT("armR")) return FVector(0,32,109);
        if (Part == TEXT("legL")) return FVector(0,-15,66);
        if (Part == TEXT("legR")) return FVector(0,15,66);
        return FVector::ZeroVector;
    }

    // The blue eyes, espresso sideburns, round jacket and ice-blue racing
    // stripes carry over from driver 2 in Sunday Service Kart.
    namespace Detail
    {
        constexpr uint32 Skin=0xf5ad82, Blush=0xe77d64, Hair=0x2c1820, Beard=0x482834;
        constexpr uint32 Ink=0x180f25, Cream=0xfff2d8, Steel=0xc3d5e3, Gold=0xffb951;
        constexpr uint32 Navy=0x141a38, Indigo=0x26365b, Denim=0x334673;
        constexpr uint32 Leather=0x241e34, Lapel=0x433653, Plum=0x684665;
        constexpr uint32 Jade=0x127877, Mint=0x44dfbc, Ice=0x81e8ff, Rose=0xf03a69;
        constexpr uint8 Oval=1, Soft=3;

        struct FFigure
        {
            TArray<FSnazPart> Pieces;

            // Author in centimetres from the ground so the seams across
            // moving parts can share coordinates. Rebase once in Model().
            void Add(uint32 RGB, double X, double Y, double Z, double D, double W, double H,
                     uint8 Shape=Oval, double Tilt=0., double Yaw=0., bool Glow=false)
            {
                auto& P=Pieces.Emplace_GetRef(FVector(X,Y,Z),FVector(D,W,H),
                    FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)),Glow);
                P.Shape=Shape;
                if (Tilt!=0. || Yaw!=0.)
                    P.Rotation=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::ForwardVector,Tilt);
            }

            void Eye(int32 S)
            {
                // Follow the curve of the cheeks. Both eyes reflect the
                // same streetlight, and one brow lifts with the smile.
                const double Angle=-S*.41;
                Add(Ink,   -27.1,13.4*S,151.7,5.4,18.1,13.8,Oval,-S*.06,Angle);
                Add(Cream, -27.9,13.1*S,151.1,5.2,16.8,12.3,Oval,-S*.06,Angle);
                Add(Navy,  -29.7,12.3*S,151.4,3.6,11.1,11.7,Oval,0,Angle);
                Add(0x1987c4,-30.3,12*S,151,3,9.7,10.6,Oval,0,Angle);
                Add(Ink,   -31,11.7*S,151.9,2.3,6.6,8.3,Oval,0,Angle);
                Add(Cream,-31.9-.69*S,11.7*S-1.8,154,1.2,3.1,3.3,Oval,0,Angle,true);
                Add(Ice,  -31.3+.56*S,11.7*S+1.7,149.3,1.1,1.4,1.4,Oval,0,Angle,true);
                const double Brow=161.2+.7*S;
                Add(Hair,-26.1,12.5*S,Brow,3.5,16.7,3.8,Oval,.11-S*.025,Angle);
                Add(Hair,-22.9,20.1*S,Brow-.5+.64*S,2.9,6.7,2.3,Oval,-S*.39,-S*.61);
                Add(Blush,-23.8,19*S,143.2,1.7,9.4,4,Oval,.08*S,-S*.58);
                Add(0xffcd9e,-24.9,18.2*S,144.1,.8,3.7,1,Oval,.07*S,-S*.58);
            }

            void Hat()
            {
                // Slouched wool crown, folded hem and raised ribbing. Each
                // rib runs down the outside of the elliptical cuff.
                Add(Navy,2,0,174,64,70,48);
                Add(0x1d2a4a,7,-2,185,44,51,25,Oval,.06);
                Add(Navy,8,-3,195.4,11,13,4.8);
                Add(0x10132d,1,0,167,67,75,8);
                Add(Indigo,1,0,169.5,67,75,12);
                Add(Indigo,1,0,174.5,67,75,12);
                for (int32 J=0; J<48; ++J)
                {
                    const double A=J*UE_DOUBLE_PI/24.;
                    const double C=FMath::Cos(A), S=FMath::Sin(A);
                    Add(J%2 ? Denim : 0x2b406b,1-32.9*C,36.9*S,172,
                        3.4,4.8,14.9,Oval,.035,-A);
                }
                // Woven heart patch on the turned-up brim.
                Add(Navy,-32.9,0,172,3.1,16.2,12.7,Soft,-.04);
                Add(Cream,-34.3,0,172,1.9,14.5,11,Soft,-.04);
                Add(Rose,-35.3,-1.8,173.4,1.2,4.8,4.8);
                Add(Rose,-35.3,1.8,173.4,1.2,4.8,4.8);
                Add(Rose,-35.3,0,171.7,1.3,5.7,5.7,Soft,UE_DOUBLE_PI*.25);
            }

            void Head()
            {
                Add(Hair,6,0,155,56,68,60);
                Add(Skin,-1,0,152,58,66,63);
                Add(Beard,-2,0,135.5,50,60,33);
                Add(Skin,-4,0,146,52,62,32);
                for (int32 S : {-1,1})
                {
                    Add(Skin,-1,32*S,146,13,12,17,Oval,-S*.17);
                    Add(Blush,-6,33.5*S,146,5.2,6.7,10,Oval,-S*.2);
                    Add(Hair,-6,30*S,158,17,10,26,Oval,-S*.14);
                    Add(0x432333,-13,27.7*S,161,11,8,18,Oval,-S*.41);
                    Add(Hair,-11,28*S,142,11,7.8,21,Oval,-S*.32);
                    Add(Beard,-13,24.5*S,134,15,9.1,22,Oval,-S*.51);
                    Eye(S);
                }
                // Short dark beard with a scalloped edge and scattered
                // lighter hairs. Taper toward the cheek on each side.
                Add(Beard,-8,0,131,42,50,23.5);
                for (int32 S : {-1,1})
                    for (int32 I=0; I<5; ++I)
                    {
                        const double Y=2.6+4.35*I, Z=124+.024*Y*Y;
                        const double X=-24.4+.017*Y*Y;
                        Add(I%2 ? Beard : 0x402331,X,S*Y,Z+3,9.1,8.3,11.8,Oval,-S*.19);
                        Add(0x835050,X-4.3,S*Y,Z+2.3+I%2,1.35,1.25,3.2,Oval,-S*.32);
                    }
                Add(0xf9ab7e,-29.1,0,145.7,6.2,7.4,11.1);
                Add(0xf29366,-31.5,0,143.1,8.8,10.8,7.4);
                Add(0xffc78f,-35.4,-1.2,144.5,1.2,3.5,1.5);
                // One raised corner, a sliver of teeth and a dimple.
                Add(0x41162a,-29.3,.4,135.5,3,16.9,5.9,Oval,.14);
                Add(Cream,-30.7,.3,136.4,1.2,13.6,2.3,Oval,.13);
                Add(0xdc5a68,-30.6,.6,133.9,1,7.6,1.5,Oval,.12);
                Add(0x51192b,-28.6,8.6,137.5,2.3,5.3,2,Oval,.57,-.27);
                Add(0xc96c55,-27.5,11.2,138.5,1.8,1.5,2.7,Oval,.24,-.39);
                Hat();
            }

            void Scarf()
            {
                // Fringed tail tucked through the front loop.
                Add(Jade,-23,-17.2,96,9,14.2,35,Soft,-.13);
                Add(Mint,-24.7,-17.2,96,8.2,13.6,34.8,Soft,-.13);
                for (double Z : {83.,87.})
                    Add(Cream,-28.5,-17.2+.13*(Z-96),Z,2.4,13.4,2,Soft,-.13);
                for (int32 I=-2; I<=2; ++I)
                    Add(I%2 ? Mint : Jade,-25,-19.6+2.54*I,77.4-.39*I,3,2.4,7,Soft,-.16);
                Add(Jade,0,0,115,48,62,16,Soft,.09);
                Add(Mint,-1,0,119,49,61,15,Soft,-.095);
                Add(0x88f8d8,-24.8,1,118.8,2.1,36,3.1,Oval,-.11);
                Add(Jade,-20,-17,111,16,17,16,Soft,-.15);
                Add(Mint,-22,-17,113,17,17,14,Soft,-.21);
            }

            void Body()
            {
                Add(Skin,0,0,120,24,28,24);
                Add(Navy,0,0,66,37,55,17,Soft);
                Add(Leather,0,0,92,43,64,53,Soft);
                Add(Leather,-1,0,87,46,66,41,Soft);
                Add(Ink,0,0,69,43,63,10,Soft);
                Add(Steel,-21.3,0,69,3.9,11.8,7.1,Soft);
                Add(Ink,-23.3,0,69,1.5,7.4,3.7,Soft);
                // Asymmetric biker zip, lapel snaps and angled pockets.
                Add(Plum,-22.2,0,105,5.3,22,20,Soft);
                Add(Steel,-24,3.3,87,2.1,1.6,30,Soft,.19);
                Add(Steel,-25,1.4,96,2.3,3.6,5.4,Soft,.19);
                for (int32 S : {-1,1})
                {
                    Add(Lapel,-22,S*11,103,6,10,25,Soft,-S*.59);
                    Add(Steel,-25,S*10,101,2.7,3.3,3.3);
                    Add(Lapel,-22,S*20,84,4,14,4.7,Soft,S*.57);
                    Add(Steel,-24.1,S*20,84,1.7,12.6,1.2,Soft,S*.57);
                    for (int32 I=0; I<3; ++I)
                        Add(Steel,-21.2+I*.46,S*(11+5*I),69,2.5,2.5,2.5);
                }
                // A little gold safety pin beside a pink enamel badge.
                Add(Gold,-24.4,18,94.2,1.8,9.3,2.5,Soft,.23);
                Add(Ink,-25,18,94.2,1.2,6.1,.95,Soft,.23);
                Add(Steel,-22.5,22,102,3.5,7.7,7.7);
                Add(Rose,-24,22,102,2,6.3,6.3);
                Add(Cream,-25,21.2,103.3,1,2.5,1.3);
                // Winged heart sewn across the back of the jacket.
                for (int32 S : {-1,1})
                {
                    for (int32 I=0; I<3; ++I)
                        Add(I==1 ? Ice : Cream,22,(16-I*1.8)*S,96-I*4.5,
                            2.9,16-I*3,3.6,Soft,S*.25);
                    Add(Rose,23,5.4*S,95.4,3.4,14,14);
                }
                Add(Rose,23,0,90,3.7,17.5,17.5,Soft,UE_DOUBLE_PI*.25);
                Add(Cream,24.65,-6,98,1,5.1,2.1,Oval,.43);
                Scarf();
            }

            void Arm(int32 S)
            {
                Add(Lapel,0,34*S,104,23,20,25,Soft,S*.21);
                Add(Leather,0,36*S,96,22,20,32,Soft,S*.17);
                Add(Leather,-1,39*S,80,21,18,26,Soft,S*.03);
                Add(Navy,-1,38*S,92,22.4,20,9,Soft,S*.16);
                Add(Ice,-1,38*S,92,23,20.6,2.3,Soft,S*.16);
                for (int32 I=-1; I<=1; ++I)
                    Add(Steel,6*I,36*S,116.8-.59*FMath::Abs(I),4,4,4.5);
                Add(Ink,-2,39*S,71,22,19,8.2,Soft);
                for (int32 I=-1; I<=1; ++I)
                    Add(Steel,-12.8,S*(39+I*4),71,2.3,2.7,2.7);
                // Fingerless gloves with a thumb turned in toward the hip.
                Add(Plum,-3,39*S,63,19,17,15,Soft);
                Add(Skin,-3.7,39*S,58.1,17,15,11);
                Add(Leather,-4,39*S,61.4,19.5,17.7,6,Soft);
                Add(Skin,-10,33.3*S,63,9.1,7.1,10.6,Oval,S*.39);
            }

            void Leg(int32 S)
            {
                Add(Indigo,0,15*S,48,26,24,43,Soft);
                Add(Navy,0,15*S,35,25,23,25,Soft);
                Add(Denim,-12,15*S,44,3.7,15.5,9,Soft,S*.09);
                Add(Leather,0,15*S,25,27,24,26,Soft);
                Add(Ink,0,15*S,35,28,25,6,Soft);
                Add(Plum,-6,15*S,13.4,39,25.5,16.8,Soft);
                Add(Leather,-6.5,15*S,12,40,26,14,Soft);
                Add(Gold,-6.5,15*S,7.6,41,26.7,3.1,Soft);
                Add(Ink,-6.5,15*S,4,42,27,8,Soft);
                for (int32 I=0; I<3; ++I)
                {
                    const double Z=22.8+4*I;
                    Add(Steel,-13,S*15-6.4,Z,2.7,2.6,2.6);
                    Add(Steel,-13,S*15+6.4,Z,2.7,2.6,2.6);
                    Add(Mint,-14,15*S,Z,2,13.7,1.6,Soft,S*(I==1 ? -.18 : .18));
                }
            }
        };
    }

    inline TArray<FSnazPart> Model(FName Part)
    {
        Detail::FFigure Figure;
        Figure.Pieces.Reserve(Part==TEXT("head") ? 128 : 56);
        if (Part==TEXT("body")) Figure.Body();
        else if (Part==TEXT("head")) Figure.Head();
        else if (Part==TEXT("armL")) Figure.Arm(-1);
        else if (Part==TEXT("armR")) Figure.Arm(1);
        else if (Part==TEXT("legL")) Figure.Leg(-1);
        else if (Part==TEXT("legR")) Figure.Leg(1);
        else return {};
        const FVector Origin=Pivot(Part);
        for (auto& P : Figure.Pieces) P.Center-=Origin;
        return MoveTemp(Figure.Pieces);
    }
}
