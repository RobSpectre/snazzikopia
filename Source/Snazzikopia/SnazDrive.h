#pragma once

#include "CoreMinimal.h"
#include "SnazDriveModel.h"

class ASnazCity;
class USceneComponent;

// Owned by the pawn. Step/Resolve bracket each movement substep. Tick advances
// pooled effects once per frame, including their short tails after parking.
struct FSnazDrive
{
    double Step(float Dt, FVector Direction, FVector2D MoveInput, bool bRunning, bool bHandbrake,
                bool bFollowing, double Yaw, FVector& Motion);
    void Resolve(float Dt, FVector Previous, FVector Feet, FVector& Motion, bool bGrounded);
    void Tick(ASnazCity* City, float DeltaSeconds, bool bDriving);
    void SetVehicle(int32 Kind);
    // Loose snow from her boots shares the pool of the tyres. Way is where it
    // flies, or zero for a ring around her.
    void Puff(ASnazCity& City, FVector At, FVector Way, int32 Count);
    void Reset();

    template<class Test>
    bool Clearance(FVector Feet,double Yaw,Test Check) const
    {
        return Hull.Clearance(Yaw,[&](SnazDriveModel::Vec Offset,double Radius,double Height)
        {
            return Check(Feet+FVector(Offset.X,Offset.Y,0.),Radius,Height);
        });
    }

    double Slip() const { return Body.Slip; }
    double SlipAngle() const { return Body.SlipAngle; }
    double SpinSpeed() const { return Body.Spin; }
    double YawRate() const { return Body.Rate; }
    FString Status() const;

private:
    SnazDriveModel::State Body;
    SnazDriveModel::Hull Hull;
    double Wheelbase=110.;
    double RearX=-52.;
    double HalfTrack=47.;
    double Heading=0.;
    bool bOnGround=false;
    bool bActive=false;
    FVector LastFeet=FVector::ZeroVector;
    FVector Tire[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool bTracing=false;
    double SmokeDelay=0.;
    int32 NextPuff=0, NextTrack=0;
    FRandomStream Random{11068};

    struct FDebris
    {
        TWeakObjectPtr<USceneComponent> Mesh;
        double Age=0., Lifetime=0., Width=0.;
    };
    struct FSmoke : FDebris
    {
        FVector Origin=FVector::ZeroVector;
        FVector Velocity=FVector::ZeroVector;
    };
    struct FTrack : FDebris { double Length=0.; };
    static constexpr int32 PuffCount=14, TrackCount=40;
    FSmoke Puffs[PuffCount];
    FTrack Tracks[TrackCount];
    void Effects(ASnazCity& City,double Dt);
};
