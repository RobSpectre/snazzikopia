#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SnazTracks.h"
#include "SnazCity.generated.h"

class ASnazPawn;
class UMaterialInterface;
class USoundBase;
class USceneComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class FJsonObject;
class FSnazPets;
struct FStreamableHandle;

// All runtime positions and dimensions use Unreal centimetres, with X pointing north.
struct FSnazPart
{
    FVector Center, Size;
    FColor Color;
    bool bGlow;
    uint8 Shape = 0; // cell, ellipsoid, tube, rounded cuboid, cone, swept lock (tip +Y)
    FQuat Rotation = FQuat::Identity;
    bool bPrint = false; // painted on a backing, so only its -X face is made
    FSnazPart(FVector InCenter, FVector InSize, FColor InColor, bool InGlow=false)
        : Center(InCenter), Size(InSize), Color(InColor), bGlow(InGlow) {}
};

struct FSnazKitMember
{
    FName Id;
    FIntVector Offset;
    int32 Turn;
};

struct FSnazBlock
{
    FName Id;
    FString Name, Category;
    FColor Color;
    bool bSolid = true;
    TArray<FSnazPart> Parts;
    float Height = 100.f;
    // Only catalog kits have members. Saves contain ordinary individual pieces.
    TArray<FSnazKitMember> Members;
    // A sculpt from Cast.bin in place of the parts, which stay the collision,
    // the ghost and the fallback. Alt is what it looks like in state 1.
    FName Mesh, Alt;
    FVector MeshAt = FVector::ZeroVector;
    float MeshScale = 1.f;
    // What it does when somebody touches it. See SnazHouseRules.h.
    FName Use;
    float Seat = 50.f;
    FString Line;
    // The paint a dye replaces, and the light it gives when it is on.
    FColor Key = FColor::Black, Shine = FColor::Black;
    float ShineRange = 0.f, ShineHeight = 0.f;
    bool bKeepsake = false;
};

struct FSnazPlace
{
    FName Id;
    FString Name, Description, Act;
    FVector Position = FVector::ZeroVector;
};

struct FSnazAttraction
{
    FName Id, Kind, Group;
    FString Name;
    FVector Position, SeatOffset;
    TArray<FVector> Circuit;
    TArray<double> Arc;
};

// A posable character as authored: a sculpted mesh per joint, or parts where
// a joint has none. Pedestrians and Rob are kept here for their own systems.
struct FSnazFigure
{
    struct FJoint
    {
        FName Id, Mesh, Parent;
        FVector Pivot = FVector::ZeroVector;
        TArray<FSnazPart> Parts;
    };
    FName Id;
    FString Name, Line;
    TArray<FJoint> Joints;
};

namespace SnazData
{
    // One row of `walkers`, `staff`, `rigs` or `partner` in City.json.
    FSnazFigure Figure(const TSharedPtr<FJsonObject>& Row);
}

struct FSnazRig
{
    USceneComponent* Base = nullptr;
    TMap<FName, USceneComponent*> Joints;
    // Rest offset of each joint from what it hangs on: the rig base, or the
    // head for ears, eyelids and the like.
    TMap<FName, FVector> Pivots;
    FName Kind, Stop;
    FVector Anchor = FVector::ZeroVector;
    float Phase = 0.f;
    int32 Unlock = 0;
};

