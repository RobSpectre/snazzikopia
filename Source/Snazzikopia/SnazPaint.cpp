#include "SnazPaint.h"

#include "SnazCity.h"
#include "SnazHouseRules.h"

void SnazPaint::Stock(ASnazCity& City)
{
    for (int32 I=0; I<=SnazHouse::Dyes; ++I)
    {
        // The rinse comes last on the shelf, where a sponge belongs.
        const int32 Dye=(I+1)%(SnazHouse::Dyes+1);
        FSnazBlock Pot;
        Pot.Id=FName(SnazHouse::PotId(Dye));
        if (City.FindBlock(Pot.Id)) continue;
        Pot.Name=UTF8_TO_TCHAR(SnazHouse::PotName(Dye));
        Pot.Category=TEXT("Paint");
        Pot.Line=Dye ? TEXT("Point at a piece to give it this color.") : TEXT("Back to the way it came.");
        Pot.Color=Pot.Key=FColor(SnazHouse::DyeColor(Dye ? Dye : SnazHouse::DyeVanilla)|0xff000000u);
        const FColor Tin(148,163,190), Rim(222,230,240);
        const auto Tube=[&](double Z,double Wide,double High,FColor Color)
        {
            // Tubes lie from west to east. This one stands.
            FSnazPart& Part=Pot.Parts.Emplace_GetRef(FVector(0,0,Z),FVector(Wide,High,Wide),Color);
            Part.Shape=2;
            Part.Rotation=FQuat(FVector::ForwardVector,UE_HALF_PI);
        };
        if (Dye)
        {
            Tube(34,62,64,Tin);
            Tube(34,64,36,Pot.Color);
            Tube(66,68,6,Rim);
            Tube(69,56,4,Pot.Color);
        }
        else
        {
            // A sponge with a wet side.
            Pot.Color=Pot.Key=FColor(255,214,105);
            Pot.Parts.Emplace(FVector(0,0,24),FVector(58,84,40),Pot.Color);
            Pot.Parts.Emplace(FVector(0,0,49),FVector(58,84,10),FColor(65,197,170));
            Pot.Parts.Emplace(FVector(12,-20,60),FVector(20,20,12),Rim);
            Pot.Parts.Emplace(FVector(-8,18,59),FVector(14,14,10),Rim);
        }
        City.Blocks.Add(MoveTemp(Pot));
    }
}

int32 SnazPaint::Pot(FName Id)
{
    static const TMap<FName,int32> Pots=[]
    {
        TMap<FName,int32> Map;
        for (int32 Dye=0; Dye<=SnazHouse::Dyes; ++Dye) Map.Add(FName(SnazHouse::PotId(Dye)),Dye);
        return Map;
    }();
    const int32* Dye=Pots.Find(Id);
    return Dye ? *Dye : INDEX_NONE;
}
