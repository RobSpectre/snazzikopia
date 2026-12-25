#include "SnazCity.h"
#include "SnazMeshBatch.h"
#include "SnazMotion.h"
#include "Components/InstancedStaticMeshComponent.h"

// The harbour. One slab carries finish 15, and tools/shade_city.py draws the
// ripples, the moon path and the city's reflections on it. The ice floes are
// one small mesh drawn many times, and none of it moves on the processor.
namespace SnazWater
{
    static constexpr double Surface=-103.; // the ground is at zero

    // A chunky slab: a snowy top, a bevel, blue sides and the pale ice that
    // shows through the water around it. Its waterline radius is one metre.
    static void Floe(SnazData::FBatch& Batch)
    {
        constexpr int32 Around=7;
        struct FRing { double Radius, Height, Lean; FColor Color; };
        const FRing Rings[]={
            {124., .6, 1.,FColor(40,96,138)}, {101., .8, 1.,FColor(96,158,196)},
            {101., .8, .1,FColor(132,184,220)}, { 98.,13., .2,FColor(172,212,240)},
            { 89.,17., .8,FColor(226,236,250)}, {   0.,21.,1.,FColor(236,243,253)}};
        FRandomStream RNG(2512);
        double Reach[Around], Bend[Around];
        for (int32 I=0; I<Around; ++I)
        {
            Reach[I]=RNG.FRandRange(.8,1.12);
            Bend[I]=(I+RNG.FRandRange(-.22,.22))*2.*UE_DOUBLE_PI/Around;
        }
        const int32 Start=Batch.Vertices.Num();
        for (const FRing& Ring : Rings) for (int32 I=0; I<Around; ++I)
        {
            const FVector Out(FMath::Cos(Bend[I]),FMath::Sin(Bend[I]),0.);
            const FVector Normal=(Out*(1.-Ring.Lean)+FVector(0,0,Ring.Lean)).GetSafeNormal();
            Batch.Emit(Out*Ring.Radius*Reach[I]+FVector(0,0,Ring.Height),Normal,FVector(-Out.Y,Out.X,0.),Ring.Color,false);
        }
        for (int32 J=0; J+1<int32(UE_ARRAY_COUNT(Rings)); ++J)
        {
            if (J==1) continue; // the same edge twice, once per side of the fold
            for (int32 I=0; I<Around; ++I)
            {
                const int32 K=(I+1)%Around, A=Start+J*Around, B=A+Around;
                for (int32 T : {A+I,B+I,B+K,A+I,B+K,A+K}) Batch.Indices.Add(T);
            }
        }
    }
}

void ASnazCity::River()
{
    TArray<FSnazPart> Water;
    Water.Emplace(FVector(0,0,SnazWater::Surface-20.),FVector(70000,70000,40),FColor(29,62,104,255-15));
    CastChecked<UPrimitiveComponent>(Prop(Water,FVector::ZeroVector))->SetCastShadow(false);

    SnazData::FBatch Batch;
    SnazWater::Floe(Batch);
    const SnazMesh::FGeometry* Lod=&Batch;
    auto* Floes=NewObject<UInstancedStaticMeshComponent>(this);
    Floes->SetMobility(EComponentMobility::Static);
    Floes->SetupAttachment(GetRootComponent());
    Floes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Floes->SetGenerateOverlapEvents(false);
    Floes->SetCanEverAffectNavigation(false);
    Floes->SetCastShadow(false);
    Floes->bReceivesDecals=false;
    Floes->SetStaticMesh(SnazMesh::Finish(SnazMesh::Cook(MakeArrayView(&Lod,1)),Paint));
    // They drift in loose families, with open water between.
    FRandomStream RNG(2512);
    TArray<FVector> Taken;
    for (int32 Family=0; Family<400 && Taken.Num()<120; ++Family)
    {
        const FVector Middle(RNG.FRandRange(-9600.,10800.),RNG.FRandRange(-9400.,10600.),SnazWater::Surface);
        for (int32 I=RNG.RandRange(2,5); I>0 && Taken.Num()<120; --I)
        {
            const double Half=FMath::Lerp(25.,110.,FMath::Square(RNG.FRand()));
            const FVector At=Middle+FVector(RNG.FRandRange(-420.,420.),RNG.FRandRange(-420.,420.),0.);
            const double Room=Half*1.4+25.; // the mooring posts stand 11 cm out
            bool bFree=!Taken.ContainsByPredicate([&](const FVector& Other){return FVector::Dist2D(At,Other)<Room+Other.Z;});
            // No ice where the ferry goes, nor where the seals have theirs.
            for (const auto& W : Wheels) if (W.Voyage.IsValid() && W.Voyage->bAfloat)
                for (const auto& Buoy : W.Voyage->Route.Points)
                    bFree&=FMath::Square(At.X-Buoy.North)+FMath::Square(At.Y-Buoy.East)>FMath::Square(Room+330.);
            for (const FBox2D& Ground : Land) bFree&=Ground.ComputeSquaredDistanceToPoint(FVector2D(At))>FMath::Square(Room);
            if (!bFree) continue;
            Taken.Emplace(At.X,At.Y,Half);
            const double Flat=RNG.FRandRange(.72,1.);
            Floes->AddInstance(FTransform(FRotator(0,RNG.FRandRange(0.,360.),0),At,
                FVector(Half/100.,Half*Flat/100.,1.+Half*.004)));
        }
    }
    Floes->RegisterComponent();
    SnazTracks::Lay(*this,Paint);
}
