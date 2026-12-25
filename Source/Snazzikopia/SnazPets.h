#pragma once

#include "CoreMinimal.h"
#include "SnazDog.h"
#include "SnazCat.h"
#include "SnazCompanions.h"
#include "SnazActingRules.h"
#include "SnazSweep.h"
#include "ProceduralMeshComponent.h"

class ASnazCity;
class ASnazController;
class ASnazPawn;
class USceneComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;
struct FSnazRig;

// Fleur, Molly, Ada and Spookerton. Each is either at home, keeping the marks
// and habits the story gives them, or out walking with Snazzica by the rules
// in SnazCompanions.h. They are cosmetic and never collide with anything.
class FSnazPets
{
public:
    static int32 Index(FName Kind);
    void SetTail(FName Kind,const TArray<FSnazPart>& Samples,USceneComponent* Limb);
    // Whether this pet should be drawn at all, wherever it is by now.
    bool Shown(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,float Dt);
    // False leaves the pose to the street cast: Spookerton at the golf course.
    bool Animate(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,float Dt,bool bVisible);
    // Moves Spookerton's mouth once the street cast has posed his head.
    void Speak(const FSnazRig& Rig) const;
    double Stroking() const { return FMath::Max(Dog.Scratch,Lap); }
    // On the couch beside her, where a hand reaches her without getting up.
    bool Cuddly(const ASnazPawn& Hero) const;
    bool Waiting() const { return bInvite && Dog.Waiting && !bPet; }
    void Request() { bPet=true; }
    FVector Head=FVector::ZeroVector;

    // For encounters. Stage may be called every frame with a moving mark. A
    // staged pet runs to it, faces Yaw (a world heading) and stays alert.
    // Pets who are not out with her ignore all of this.
    bool Following(FName Kind) const;
    // The closest of them on the ground within reach of her, if there is one.
    bool Nearby(const FVector& Feet,double Reach,FVector& Where) const;
    // Following, and in sight: not waiting out a drive, a ride or the bus.
    bool Beside(FName Kind) const { return Following(Kind) && (!Group.Hide || Lodged(Kind)); }
    // In a place of its own in her house, or on the way to it.
    bool Lodged(FName Kind) const;
    // Whether somebody is on that piece, or on the way up. The lens leaves it alone.
    bool Holds(const FIntVector& Cell) const;
    FVector Position(FName Kind) const;
    void Stage(FName Kind,FVector Mark,double Yaw);
    // The cats answer the bell even from home. Release sends them back.
    void Summon() { bDuel=true; }
    void Release();
    void Cheer(FName Kind);

private:
    // A cat's tail: a bending sweep whose skin is combed into overlapping
    // locks, with the colours running into each other along them.
    struct FBrush
    {
        TArray<FVector> Rest,Pose;
        double LastUpdate=-1.;
        void Comb(USceneComponent* Limb,const TArray<FSnazPart>& Samples,bool bLush);
        void Curl(USceneComponent* Limb,double Time,double Motion,bool bMolly,bool bNear);

    private:
        int32 Sides=0;
        double Round=1.; // how much of the locks' relief is left out of the light
        TArray<FVector2D> Circle;
        TArray<double> Reach; // the skin's distance from its sample
        TArray<FVector> Skin,Radial,Normals;
        TArray<FProcMeshTangent> Flow;
        void Bend();
    };
    FBrush Brushes[2];
    struct FStride
    {
        FVector At=FVector::ZeroVector;
        double Facing=0., Phase=0., Motion=0., Blocked=0.;
        bool bArrived=false,bLive=false;
        void Move(ASnazPawn& Hero,FVector Target,double Speed,double Dt,bool bDog);
    };
    FStride Walk[3];
    SnazCat::State Cats[2];
    SnazDog::State Dog;
    TWeakObjectPtr<USceneComponent> Toy;
    bool bPet=false,bInvite=false;
    double ToyRoll=0.;

    // One pose for the four-legged rigs, from either half of their lives.
    struct FPose
    {
        FVector At=FVector::ZeroVector;
        double Floor=0., Facing=0., Lift=0., Pitch=0., Roll=0., Low=0., Scale=1.;
        double Look=0., Glance=0., Lean=0., Nuzzle=0., Tail=0., TailLift=0.;
        double Phase=0., Motion=0., Gallop=0.;
        double Hug=0., Sit=0., Lie=0., Bow=0., Reach=0., Paw=0., Leap=0.;
        double Shut=0., Soft=0., Jaw=0., Pant=0., Flop=0.; // Soft: half-shut lids
        double Brow=0., Perk=0.; // Perk: ears forward
        double Curl=0.; // the tail, round to one side
        bool bPlanted=false;
    };
    void Pose(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,const FPose& P,double T,bool bDelivery);
    void Face(const FSnazRig& Rig,const FPose& P,double T,int32 Who) const;

    // What a conversation does to a pet: a mouth for its own line, and a head
    // that turns to whoever else has the floor.
    struct FHeed
    {
        SnazActing::FSpring Turn,Tip,Brow,Perk;
        double WantTurn=0., WantTip=0.;
        double Mouth=0., Hush=0.;
        bool bJudging=false;
        void Colour(FPose& P) const;
    } Heeds[SnazCompanions::Count];
    void Heed(const ASnazCity& City,const ASnazPawn& Hero,int32 Who,const FVector& At,double Facing,double Dt);