UCLASS()
class SNAZZIKOPIA_API ASnazCity : public AActor
{
    GENERATED_BODY()

public:
    ASnazCity();
    bool Generate(ASnazPawn* Player);
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    const FSnazBlock* FindBlock(FName Id) const;
    const FSnazPlace* FindPlace(FName Id) const;
    TArray<FSnazBlock> Blocks;
    TArray<FSnazPlace> Places, Race;
    TArray<FSnazAttraction> Attractions;
    TArray<FVector> Track;
    TArray<double> Speeds, Arc, Banks;
    FVector PointOnTrack(double Distance) const;
    FVector SeatAt(int32 Index) const;
    bool bOnRide = false, bHidePassenger = false, bSeated = false;
    float ShowTime = -1.f;
    TArray<FBox2D> Land;
    FVector Golf = FVector::ZeroVector;
    TMap<FName, TArray<FString>> Script;
    struct FCaption { double Start; FString Text; };
    TMap<FName, TArray<FCaption>> Captions;
    TMap<FName, FString> TrackTitles;
    TArray<FName> Date;
    TArray<FString> Tasks;
    int32 Progress = 0;
    FName Performing;
    FName Talking;
    bool bAdaPortrait = false;
    bool FramingAda() const
    {
        return bAdaPortrait && Progress>=5 && Talking==TEXT("coney") && AdaHead().Z>10.;
    }
    // A close-up through an orthographic lens: the middle of the picture, its
    // size in centimetres and the ground the two actors stand on.
    struct FCloseUp
    {
        FVector Focus;
        FRotator Angle;
        double Width, Height;
        FVector Left, Right;
        // How far from the focus the lens must be for the bottom edge of the
        // picture to rest on the ground. Any nearer and it slices the street.
        double Footing() const;
    };
    // The distance for a close-up, from Near up to its footing, that brings
    // nothing new in front of the actors. Tall scenery in the way is cut out
    // until EndCloseUp. Low things and player builds hold the lens back.
    double StandBack(const FCloseUp& View, double Near, TConstArrayView<FBox> Built);
    void EndCloseUp();
    bool IsLand(FVector Feet) const;
    bool IsBlocked(FVector Feet, float Radius, float Height) const;
    void Notify(const FString& Text);
    void Sound(FName Id);
    // Skip leaves out the first seconds of a recording that starts slowly.
    void Sound(FName Id, float Pitch, float Gain, float Skip=0.f);
    void RailSound(float Speed);
    FIntVector GeometryTotals() const;
    USceneComponent* MakeBlock(FName Id, FVector BottomCenter, int32 QuarterTurns, bool bGhost=false,
        uint8 Dye=0, uint8 State=0);
    // Paint and switch a piece that already stands. Copies still share a mesh.
    void Dress(USceneComponent* Piece, const FSnazBlock& Block, uint8 Dye, uint8 State) const;
    void RemoveBlock(USceneComponent* Component);
    // Equal part lists share one mesh, so repeated wheels, blocks and
    // passers-by are instanced by the renderer.
    USceneComponent* Prop(const TArray<FSnazPart>& Parts, FVector Origin, bool bSky=false, bool bMarquee=false);
    // A movable copy of a sculpted mesh, or nullptr when Cast.bin has none.
    UStaticMeshComponent* Sculpt(FName Id, FVector Origin);
    // Lamps of placed pieces share the budget of the street lamps. A slot is
    // INDEX_NONE when the house has enough of them, and then the piece only glows.
    int32 HouseLamp(FVector At, FLinearColor Color, float Radius, float Power);
    void DimHouseLamp(int32 Slot, float Power);
    void FreeHouseLamp(int32 Slot);
    // Footprints, wheel marks and the river are in SnazTracks.cpp and SnazWater.cpp.
    void Stamp(ETrack Kind, FVector Feet, double Yaw, bool bLeft=false);
    bool Soft(FVector Feet) const;
    // Who has the line on screen, so that their mouth moves and the rest listen.
    FString Speaking;
    // Feet on the skating rink glide.
    bool OnIce(FVector Feet) const;
    // Staff, crowd, birds and rink, for RunSmokeCheck. Leaves her where she was.
    bool SmokeLife();
    double SpokeAt = 0.;
    void Say(const FString& Speaker, const FString& Line);
    // Hang every joint of a figure on Base. Eyelids (`lids`) and faces for a
    // mood (`mood...`) start with
    // SetHiddenInGame(true), which showing and hiding the whole rig leaves
    // alone. Clear it for the length of a blink.
    void Assemble(const FSnazFigure& Figure, USceneComponent* Base,
        TMap<FName,USceneComponent*>& Joints, TMap<FName,FVector>& Pivots);
    TArray<FSnazFigure> Walkers;
    FSnazFigure Partner;
    void Celebrate(FVector Origin, float Size=1.f);
    bool CanPetAda() const;
    FVector AdaHead() const;
    void PetAda();
    bool HasSong(FName Id) const;
    void Song(FName Id);
    void Encore();
    FString TrackLabel() const;
    void SetMuted(bool bMuted);
    bool bSilent = false;
    bool bOpening = true;
    void Narrate(FName Stop);
    bool Narrating() const;
    // Somebody is playing the piano, so the band sits back for a moment.
    void HoldMusic(float Seconds) { MusicHeld=Seconds; }
    float MusicHeld=0.f;
    UPROPERTY(Transient)
    TObjectPtr<class UAudioComponent> Voice;

private:
    friend class FSnazShop;
    friend class ASnazController; // the capture tours look for their subjects
    friend class ASnazPawn; // close-ups put the pets on their marks
    friend struct FSnazBattle;
    friend class FSnazActivities;
    friend struct FSnazOverlay;
    friend struct FSnazStreetPeople;
    friend struct FSnazEvening;
    friend struct FSnazHouse;
    friend struct FSnazStaff;
    friend struct FSnazCrowd;
    friend struct FSnazStreetLife;
    friend struct FSnazRink;
    friend struct FSnazShore;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY(Transient)
    TObjectPtr<ASnazPawn> Hero;
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<USoundBase>> Audio;
    UPROPERTY(Transient)
    TObjectPtr<class UAudioComponent> Music;
    UPROPERTY(Transient)
    TObjectPtr<class UAudioComponent> OutgoingMusic;
    UPROPERTY(Transient)
    TObjectPtr<class UAudioComponent> Chain;
    UPROPERTY(Transient)
    TObjectPtr<class UAudioComponent> Coasting;
    TArray<TWeakObjectPtr<UAudioComponent>> OneShots;
    TMap<FName, FString> MusicPaths;
    TSet<FName> NextSideB;
    TSharedPtr<FStreamableHandle> MusicLoad;
    FName RequestedCue, NowPlaying, LoadingTrack, ActiveTrack;
    float CueDelay = 0.f;
    float MusicGain = .32f;
    bool bMuteApplied = false;
    void TickAudio(float Dt);
    void CancelMusicLoad();
    FName TrackFor(FName Cue) const;

