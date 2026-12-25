#pragma once

#include "CoreMinimal.h"
#include "SnazCity.h"
#include "UObject/WeakObjectPtr.h"

class ASnazPawn;
class UStaticMeshComponent;
class FJsonObject;

// Little fans on the speaker stacks, ponchos in the splash zone, people along
// the marathon. One mesh each. Only the crowd nearest to Snazzica moves, and
// the others are not even in the scene.
struct FSnazCrowd
{
    void Load(ASnazCity& City, ASnazPawn* Player, const TSharedPtr<FJsonObject>& Data);
    void Tick(ASnazCity& City, float Dt);
    bool Smoke(ASnazCity& City);

private:
    struct FFan
    {
        FName Mesh;
        FVector At=FVector::ZeroVector;
        double Yaw=0., Phase=0.;
        bool bTall=false, bLooks=false, bPoncho=false;
        TWeakObjectPtr<UStaticMeshComponent> Body;
        bool bShown=false;
    };
    struct FGroup
    {
        FName Stop;
        TArray<FFan> Fans;
        FVector Middle=FVector::ZeroVector;
        double Reach=0., Tempo=102.;
        double Live=0., Cheer=0., Party=0.;
        bool bPlayed=false;
    };
    TArray<FGroup> Groups;
    TWeakObjectPtr<ASnazPawn> Hero;
    double Time=0., Owed=0.;
    FName Song;
    void Show(ASnazCity& City, FFan& Fan, bool bShow);
};
