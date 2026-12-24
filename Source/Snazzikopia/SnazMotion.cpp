#include "SnazMotion.h"
#include "Components/SceneComponent.h"

namespace SnazRail
{
    FVector Along(const TArray<FVector>& Points,const TArray<double>& Arc,double S)
    {
        if (Points.Num()<2 || Arc.Num()!=Points.Num()+1 || Arc.Last()<=0.) return FVector::ZeroVector;
        S=FMath::Fmod(S,Arc.Last());
        if (S<0.) S+=Arc.Last();
        const int32 I=SegmentAt(Arc,S);
        const double Fraction=(S-Arc[I])/FMath::Max(.0001,Arc[I+1]-Arc[I]);
        return Points[I]+(Points[(I+1)%Points.Num()]-Points[I])*Fraction;
    }
}

FVector ASnazCity::PointOnTrack(double Distance) const
{
    return SnazRail::Along(Track,Arc,Distance);
}

FVector ASnazCity::SeatAt(int32 Index) const
{
    const auto& Entry=Attractions[Index];
    const auto* Hub=Pivots.FindRef(Entry.Group);
    return Hub?Hub->GetComponentTransform().TransformPosition(Entry.SeatOffset):Entry.Position;
}

void ASnazCity::Spin(const FSpin& Motion)
{
    const double Phase=Clock*Motion.Speed;
    auto* Hub=Motion.Node;
    if (Motion.Axis==TEXT("y"))
        Hub->SetRelativeRotation(FQuat(FVector::UpVector,-Phase));
    else if (Motion.Axis==TEXT("lift"))
        Hub->SetWorldLocation(Motion.Origin+FVector(0,0,250.*(1.-FMath::Cos(Phase))));
    else if (Motion.Axis==TEXT("swing"))
        Hub->SetRelativeRotation(FQuat(FVector::ForwardVector,.785398*FMath::Sin(Phase)));
    else if (Motion.Axis==TEXT("shuttle") && Attractions.IsValidIndex(Motion.Route))
    {
        const auto& A=Attractions[Motion.Route];
        const double S=Phase*100.;
        const FVector Front=SnazRail::Along(A.Circuit,A.Arc,S+38.);
        const FVector Back=SnazRail::Along(A.Circuit,A.Arc,S-38.);
        Hub->SetWorldLocationAndRotation(SnazRail::Along(A.Circuit,A.Arc,S),
            FRotator(0,(Front-Back).Rotation().Yaw-90.,0));
    }
    else Hub->SetRelativeRotation(FQuat(FVector::ForwardVector,Phase));
}
