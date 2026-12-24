#pragma once

#include "SnazCity.h"

namespace SnazShopStations
{
    inline const TCHAR* Name(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("Block & Mortar");
        case 1: return TEXT("Velvet Voltage");
        case 2: return TEXT("Sunday Service");
        default: return TEXT("");
        }
    }

    // South-facing counters. The approach is 165 cm south of the centre,
    // outside the date and activity triggers, with a clear view to the till.
    inline FVector Counter(int32 Index)
    {
        switch (Index)
        {
        case 0: return FVector(-210,615,0);     // Tribeca square, east side
        case 1: return FVector(2200,-3300,0);   // West of The Shed
        case 2: return FVector(-3660,-2700,0);  // Staten Island, north of the start
        default: return FVector::ZeroVector;
        }
    }

    inline TArray<FSnazPart> Model(int32 Index)
    {
        TArray<FSnazPart> Parts;
        if (Index<0 || Index>2) return Parts;
        Parts.Reserve(200);

        const FColor Ink(33,22,51), Ivory(255,238,202), Snow(238,247,255), Brass(237,160,55);
        const FColor Timber(113,55,49), Cherry(206,40,75), Lagoon(22,130,128);
        const FColor Trim[] = {Lagoon, FColor(183,29,99), FColor(38,66,154)};
        const FColor Neon[] = {FColor(79,247,198), FColor(255,126,188), FColor(255,207,55)};
        const FColor Body=Trim[Index], Accent=Neon[Index];

        // One mesh per stand. X is depth, Y runs across the shopfront.
        auto Box = [&](double X, double Y, double Z, double Depth, double Width, double Height,
                       FColor Paint, bool bLit=false, double Roll=0.)
        {
            FSnazPart P(FVector(X,Y,Z),FVector(Depth,Width,Height),Paint,bLit);
            if (Roll!=0.) P.Rotation=FQuat(FVector::ForwardVector,Roll);
            Parts.Add(P);
        };
        auto Wheel = [&](double X, double Y, double Z, double Depth, double Diameter,
                         FColor Paint, bool bLit=false)
        {
            FSnazPart P(FVector(X,Y,Z),FVector(Diameter,Depth,Diameter),Paint,bLit);
            P.Shape=2;
            P.Rotation=FQuat(FVector::UpVector,UE_DOUBLE_PI*.5);
            Parts.Add(P);
        };

        Box(0,0,7,136,272,14,Ink);
        Box(4,0,49,118,264,70,Body);
        Box(55,0,146,16,263,176,Ink);
        Box(45,0,144,5,237,116,Index==0 ? Timber : Body);
        Box(-5,0,89,130,278,10,Index==2 ? Ink : Brass);
        Box(-7,0,96,126,276,4,Ivory);
        Box(-58,0,28,7,262,5,Accent,true);
        for (int32 S : {-1,1})
        {
            // Brass-tipped window frames with illuminated corner fins.
            Box(3,S*128,144,115,13,180,Ink);
            Box(-55,S*128,153,11,14,110,Body);
            Box(-61,S*128,152,4,7,95,Accent,true);
            Box(1,S*135,150,88,3,94,Body);
            for (int32 Line : {-1,0,1})
                Box(3,S*137,151+Line*19,Line==0?64:42,3,7,Accent,true);
            Box(3,S*133,194,117,9,7,Brass);
            Box(3,S*133,104,117,9,7,Brass);
        }

        // Shared midnight letterpress marquee. Each five-bit row is drawn
        // in runs so the pixel lettering matches the signs on the venues.
        static constexpr uint8 Words[3][5][7] = {
            {{30,17,17,30,17,17,30},{17,17,17,17,17,17,14},{14,4,4,4,4,4,14},
             {16,16,16,16,16,16,31},{30,17,17,17,17,17,30}}, // BUILD
            {{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,10,4,4,4,4},
             {16,16,16,16,16,16,31},{31,16,16,30,16,16,31}}, // STYLE
            {{17,18,20,24,20,18,17},{14,17,17,31,17,17,17},{30,17,17,30,20,18,17},
             {31,4,4,4,4,4,4},{15,16,16,14,1,1,30}} // KARTS
        };
        Box(0,0,209,130,280,12,Body);
        Box(0,0,245,116,263,60,Ink);
        Box(-59,0,245,4,254,56,Body);
        Box(-62,0,245,4,245,53,Ink);
        Box(0,0,278,136,276,8,Brass);
        Box(0,0,285,137,278,6,Snow);
        for (int32 Letter=0; Letter<5; ++Letter)
        for (int32 Row=0; Row<7; ++Row)
        {
            const int32 Mask=Words[Index][Letter][Row];
            for (int32 Col=0; Col<5; ++Col)
            {
                if (!(Mask & (16>>Col))) continue;
                const int32 Begin=Col;
                while (Col<4 && (Mask & (8>>Col))) ++Col;
                Box(-65, (Letter-2)*42+(Begin+Col-4)*3.5, 245+(3-Row)*6.5,
                    3, (Col-Begin+1)*7, 6.5, Accent, true);
            }
        }
        for (int32 S : {-1,1})
        for (int32 I=-1; I<=1; ++I)
            Wheel(-65,S*112,245+I*15,4,7,Ivory,true);

        if (Index==0)
        {
            // Jade subway-tile base. Samples correspond to the three actual
            // materials, with a stack of over-scale sample blocks up top.
            const FColor Samples[] = {FColor(68,199,171),FColor(223,115,151),FColor(86,67,157)};
            for (int32 Row=0; Row<3; ++Row)
            for (int32 Col=0; Col<6; ++Col)
            {
                const double Left=FMath::Max(-126.,-126.+47*Col-(Row%2)*23.);
                const double Right=FMath::Min(126.,-79.+47*Col-(Row%2)*23.);
                if (Right>Left+3)
                    Box(-58,(Left+Right)*.5,40+Row*17,7,Right-Left-2,15,Col%2 ? Lagoon : Samples[0]);
            }
            Box(23,0,148,43,234,6,Brass);
            for (int32 I=0; I<3; ++I)
            {
                const double Y=(I-1)*69.;
                for (int32 J=0; J<2; ++J)
                {
                    Box(J?23:-22,Y,J?171:118,39,42,40,Samples[I]);
                    const double X=J?2.:-43., Z=J?171.:118.;
                    if (I==0)
                    {
                        for (int32 S : {-1,1})
                        {
                            Box(X,Y,Z+S*7,3,42,2,Ivory);
                            Box(X,Y+S*6,Z+S*14,3,2,12,Ivory);
                        }
                    }
                    else if (I==1)
                    {
                        for (int32 S : {-1,1})
                        {
                            Box(X,Y+S*10,Z+S*8,3,9,5,Brass,false,.42);
                            Box(X,Y-S*9,Z+S*10,3,7,6,Ivory,false,-.3);
                        }
                    }
                    else
                    {
                        Box(X,Y,Z,3,32,6,Brass,true);
                        Box(X,Y,Z,4,8,31,Ivory,true);
                    }
                }
                Box(0,I==2 ? 0 : I*36-18,I==2 ? 339 : 305,34,34,34,Samples[I]);
            }
            for (int32 S : {-1,1}) Box(-1,S*67,295,8,56,7,Accent,true);
        }
        else if (Index==1)
        {
            // A scalloped cabaret awning and a trio of velvet jackets.
            for (int32 I=-6; I<=6; ++I)
            {
                Box(-40,I*21,208,59,21,12,I%2 ? Ivory : Body);
                Wheel(-66,I*21,202,8,21,I%2 ? Ivory : Body);
            }
            const FColor Cloth[] = {FColor(64,33,73),FColor(22,153,139),Cherry};
            Box(11,0,183,6,234,6,Brass);
            for (int32 I=-1; I<=1; ++I)
            {
                const double Y=I*74;
                Box(11,Y,177,6,5,12,Brass);
                Box(10,Y,139,26,42,62,Cloth[I+1]);
                Box(-4,Y,135,4,3,53,Brass);
                for (int32 S : {-1,1})
                {
                    Box(11,Y+S*25,146,25,13,43,Cloth[I+1],false,.22*S);
                    Box(-6,Y+S*8,159,5,10,27,Ivory,false,-.55*S);
                }
            }
            // Gold bow brooch and a heart-shaped theatre sign.
            for (int32 S : {-1,1})
            {
                Box(-59,S*24,55,11,42,29,Accent,false,S*.24);
                Box(-59,S*84,55,9,48,5,Brass);
            }
            Wheel(-64,0,55,9,23,Brass,true);
            for (int32 I=0; I<4; ++I)
                Box(0,0,294+I*12,24,19+I*19,12,Accent,true);
            for (int32 S : {-1,1}) Box(0,S*22,342,24,30,12,Accent,true);
        }
        else
        {
            // Pit wall, tool chest, race tyres, and a winged wheel.
            for (int32 Row=0; Row<3; ++Row)
            for (int32 Col=0; Col<13; ++Col)
                Box(-59,(Col-6)*20,40+Row*18,9,20,18,(Col+Row)%2 ? Ivory : Ink);
            Box(12,-57,135,54,94,74,Cherry);
            for (int32 I=0; I<4; ++I)
            {
                Box(-17,-57,108+I*17,5,88,14,Ink);
                Box(-21,-57,111+I*17,4,49,3,Ivory);
            }
            Wheel(19,53,141,34,86,Ink);
            Wheel(-20,53,141,34,86,Ink);
            Wheel(-38,53,141,4,62,Brass);
            Wheel(-41,53,141,3,49,Body);
            Wheel(-44,53,141,4,17,Ivory);
            for (int32 S : {-1,1})
            for (int32 I=0; I<3; ++I)
                Box(0,S*(43+I*9),304+I*11,13,38+I*18,7,Accent,true);
            Wheel(0,0,322,31,68,Ink);
            Wheel(-16,0,322,5,45,Accent,true);
            Wheel(-20,0,322,5,29,Body);
            Wheel(-23,0,322,5,11,Ivory,true);
        }
        return Parts;
    }
}
