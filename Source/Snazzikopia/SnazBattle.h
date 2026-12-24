#pragma once

#include "CoreMinimal.h"
#include "SnazBattleRules.h"

class ASnazController;
class USceneComponent;
struct FSnazRig;

struct FSnazBattle
{
    static bool IsFriend(FName Stop);
    bool Begin(ASnazController* Controller,FName Stop);
    void Action(FName Id);
    void Tick(float Dt);
    void Pose(FSnazRig& Rig) const;
    const TCHAR* Name() const;
    const TCHAR* Special() const;
    const TCHAR* Victory() const;
    SnazDuel::FRound State;

    void AutoInput();
    void AutoFinish();

private:
    ASnazController* Game=nullptr;
    FName Target=NAME_None;
    FVector HeroMark=FVector::ZeroVector, RivalMark=FVector::ZeroVector;
    TWeakObjectPtr<USceneComponent> Ball, Volley, Spark;
    void Finish(bool bCaught);
    void Transition(SnazDuel::EPhase Previous);
    void Projectiles() const;
};