    TMap<FIntPoint,TArray<FBox>> Obstacles;
    struct FSpin
    {
        USceneComponent* Node; float Speed; FName Axis; FVector Origin; int32 Route;
        // Whatever hangs on it, to ask whether anybody can see it turn, and
        // its place in the round of updates, shared with its own cars.
        TWeakObjectPtr<UPrimitiveComponent> Face=nullptr;
        int32 Turn=0;
        TSharedPtr<struct FSnazVoyage> Voyage=nullptr; // the line a "path" group follows, SnazMotion.h
    };
    TMap<FName,USceneComponent*> Pivots;
    TArray<FSpin> Wheels;
    TArray<FSnazRig> Rigs;
    TSharedPtr<FSnazPets> Pets;
    // Scenery the camera can cut away. Waist-high (bLow) slices only step
    // aside for a close-up. Street tiles name a block, whose one
    // merged mesh is drawn until any of its tiles has to step aside.
    // Host is the slice a wreath hangs on. They come and go together.
    struct FSlice { USceneComponent* Mesh; FBox Bounds; int32 Block=INDEX_NONE; bool bCut=false, bStaged=false, bLow=false; int32 Host=INDEX_NONE; };
    TArray<FSlice> Slices;
    // Everything above shin height, part by part. A tall part names the slice
    // that can take it out of a close-up. Benches and the like are props,
    // which look at home in the foreground, so they are not bStreet.
    struct FBlocker { FBox3f Box; int32 Slice=INDEX_NONE; bool bStreet=true; };
    TArray<FBlocker> Blockers;
    static constexpr double Shin=40., Waist=90.;
    struct FBlock { USceneComponent* Mesh=nullptr; bool bSplit=false; };
    TArray<FBlock> CityBlocks;
    void Cutaway(FVector Feet, FVector CameraPos);
    // Finds out once what hangs on what. See SnazCutawayRules.h.
    TSharedPtr<struct FSnazAside> Aside;
    void Survey();
    UPROPERTY(Transient)
    TMap<uint64, TObjectPtr<UStaticMesh>> PropMeshes;
    UStaticMeshComponent* Place(UStaticMesh* Mesh, FVector Origin, bool bStill=false);
    void LoadProps(const TSharedPtr<FJsonObject>& Data);
    TArray<UPointLightComponent*> Lamps;
    // LightOrder keeps positions in Lamps, so nothing is ever taken out of it.
    // Free places are drawn again for the next piece.
    TArray<float> LampPower;
    TArray<int32> FreeLamps;
    int32 HouseLamps=0;
    UPointLightComponent* AddLamp(FVector At, FLinearColor Color, float Radius);
    TArray<int32> LightOrder;
    FVector LastLightFocus=FVector(0,0,-10000);
    float LampTimer=0.f;
    double Round=0.;
    TSharedPtr<class FSnazMoonlight,ESPMode::ThreadSafe> Moonlight;
    void UpdateLights(FVector Feet, float Dt);
    TArray<USceneComponent*> Flakes;
    TArray<USceneComponent*> Confetti;
    float Clock = 0.f, Burst = 0.f, BurstSize = 1.f;
    TSharedPtr<struct FSnazTracks> Prints;
    // Whoever stands around and reacts. Each sleeps where nobody can see it.
    TSharedPtr<struct FSnazStaff> Staff;
    TSharedPtr<struct FSnazCrowd> Crowd;
    TSharedPtr<struct FSnazStreetLife> Life;
    TSharedPtr<struct FSnazRink> Rink;
    TSharedPtr<struct FSnazShore> Shore;
    // Trees, snowmen and trash cans by mesh, for the ones that react.
    TArray<TPair<FName,TWeakObjectPtr<UStaticMeshComponent>>> Fixtures;
    void River();
    // Puffs from the grates and chimneys, see SnazSteam.cpp. SteamRoofs names
    // the slice each chimney stands on.
    void Steam(const TSharedPtr<FJsonObject>& Data);
    void BlowSteam(FVector Feet);
    UPROPERTY(Transient)
    TObjectPtr<class UProceduralMeshComponent> SteamPuffs;
    TArray<int32> SteamRoofs;
    FVector4 SteamKnows=FVector4(1.e9,0,0,0);
    void LoadCity(const TSharedPtr<FJsonObject>& Data);
    void Spin(const FSpin& Motion);
    void LoadActors(const TSharedPtr<FJsonObject>& Data);
    void Animate(FSnazRig& Rig, float Dt, bool bRefreshAll);
    void Illuminate(const TSharedPtr<FJsonObject>& Data);
    USceneComponent* Node(USceneComponent* Parent, FVector Offset);
};
