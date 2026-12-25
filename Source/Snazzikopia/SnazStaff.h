#pragma once

#include "CoreMinimal.h"
#include "SnazCity.h"
#include "SnazStaffRules.h"
#include "UObject/WeakObjectPtr.h"

class ASnazPawn;
class ASnazController;
class USceneComponent;
class FJsonObject;

// The people who work here: a bartender, an usher, three gulls in a coat.
// They stand at their posts, step up when Snazzica talks to them and go back
// to work. Nobody is built before she first comes near, and nobody moves
// while they are out of sight. Poses are in SnazStaffRules.h.
struct FSnazStaff
{
    void Load(ASnazCity& City, ASnazPawn* Player, const TSharedPtr<FJsonObject>& Data);
    void Tick(ASnazCity& City, float Dt);
    // Everybody at the post when she is near, at most two up, none when she is not.
    bool Smoke(ASnazCity& City);
    // Where whoever works at this stop is standing, or nullptr when they are
    // out of sight.
    const FVector* At(FName Stop) const;

private:
    struct FPost
    {
        FName Stop;
        FVector At=FVector::ZeroVector, Mark=FVector::ZeroVector;
        double Yaw=0., MarkYaw=0.;
        int32 From=0, Until=MAX_int32;
        SnazStaff::EMove Move=SnazStaff::Step;
    };
    struct FPerson
    {
        FSnazFigure Figure;
        SnazStaff::EWho Who=SnazStaff::Anybody;
        TArray<FPost> Posts;
        TWeakObjectPtr<USceneComponent> Body, Head, Lids, Jaw, Arms[2], Legs[2];
        FVector Neck=FVector::ZeroVector;
        int32 Post=INDEX_NONE;
        // Where they stand, where they go to talk, and how far along they are.
        FVector At=FVector::ZeroVector, Stand=FVector::ZeroVector, Aside=FVector::ZeroVector, Bend=FVector::ZeroVector;
        double Go=0., Yaw=0., Look=0., Phase=0., Blink=2.;
        double Work=1., Heed=0., Talk=0., Owed=0.;
        // bPlaced: Stand has been settled for the conversation going on.
        bool bOut=false, bVisible=false, bPlaced=false;
    };
    TArray<FPerson> People;
    TWeakObjectPtr<ASnazPawn> Hero;
    double Time=0.;
    FVector Trod=FVector::ZeroVector, Run=FVector::ZeroVector;
    static bool Speaks(const ASnazCity& City, const FPerson& P, FName Stop);
    FVector Clear(const ASnazCity& City, const FPost& Post) const;
    // How far to swing out on the way there, so nobody goes through her or a pet.
    FVector Round(const ASnazCity& City, const FVector& From, const FVector& To) const;
    void Build(ASnazCity& City, FPerson& P);
    void Show(FPerson& P, bool bShow);
    void Pose(ASnazCity& City, FPerson& P, const ASnazController* PC, double Dt, bool bTalk);
};
