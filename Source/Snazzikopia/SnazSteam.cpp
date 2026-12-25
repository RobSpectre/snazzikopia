#include "SnazCity.h"
#include "SnazPerformance.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

// Warm breath from the street grates and the chimneys. One mesh of soft balls
// that M_SnazPuff blows about, so nothing moves on the processor. It is told
// where she stands, to keep out of her face, and which roofs are away.
void ASnazCity::Steam(const TSharedPtr<FJsonObject>& Data)
{
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    auto* Look=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_SnazPuff.M_SnazPuff"));
    if (!Look || !Data->TryGetArrayField(TEXT("steam"),Rows)) return;

    // A dome that always faces the lens: right, up, and out towards it. Its rim
    // has sixteen corners, so a puff is round for the price of a rough ball.
    constexpr int32 Rim=16, Ring=8;
    TArray<FVector> Ball={{0,0,1}};
    TArray<int32> Skin;
    for (int32 I=0; I<Ring; ++I) Ball.Emplace(.62*FMath::Cos(2*PI*I/Ring),.62*FMath::Sin(2*PI*I/Ring),.78);
    for (int32 I=0; I<Rim; ++I) Ball.Emplace(FMath::Cos(2*PI*I/Rim),FMath::Sin(2*PI*I/Rim),0.);
    for (int32 I=0; I<Ring; ++I)
    {
        const int32 A=1+I, B=1+(I+1)%Ring, Out=1+Ring+2*I, Next=1+Ring+(2*I+2)%Rim;
        for (int32 V : {0,A,B, A,Out,Out+1, A,Out+1,B, B,Out+1,Next}) Skin.Add(V);
    }

    TArray<FVector> Pos;
    TArray<int32> Indices;
    TArray<FVector2D> Out,Rest,Kind;
    TArray<FColor> Colors;
    FRandomStream RNG(1224);
    const int32 Puffs=SnazQuality::Handheld() ? 5 : 7;
    for (const auto& V : *Rows)
    {
        const auto Row=V->AsObject();
        const auto& At=Row->GetArrayField(TEXT("pos"));
        const FVector From(At[0]->AsNumber(),At[1]->AsNumber(),At[2]->AsNumber());
        bool bRoof=false;
        Row->TryGetBoolField(TEXT("roof"),bRoof);
        int32 Number=0;
        if (bRoof)
        {
            if (SteamRoofs.Num()==24) continue; // as many as one float can count
            // The smallest piece of town around the pot carries it.
            int32 Best=INDEX_NONE;
            for (int32 I=0; I<Slices.Num(); ++I)
                if (Slices[I].Bounds.ExpandBy(30.).IsInside(From) &&
                    (Best==INDEX_NONE || Slices[I].Bounds.GetVolume()<Slices[Best].Bounds.GetVolume())) Best=I;
            SteamRoofs.Add(Best);
            Number=SteamRoofs.Num();
        }
        const double Size=Row->GetNumberField(TEXT("size"))*(bRoof ? 31. : 27.), Start=RNG.FRand();
        for (int32 I=0; I<Puffs; ++I)
        {
            const int32 First=Pos.Num();
            const double Phase=FMath::Frac(Start+(I+RNG.FRandRange(-.2,.2))/Puffs), Wide=Size*RNG.FRandRange(.8,1.15);
            for (const FVector& Way : Ball)
            {
                Pos.Add(From);
                Out.Emplace(Way.X,Way.Y);
                Rest.Emplace(Way.Z,Phase);
                Kind.Emplace(Wide,Number);
                // Moonlight on top, the shade of the street below.
                Colors.Add(FMath::Lerp(FLinearColor(.30f,.30f,.52f),FLinearColor(.66f,.76f,1.f),float(FMath::Clamp(.5+.5*Way.Y+.15*Way.X,0.,1.))).ToFColor(false));
            }
            for (int32 Index : Skin) Indices.Add(First+Index);
        }
    }
    if (Pos.IsEmpty()) return;
    SteamPuffs=NewObject<UProceduralMeshComponent>(this);
    SteamPuffs->SetupAttachment(GetRootComponent());
    SteamPuffs->SetCastShadow(false);
    SteamPuffs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SteamPuffs->SetMaterial(0,Look);
    SteamPuffs->RegisterComponent();
    SteamPuffs->CreateMeshSection(0,Pos,Indices,{},Out,Rest,Kind,{},Colors,{},false);
}

void ASnazCity::BlowSteam(FVector Feet)
{
    if (!SteamPuffs) return;
    uint32 Away=0;
    for (int32 I=0; I<SteamRoofs.Num(); ++I)
        if (Slices.IsValidIndex(SteamRoofs[I]) && Slices[SteamRoofs[I]].bCut) Away|=1u<<I;
    // A scene keeps the whole stage clear.
    const float Clear=Talking.IsNone() ? 130.f : 700.f;
    const FVector4 Her(Feet.X,Feet.Y,Clear,Away);
    if (Her.Equals(SteamKnows,1.)) return;
    SteamKnows=Her;
    for (int32 I=0; I<4; ++I) SteamPuffs->SetCustomPrimitiveDataFloat(I,float(Her[I]));
}
