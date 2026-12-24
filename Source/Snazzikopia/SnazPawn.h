#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SaveGame.h"
#include "SnazDrive.h"
#include "SnazPawn.generated.h"

class ASnazCity;
class UCameraComponent;
class USceneComponent;

USTRUCT()
struct FSnazPiece
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    FIntVector Cell = FIntVector::ZeroValue;

    UPROPERTY(SaveGame)
    FName Id = NAME_None;

    UPROPERTY(SaveGame)
    int32 Turn = 0;
};

UCLASS()
class SNAZZIKOPIA_API USnazBuildSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    int32 Version = 1;

    UPROPERTY(SaveGame)
    int64 Revision = 0;

    UPROPERTY(SaveGame)
    TArray<FSnazPiece> Pieces;

    UPROPERTY(SaveGame)
    FName Selected = NAME_None;

    UPROPERTY(SaveGame)
    int32 QuarterTurns = 0;
};

/** Snazzica's movement and the shared build grid. Actor origin is at her feet, in cm. */
UCLASS()
class SNAZZIKOPIA_API ASnazPawn : public APawn
{
    GENERATED_BODY()

public:
    ASnazPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    void SetCity(ASnazCity* InCity, bool bLoadBuilds=true);
    void SetMoveInput(FVector2D RightForward, float Rise, bool bRun);
    void MoveTo(FVector Feet);
    void CancelMove();
    bool PetCanStand(FVector Feet) const { return City && !Blocked(Feet); }
    void TeleportToSpot(FVector Feet);
    void Jump();
    void ToggleFlight();
    void RotateView(int32 Steps);
    void Zoom(float WheelDelta);
    void SetOpening(bool bEnabled);
    void SetGolfCamera(bool bEnabled, FVector Center);
    void SetLotView(bool bEnabled, FVector Center=FVector::ZeroVector, float Span=3000.f);
    void SetRacing(bool bEnabled);
    void SetRideView(bool bEnabled);
    int32 CountNear(FVector Center, double Range) const;
    void SaveIfDirty();
    FVector GetCameraLocation() const;
    FVector CursorGround() const;

    void SetBuilding(bool bEnabled);
    void Select(FName Id);
    void RotateBlock();
    void Place();
    bool PlaceAt(const FSnazPiece& Candidate, bool bPartner=false);
    void Erase();
    // The guest has an independent cursor and selection. Both builders edit
    // the same cells, undo stack and save. Lot bounds include both endpoints.
    bool GuestTarget(FVector2D ScreenPos, FName PieceId, int32 Turn, FIntVector& Cell,
        FIntVector& EraseAt, bool& bPlaceOK, bool& bEraseOK) const;
    bool GuestErase(FIntVector Cell);
    bool InLot(const FSnazPiece& Piece, FIntPoint Min, FIntPoint Max) const;
    int32 CountLot(FIntPoint Min, FIntPoint Max) const;
    float LotFloor(FVector Feet) const;
    void Undo();
    void Redo();
    void ResetBuilds();
    bool Save();
    bool Load();

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> Camera;

    bool bInputEnabled = true;
    float IntroTime = 0.f;
    bool bPadCursor = false;
    bool bDriving = false;
    bool bEnclosed = false;
    bool bHandbrake = false;
    FSnazDrive Drive;
    bool StreetBlocked(FVector Feet, float Radius, float Height) const;
    double StreetSpeed() const { return Motion.Size2D(); }
    FVector2D PadCursor = FVector2D::ZeroVector;
    bool bOverHUD = false;
    bool bErasePreview = false;
    bool bBuilding = false;
    bool bFlying = false;
    bool bMoving = false;
    bool bGrounded = true;
    bool bCanPlace = false;
    bool bCanErase = false;
    FName Selected = NAME_None;
    int32 QuarterTurns = 0;
    int32 Count = 0;
    FVector Target = FVector::ZeroVector;

private:
    UPROPERTY(Transient)
    TObjectPtr<ASnazCity> City;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> Ghost;

    // The camera is absolute, independent of Snazzica's facing.
    float DesiredYaw = -45.f;
    float ViewYaw = -45.f;
    float ViewPitch = -37.f;
    float DesiredWidth = 2400.f;
    FVector Focus = FVector::ZeroVector;
    bool bOpening = false;
    bool bGolfCamera = false;
    bool bLeavingPortrait = false;
    bool bRacing = false;
    bool bRideView = false;
    FVector GolfCenter = FVector::ZeroVector;
    bool bLotView = false;
    FVector LotCenter = FVector::ZeroVector;
    float LotSpan = 3000.f;
    float LotYaw = 0.f;
    float LotZoom = 1.f;
    void UpdateCamera(float Dt, bool bSnap);
    bool CursorRay(FVector& Origin, FVector& Direction, double& Distance,
        const FVector2D* ScreenPos=nullptr) const;

    FVector2D MoveInput = FVector2D::ZeroVector;
    float VerticalInput = 0.f;
    bool bRunning = false;
    FVector Motion = FVector::ZeroVector;
    TArray<FVector> Path;
    int32 Waypoint = 0;
    float StuckTime = 0.f;
    float JumpBuffer = 0.f;
    float Coyote = 0.f;
    double StepDistance = 0.0;
    void Simulate(float Dt);
    bool Blocked(FVector Feet) const;
    void StepSideways(FVector& Feet, FVector Delta) const;
    bool StepVertical(FVector& Feet, double Delta) const;

    struct FPlaced
    {
        FSnazPiece Data;
        TWeakObjectPtr<USceneComponent> Root;
        TArray<FBox> Bounds;
        bool bSolid = false;
        int32 Levels = 2;
    };
    struct FEdit
    {
        bool bAdd = false;
        TArray<FSnazPiece> Pieces;
    };
    TMap<FIntVector, FPlaced> Pieces;
    TArray<FEdit> UndoHistory;
    TArray<FEdit> RedoHistory;
    FIntVector PlaceCell = FIntVector::ZeroValue;
    FIntVector EraseCell = FIntVector::ZeroValue;
    FSnazPiece Preview;
    void ClearGhost();
    bool TraceTarget(const FVector2D* ScreenPos, FSnazPiece& Candidate,
        FIntVector& EraseAt, bool& bHit) const;
    void RefreshTarget();
    bool ValidPiece(const FSnazPiece& Piece, bool bCheckPlayer) const;
    bool ResolvePlacement(const FSnazPiece& Candidate, FEdit* Result) const;
    bool FreeCell(const FSnazPiece& Piece) const;
    void SpawnPiece(const FSnazPiece& Piece);
    void DestroyPiece(const FIntVector& Cell);
    void ClearPieces();
    void Commit(FEdit Edit);
    void Rewind(TArray<FEdit>& From, TArray<FEdit>& To, bool bReverse);

    int64 Revision = 0;
    bool bDirty = false;
    bool bTemporary = false;
    float SaveDelay = 0.f;
    bool WriteSave(bool bManual);
    bool ReadSave(bool bManual);
    bool ValidSave(const USnazBuildSave* Snapshot) const;
};
