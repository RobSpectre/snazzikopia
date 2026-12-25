#include "SnazStreetVehicles.h"
#include "SnazShopKarts.h"

#include "Components/StaticMeshComponent.h"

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
    }

    const TCHAR* Name(int32 Kind)
    {
        if (Kind<0 || Kind>=Count) return TEXT("");
        return IsKart(Kind) ? SnazShopKarts::Name(Kind-Prius) : Detail::Fleet[Kind].Label;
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

    FName MeshId(int32 Kind, int32 Paint)
    {
        static constexpr const TCHAR* Stems[]={TEXT("sedan"),TEXT("suv"),TEXT("hatch"),TEXT("limo"),
            TEXT("police"),TEXT("bus"),TEXT("prius"),TEXT("amg"),TEXT("combine")};
        static_assert(UE_ARRAY_COUNT(Stems)==Count);
        if (Kind<0 || Kind>=Count) return NAME_None;
        const int32 Coat=Kind<Police ? (Paint%6+6)%6 : 0;
        return FName(*FString::Printf(TEXT("car/%s-%d"),Stems[Kind],Coat));
    }

    FName WheelId(int32 Kind)
    {
        if (Kind<0 || Kind>=Count) return NAME_None;
        FString Id=MeshId(Kind).ToString();
        Id.LeftChopInline(1);
        return FName(*(Id+TEXT("wheel")));
    }

    USceneComponent* Build(ASnazCity& City, int32 Kind, int32 Paint, FVector Origin, bool bWheels)
    {
        USceneComponent* Body=City.Sculpt(MeshId(Kind,Paint),Origin);
        if (!Body) Body=City.Prop({},Origin);
        for (int32 I=0; bWheels && I<4; ++I) BuildWheel(City,Kind,I,*Body);
        return Body;
    }

    USceneComponent* BuildWheel(ASnazCity& City, int32 Kind, int32 Corner, USceneComponent& Body)
    {
        const FVector Hub=Axle(Kind,Corner);
        USceneComponent* Tire=City.Sculpt(WheelId(Kind),Hub);
        if (!Tire) Tire=City.Prop({},Hub);
        Tire->AttachToComponent(&Body,FAttachmentTransformRules::KeepRelativeTransform);
        return Tire;
    }

    USceneComponent* BuildPole(ASnazCity& City, FVector Origin)
    {
        USceneComponent* Pole=City.Sculpt(TEXT("prop/m14-pole"),Origin);
        return Pole ? Pole : City.Prop({},Origin);
    }

    void Scrap(ASnazCity& City, USceneComponent* Body)
    {
        if (!IsValid(Body)) return;
        TArray<USceneComponent*> Fitted;
        Body->GetChildrenComponents(true,Fitted);
        for (auto* Part : Fitted) City.RemoveBlock(Part);
        City.RemoveBlock(Body);
    }
}
