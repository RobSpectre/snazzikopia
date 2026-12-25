#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "SnazBattleRules.h"

class ASnazController;
class USceneComponent;
struct FSnazRig;

struct FSnazBattle
{
    static bool IsFriend(FName Stop);
    static const TCHAR* PetName(int32 Who);
    static const TCHAR* Assist(int32 Who);
    static const TCHAR* Effect(int32 Who);
    bool Begin(ASnazController* Controller,FName Stop);
    void Action(FName Id,int32 Value=0);
    void Tick(float Dt);
    void Pose(FSnazRig& Rig) const;
    const TCHAR* Name() const;
    const TCHAR* Special() const;
    const TCHAR* Victory() const;
    // What the crowd says when the right pet meets the right rival.
    const TCHAR* Quip() const;
    // What the rival says while the opening card is up. The duel waits for her.
    const TCHAR* Challenge() const;
    bool Hailing() const { return bHail; }
    float SinceStart() const { return Clock; }
    FName Stop() const { return Target; }
    // Seconds since the last assist was called.
    float SinceCall() const { return Clock-CalledAt; }
    // The Snazziball has rocked three times and clicked shut.
    bool Caught() const;
    SnazDuel::FRound State;

    void AutoInput();
    void AutoFinish();

private:
    // Stars, rings and puffs are made once per battle, then recycled.
    struct FBit
    {
        TWeakObjectPtr<USceneComponent> Mesh;
        FVector At=FVector::ZeroVector, Speed=FVector::ZeroVector;
        float Age=1.f, Life=0.f, Size=1.f, Spin=0.f;
    };
    struct FBits { TArray<FBit> Pool; int32 Next=0; };
    // A pet's whole pose, turned about the middle of the body.
    struct FAct
    {
        FVector At=FVector::ZeroVector, Scale=FVector::OneVector;
        FRotator Turn=FRotator::ZeroRotator;
        double Reach=0., Stride=0., Beat=0., Nod=0., Shake=0.;
        bool bLive=false;
    };

    ASnazController* Game=nullptr;
    FName Target=NAME_None;
    FVector HeroMark=FVector::ZeroVector, RivalMark=FVector::ZeroVector;
    double Crown=150.;
    TWeakObjectPtr<USceneComponent> Ball, Volley, Spark, Orbit[3];
    FBits Stars, Rings, Puffs, Hearts;
    float Clock=0.f, CalledAt=-99.f, StruckAt=-99.f, Jolt=0.f, OnGuard=0.f;
    int32 Calls=0;
    bool bHail=false;

    void Muster();
    void StartPlaying();
    void Finish(bool bCaught);
    void Transition(SnazDuel::EPhase Previous,float Before);
    void Beats(float Before);
    void Impact(FVector At,float Power);
    void Throw(FBits& Bits,FVector At,FVector Speed,float Life,float Size,float Spin=0.f);
    void Burst(FVector At,int32 Count,float Power);
    void Drift(FBits& Bits,float Dt);
    void Projectiles() const;
    void Decorate() const;
    void Trophy(const USceneComponent& Arm) const;
    double Joy() const;
    FVector Mark(int32 Who) const;
    FVector Post() const;
    double Aim(int32 Who,double Intent=0.) const;
    FVector Mouth(const FAct& Ada) const;
    FAct Act(int32 Who) const;
    bool Dizzy() const;
};
