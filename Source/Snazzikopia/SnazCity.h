#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SnazCity.generated.h"

class ASnazPawn;
class UMaterialInterface;
class USoundBase;
class USceneComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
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

struct FSnazRig
{
    USceneComponent* Base = nullptr;
    TMap<FName, USceneComponent*> Joints;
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
    bool IsLand(FVector Feet) const;
    bool IsBlocked(FVector Feet, float Radius, float Height) const;
    void Notify(const FString& Text);
    void Sound(FName Id);
    void RailSound(float Speed);
    FIntVector GeometryTotals() const;
    USceneComponent* MakeBlock(FName Id, FVector BottomCenter, int32 QuarterTurns, bool bGhost=false);
    void RemoveBlock(USceneComponent* Component);
    USceneComponent* Prop(const TArray<FSnazPart>& Parts, FVector Origin, bool bSky=false, bool bMarquee=false);
    void Celebrate(FVector Origin);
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
    UPROPERTY(Transient)
    TObjectPtr<class UAudioComponent> Voice;

private:
    friend class FSnazShop;
    friend struct FSnazBattle;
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
    struct FSpin { USceneComponent* Node; float Speed; FName Axis; FVector Origin; int32 Route; };
    TMap<FName,USceneComponent*> Pivots;
    TArray<FSpin> Wheels;
    TArray<FSnazRig> Rigs;
    TSharedPtr<FSnazPets> Pets;
    struct FSlice { USceneComponent* Mesh; FBox Bounds; };
    TArray<FSlice> Slices;
    TArray<UPointLightComponent*> Lamps;
    TArray<int32> LightOrder;
    FVector LastLightFocus=FVector(0,0,-10000);
    float LampTimer=0.f;
    float RideTimer=0.f;
    void UpdateLights(FVector Feet, float Dt);
    TArray<USceneComponent*> Flakes;
    TArray<USceneComponent*> Confetti;
    float Clock = 0.f, Burst = 0.f;
    void LoadCity(const TSharedPtr<FJsonObject>& Data);
    void Spin(const FSpin& Motion);
    void LoadActors(const TSharedPtr<FJsonObject>& Data);
    void Animate(FSnazRig& Rig, float Dt, bool bRefreshAll);
    void Illuminate(const TSharedPtr<FJsonObject>& Data);
    USceneComponent* Node(USceneComponent* Parent, FVector Offset);
};
