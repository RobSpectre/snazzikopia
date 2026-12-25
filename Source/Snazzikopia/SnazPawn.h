#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SaveGame.h"
#include "SnazDrive.h"
#include "SnazStride.h"
#include "SnazPawn.generated.h"

class ASnazCity;
struct FSnazBlock;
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

    // Zero is the authored paint and the way it always looked. Older builds
    // have neither number, and a wrong one becomes zero when it is loaded.
    UPROPERTY(SaveGame)
    uint8 Dye = 0;

    UPROPERTY(SaveGame)
    uint8 State = 0;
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

    // The nine pieces on her number keys. Empty is the usual set.
    UPROPERTY(SaveGame)
    TArray<FName> Belt;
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
    // The same for the four of them, who also leave Rob some room.
    bool PawsFit(FVector Feet) const;
    bool KeepsOldBuilds() const;
    void TeleportToSpot(FVector Feet);
    void Jump();
    void ToggleFlight();
    // She takes a seat facing Yaw. Any movement stands her up at a free spot.
    bool SitAt(FVector Seat, double Yaw);
    void StandUp();
    bool bSitting = false;
    // Down on the cushion, no longer on her way to it. The seated pose starts here.
    bool OnSeat() const { return bSitting && Seat.Time >= .16f; }
    // The cushion she has, while bSitting.
    FVector SeatMiddle() const { return Seat.To; }
    void RotateView(int32 Steps);
    void Zoom(float WheelDelta);
    // The width she asked for, which the camera may still be moving to.
    float ViewWidth() const { return DesiredWidth; }
    void SetOpening(bool bEnabled);
    void SetGolfCamera(bool bEnabled, FVector Center);
    void SetLotView(bool bEnabled, FVector Center=FVector::ZeroVector, float Span=3000.f);
    bool OnLotView() const { return bLotView; }
    void SetRacing(bool bEnabled);
    void SetRideView(bool bEnabled);
    int32 CountNear(FVector Center, double Range) const;
    void SaveIfDirty();
    // SnazShelf.cpp reads and fills the nine. A new set is saved like a build.
    const TArray<FName>& GetBelt() const { return Belt; }
    void SetBelt(TArray<FName> Nine) { Belt = MoveTemp(Nine); bDirty = true; SaveDelay = 1.5f; }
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
    int32 CountKind(TConstArrayView<FName> Ids, FIntPoint Min, FIntPoint Max) const;
    // Give a placed piece another colour or state. Not a step to undo.
    bool Restyle(FIntVector Cell, uint8 Dye, uint8 State);
    const FSnazPiece* PieceAt(FIntVector Cell) const;
    USceneComponent* PieceRoot(FIntVector Cell) const;
    // Its size when nothing is hopping.
    FVector PieceSize(FIntVector Cell) const;
    // Nothing stands in the metre above a piece.
    bool Clear(FIntVector Cell) const;
    // The piece under her cursor, on foot or while building.
    bool Pointed(FIntVector& Cell) const;
    // On her way to somewhere she was sent.
    bool Walking() const { return Path.IsValidIndex(Waypoint); }
    float LotFloor(FVector Feet) const;
    // A few words for the tag beside the cursor: why the piece cannot go
    // here, or how much she is drawing. Empty most of the time.
    FString Refusal, BrushNote;
    // Take the piece under the cursor in hand, with its colour and turn.
    void Pick();
    // The colour that goes with the piece in hand, 0 for its own paint.
    uint8 HandDye() const { return Selected==DyedId ? DyeInHand : 0; }
    // The button that just called Place or Erase is held down or let go. Pulled
    // far enough it draws a row or a floor, which lands when it is let go.
    void BrushHeld(bool bDown);
    bool Dragging() const { return Drag.bDrawing; }
    void DropBrush();
    // The middle of a piece's base as it is drawn. It rests on whatever is
    // under it, so a candle on a table is lower than its cell.
    FVector Drawn(FIntVector Cell) const;
    // The room the piece in hand would take, so that the HUD can outline it
    // when a building hides it. False when there is nothing to show.
    bool GhostRoom(FBox& Room, bool& bStop) const;
    bool Smoke(class ASnazController& Game);
    // The one place that decides which of her pieces are drawn right now.
    void ShowPieces();
    // Heads the lens must see while a scene is staged. Empty otherwise.
    TArray<FVector> StagePoints;
    // Put everybody in a good spot for the conversation at Place and cut to
    // them. The camera does this by itself as soon as a talk is on screen.
    void StageTalk(FName Place);
    // Where Rob stands at the gate, from the question until she walks away.
    // With bTalking only while they talk there.
    bool RobAt(FVector& Feet, bool bTalking=false) const;
    // A close look at something small, for a moment, if nothing else is going
    // on. The first step she takes ends it.
    void Peek(FVector At, float Width = 420.f, float Seconds = 2.f);
    bool Peeking() const;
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
    // The close-up in progress and how far back the street lets it stand.
    struct FStage
    {
        FName Scene;
        FVector Focus = FVector::ZeroVector;
        double Width = 0., Height = 0., Limit = 0., Distance = 0.;
    };
    FStage Stage;
    // The conversation on screen, and who stands where. See SnazCamera.cpp.
    TSharedPtr<struct FSnazScene> Scene;
    FName OnStage() const;
    void Watch(FVector Left, FVector Right);
    void MeetRob(bool bCoffee);
    void TickRob(float Dt);
    void TakeDetail(float Dt);
    double StandBack(FName Scene, FVector Middle, FRotator Angle, double Width, double Near,
        FVector Left, FVector Right, float Blend);
    void LeaveStage();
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
    // The seat, where she came from, and the short hop between the two.
    struct FSeat
    {
        FVector From = FVector::ZeroVector, To = FVector::ZeroVector, Entry = FVector::ZeroVector;
        double Yaw = 0., FromYaw = 0.;
        float Time = 0.f;
        bool bHeld = false, bRising = false;
    };
    FSeat Seat;
    bool TickSeat(float Dt);
    // Blocked() is where anybody can stand. She may also fly over the water.
    bool Barred(FVector Feet) const;
    FVector Around(FVector Feet, FVector Way, float Dt);
    // The friends on the street take up room as well, at least for her.
    TArray<FVector2D, TInlineAllocator<8>> Company() const;
    SnazStride::Memory Detour;
    FBox2D Harbour = FBox2D(ForceInit);
    // Land is asked for over the river, so she glides to this spot by herself.
    bool bHoming = false;
    FVector Shore = FVector::ZeroVector;
    float HomingStuck = 0.f, EdgeNote = 0.f, PuffRest = 0.f;
    // A long car that can neither turn nor pull away rolls straight out.
    float Wedged = 0.f, Rolling = 0.f;
    double RollSide = 0.;
    bool RollOut(float Dt, FVector& Feet, FVector Direction);
    bool FindShore();
    void GlideHome(float Dt);
    // A soft spot under her while she flies, on the ground or on a roof.
    // Over the water it is a pale ring instead, because dark dots would drown.
    TWeakObjectPtr<USceneComponent> Shadow, Ripple;
    void Shade();
    bool WayOut(FVector Way, FVector& Feet) const;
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
        // Everything it takes up, and how far below its cell it is drawn.
        FBox Hull = FBox(ForceInit);
        double Drop = 0.;
        bool bWall = false; // as wide and tall as its cell
        bool bPane = false; // a window or a fence, whose gaps count as well
        bool bLift = false, bHidden = false;
        double HideUntil = 0.;
        FVector Size = FVector::OneVector; // the scale it is drawn at, at rest
    };
    struct FEdit
    {
        bool bAdd = false;
        TArray<FSnazPiece> Pieces;
        // Paint: Pieces is how they look after it and Before how they did.
        bool bSwap = false;
        TArray<FSnazPiece> Before;
        uint32 Serial = 0;
    };
    TMap<FIntVector, FPlaced> Pieces;
    // Pulling the button. Nothing lands before it is let go.
    struct FDrag
    {
        bool bReady = false, bHeld = false, bMoved = false, bDrawing = false, bErase = false, bPaint = false, bPad = false;
        uint32 Serial = 0;            // the edit the press made, 0 for none
        FIntVector Anchor = FIntVector::ZeroValue;
        FSnazPiece Piece;
        FVector2D Press = FVector2D::ZeroVector, Last = FVector2D::ZeroVector;
        FVector From = FVector::ZeroVector;
        FIntPoint Far = FIntPoint::ZeroValue;
        TArray<FSnazPiece> Cells;
    };
    FDrag Drag;
    uint32 Serials = 0;
    int32 Singles = 0;                // pieces laid one by one
    UPROPERTY(Transient)
    TObjectPtr<class UInstancedStaticMeshComponent> Draft;
    TArray<FIntVector> Doomed;        // red while a pull would erase them
    // Twelve bright edges around the piece that is about to go or be painted.
    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> Frame;
    FIntVector Marked = FIntVector::ZeroValue;
    int32 Mark = 0;                   // 0 nothing, 1 red, 2 and up a dye
    FName DyedId, LastPiece;
    uint8 DyeInHand = 0;
    // What has just been set down hops into place, a little after its neighbour.
    struct FLanding { TWeakObjectPtr<USceneComponent> Root; FVector Size; double At = 0.; };
    TArray<FLanding> Landings;
    // Counts every change to the pieces, for whoever keeps an answer.
    uint32 Built = 0;
    struct FView
    {
        uint32 Built = 0, Mode = 0;
        FVector Feet = FVector(1.e9), Guest = FVector::ZeroVector, Way = FVector::ZeroVector, Points = FVector::ZeroVector, Aim = FVector::ZeroVector;
    };
    FView Seen;
    // One for each builder: under a roof, since when, and on which floor.
    struct FIndoors { bool bUnder = false; FIntVector Cell = FIntVector(MAX_int32); double Until = 0., Floor = 0.; };
    FIndoors Indoors[2];
    bool bHolding = false;
    // Where the cursor last pointed while she builds. What is near it stays.
    bool bAimed = false;
    FVector AimFrom = FVector::ZeroVector, AimWay = FVector::ZeroVector;
    FString Reason;
    FSnazPiece ReasonFor, SlidFrom;
    uint32 ReasonBuilt = 0;
    double ReasonAt = 0.;
    uint32 SlidBuilt = 0;
    double SlidAt = 0.;
    FIntPoint Slid = FIntPoint::ZeroValue;
    bool bSlid = false, bRedGhost = false;
    TArray<TPair<FBox,FString>> Landmarks;
    FVector2D CursorSpot() const;
    bool PlaneSpot(double Z, FVector& Spot) const;
    void PullBrush();
    void Spread(FIntPoint Far);
    void MergeInto(uint32 Serial);
    void DropDraft();
    bool Paint(FIntVector Cell, uint8 Dye);
    double Settle(const FSnazPiece& Piece, const FSnazBlock& Block) const;
    void Resettle(FIntVector From);
    void Highlight(FIntVector Cell, int32 Kind);
    FString Why(const FSnazPiece& Piece);
    bool SlideKit(FSnazPiece& Candidate);
    void Land(FIntVector Cell, double Delay);
    void HideStage(double Now);
    TArray<FEdit> UndoHistory;
    TArray<FEdit> RedoHistory;
    TArray<FName> Belt;
    bool bLeftFoot = false;
    double PrintDistance = 0.;
    FIntVector PlaceCell = FIntVector::ZeroValue;
    FIntVector EraseCell = FIntVector::ZeroValue;
    FSnazPiece Preview;
    void ClearGhost();
    bool TraceTarget(const FVector2D* ScreenPos, FSnazPiece& Candidate,
        FIntVector& EraseAt, bool& bHit) const;
    void RefreshTarget();
    bool ValidPiece(const FSnazPiece& Piece, bool bCheckPlayer, bool bNew = true) const;
    bool ResolvePlacement(const FSnazPiece& Candidate, FEdit* Result) const;
    bool FreeCell(const FSnazPiece& Piece) const;
    void SpawnPiece(const FSnazPiece& Piece);
    void DestroyPiece(const FIntVector& Cell);
    void ClearPieces();
    bool Commit(FEdit Edit);
    void Rewind(TArray<FEdit>& From, TArray<FEdit>& To, bool bReverse);

    int64 Revision = 0;
    bool bDirty = false;
    bool bTemporary = false;
    float SaveDelay = 0.f;
    bool WriteSave(bool bManual);
    bool ReadSave(bool bManual);
    bool ValidSave(const USnazBuildSave* Snapshot) const;
};
