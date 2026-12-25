#pragma once

#include "SnazCity.h"

namespace SnazShopMaterials
{
    // The same axis-aligned boxes drive mesh generation, inventory thumbnails,
    // stacking and picking. Keep the entire relief inside one 100 cm cell.
    inline FSnazBlock Block(int32 Index)
    {
        FSnazBlock B;
        B.Category = TEXT("Boutique");
        B.Height = 100.f;
        B.bSolid = true;
        auto Box = [&](double X, double Y, double Z, double W, double D, double H,
                       FColor Paint, bool bLit = false)
        {
            B.Parts.Emplace(FVector(X,Y,Z), FVector(W,D,H), Paint, bLit);
        };
        // Paint is opaque, so its alpha carries a finish from
        // src/world/surfaces.js, counted down from 255 as in the bake.
        auto Finish = [](FColor Paint, uint8 Id) { Paint.A = 255-Id; return Paint; };

        if (Index == 0)
        {
            B.Id = TEXT("shop_metro");
            B.Name = TEXT("Mint Metro");
            B.Color = FColor(68,199,171);
            B.Line = TEXT("Every station should be so lucky.");
            const FColor Grout(247,239,196), Mint=Finish(B.Color,6);
            const FColor Jade=Finish(FColor(34,148,140),6), Glaze=Finish(FColor(106,224,195),6);
            // Offset the vertical joints by half a tile on alternating courses.
            Box(0,0,49.5,96,96,99,Grout);
            for (int32 Row=0; Row<4; ++Row)
            {
                const double Z = 12.5 + Row*25;
                const double Seam = (Row%2 ? 24. : -24.);
                for (int32 Side : {-1,1})
                {
                    const double Length = 46. - Side*Seam;
                    const double Mid = (Seam + Side*48.) * .5;
                    const FColor Shade = (Row + Side + 1)%3 == 0 ? Jade : Mint;
                    for (int32 Face : {-1,1})
                    {
                        Box(49*Face,Mid,Z,2,Length,22,Shade);
                        Box(Mid,49*Face,Z,Length,2,22,Shade);
                    }
                }
            }
            // Cap the floor-facing side with four square glazed tiles.
            for (int32 I : {-1,1}) for (int32 J : {-1,1})
                Box(24*I,24*J,99.5,46,46,1,I==J ? Glaze : Mint);
        }
        else if (Index == 1)
        {
            B.Id = TEXT("shop_terrazzo");
            B.Name = TEXT("Rose Terrazzo");
            B.Color = FColor(223,115,151);
            B.Line = TEXT("Pink underfoot, gold in the cracks.");
            const FColor Blush(255,186,184), Cream(255,235,208), Berry(124,41,86), Brass(246,176,77);
            Box(0,0,49,99,99,98,Finish(B.Color,26));
            Box(0,0,98.75,100,100,1.5,Blush);
            for (int32 Face : {-1,1})
            {
                Box(Face*49.75,-25,72,.5,21,11,Cream);
                Box(Face*49.75,16,31,.5,10,16,Berry);
                Box(Face*49.75,34,60,.5,9,9,Brass);
                Box(-14,Face*49.75,27,16,.5,13,Brass);
                Box(28,Face*49.75,66,19,.5,10,Cream);
                Box(-26,Face*49.75,76,11,.5,14,Berry);
            }
            auto Chip = [&](double X, double Y, double W, double D, FColor Tint)
            {
                Box(X,Y,99.25,W,D,1.5,Tint);
            };
            Chip(-35,-25,12,19,Cream);
            Chip(-20,23,22,11,Berry);
            Chip(-32,34,9,8,Brass);
            Chip(-15,-8,9,8,B.Color);
            Chip(5,4,16,18,Cream);
            Chip(11,-31,23,8,Brass);
            Chip(18,37,19,8,B.Color);
            Chip(35,11,9,14,Brass);
            Chip(37,-16,12,17,Berry);
        }
        else if (Index == 2)
        {
            B.Id = TEXT("shop_lantern");
            B.Name = TEXT("Star Lantern");
            B.Color = FColor(86,67,157);
            B.Line = TEXT("Four stars, one switch.");
            B.Use = TEXT("lamp");
            B.Shine = FColor(255,214,85);
            B.ShineRange = 480.f;
            B.ShineHeight = 90.f;
            const FColor Brass=Finish(FColor(235,156,65),5), Gold(255,214,85), Ivory(255,240,182), Ink(44,31,86);
            Box(0,0,50,96,96,84,B.Color);
            for (int32 Side : {-1,1})
            {
                Box(0,0,50+Side*47,100,100,6,Ink);
                Box(0,0,50+Side*43,98,98,2,Brass);
                for (int32 Corner : {-1,1})
                    Box(Side*47,Corner*47,50,6,6,84,Brass);
                for (int32 Axis=0; Axis<2; ++Axis)
                {
                    auto Pane = [&](double Z, double W, double H, FColor Tint)
                    {
                        if (Axis == 0) Box(Side*49,0,Z,2,W,H,Tint,true);
                        else Box(0,Side*49,Z,W,2,H,Tint,true);
                    };
                    // Step the light out to four points on every wall.
                    Pane(50,62,7,Ivory);
                    for (int32 Tip : {-1,1})
                    {
                        Pane(50+Tip*6.5,36,6,Gold);
                        Pane(50+Tip*13.5,21,8,Gold);
                        Pane(50+Tip*25,7,15,Ivory);
                    }
                }
            }
        }
        B.Key = B.Color;
        return B;
    }
}