    // Where a pet last left a print. The next one falls a step further on.
    struct FTread
    {
        FVector Last=FVector::ZeroVector;
        bool bDown=false, bLeft=false;
    } Treads[SnazCompanions::Count];
    void Tread(ASnazCity& City,int32 Who,const FVector& At,bool bDown);
    void AtHome(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,double Dt,double T);
    void OutWalking(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,double Dt,double T,bool bSeen);

    // His travelling body. Rings run from the tail to the neck, blended
    // between the resting coil and her footsteps.
    struct FSerpent
    {
        FSnazSweep Mesh;
        TWeakObjectPtr<UProceduralMeshComponent> Skin;
        TArray<FVector> Coil,Pose;
        TArray<double> Back,Radii;
        double Uncoiled=0.;
        // After a yawn he holds his chin up, pleased with it.
        double Proud=0.;
        bool bRoom=true,bRested=false,bYawned=false;
        void Build(ASnazCity& City,USceneComponent* Limb);
    } Serpent;
    void Slither(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,double Dt,double T,bool bSeen);

    // Her house, as far as they are concerned: every place worth lying on,
    // worked out again whenever she changes something.
    void Furnish(ASnazCity& City,ASnazPawn& Hero,ASnazController& PC);
    void Homely(ASnazCity& City,ASnazPawn& Hero,ASnazController& PC,double Dt);
    int32 Counted=-1;
    uint32 Seating=0;
    bool bThanked[SnazCompanions::Count]={}, bBlinked[SnazCompanions::Count]={}, bCrowded=false, bWarm=false;
    double Fondle=0., Lap=0., Keen=0.;

    // Paper hearts, from the pets and only when they mean it.
    struct FHeart
    {
        TWeakObjectPtr<USceneComponent> Mesh;
        FVector At=FVector::ZeroVector;
        double Age=100., Way=1.;
    } Hearts[5];
    int32 NextHeart=0;
    double Fluttered=0.;
    void Love(ASnazCity& City,FVector At);
    void Flutter(ASnazPawn& Hero,double Dt);

    // After the finale the cats see her off from the tree and take the train.
    // They are sitting at the gate of the lot when she gets there.
    enum class ETrain { None, Waving, Aboard, Waiting } Train=ETrain::None;
    double Trip=0.;
    bool bTold=false;
    int32 WasProgress=-1;
    void Ride(ASnazCity& City,ASnazPawn& Hero,ASnazController& PC,double Dt);

    // At the gate of the lot nobody else is talking, so the lens lines all of
    // them up around her. Whoever's mark is under something she built takes
    // the nearest free one in the picture. Without one they would be left
    // wherever they were, behind her more often than not.
    double Posing=0.;
    void LineUp(const ASnazCity& City,const ASnazPawn& Hero,const ASnazController& PC,double Dt);

    SnazCompanions::Pack Group;
    uint8 Stepped=0; // which pets have been posed since the last step
    bool bOut[SnazCompanions::Count]={};
    double Unposed[SnazCompanions::Count]={};
    double SinceHug=1000., Calling=0., Asking=0., Shy=0., Settling=0., Aside=0.;
    FVector Home[SnazCompanions::Count]={};
    bool bRelease=false,bDuel=false;
    bool bSaid[SnazCompanions::Count]={}; // each introduction is news once
    static bool Away(const ASnazCity& City,const ASnazPawn& Hero);
    void Tick(ASnazCity& City,ASnazPawn& Hero,int32 Who,double Dt);
    bool Invited(const ASnazCity& City,const FVector& Feet,const FSnazRig& Rig,int32 Who) const;
    static bool OnScreen(const ASnazPawn& Hero,const FVector& At);

    // They dress like her: earmuffs, a stage bow or a bow tie, one thing each
    // from src/accessories.js. What it is follows from what she is wearing, so
    // there is nothing to save and nobody can end up in last week's.
    static constexpr int32 Unseen=-2;
    struct FWear
    {
        TWeakObjectPtr<UStaticMeshComponent> Piece;
        int32 On=INDEX_NONE;
        double Age=100.; // since it was popped on, or below zero while waiting for a turn
    } Worn[SnazCompanions::Count];
    int32 Suit=Unseen, Changes=0;
    double Remark=0.;
    void Dress(ASnazCity& City,const FSnazRig& Rig,int32 Who,double Dt);
    void Admire(const ASnazPawn& Hero,double Dt);

    struct FSparkle
    {
        TWeakObjectPtr<USceneComponent> Mesh;
        int32 Seen=0;
        double Age=1.;
        bool bNose=false; // a small one, off the end of a sneeze
    } Sparkles[SnazCompanions::Count];
    void Sparkle(ASnazCity& City,int32 Who,FVector At,double Dt);
    int32 Sneezed[SnazCompanions::Count]={};
    double Grow[SnazCompanions::Count]={1.,1.,1.,1.};
};
