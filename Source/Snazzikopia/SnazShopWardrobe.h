#pragma once

#include "SnazCity.h"

namespace SnazShopWardrobe
{
    inline constexpr uint8 Oval=1, Soft=3;

    inline const TCHAR* Name(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("Snow Day");
        case 1: return TEXT("Encore");
        case 2: return TEXT("Midnight Gala");
        default: return TEXT("Original");
        }
    }

    // Joint-local centimetres for Snazzica's bind pose. Front is -X.
    // Each garment follows the existing mesh, including the seated pose.
    inline TArray<FSnazPart> Garment(int32 Index, FName Joint)
    {
        TArray<FSnazPart> Parts;
        if (Index < 0 || Index > 2) return Parts;
        const bool bSnow = Index == 0, bPunk = Index == 1;
        const FColor Ice(99,214,234), Raspberry(237,43,131), Iris(68,50,140);
        const FColor Snow(255,249,225), Leather(31,21,43), Gold(255,194,81);
        const FColor Main = bSnow ? Ice : bPunk ? Raspberry : Iris;
        const FColor Dark = bSnow ? FColor(31,119,160) : bPunk ? Leather : FColor(37,24,85);
        const FColor Trim = bSnow ? Snow : bPunk ? FColor(208,231,245) : Gold;
        auto Sew = [&](double X, double Y, double Z, double D, double W, double H,
                       FColor Dye, uint8 Shape=Soft, double Tilt=0., bool bLit=false)
        {
            auto& Piece = Parts.Emplace_GetRef(FVector(X,Y,Z),FVector(D,W,H),Dye,bLit);
            Piece.Shape = Shape;
            if (Tilt != 0.) Piece.Rotation = FQuat(FVector::ForwardVector,Tilt);
        };
        auto Spark = [&](double X, double Y, double Z, double Long)
        {
            Sew(X,Y,Z,1.8,Long*.24,Long,Trim,Oval);
            Sew(X,Y,Z,1.8,Long*.8,Long*.24,Trim,Oval);
            Sew(X-.72,Y,Z,1.6,Long*.25,Long*.25,Snow,Oval,0.,true);
        };

        if (Joint == TEXT("core"))
        {
            // Cut the front panels over the crossbody strap, with a matching
            // flap on the original right-hip bag. Leave the copper locks out.
            Sew(-1.6,0,92,45,55,43,Main);
            Sew(0,0,65,45,63,20,Dark);
            Sew(-1,0,76,47,57,7,Dark);
            Sew(-1,0,112.7,43,54,12,Trim);
            Sew(-12.5,-21.5,109,13,14,16,Trim,Oval);
            Sew(-22.6,27,68.5,4.8,19.6,10,Main,Soft,-.09);
            Sew(-25,26.8,65,2.6,5.4,5.4,Trim,Soft,.785);
            if (bSnow)
            {
                // Quilted coat with a shearling hem and two rows of snaps.
                for (int32 Row=0; Row<3; ++Row)
                    Sew(-2,0,82+Row*10,47,56,11.5,Ice);
                Sew(-1,0,58,48,66,8,Snow);
                Sew(-25.2,0,91,2.7,2.3,32,Dark);
                for (int32 Side : {-1,1})
                    for (int32 Row=0; Row<3; ++Row)
                        Sew(-25.6,Side*7,82+Row*10,3,3.6,3.6,Snow,Oval);
                Sew(-22,-16,102,9,12,25,Snow,Soft,-.24);
                Sew(-23,-13.7,91,9,13,6,Dark,Soft,-.24);
            }
            else if (bPunk)
            {
                // Off-centre moto zip, pointed lapels, punched belt and tartan.
                Sew(-24,0,97,4,27,24,Leather);
                for (int32 Side : {-1,1})
                {
                    Sew(-25,Side*10,100,5,8,23,Raspberry,Soft,-Side*.49);
                    Sew(-27.5,Side*12,104,2,3,3,Trim,Oval);
                    for (int32 I=1; I<4; ++I)
                        Sew(-24.6,Side*I*5.2,76,2.6,2.6,2.6,Trim,Oval);
                }
                Sew(-26,3,87,2.2,1.9,20,Trim,Soft,-.35);
                Sew(-26.2,0,76,3,8,6,Trim);
                Sew(-27.6,0,76,1.2,5,3,Leather);
                for (int32 I=-2; I<=2; ++I)
                    Sew(-22+FMath::Abs(I)*.6,I*9,64,3.7,4,16,Raspberry);
                Sew(-23,0,60.5,3.2,44,2.6,Raspberry);
            }
            else
            {
                // Two velvet tiers and a jewelled waist. The split stays
                // above the knees so a seated rider can bend both legs.
                Sew(0,0,63,50,70,17,Iris);
                Sew(0,0,56,52,73,5,Gold);
                Sew(0,0,73,48,63,12,Dark);
                Sew(-24.2,0,76,4,36,4,Gold);
                Spark(-25.4,0,95,17);
                for (int32 Side : {-1,1})
                {
                    Spark(-24.3,Side*14,88,6);
                    Spark(-25,Side*10,64,8);
                }
            }
        }
        else if (Joint == TEXT("head"))
        {
            // All headwear sits above the brow, clear of eyes and earrings.
            if (bSnow)
            {
                Sew(6,0,65,80,88,36,Dark,Oval);
                Sew(5,0,64,81,89,31,Ice,Oval);
                Sew(4,0,57,80,91,13,Snow);
                Sew(6,0,85,19,19,19,Snow,Oval);
                Sew(-36,0,57,4,14,14,Dark,Oval);
                Spark(-38,0,57,11);
            }
            else if (bPunk)
            {
                // A knotted, off-axis stage bow with chrome eyelets.
                Sew(-21,23,62,21,11,12,Leather,Oval);
                for (int32 Side : {-1,1})
                {
                    Sew(-26,23+Side*11,66+Side*2,17,24,20,Leather,Soft,Side*.44);
                    Sew(-30,23+Side*11,66+Side*2,13,20,17,Raspberry,Soft,Side*.44);
                    Sew(-36.5,23+Side*14,66+Side*2,3.5,4,4,Trim,Oval);
                }
                Sew(-33,23,66,14,12,15,Leather,Soft,.18);
                Spark(-40,23,66,10);
            }
            else
            {
                // Gilded comb with three sapphire settings and a central star.
                Sew(-14,0,57,37,63,5,Gold,Oval);
                for (int32 I=-1; I<=1; ++I)
                {
                    const double X = I == 0 ? -31. : -29.;
                    const double Z = I == 0 ? 65. : 61.;
                    Sew(X,I*18,Z,6,14,14,Gold,Soft,.785);
                    Sew(X-3,I*18,Z,4,9,9,Iris,Soft,.785);
                }
                Spark(-35.5,0,76,18);
            }
        }
        else if (Joint == TEXT("armL") || Joint == TEXT("armR"))
        {
            const int32 Side = Joint == TEXT("armL") ? -1 : 1;
            Sew(-.5,Side*2.2,-5.8,27,23,26,bPunk ? Dark : Main,Oval,.19*Side);
            Sew(-1,Side*3.8,-11,26,23,9,bSnow ? Dark : Trim,Oval,.19*Side);
            if (bPunk)
            {
                // Keep the forearm tattoo visible below the cap sleeve.
                for (int32 I=-1; I<=1; ++I)
                    Sew(-7,Side*(2+I*5),4,5,4,5,Trim,Oval);
                Sew(-3,Side*7.9,-35,18,17,7,Raspberry);
            }
            else
            {
                Sew(-1.7,Side*6,-21,21,19,31,bSnow ? Ice : Dark,Soft,.13*Side);
                Sew(-3.2,Side*7.9,-34.7,21,20,bSnow ? 10 : 5,Trim);
            }
        }
        else if (Joint == TEXT("left") || Joint == TEXT("right"))
        {
            // Boot tops and soles turn with the hips, just above ground level.
            Sew(0,0,-32,25,22,10,Main);
            Sew(0,0,-29,26,23,bSnow ? 7 : 3,Trim);
            Sew(-5.4,0,-57.5,36,24,6,Main);
            if (bSnow) Sew(-5.6,0,-51,36,23,17,Dark);
            else if (!bPunk) Spark(-12,0,-39,8);
        }
        return Parts;
    }
}
