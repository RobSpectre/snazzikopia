#include "SnazSweep.h"
#include "SnazCity.h"
#include "ProceduralMeshComponent.h"

void FSnazSweep::BuildStatic(USceneComponent* Limb,const TArray<FSnazPart>& Samples)
{
    FSnazSweep Sweep;
    Sweep.Init(Limb,Samples);
}

void FSnazSweep::Init(USceneComponent* Limb,const TArray<FSnazPart>& Samples)
{
    auto* Mesh=Cast<UProceduralMeshComponent>(Limb);
    if (!Mesh || Samples.Num()<2) return;
    TArray<FVector> Centers;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    const int32 Count=Samples.Num();
    const int32 Cap=Count*Sides;
    Centers.Reserve(Count);
    Radii.SetNumUninitialized(Count);
    Vertices.SetNumUninitialized(Cap+2);
    Normals.SetNumUninitialized(Cap+2);
    Colors.Reserve(Cap+2);
    UV.Init(FVector2D(.16,0.),Cap+2);
    Indices.Reserve(6*Cap);
    for (int32 J=0; J<Sides; ++J)
    {
        const double Angle=2.*UE_DOUBLE_PI*J/Sides;
        Circle[J]=FVector2D(FMath::Cos(Angle),FMath::Sin(Angle));
    }
    for (int32 I=0; I<Count; ++I)
    {
        Centers.Add(Samples[I].Center);
        Radii[I]=Samples[I].Size.Z*.5;
        for (int32 J=0; J<Sides; ++J)
        {
            Colors.Add(Samples[I].Color);
            if (!I) continue;
            const int32 A=(I-1)*Sides+J, B=(I-1)*Sides+(J+1)%Sides;
            Indices.Append({A,B+Sides,B,A,A+Sides,B+Sides});
        }
    }
    Colors.Add(Samples[0].Color);
    Colors.Add(Samples.Last().Color);
    const int32 Last=Cap-Sides;
    for (int32 J=0; J<Sides; ++J)
    {
        const int32 Next=(J+1)%Sides;
        Indices.Append({Cap,J,Next,Cap+1,Last+Next,Last+J});
    }
    Pose(Centers);
    // Replace section zero on the existing limb, keeping its material,
    // parent, pose and visibility. The topology stays fixed thereafter.
    Mesh->CreateMeshSection(0,Vertices,Indices,Normals,UV,Colors,TArray<FProcMeshTangent>(),false);
}

void FSnazSweep::Pose(const TArray<FVector>& Centers)
{
    // Project the preceding radius into each new normal plane. This keeps
    // adjacent rings aligned through vertical turns and through inflections.
    FVector Across=FVector::ZeroVector;
    const int32 Last=Centers.Num()-1;
    for (int32 I=0; I<=Last; ++I)
    {
        const int32 A=FMath::Max(0,I-1), B=FMath::Min(Last,I+1);
        const FVector Axis=Centers[B]-Centers[A];
        const double Length=FMath::Max(Axis.Size(),.00001);
        const FVector Tangent=Axis/Length;
        const double Slope=(Radii[B]-Radii[A])/Length;
        if (I==0) Across=FMath::Abs(Tangent.Z)<.9 ? FVector::UpVector : FVector::RightVector;
        const FVector Side=FVector::CrossProduct(Tangent,Across).GetSafeNormal();
        Across=FVector::CrossProduct(Side,Tangent);
        for (int32 J=0; J<Sides; ++J)
        {
            const FVector Radial=Across*Circle[J].X+Side*Circle[J].Y;
            Vertices[I*Sides+J]=Centers[I]+Radial*Radii[I];
            Normals[I*Sides+J]=(Radial-Tangent*Slope).GetSafeNormal();
        }
        if (I==0 || I==Last)
        {
            const int32 Cap=Centers.Num()*Sides+(I==Last ? 1 : 0);
            Vertices[Cap]=Centers[I];
            Normals[Cap]=I==0 ? -Tangent : Tangent;
        }
    }
}

void FSnazSweep::Update(USceneComponent* Limb,const TArray<FVector>& Centers)
{
    auto* Mesh=Cast<UProceduralMeshComponent>(Limb);
    if (!Mesh || Centers.Num()<2 || Centers.Num()!=Radii.Num()) return;
    Pose(Centers);
    Mesh->UpdateMeshSection(0,Vertices,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
}
