// Placing, erasing, undoing and saving what the player builds.
#include "SnazPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazHouseRules.h"
#include "SnazIntro.h"
#include "SnazMesh.h"
#include "SnazPaint.h"
#include "SnazPets.h"
#include "SnazPawnParts.h"
#include "SnazSave.h"

namespace
{
    // The bright edges of a ghost, and what they turn when it cannot stay.
    const FColor Edge(65,255,205), Stop(255,58,84);

    double Clock(const AActor& Who)
    {
        return Who.GetWorld() ? Who.GetWorld()->GetTimeSeconds() : 0.;
    }

    void Wash(USceneComponent* Piece, FColor Key, FColor Color)
    {
        auto* Skin = Cast<UPrimitiveComponent>(Piece);
        if (!Skin) return;
        const float Data[] = {Color.R/255.f, Color.G/255.f, Color.B/255.f, 1.f, Key.R/255.f, Key.G/255.f, Key.B/255.f};
        for (int32 I = 0; I < UE_ARRAY_COUNT(Data); ++I) Skin->SetCustomPrimitiveDataFloat(I + 1, Data[I]);
    }

    FString Many(int32 Count, const TCHAR* Verb)
    {
        return Count == 1 ? FString::Printf(TEXT("%s1 piece"), Verb) : FString::Printf(TEXT("%s%d pieces"), Verb, Count);
    }
}

int32 ASnazPawn::CountNear(FVector Center, double Range) const
{
    int32 Nearby = 0;
    for (const auto& Pair : Pieces)
        if (FVector::DistSquared2D(SnazMotion::Base(Pair.Key), Center) <= Range * Range)
            ++Nearby;
    return Nearby;
}

bool ASnazPawn::InLot(const FSnazPiece& Piece, FIntPoint Min, FIntPoint Max) const
{
    if (!City || Piece.Turn < 0 || Piece.Turn > 3) return false;
    const FSnazBlock* Block = City->FindBlock(Piece.Id);
    if (!Block) return false;
    if (Block->Members.IsEmpty()) return SnazMotion::Inside(Piece.Cell, Min, Max);
    for (const auto& Member : Block->Members)
        if (!SnazMotion::Inside(SnazMotion::KitPart(Piece, Member).Cell, Min, Max)) return false;
    return true;
}

int32 ASnazPawn::CountLot(FIntPoint Min, FIntPoint Max) const
{
    int32 Total = 0;
    for (const auto& Pair : Pieces)
        if (SnazMotion::Inside(Pair.Key, Min, Max)) ++Total;
    return Total;
}

int32 ASnazPawn::CountKind(TConstArrayView<FName> Ids, FIntPoint Min, FIntPoint Max) const
{
    int32 Total = 0;
    for (const auto& Pair : Pieces)
        if (SnazMotion::Inside(Pair.Key, Min, Max) && Ids.Contains(Pair.Value.Data.Id)) ++Total;
    return Total;
}

const FSnazPiece* ASnazPawn::PieceAt(FIntVector Cell) const
{
    const FPlaced* Placed = Pieces.Find(Cell);
    return Placed ? &Placed->Data : nullptr;
}

USceneComponent* ASnazPawn::PieceRoot(FIntVector Cell) const
{
    const FPlaced* Placed = Pieces.Find(Cell);
    return Placed ? Placed->Root.Get() : nullptr;
}

FVector ASnazPawn::PieceSize(FIntVector Cell) const
{
    const FPlaced* Placed = Pieces.Find(Cell);
    return Placed ? Placed->Size : FVector::OneVector;
}

bool ASnazPawn::Clear(FIntVector Cell) const
{
    const FPlaced* Placed = Pieces.Find(Cell);
    if (!Placed) return false;
    const FIntVector Top = Cell + FIntVector(0, 0, Placed->Levels);
    return !Pieces.Contains(Top) && !Pieces.Contains(Top + FIntVector(0, 0, 1));
}

bool ASnazPawn::Pointed(FIntVector& Cell) const
{
    if (bOverHUD || !City || City->Blocks.IsEmpty() || Pieces.IsEmpty()) return false;
    if (bBuilding)
    {
        // Already looked up for the outline this frame.
        Cell = EraseCell;
        return bCanErase;
    }
    FSnazPiece Any;
    Any.Id = City->Blocks[0].Id;
    bool bHit = false;
    return TraceTarget(nullptr, Any, Cell, bHit) && bHit;
}

bool ASnazPawn::Restyle(FIntVector Cell, uint8 Dye, uint8 State)
{
    FPlaced* Placed = Pieces.Find(Cell);
    const FSnazBlock* Block = Placed && City ? City->FindBlock(Placed->Data.Id) : nullptr;
    if (!Block) return false;
    if (Placed->Data.Dye == Dye && Placed->Data.State == State) return true;
    Placed->Data.Dye = Dye;
    Placed->Data.State = State;
    if (Mark && Marked == Cell)
    {
        Mark = 0;
        if (Frame) Frame->SetVisibility(false);
    }
    City->Dress(Placed->Root.Get(), *Block, Dye, State);
    if (ASnazController* PC = Cast<ASnazController>(GetController())) PC->House.Restyled(Placed->Data);
    bDirty = true;
    SaveDelay = 1.5f;
    return true;
}

void ASnazPawn::SetBuilding(bool bEnabled)
{
    DropBrush();
    bBuilding = bEnabled;
    CancelMove();
    RefreshTarget();
}

void ASnazPawn::Select(FName Id)
{
    if (!City || !City->FindBlock(Id)) return;
    Selected = Id;
    DyedId = NAME_None;
    Singles = FMath::Min(Singles, 0);
    SetBuilding(true);
    City->Sound(TEXT("select"));
}

void ASnazPawn::RotateBlock()
{
    if (!City || !bBuilding) return;
    QuarterTurns = (QuarterTurns + 1) % 4;
    City->Sound(TEXT("rotate"));
    RefreshTarget();
}

void ASnazPawn::Pick()
{
    FIntVector Cell;
    if (!City || !bInputEnabled || bDriving || Drag.bDrawing) return;
    const FPlaced* Placed = Pointed(Cell) ? Pieces.Find(Cell) : nullptr;
    if (!Placed)
    {
        City->Notify(TEXT("Point at a piece to take another one like it."));
        return;
    }
    const FSnazPiece Copy = Placed->Data;
    if (ASnazController* PC = Cast<ASnazController>(GetController()))
    {
        PC->bEraser = false;
        PC->Taught |= ASnazController::CopyLesson;
    }
    bErasePreview = false;
    Selected = DyedId = Copy.Id;
    DyeInHand = Copy.Dye;
    QuarterTurns = Copy.Turn;
    Singles = FMath::Min(Singles, 0);
    if (!bBuilding) SetBuilding(true);
    else RefreshTarget();
    City->Sound(TEXT("select"));
}

void ASnazPawn::ClearGhost()
{
    if (IsValid(City.Get()) && IsValid(Ghost.Get())) City->RemoveBlock(Ghost.Get());
    Ghost = nullptr;
}

bool ASnazPawn::TraceTarget(const FVector2D* ScreenPos, FSnazPiece& Candidate,
    FIntVector& EraseAt, bool& bHit) const
{
    bHit = false;
    EraseAt = Candidate.Cell = FIntVector::ZeroValue;
    if (!IsValid(City.Get()) || Candidate.Turn < 0 || Candidate.Turn > 3) return false;
    const FSnazBlock* Block = City->FindBlock(Candidate.Id);
    FVector Origin, Direction;
    double Distance;
    if (!Block || !CursorRay(Origin, Direction, Distance, ScreenPos)) return false;

    const FVector Ground = Origin + Direction * Distance;
    Candidate.Cell = FIntVector(SnazGrid::Snap(Ground.X), SnazGrid::Snap(Ground.Y), 0);
    int Axis = 2;
    int Side = 1;
    for (const auto& Pair : Pieces)
    {
        const FPlaced& Placed = Pair.Value;
        // What stepped aside so that she can see is not in the way of the
        // cursor either. The gap in a window belongs to the window.
        if (Placed.bHidden) continue;
        const TConstArrayView<FBox> Boxes = Placed.bPane ? TConstArrayView<FBox>(&Placed.Hull, 1) : TConstArrayView<FBox>(Placed.Bounds);
        for (const FBox& Box : Boxes)
        {
            if (SnazGrid::RayBox(Origin, Direction, Box.Min, Box.Max, Distance, Axis, Side))
            {
                bHit = true;
                EraseAt = Pair.Key;
            }
        }
    }
    if (bHit)
    {
        Candidate.Cell = EraseAt;
        if (Axis == 0) Candidate.Cell.X += Side;
        else if (Axis == 1) Candidate.Cell.Y += Side;
        else if (Side > 0) Candidate.Cell.Z += Pieces.FindChecked(EraseAt).Levels;
        else Candidate.Cell.Z -= SnazMotion::Levels(*Block);
    }
    return true;
}

bool ASnazPawn::GuestTarget(FVector2D ScreenPos, FName PieceId, int32 Turn,
    FIntVector& Cell, FIntVector& EraseAt, bool& bPlaceOK, bool& bEraseOK) const
{
    FSnazPiece Candidate;
    Candidate.Id = PieceId;
    Candidate.Turn = Turn;
    const bool bValid = TraceTarget(&ScreenPos, Candidate, EraseAt, bEraseOK);
    if (SnazPaint::Pot(PieceId) >= 0)
    {
        Cell = EraseAt;
        bPlaceOK = bValid && bEraseOK;
        return bValid;
    }
    Cell = Candidate.Cell;
    bPlaceOK = bValid && ResolvePlacement(Candidate, nullptr);
    return bValid;
}

void ASnazPawn::RefreshTarget()
{
    double Reach;
    if (!bBuilding || bLotView) bAimed = false;
    else if (!bOverHUD && bInputEnabled && CursorRay(AimFrom, AimWay, Reach))
    {
        AimFrom += AimWay * Reach;
        bAimed = true;
    }
    ShowPieces();
    const double Now = Clock(*this);
    for (int32 I = Landings.Num() - 1; I >= 0; --I)
    {
        const FLanding& Item = Landings[I];
        const bool bDone = Now >= Item.At + SnazHouse::LandTime || !Item.Root.IsValid();
        if (Item.Root.IsValid()) Item.Root->SetRelativeScale3D(Item.Size * (Now < Item.At ? .02 : SnazHouse::Landing(Now - Item.At)));
        if (bDone) Landings.RemoveAtSwap(I);
    }

    bCanPlace = bCanErase = false;
    Refusal.Reset();
    const int32 Pot = SnazPaint::Pot(Selected);
    if (Pot < 0) LastPiece = Selected;
    FSnazPiece Candidate;
    Candidate.Id = Selected;
    Candidate.Turn = QuarterTurns;
    Candidate.Dye = HandDye();
    if (Drag.bHeld && (!bBuilding || !bInputEnabled)) DropBrush();
    if (bOverHUD || !bBuilding || !bInputEnabled ||
        !TraceTarget(nullptr, Candidate, EraseCell, bCanErase))
    {
        ClearGhost();
        Highlight(EraseCell, 0);
        return;
    }
    PlaceCell = Candidate.Cell;
    if (Drag.bHeld)
    {
        PullBrush();
        if (Drag.bDrawing)
        {
            ClearGhost();
            Highlight(EraseCell, 0);
            bCanErase = false;
            return;
        }
    }
    if (bErasePreview || Pot >= 0)
    {
        // The piece itself shows what is about to happen to it.
        Target = bCanErase ? Drawn(EraseCell) : SnazMotion::Base(PlaceCell);
        ClearGhost();
        Highlight(EraseCell, !bCanErase ? 0 : bErasePreview ? 1 : 2 + Pot);
        bCanPlace = bCanErase && !bErasePreview;
        return;
    }
    Highlight(EraseCell, 0);
    const FSnazBlock* Block = City->FindBlock(Selected);
    bCanPlace = ResolvePlacement(Candidate, nullptr);
    if (!bCanPlace && Block && !Block->Members.IsEmpty()) bCanPlace = SlideKit(Candidate);
    if (!bCanPlace)
    {
        // The cursor rests on the very piece she just put down. Nothing is wrong.
        if (const FPlaced* Same = Pieces.Find(Candidate.Cell); Same && Same->Data.Id == Candidate.Id && Same->Data.Turn == Candidate.Turn)
        {
            Target = SnazMotion::Base(Candidate.Cell);
            ClearGhost();
            return;
        }
        Refusal = Why(Candidate);
    }
    Target = SnazMotion::Base(Candidate.Cell);
    if (Block) Target.Z -= Settle(Candidate, *Block);
    const bool bFresh = !Ghost || Preview.Id != Selected || Preview.Turn != QuarterTurns || Preview.Dye != Candidate.Dye;
    if (bFresh)
    {
        ClearGhost();
        Ghost = City->MakeBlock(Selected, Target, QuarterTurns, true);
    }
    else if (!Ghost->GetComponentLocation().Equals(Target, .1)) Ghost->SetWorldLocation(Target);
    if (Ghost && Block && (bFresh || bRedGhost == bCanPlace))
    {
        // A piece that cannot stay where it is turns red and says why. One
        // that can shows the colour it was picked with.
        bRedGhost = !bCanPlace;
        if (bRedGhost) Wash(Ghost, Edge, Stop);
        else if (Candidate.Dye) Wash(Ghost, Block->Key, FColor(SnazHouse::DyeColor(Candidate.Dye) | 0xff000000u));
        else Wash(Ghost, Edge, Edge);
    }
    Preview = Candidate;
}

// The piece that is about to go turns red, and one about to be painted shows
// its new colour. Kind is 0 for none, 1 for red, 2 and up for a pot of paint.
void ASnazPawn::Highlight(FIntVector Cell, int32 Kind)
{
    if (!City || (Kind == Mark && (!Kind || Cell == Marked))) return;
    if (Mark)
        if (const FPlaced* Old = Pieces.Find(Marked))
            if (const FSnazBlock* Block = City->FindBlock(Old->Data.Id))
                City->Dress(Old->Root.Get(), *Block, Old->Data.Dye, Old->Data.State);
    const FPlaced* Placed = Kind ? Pieces.Find(Cell) : nullptr;
    const FSnazBlock* Block = Placed ? City->FindBlock(Placed->Data.Id) : nullptr;
    Mark = Block ? Kind : 0;
    Marked = Cell;
    if (Frame) Frame->SetVisibility(Mark != 0);
    if (!Mark) return;
    if (!Frame)
    {
        TArray<FSnazPart> Edges;
        for (int32 I = 0; I < 3; ++I)
            for (int32 A : {-1, 1}) for (int32 B : {-1, 1})
            {
                const int32 U = (I + 1) % 3, V = (I + 2) % 3;
                FVector Center(0, 0, 50.), Size(3.);
                Center[U] += 51. * A;
                Center[V] += 51. * B;
                Size[I] = 105.;
                Edges.Emplace(Center, Size, Edge, true);
            }
        Frame = City->Prop(Edges, FVector::ZeroVector);
        CastChecked<UPrimitiveComponent>(Frame)->SetCastShadow(false);
    }
    const uint8 Dye = uint8(FMath::Max(0, Kind - 2));
    const FColor Color = Kind == 1 ? Stop : Dye ? FColor(SnazHouse::DyeColor(Dye) | 0xff000000u) : Edge;
    if (Kind == 1) Wash(Placed->Root.Get(), Block->Key, Color);
    else City->Dress(Placed->Root.Get(), *Block, Dye, Placed->Data.State);
    Wash(Frame, Edge, Color);
    const FVector Base = Drawn(Cell);
    Frame->SetWorldLocation(Base);
    Frame->SetWorldScale3D(FVector(1., 1., FMath::Max(12., Placed->Hull.Max.Z - Base.Z) / 100.));
}

FVector ASnazPawn::Drawn(FIntVector Cell) const
{
    const FPlaced* Placed = Pieces.Find(Cell);
    return SnazMotion::Base(Cell) - FVector(0, 0, Placed ? Placed->Drop : 0.);
}

bool ASnazPawn::GhostRoom(FBox& Room, bool& bStop) const
{
    if (!IsValid(Ghost.Get())) return false;
    const FVector Base = Ghost->GetComponentLocation();
    const FSnazBlock* Block = City ? City->FindBlock(Preview.Id) : nullptr;
    if (!Block) return false;
    Room = Block->Members.IsEmpty() ? FBox(Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height)) : Ghost->Bounds.GetBox();
    bStop = bRedGhost;
    return true;
}

// How far below its cell a piece is drawn. Only cells are saved, so a candle
// from an old build comes down to the table by itself.
double ASnazPawn::Settle(const FSnazPiece& Piece, const FSnazBlock& Block) const
{
    if (!Block.Members.IsEmpty() || Pieces.IsEmpty()) return 0.;
    const FPlaced* Below = Pieces.Find(Piece.Cell - FIntVector(0, 0, 1));
    if (!Below || Below->Levels != 1)
    {
        Below = Pieces.Find(Piece.Cell - FIntVector(0, 0, 2));
        if (!Below || Below->Levels != 2) return 0.;
    }
    const FVector Base = SnazMotion::Base(Piece.Cell);
    if (Below->Hull.Max.Z >= Base.Z - 1.5) return 0.;
    FBox Own(ForceInit);
    for (const FSnazPart& Part : Block.Parts)
    {
        Own += Part.Center - Part.Size * .5;
        Own += Part.Center + Part.Size * .5;
    }
    if (!Own.IsValid || !SnazHouse::Rests(Own.GetSize().X, Own.GetSize().Y, Own.Min.Z, Own.Max.Z, Block.Height,
        Block.bSolid, !Block.Mesh.IsNone())) return 0.;
    // A cat lies on the seat of the armchair and not on its back.
    FVector Half = Own.GetExtent() * .55;
    if (Piece.Turn & 1) Swap(Half.X, Half.Y);
    const FVector Middle = Base + FRotator(0, Piece.Turn * 90, 0).RotateVector(FVector(Own.GetCenter().X, Own.GetCenter().Y, 0));
    double Top = -1.;
    for (const FBox& Box : Below->Bounds)
        if (Box.Min.X < Middle.X + Half.X && Box.Max.X > Middle.X - Half.X &&
            Box.Min.Y < Middle.Y + Half.Y && Box.Max.Y > Middle.Y - Half.Y) Top = FMath::Max(Top, Box.Max.Z);
    if (Top < 0.) Top = Below->Hull.Max.Z;
    return FMath::Max(0., Base.Z - Top);
}

// A piece came or went at From. Whatever stands above it finds its new height.
void ASnazPawn::Resettle(FIntVector From)
{
    ASnazController* PC = Cast<ASnazController>(GetController());
    for (int32 Gap = 0; Gap < 3 && From.Z * SnazGrid::Rise < SnazGrid::Ceiling; ++From.Z, ++Gap)
    {
        FPlaced* Placed = Pieces.Find(From);
        const FSnazBlock* Block = Placed ? City->FindBlock(Placed->Data.Id) : nullptr;
        if (!Block) continue;
        Gap = -1;
        const double Drop = Settle(Placed->Data, *Block), Shift = Placed->Drop - Drop;
        From.Z += Placed->Levels - 1;
        if (FMath::Abs(Shift) < .01) continue;
        const FVector Move(0, 0, Shift);
        Placed->Drop = Drop;
        Placed->Hull = Placed->Hull.ShiftBy(Move);
        for (FBox& Box : Placed->Bounds) Box = Box.ShiftBy(Move);
        if (Placed->Root.IsValid()) Placed->Root->AddWorldOffset(Move);
        if (!PC || (Block->Use.IsNone() && Block->ShineRange <= 0.f)) continue;
        // Its light and its seat come along.
        PC->House.Removed(Placed->Data.Cell);
        PC->House.Spawned(Placed->Data, *Block, Placed->Root.Get());
    }
}

FString ASnazPawn::Why(const FSnazPiece& Piece)
{
    const double Now = Clock(*this);
    if (Reason.Len() && ReasonBuilt == Built && Now - ReasonAt < .25 && ReasonFor.Cell == Piece.Cell &&
        ReasonFor.Id == Piece.Id && ReasonFor.Turn == Piece.Turn) return Reason;
    ReasonFor = Piece;
    ReasonBuilt = Built;
    ReasonAt = Now;
    Reason = TEXT("No room here");
    const FSnazBlock* Kit = City->FindBlock(Piece.Id);
    if (!Kit) return Reason;
    TArray<FSnazPiece> Parts;
    for (const auto& Member : Kit->Members) Parts.Add(SnazMotion::KitPart(Piece, Member));
    if (Parts.IsEmpty()) Parts.Add(Piece);
    for (const FSnazPiece& Part : Parts)
    {
        const FSnazBlock* Block = City->FindBlock(Part.Id);
        if (!Block || (ValidPiece(Part, true) && FreeCell(Part))) continue;
        const FVector Base = SnazMotion::Base(Part.Cell);
        const int32 Levels = SnazMotion::Levels(*Block);
        if (Part.Cell.Z < 0) return Reason = TEXT("That is under the ground");
        if (Part.Cell.Z + Levels > SnazGrid::Ceiling / SnazGrid::Rise) return Reason = TEXT("That is high enough");
        if (!City->IsLand(Base)) return Reason = TEXT("The river is in the way");
        for (int32 Level = -1; Level < Levels; ++Level)
            if (const FPlaced* Other = Pieces.Find(Part.Cell + FIntVector(0, 0, Level)); Other && Level + Other->Levels > 0)
                if (const FSnazBlock* Name = City->FindBlock(Other->Data.Id)) return Reason = Name->Name + TEXT(" is in the way");
        const FBox Room(Base - FVector(49, 49, 0), Base + FVector(49, 49, Block->Height));
        if (SnazGrid::TouchesPlayer(GetActorLocation(), SnazMotion::Radius, SnazMotion::Height, Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height)))
            return Reason = TEXT("You are standing there");
        const ASnazController* PC = Cast<ASnazController>(GetController());
        if (PC && PC->Home.Active() && SnazGrid::TouchesPlayer(PC->Home.Spot(), SnazMotion::Radius, 202., Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height)))
            return Reason = PC->Home.bSat ? TEXT("Rob is sitting there") : TEXT("Rob is standing there");
        if (FVector Rob; RobAt(Rob) && SnazGrid::TouchesPlayer(Rob, SnazMotion::Radius, 202., Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height)))
            return Reason = TEXT("Rob is standing there");
        // The street furniture knows its own name. Walls and curbs do not.
        if (Landmarks.IsEmpty())
        {
            const TPair<const TCHAR*, const TCHAR*> Names[] = {{TEXT("prop/bench"),TEXT("A bench")}, {TEXT("prop/lamp"),TEXT("A street lamp")},
                {TEXT("prop/tree"),TEXT("A tree")}, {TEXT("prop/tree-blue"),TEXT("A tree")}, {TEXT("prop/tree-moss"),TEXT("A tree")},
                {TEXT("prop/tree-festive"),TEXT("The Christmas tree")}, {TEXT("prop/kiosk"),TEXT("A kiosk")}, {TEXT("prop/taxi"),TEXT("A taxi")},
                {TEXT("prop/snowman"),TEXT("A snowman")}, {TEXT("prop/snowman-berry"),TEXT("A snowman")}, {TEXT("prop/snowman-plum"),TEXT("A snowman")},
                {TEXT("prop/snowman-pine"),TEXT("A snowman")}, {TEXT("prop/hydrant"),TEXT("A hydrant")}, {TEXT("prop/trash"),TEXT("A trash can")},
                {TEXT("prop/mailbox"),TEXT("A mailbox")}, {TEXT("prop/gift-cherry"),TEXT("A present")}, {TEXT("prop/gift-teal"),TEXT("A present")},
                {TEXT("prop/gift-blue"),TEXT("A present")}, {TEXT("prop/gift-gold"),TEXT("A present")}, {TEXT("prop/gift-mint"),TEXT("A present")},
                {TEXT("prop/gift-bone"),TEXT("Ada\u2019s present")}};
            TMap<const UStaticMesh*, FString> Known;
            for (const auto& Name : Names) if (const auto* Mesh = SnazMesh::Find(Name.Key)) Known.Add(Mesh, Name.Value);
            TSet<const USceneComponent*> Mine;
            for (const auto& Pair : Pieces) Mine.Add(Pair.Value.Root.Get());
            TInlineComponentArray<UStaticMeshComponent*> Things(City.Get());
            for (const UStaticMeshComponent* Thing : Things)
                if (const FString* Name = Known.Find(Thing->GetStaticMesh()); Name && !Mine.Contains(Thing))
                    Landmarks.Emplace(Thing->Bounds.GetBox(), *Name);
            Landmarks.Emplace(FBox(FVector(-1.e9), FVector(-1.e9)), FString());
        }
        for (const auto& Thing : Landmarks) if (Thing.Key.Intersect(Room)) return Reason = Thing.Value + TEXT(" is in the way");
        return Reason = TEXT("The city got there first");
    }
    return Reason;
}

// A kit with one foot on a hydrant moves over to the nearest free spot.
bool ASnazPawn::SlideKit(FSnazPiece& Candidate)
{
    const bool bSame = SlidFrom.Cell == Candidate.Cell && SlidFrom.Id == Candidate.Id && SlidFrom.Turn == Candidate.Turn;
    if (!bSame || SlidBuilt != Built || Clock(*this) - SlidAt > .4)
    {
        SlidFrom = Candidate;
        SlidBuilt = Built;
        SlidAt = Clock(*this);
        bSlid = false;
        static const TArray<FIntPoint> Nearest = []
        {
            TArray<FIntPoint> Steps;
            for (int32 X = -4; X <= 4; ++X) for (int32 Y = -4; Y <= 4; ++Y) if (X || Y) Steps.Emplace(X, Y);
            Steps.StableSort([](FIntPoint A, FIntPoint B) { return A.SizeSquared() < B.SizeSquared(); });
            return Steps;
        }();
        for (const FIntPoint Step : Nearest)
        {
            FSnazPiece Moved = Candidate;
            Moved.Cell += FIntVector(Step.X, Step.Y, 0);
            if (!ResolvePlacement(Moved, nullptr)) continue;
            Slid = Step;
            bSlid = true;
            break;
        }
    }
    if (bSlid) Candidate.Cell += FIntVector(Slid.X, Slid.Y, 0);
    return bSlid;
}

bool ASnazPawn::ResolvePlacement(const FSnazPiece& Candidate, FEdit* Result) const
{
    const auto* Block = City->FindBlock(Candidate.Id);
    if (!Block) return false;
    if (Block->Members.IsEmpty())
    {
        if (!ValidPiece(Candidate, true) || !FreeCell(Candidate)) return false;
        if (Result) Result->Pieces.Add(Candidate);
        return true;
    }
    // Validate every destination before committing a single undoable edit.
    for (const auto& Member : Block->Members)
    {
        const FSnazPiece Part = SnazMotion::KitPart(Candidate, Member);
        if (!ValidPiece(Part, true) || !FreeCell(Part)) return false;
        if (Result) Result->Pieces.Add(Part);
    }
    return true;
}

bool ASnazPawn::ValidPiece(const FSnazPiece& Piece, bool bCheckPlayer, bool bNew) const
{
    const FSnazBlock* Block = City->FindBlock(Piece.Id);
    const FIntVector& Cell = Piece.Cell;
    // Validate addresses before multiplication, including imported save data.
    if (!Block || !Block->Members.IsEmpty() || SnazPaint::Pot(Piece.Id) >= 0 || Piece.Turn < 0 || Piece.Turn > 3 ||
        Cell.X < -10000 || Cell.X > 10000 || Cell.Y < -10000 || Cell.Y > 10000 ||
        Cell.Z < 0 || Cell.Z > SnazGrid::Ceiling / SnazGrid::Rise - SnazMotion::Levels(*Block))
        return false;

    FVector Base = SnazMotion::Base(Cell);
    if (!City->IsLand(Base)) return false;
    if (bCheckPlayer) Base.Z -= Settle(Piece, *Block);
    // Scenery only stops new blocks. One refused piece rejects a whole save,
    // and the town keeps gaining props where older builds already stand.
    if (bCheckPlayer && bNew && City->IsBlocked(Base + FVector(0, 0, .5), 49.f, Block->Height - 1.f)) return false;
    if (bCheckPlayer && bLotView)
    {
        const ASnazController* PC=Cast<ASnazController>(GetController());
        if (PC && PC->Home.Active() && SnazGrid::TouchesPlayer(PC->Home.Spot(), SnazMotion::Radius, 202.,
            Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height))) return false;
    }
    // He waits at the gate while she lays the first bricks. Not under them.
    if (FVector Rob; bCheckPlayer && RobAt(Rob) && SnazGrid::TouchesPlayer(Rob, SnazMotion::Radius, 202.,
        Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height))) return false;
    if (bCheckPlayer && SnazGrid::TouchesPlayer(GetActorLocation(), SnazMotion::Radius, SnazMotion::Height,
        Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height))) return false;
    return true;
}

bool ASnazPawn::FreeCell(const FSnazPiece& Piece) const
{
    const FIntVector& Cell = Piece.Cell;
    if (Pieces.Contains(Cell)) return false;
    const FPlaced* Below = Pieces.Find(Cell - FIntVector(0, 0, 1));
    if (Below && Below->Levels > 1) return false;
    return SnazMotion::Levels(*City->FindBlock(Piece.Id)) == 1 || !Pieces.Contains(Cell + FIntVector(0, 0, 1));
}

void ASnazPawn::SpawnPiece(const FSnazPiece& Piece)
{
    const FSnazBlock& Block = *City->FindBlock(Piece.Id);
    const double Drop = Settle(Piece, Block);
    const FVector Base = SnazMotion::Base(Piece.Cell) - FVector(0, 0, Drop);
    const FRotator Orientation(0, Piece.Turn * 90, 0);
    FPlaced& Placed = Pieces.Add(Piece.Cell);
    Placed.Data = Piece;
    Placed.Data.Dye = SnazHouse::KnownDye(Piece.Dye);
    Placed.Data.State = SnazHouse::Known(SnazHouse::Tag(TCHAR_TO_ANSI(*Block.Use.ToString())), Piece.State);
    Placed.Levels = SnazMotion::Levels(Block);
    Placed.bSolid = Block.bSolid;
    Placed.Drop = Drop;
    Placed.Root = City->MakeBlock(Piece.Id, Base, Piece.Turn, false, Placed.Data.Dye, Placed.Data.State);
    if (Placed.Root.IsValid()) Placed.Size = Placed.Root->GetRelativeScale3D();
    Placed.Bounds.Reserve(Block.Parts.Num());
    for (const FSnazPart& Part : Block.Parts)
    {
        const FVector Center = Base + Orientation.RotateVector(Part.Center);
        FVector Half = Part.Size * 0.5;
        if (Piece.Turn & 1) Swap(Half.X, Half.Y);
        Placed.Hull += Placed.Bounds.Emplace_GetRef(Center - Half, Center + Half);
    }
    if (!Placed.Hull.IsValid) Placed.Hull = FBox(Base, Base);
    const FVector Size = Placed.Hull.GetSize();
    const double Wide = FMath::Max(Size.X, Size.Y);
    Placed.bWall = Block.bSolid && Wide >= 96. && Placed.Hull.Min.Z - Base.Z <= 12. && Size.Z >= Block.Height - 4.;
    Placed.bPane = Wide >= 96. && FMath::Min(Size.X, Size.Y) <= 52. && Size.Z >= 75.;
    Count = Pieces.Num();
    ++Built;
    if (ASnazController* PC = Cast<ASnazController>(GetController())) PC->House.Spawned(Placed.Data, Block, Placed.Root.Get());
    Resettle(Piece.Cell + FIntVector(0, 0, Pieces.FindChecked(Piece.Cell).Levels));
}

void ASnazPawn::DestroyPiece(const FIntVector& Cell)
{
    if (const FPlaced* Piece = Pieces.Find(Cell))
    {
        if (Mark && Marked == Cell) Highlight(Cell, 0);
        if (Piece->Root.IsValid()) City->RemoveBlock(Piece->Root.Get());
        Pieces.Remove(Cell);
        ++Built;
        if (ASnazController* PC = Cast<ASnazController>(GetController())) PC->House.Removed(Cell);
        Resettle(Cell + FIntVector(0, 0, 1));
    }
    Count = Pieces.Num();
}

void ASnazPawn::ClearPieces()
{
    DropBrush();
    Highlight(FIntVector::ZeroValue, 0);
    if (IsValid(City.Get()))
        for (const auto& Pair : Pieces)
            if (Pair.Value.Root.IsValid()) City->RemoveBlock(Pair.Value.Root.Get());
    Pieces.Reset();
    Landings.Reset();
    Count = 0;
    ++Built;
    if (ASnazController* PC = Cast<ASnazController>(GetController())) PC->House.Cleared();
}

void ASnazPawn::Land(FIntVector Cell, double Delay)
{
    const FPlaced* Placed = Pieces.Find(Cell);
    USceneComponent* Root = Placed ? Placed->Root.Get() : nullptr;
    if (!Root || Landings.ContainsByPredicate([Root](const FLanding& Item) { return Item.Root == Root; })) return;
    Landings.Add({Root, Placed->Size, Clock(*this) + Delay});
}

void ASnazPawn::Place()
{
    if (!City || !bBuilding || !bInputEnabled) return;
    // The other button lets go of a wall that was not meant.
    if (Drag.bDrawing) { DropBrush(); return; }
    RefreshTarget();
    Drag = FDrag();
    Drag.Press = Drag.Last = CursorSpot();
    Drag.bPad = bPadCursor;
    if (const int32 Pot = SnazPaint::Pot(Selected); Pot >= 0)
    {
        if (auto* PC = Cast<ASnazController>(GetController())) PC->Taught |= ASnazController::PaintLesson;
        if (!bCanErase) City->Notify(TEXT("Point at a piece to paint it."));
        else if (Paint(EraseCell, uint8(Pot))) Drag.Serial = Serials;
        // Paint keeps running while the button is down, wherever it began.
        Drag.bPaint = Drag.bReady = true;
        return;
    }
    if (!bCanPlace)
    {
        City->Notify(Refusal.IsEmpty() ? FString(TEXT("Find an open spot on land or on a block.")) : Refusal + TEXT("."));
        return;
    }
    const FSnazPiece Piece = Preview;
    if (!PlaceAt(Piece)) return;
    const bool bKit = !City->FindBlock(Piece.Id)->Members.IsEmpty();
    const FVector Middle = SnazMotion::Base(Piece.Cell);
    for (const FSnazPiece& Each : UndoHistory.Last().Pieces)
        Land(Each.Cell, FMath::Min(.4, FVector::Dist(SnazMotion::Base(Each.Cell), Middle) * .0009));
    if (bKit) return;
    Drag.Piece = Piece;
    Drag.Anchor = Piece.Cell;
    Drag.Serial = Serials;
    Drag.bReady = PlaneSpot(Middle.Z, Drag.From);
    if (++Singles >= 3)
        if (auto* PC = Cast<ASnazController>(GetController()); !PC || PC->Teach(ASnazController::RowLesson,
            TEXT("Hold and pull to lay a whole row."), TEXT("Hold RT and move to lay a whole row."))) Singles = MIN_int32;
}

bool ASnazPawn::PlaceAt(const FSnazPiece& Candidate, bool bPartner)
{
    if (!City || Candidate.Turn<0 || Candidate.Turn>3) return false;
    if (const int32 Pot = SnazPaint::Pot(Candidate.Id); Pot >= 0)
    {
        Paint(Candidate.Cell, uint8(Pot));
        return Pieces.Contains(Candidate.Cell);
    }
    FEdit Edit;
    Edit.bAdd = true;
    if (!ResolvePlacement(Candidate, &Edit)) return false;
    ASnazController* PC=Cast<ASnazController>(GetController());
    const int32 Working = PC ? PC->House.Live().Num() : 0;
    if (!Commit(MoveTemp(Edit))) return false;
    if (PC) PC->House.Placed(*PC, Working);
    if (bLotView)
        if (PC && PC->Home.Active() &&
            InLot(Candidate,PC->Home.Min(),PC->Home.Max()))
            PC->Home.Placed(*PC,bPartner,SnazMotion::Base(Candidate.Cell));
    return true;
}

void ASnazPawn::Erase()
{
    if (!City || !bBuilding || !bInputEnabled) return;
    if (Drag.bDrawing) { DropBrush(); return; }
    RefreshTarget();
    Drag = FDrag();
    if (!bCanErase)
    {
        City->Notify(TEXT("Point at a block you placed."));
        return;
    }
    const FIntVector Cell = EraseCell;
    Drag.Press = Drag.Last = CursorSpot();
    Drag.bPad = bPadCursor;
    Drag.Anchor = Cell;
    Drag.bErase = true;
    Drag.bReady = PlaneSpot(Pieces.FindChecked(Cell).Hull.Max.Z, Drag.From);
    if (GuestErase(Cell)) Drag.Serial = Serials;
    else Drag.bReady = false;
}

bool ASnazPawn::GuestErase(FIntVector Cell)
{
    if (!City) return false;
    const FPlaced* Piece = Pieces.Find(Cell);
    if (!Piece) return false;
    FEdit Edit;
    Edit.Pieces.Add(Piece->Data);
    return Commit(MoveTemp(Edit));
}

bool ASnazPawn::Paint(FIntVector Cell, uint8 Dye)
{
    const FPlaced* Placed = Pieces.Find(Cell);
    // The colour it already has is no news to anybody.
    if (!City || !Placed || Placed->Data.Dye == Dye) return false;
    FEdit Edit;
    Edit.bSwap = true;
    Edit.Before.Add(Placed->Data);
    Edit.Pieces.Add(Placed->Data);
    Edit.Pieces[0].Dye = Dye;
    if (!Commit(MoveTemp(Edit))) return false;
    // Already half way up, so it only shivers.
    Land(Cell, -.45 * SnazHouse::LandTime);
    return true;
}

FVector2D ASnazPawn::CursorSpot() const
{
    if (bPadCursor) return PadCursor;
    FVector2D Spot = FVector2D::ZeroVector;
    if (const APlayerController* PC = Cast<APlayerController>(GetController())) PC->GetMousePosition(Spot.X, Spot.Y);
    return Spot;
}

// Where the cursor meets the level Z.
bool ASnazPawn::PlaneSpot(double Z, FVector& Spot) const
{
    FVector Origin, Direction;
    double Distance;
    if (!CursorRay(Origin, Direction, Distance)) return false;
    Spot = Origin + Direction * ((Z - Origin.Z) / Direction.Z);
    return true;
}

void ASnazPawn::BrushHeld(bool bDown)
{
    if (bDown)
    {
        Drag.bHeld = Drag.bReady;
        return;
    }
    const FDrag Done = MoveTemp(Drag);
    DropBrush();
    if (!City || !Done.bDrawing) return;
    FEdit Edit;
    Edit.bAdd = !Done.bErase;
    for (const FSnazPiece& Piece : Done.Cells)
    {
        // The other builder may have been here since.
        const FPlaced* Placed = Pieces.Find(Piece.Cell);
        if (Done.bErase && Placed) Edit.Pieces.Add(Placed->Data);
        if (!Done.bErase && !Placed && ValidPiece(Piece, true) && FreeCell(Piece)) Edit.Pieces.Add(Piece);
    }
    if (Edit.Pieces.IsEmpty()) return;
    const TArray<FSnazPiece> Laid = Edit.bAdd ? Edit.Pieces : TArray<FSnazPiece>();
    if (!Commit(MoveTemp(Edit))) return;
    MergeInto(Done.Serial);
    Singles = MIN_int32; // she knows
    if (auto* PC = Cast<ASnazController>(GetController())) PC->Taught |= ASnazController::RowLesson;
    const FVector Middle = SnazMotion::Base(Done.Anchor);
    for (const FSnazPiece& Piece : Laid)
        Land(Piece.Cell, FMath::Min(.4, FVector::Dist(SnazMotion::Base(Piece.Cell), Middle) * .00015));
}

// One pull is one step to undo, together with the piece it began with. If the
// other builder did something in between, it stays a step of its own.
void ASnazPawn::MergeInto(uint32 Serial)
{
    if (!Serial || UndoHistory.Num() < 2) return;
    FEdit& First = UndoHistory.Last(1);
    if (First.Serial != Serial || First.bAdd != UndoHistory.Last().bAdd || First.bSwap != UndoHistory.Last().bSwap) return;
    FEdit Rest = UndoHistory.Pop();
    First.Pieces.Append(MoveTemp(Rest.Pieces));
    First.Before.Append(MoveTemp(Rest.Before));
}

void ASnazPawn::DropBrush()
{
    Drag.Cells.Reset();
    DropDraft();
    Drag = FDrag();
    BrushNote.Reset();
}

void ASnazPawn::DropDraft()
{
    if (IsValid(Draft.Get())) Draft->DestroyComponent();
    Draft = nullptr;
    if (IsValid(City.Get()))
        for (const FIntVector& Cell : Doomed)
            if (const FPlaced* Placed = Pieces.Find(Cell))
                if (const FSnazBlock* Block = City->FindBlock(Placed->Data.Id))
                    City->Dress(Placed->Root.Get(), *Block, Placed->Data.Dye, Placed->Data.State);
    Doomed.Reset();
}

void ASnazPawn::PullBrush()
{
    const FVector2D Spot = CursorSpot();
    int32 W = 0, H = 0;
    if (const APlayerController* PC = Cast<APlayerController>(GetController())) PC->GetViewportSize(W, H);
    const double Scale = FMath::Max(1., H / 720.);
    // A stick moves the cursor a little at a time. A jump means that another
    // device took over or the cursor went back to the middle, not a pull.
    if (Drag.bPad != bPadCursor || (bPadCursor && FVector2D::Distance(Spot, Drag.Last) > 90. * Scale))
    {
        DropBrush();
        return;
    }
    if (!Drag.bMoved)
    {
        if (FVector2D::Distance(Spot, Drag.Press) < SnazHouse::PullPixels * Scale)
        {
            Drag.Last = Spot;
            return;
        }
        Drag.bMoved = true;
    }
    // Only the cursor draws. Walking with the button held never does.
    if (Spot == Drag.Last) return;
    Drag.Last = Spot;
    if (Drag.bPaint)
    {
        const int32 Pot = SnazPaint::Pot(Selected);
        const uint32 Stroke = Drag.Serial;
        if (Pot < 0 || !bCanErase || !Paint(EraseCell, uint8(Pot))) return;
        MergeInto(Stroke);
        Drag.Serial = UndoHistory.Last().Serial;
        return;
    }
    const FPlaced* First = Pieces.Find(Drag.Anchor);
    if (!Drag.bErase && !First) { DropBrush(); return; } // somebody took it away
    FVector To;
    const double Level = Drag.bErase ? Drag.From.Z : SnazMotion::Base(Drag.Anchor).Z;
    if (!PlaneSpot(Level, To)) return;
    const auto Far = SnazHouse::Pull(To.X - Drag.From.X, To.Y - Drag.From.Y);
    if (Drag.bDrawing && Far.North == Drag.Far.X && Far.East == Drag.Far.Y) return;
    Spread(FIntPoint(Far.North, Far.East));
}

// Show what a pull this far would do. Cells that are taken are left out.
void ASnazPawn::Spread(FIntPoint Far)
{
    DropDraft();
    Drag.Cells.Reset();
    Drag.Far = Far;
    Drag.bDrawing = Far != FIntPoint::ZeroValue;
    BrushNote.Reset();
    if (!Drag.bDrawing) return;
    for (int32 X = 0; X <= FMath::Abs(Far.X); ++X) for (int32 Y = 0; Y <= FMath::Abs(Far.Y); ++Y)
    {
        FSnazPiece Piece = Drag.Piece;
        Piece.Cell = Drag.Anchor + FIntVector(X * FMath::Sign(Far.X), Y * FMath::Sign(Far.Y), 0);
        if (Piece.Cell == Drag.Anchor) continue;
        if (Drag.bErase)
        {
            const FPlaced* Placed = Pieces.Find(Piece.Cell);
            const FSnazBlock* Block = Placed && !Placed->bHidden ? City->FindBlock(Placed->Data.Id) : nullptr;
            if (!Block) continue;
            Wash(Placed->Root.Get(), Block->Key, Stop);
            Doomed.Add(Piece.Cell);
        }
        else if (!ValidPiece(Piece, true) || !FreeCell(Piece)) continue;
        Drag.Cells.Add(Piece);
    }
    BrushNote = Many(Drag.Cells.Num() + 1, Drag.bErase ? TEXT("Away with ") : TEXT(""));
    if (Drag.bErase) return;
    // Copies of the first piece, a touch smaller, in one draw.
    const FPlaced& First = Pieces.FindChecked(Drag.Anchor);
    const auto* Model = Cast<UStaticMeshComponent>(First.Root.Get());
    const FSnazBlock* Block = City->FindBlock(Drag.Piece.Id);
    if (!Model || !Block || Drag.Cells.IsEmpty()) return;
    Draft = NewObject<UInstancedStaticMeshComponent>(this);
    Draft->SetUsingAbsoluteLocation(true);
    Draft->SetUsingAbsoluteRotation(true);
    Draft->SetUsingAbsoluteScale(true);
    Draft->SetupAttachment(GetRootComponent());
    Draft->SetStaticMesh(Model->GetStaticMesh());
    Draft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Draft->SetGenerateOverlapEvents(false);
    Draft->SetCanEverAffectNavigation(false);
    Draft->SetCastShadow(false);
    Draft->bReceivesDecals = false;
    const TArray<float>& Look = Model->GetCustomPrimitiveData().Data;
    for (int32 I = 0; I < Look.Num(); ++I) Draft->SetCustomPrimitiveDataFloat(I, Look[I]);
    Draft->RegisterComponent();
    const FTransform Shape = Model->GetComponentTransform();
    const FVector Origin = Shape.GetLocation() - Drawn(Drag.Anchor);
    TArray<FTransform> Copies;
    for (const FSnazPiece& Piece : Drag.Cells)
        Copies.Emplace(Shape.GetRotation(), SnazMotion::Base(Piece.Cell) - FVector(0, 0, Settle(Piece, *Block)) + Origin, FVector(Block->Mesh.IsNone() ? .96 : .96 * Block->MeshScale));
    Draft->AddInstances(Copies, false, true);
}

void ASnazPawn::ResetBuilds()
{
    if (!City || Pieces.IsEmpty()) return;
    FEdit Edit;
    Edit.Pieces.Reserve(Count);
    for (const auto& Pair : Pieces) Edit.Pieces.Add(Pair.Value.Data);
    Commit(MoveTemp(Edit));
    City->Notify(TEXT("Cleared your blocks. Undo to bring them back."));
}

bool ASnazPawn::Commit(FEdit Edit)
{
    Edit.Serial = ++Serials;
    RedoHistory.Reset();
    RedoHistory.Add(MoveTemp(Edit));
    Redo();
    const bool bDone = RedoHistory.IsEmpty();
    RedoHistory.Reset();
    return bDone;
}

void ASnazPawn::Undo()
{
    Rewind(UndoHistory, RedoHistory, true);
}

void ASnazPawn::Redo()
{
    Rewind(RedoHistory, UndoHistory, false);
}

void ASnazPawn::Rewind(TArray<FEdit>& From, TArray<FEdit>& To, bool bReverse)
{
    if (!City || From.IsEmpty()) return;
    FEdit& Edit = From.Last();
    if (Edit.bSwap)
    {
        // Only the colour. A lamp somebody switched since stays as it is.
        for (const FSnazPiece& Look : bReverse ? Edit.Before : Edit.Pieces)
            if (const FPlaced* Live = Pieces.Find(Look.Cell); Live && Live->Data.Id == Look.Id)
                Restyle(Look.Cell, Look.Dye, Live->Data.State);
        To.Add(From.Pop());
        if (To.Num() > SnazMotion::HistoryLimit) To.RemoveAt(0);
        City->Sound(TEXT("putt"));
        RefreshTarget();
        return;
    }
    const bool bInsert = Edit.bAdd != bReverse;
    if (bInsert)
    {
        // Validate the entire operation before changing the scene. In particular,
        // undoing a reset must never leave half the original structure behind.
        for (const FSnazPiece& Piece : Edit.Pieces)
        {
            // Whatever undo brings back stood here before, scenery or not.
            if (!ValidPiece(Piece, true, false) || !FreeCell(Piece))
            {
                City->Notify(TEXT("Step out of the way, then try again."));
                return;
            }
        }
    }
    for (FSnazPiece& Piece : Edit.Pieces)
    {
        if (bInsert) SpawnPiece(Piece);
        else
        {
            // A switch is not a step, so what comes back is what was last seen.
            if (const FPlaced* Live = Pieces.Find(Piece.Cell))
            {
                Piece.Dye = Live->Data.Dye;
                Piece.State = Live->Data.State;
            }
            DestroyPiece(Piece.Cell);
        }
    }
    To.Add(From.Pop());
    if (To.Num() > SnazMotion::HistoryLimit) To.RemoveAt(0);
    bDirty = true;
    SaveDelay = 1.5f;
    City->Sound(bInsert ? TEXT("place") : TEXT("erase"));
    RefreshTarget();
}

bool ASnazPawn::Save()
{
    return WriteSave(true);
}

void ASnazPawn::SaveIfDirty()
{
    if (bDirty) WriteSave(false);
}

bool ASnazPawn::Load()
{
    return ReadSave(true);
}

bool ASnazPawn::WriteSave(bool bManual)
{
    if (bTemporary) return false;
    USnazBuildSave* Snapshot = Cast<USnazBuildSave>(UGameplayStatics::CreateSaveGameObject(USnazBuildSave::StaticClass()));
    if (!Snapshot) return false;
    Snapshot->Revision = Revision + 1;
    // Never a pot of paint: older games do not know what that is.
    Snapshot->Selected = SnazPaint::Pot(Selected) < 0 ? Selected : LastPiece.IsNone() ? City->Blocks[0].Id : LastPiece;
    Snapshot->QuarterTurns = QuarterTurns;
    Snapshot->Belt = Belt;
    Snapshot->Pieces.Reserve(Count);
    for (const auto& Pair : Pieces) Snapshot->Pieces.Add(Pair.Value.Data);
    if (!UGameplayStatics::SaveGameToSlot(Snapshot, SnazMotion::Slot(Snapshot->Revision), 0))
    {
        SaveDelay = 30.f;
        if (IsValid(City.Get())) City->Notify(TEXT("Couldn't save. Check your free disk space."));
        return false;
    }
    Revision = Snapshot->Revision;
    bDirty = false;
    if (bManual && City) City->Notify(TEXT("Your blocks are saved."));
    return true;
}

bool ASnazPawn::ValidSave(const USnazBuildSave* Snapshot) const
{
    if (!Snapshot || Snapshot->Version != 1 || Snapshot->Revision < 1 ||
        Snapshot->Revision >= MAX_int64 - 1 || Snapshot->QuarterTurns < 0 || Snapshot->QuarterTurns > 3)
        return false;
    TSet<FIntVector> Occupied;
    for (const FSnazPiece& Piece : Snapshot->Pieces)
    {
        if (!ValidPiece(Piece, false)) return false;
        const int32 Levels = SnazMotion::Levels(*City->FindBlock(Piece.Id));
        for (int32 Level = 0; Level < Levels; ++Level)
        {
            const FIntVector Cell = Piece.Cell + FIntVector(0, 0, Level);
            if (Occupied.Contains(Cell)) return false;
            Occupied.Add(Cell);
        }
    }
    return true;
}

// The town has gained props since the first builds were saved. A block that
// stands where one is now must still load, though no new one may go there.
bool ASnazPawn::KeepsOldBuilds() const
{
    FSnazPiece Old;
    Old.Id = TEXT("brick");
    Old.Cell = FIntVector(-17, 12, 0);
    USnazBuildSave* Snapshot = Cast<USnazBuildSave>(UGameplayStatics::CreateSaveGameObject(USnazBuildSave::StaticClass()));
    if (!City || !Snapshot || !City->IsBlocked(SnazMotion::Base(Old.Cell) + FVector(0, 0, .5), 49.f, 49.f)) return false;
    Snapshot->Revision = 1;
    Snapshot->Pieces.Add(Old);
    if (!ValidSave(Snapshot) || ValidPiece(Old, true)) return false;
    // Overlapping blocks are still damage, not history.
    Snapshot->Pieces.Add(Old);
    return !ValidSave(Snapshot);
}

bool ASnazPawn::ReadSave(bool bManual)
{
    if (!City) return false;
    USnazBuildSave* Best = nullptr;
    bool bInvalid = false;
    for (int32 Slot = 0; Slot < 2; ++Slot)
    {
        const FString Name = SnazMotion::Slot(Slot);
        if (!UGameplayStatics::DoesSaveGameExist(Name, 0)) continue;
        USnazBuildSave* Snapshot = Cast<USnazBuildSave>(UGameplayStatics::LoadGameFromSlot(Name, 0));
        const bool bValid = ValidSave(Snapshot);
        UE_LOG(LogTemp, Display, TEXT("Snazzikopia %s: revision %lld, %d blocks, %s"), *Name,
            Snapshot ? Snapshot->Revision : 0, Snapshot ? Snapshot->Pieces.Num() : 0, bValid ? TEXT("read") : TEXT("rejected"));
        if (!bValid)
        {
            bInvalid = true;
            SnazSave::Keep(Name);
        }
        else if (!Best || Best->Revision < Snapshot->Revision) Best = Snapshot;
    }
    if (!Best)
    {
        if (bInvalid) City->Notify(TEXT("Couldn't read the saved blocks. Your current build is unchanged."));
        else if (bManual) City->Notify(TEXT("No saved blocks yet."));
        return false;
    }
    ClearGhost();
    ClearPieces();
    UndoHistory.Reset();
    RedoHistory.Reset();
    Revision = Best->Revision;
    bDirty = false;
    if (City->FindBlock(Best->Selected) && SnazPaint::Pot(Best->Selected) < 0) Selected = Best->Selected;
    QuarterTurns = Best->QuarterTurns;
    // Only names, and nine at most. Whoever reads them checks that they exist.
    Belt = Best->Belt;
    if (Belt.Num() > 9) Belt.SetNum(9);
    for (const FSnazPiece& Piece : Best->Pieces) SpawnPiece(Piece);
    if (Blocked(GetActorLocation())) TeleportToSpot(GetActorLocation());
    RefreshTarget();
    if (bInvalid) City->Notify(TEXT("Recovered your blocks from the backup."));
    else if (bManual) City->Notify(TEXT("Welcome back to your build."));
    return true;
}

// Everything that ever hides one of her pieces is decided here.
void ASnazPawn::ShowPieces()
{
    if (!City || Pieces.IsEmpty() || !Camera) return;
    const double Now = Clock(*this);
    const ASnazController* PC = Cast<ASnazController>(GetController());
    const bool bGuest = bLotView && PC && PC->Home.Active();
    const bool bPlain = !bOpening && !bRacing && !bGolfCamera && !bRideView;
    const bool bStage = bPlain && (!StagePoints.IsEmpty() || !City->Talking.IsNone());
    const FVector Feet = GetActorLocation(), Way = -Camera->GetForwardVector();
    FView View;
    View.Built = Built;
    View.Mode = int32(bOpening) | bRacing << 1 | bGolfCamera << 2 | bBuilding << 3 | bLotView << 4 | bGuest << 5 | bStage << 6 | bRideView << 7 | bDriving << 8;
    View.Feet = Feet;
    if (bGuest) View.Guest = PC->Home.Feet;
    View.Way = Way;
    for (const FVector& Point : StagePoints) View.Points += Point;
    // While she builds, a wall steps aside only as long as nobody points at it
    // or draws, so nothing goes from under the cursor.
    const bool bReveal = bAimed && bBuilding && !bLotView && !Drag.bMoved;
    View.Mode |= bReveal << 9;
    if (bReveal) View.Aim = AimFrom;
    if (!bHolding && View.Built == Seen.Built && View.Mode == Seen.Mode && View.Feet.Equals(Seen.Feet, 6.) &&
        View.Guest.Equals(Seen.Guest, 6.) && View.Way.Equals(Seen.Way, .01) && View.Points.Equals(Seen.Points, 4.) &&
        View.Aim.Equals(Seen.Aim, 8.)) return;
    Seen = View;

    // Under her own roof the lid comes off, together with the walls between
    // the lens and the floor. Laying the last plank over her own head does not
    // count: she may still be working on it. The next step she takes does.
    SnazHouse::Room Rooms[2];
    FIntVector Middle[2];
    double Floors[2] = {};
    const double Rise = FMath::Max(.2, Way.Z), SlopeX = Way.X / Rise, SlopeY = Way.Y / Rise;
    for (int32 Who = 0; Who < 2; ++Who)
    {
        FIndoors& In = Indoors[Who];
        if (!bPlain || bStage || bDriving || (Who && !bGuest)) { In.bUnder = false; In.Until = 0.; continue; }
        const FVector At = Who ? PC->Home.Feet : Feet;
        // A jump is not another floor, and neither is a cushion. Counted from
        // there an ordinary ceiling was too low, and the roof came back on.
        if (Who || (!bSitting && (bGrounded || bFlying || FMath::Abs(At.Z - In.Floor) > 140.))) In.Floor = At.Z;
        const int32 Level = FMath::FloorToInt32((In.Floor + 2.) / SnazGrid::Rise);
        const FIntVector Cell(SnazGrid::Snap(At.X), SnazGrid::Snap(At.Y), Level);
        const auto Tall = [&](int32 X, int32 Y, int32 Z)
        {
            const FPlaced* Placed = Pieces.Find(FIntVector(X, Y, Z));
            if (!Placed) { Placed = Pieces.Find(FIntVector(X, Y, Z - 1)); if (Placed && Placed->Levels < 2) Placed = nullptr; }
            return Placed && Placed->bWall;
        };
        SnazHouse::Room Room = SnazHouse::Room::Around([&](int32 X, int32 Y, bool& bWall) -> double
        {
            X += Cell.X;
            Y += Cell.Y;
            bWall = Tall(X, Y, Level) && Tall(X, Y, Level + 1) && Tall(X, Y, Level + 2);
            for (int32 Z = Level + 3; Z <= Level + 18; ++Z)
            {
                const FPlaced* Placed = Pieces.Find(FIntVector(X, Y, Z));
                if (!Placed || !Placed->bSolid || Placed->Hull.GetSize().X < 88. || Placed->Hull.GetSize().Y < 88.) continue;
                const double Under = Z * SnazGrid::Rise - In.Floor;
                if (Under >= SnazHouse::HeadRoom && Under <= SnazHouse::Loft) return Under;
            }
            return 0.;
        });
        const bool bWas = In.bUnder;
        In.bUnder = Room.Cells > 0 && (bWas || !bBuilding || Cell != In.Cell);
        In.Cell = Cell;
        if (!In.bUnder) continue;
        Rooms[Who] = Room;
        Middle[Who] = Cell;
        Floors[Who] = In.Floor;
    }

    // On foot, whatever stands between her and the lens steps aside.
    TArray<FVector, TInlineAllocator<16>> Sights;
    const FVector Across = Camera->GetRightVector();
    if (bPlain && !bStage && !bLotView && (!bBuilding || bReveal))
        for (double Up : {76., 112., 152.}) for (double Side : {-1., 0., 1.})
            Sights.Add(Feet + FVector(0, 0, Up) + Across * (Side * (bDriving ? 95. : 30.)));

    bHolding = false;
    for (auto& Pair : Pieces)
    {
        FPlaced& Placed = Pair.Value;
        bool bLift = false;
        for (int32 Who = 0; Who < 2 && !bLift; ++Who)
            if (Rooms[Who].Cells)
                bLift = Rooms[Who].Hides(Pair.Key.X - Middle[Who].X, Pair.Key.Y - Middle[Who].Y,
                    Placed.Hull.Min.Z - Floors[Who], Placed.Hull.Max.Z - Floors[Who], SlopeX, SlopeY);
        const bool bRoom = bLift;
        if (!bRoom && !Sights.IsEmpty())
        {
            const FVector Gap = Placed.Hull.GetCenter() - Feet;
            if (FMath::Abs(Gap | Across) < 240. && (Gap | Way) > -120.)
                for (const FVector& From : Sights)
                    if (SnazHouse::Between(From, Way, Placed.Hull.Min, Placed.Hull.Max)) { bLift = true; break; }
            // Back at once when the cursor comes near, not in a moment.
            // The lid of the room she is in stays off either way.
            if (bReveal && (bLift || Placed.bHidden))
            {
                const FBox Room = Placed.Hull.ExpandBy(SnazHouse::AimRoom);
                if (SnazHouse::Between(AimFrom - AimWay * 9000., AimWay, Room.Min, Room.Max))
                {
                    bLift = false;
                    Placed.HideUntil = 0.;
                }
            }
        }
        Placed.bLift = bLift;
    }
    if (bStage) HideStage(Now);
    for (auto& Pair : Pieces)
    {
        FPlaced& Placed = Pair.Value;
        bool bHide = bOpening || bRacing;
        if (bGolfCamera)
        {
            const FVector Offset = SnazMotion::Base(Pair.Key) - GolfCenter;
            bHide |= FMath::Abs(Offset.X) < 1000. && FMath::Abs(Offset.Y) < 1300.;
        }
        // Gone for a moment at least, so a doorway does not make it blink.
        if (Placed.bLift) Placed.HideUntil = Now + .4;
        if (!bHide && (Placed.bLift || (Placed.bHidden && bPlain && Now < Placed.HideUntil)))
        {
            bHide = true;
            bHolding |= !Placed.bLift;
        }
        Placed.bHidden = bHide;
        if (USceneComponent* Root = Placed.Root.Get(); Root && Root->IsVisible() == bHide) Root->SetVisibility(!bHide, true);
    }
}

// While somebody talks or throws snowballs, nothing she built comes between
// the lens and the faces, and neither does the rest of that wall.
void ASnazPawn::HideStage(double Now)
{
    TArray<FVector, TInlineAllocator<8>> Heads(StagePoints);
    if (Heads.IsEmpty())
        if (const FSnazPlace* Spot = City->FindPlace(City->Talking))
        {
            Heads.Add(GetActorLocation() + FVector(0, 0, 150));
            Heads.Add(Spot->Position + FVector(0, 0, 150));
            Heads.Add(Spot->Position + FVector(27, 116, 90));
        }
    const FVector Way = -Camera->GetForwardVector(), Across = Camera->GetRightVector();
    double Front = 1.e12;
    struct FSight { FVector From, Head; };
    TArray<FSight, TInlineAllocator<72>> Sights;
    for (const FVector& Head : Heads)
    {
        Front = FMath::Min(Front, Head | Way);
        const double Ground = FMath::Max(0., Head.Z - 150.);
        for (double Up : {30., -25., -80., -130.}) for (double Side : {-1., 0., 1.})
            if (Head.Z + Up > Ground + 8.) Sights.Add({Head + FVector(0, 0, Up) + Across * (Side * 52.), Head});
    }
    TArray<FIntVector> Queue;
    // Nobody pulls a windowsill out from under a cat.
    const auto Seat = [this](FIntVector Cell) { return City->Pets.IsValid() && City->Pets->Holds(Cell); };
    for (auto& Pair : Pieces)
    {
        const FBox& Hull = Pair.Value.Hull;
        const bool bSeat = Seat(Pair.Key);
        for (const FSight& Sight : Sights)
        {
            if (bSeat && Hull.ExpandBy(60.).IsInsideXY(Sight.Head)) continue;
            if (!SnazHouse::Between(Sight.From, Way, Hull.Min, Hull.Max)) continue;
            Pair.Value.bLift = true;
            Queue.Add(Pair.Key);
            break;
        }
    }
    // Half a heart in the air would be worse than none.
    for (int32 I = 0; I < Queue.Num(); ++I)
        for (int32 X = -1; X <= 1; ++X) for (int32 Y = -1; Y <= 1; ++Y) for (int32 Z = -2; Z <= 2; ++Z)
        {
            const FIntVector Cell = Queue[I] + FIntVector(X, Y, Z);
            FPlaced* Next = Pieces.Find(Cell);
            if (!Next || Next->bLift || (Next->Hull.GetCenter() | Way) < Front - 20. || Seat(Cell)) continue;
            Next->bLift = true;
            Queue.Add(Cell);
        }
}

bool ASnazPawn::Smoke(ASnazController& Game)
{
    const auto Fail = [](const TCHAR* Why)
    {
        UE_LOG(LogTemp, Error, TEXT("Snazzikopia building: %s"), Why);
        return false;
    };
    const int32 Before = Count, Credits = Game.Shop.Credits(), WasTurn = QuarterTurns, WasSingles = Singles;
    const bool bWasOver = bOverHUD, bWasBuilding = bBuilding, bWasErasing = bErasePreview;
    const FName WasSelected = Selected;
    const FVector WasAt = GetActorLocation();
    const FRotator WasFacing = GetActorRotation();
    const float WasYaw = DesiredYaw;
    // A real pointer over the window must not choose a piece for the check.
    bOverHUD = true;
    bErasePreview = false;
    SetBuilding(false);
    TeleportToSpot(FSnazHome::Center());
    bBuilding = bInputEnabled = true;
    FSnazPiece Piece;
    const auto Put = [&](const TCHAR* Id, int32 X, int32 Y, int32 Z)
    {
        Piece.Id = Id;
        Piece.Cell = FIntVector(X, Y, Z);
        return PlaceAt(Piece);
    };
    const auto Low = [&](int32 X, int32 Y, int32 Z) { const FPlaced* Placed = Pieces.Find(FIntVector(X, Y, Z)); return Placed ? Placed->Hull.Min.Z : -1.; };
    const auto High = [&](int32 X, int32 Y, int32 Z) { const FPlaced* Placed = Pieces.Find(FIntVector(X, Y, Z)); return Placed ? Placed->Hull.Max.Z : -1.; };
    const auto Dye = [&]() { const FSnazPiece* Now = PieceAt(Piece.Cell); return Now ? int32(Now->Dye) : -1; };

    // A table on a rug and a candle on the table, whatever comes first.
    if (!Put(TEXT("candle"), 14, 38, 4) || Low(14, 38, 4) != 200. || !Put(TEXT("table"), 14, 38, 2) || !Put(TEXT("rug"), 14, 38, 0))
        return Fail(TEXT("no room for a rug, a table and a candle"));
    if (!FMath::IsNearlyEqual(Low(14, 38, 2), High(14, 38, 0), .1) || !FMath::IsNearlyEqual(Low(14, 38, 4), High(14, 38, 2), .1))
        return Fail(TEXT("the furniture floats"));
    if (!GuestErase(FIntVector(14, 38, 0)) || Low(14, 38, 2) != 100. || !FMath::IsNearlyEqual(Low(14, 38, 4), High(14, 38, 2), .1))
        return Fail(TEXT("the table fell with the rug"));
    Undo();
    if (Count != Before + 3 || !FMath::IsNearlyEqual(Low(14, 38, 2), High(14, 38, 0), .1)) return Fail(TEXT("the rug came back beside the table"));
    if (!Put(TEXT("brick"), 14, 39, 2) || Low(14, 39, 2) != 100.) return Fail(TEXT("a brick left the grid"));
    for (int32 I = 0; I < 4; ++I) Undo();

    // Paint is a step of its own, there and back, and a pot is never a piece.
    if (!Put(TEXT("brick"), 14, 38, 0) || !Put(TEXT("dye_cranberry"), 14, 38, 0) || Dye() != 1) return Fail(TEXT("the paint does not stick"));
    const int32 Steps = UndoHistory.Num();
    if (!Put(TEXT("dye_cranberry"), 14, 38, 0) || UndoHistory.Num() != Steps) return Fail(TEXT("the same paint twice is a step"));
    Undo();
    if (Dye() != 0) return Fail(TEXT("undo leaves the paint on"));
    Redo();
    if (Dye() != 1 || !Put(TEXT("dye_rinse"), 14, 38, 0) || Dye() != 0) return Fail(TEXT("redo or the rinse forgot the paint"));
    Undo();
    Undo();
    Undo();
    if (Count != Before) return Fail(TEXT("paint undid more than itself"));
    Piece.Id = TEXT("dye_mint");
    Piece.Cell = FIntVector(14, 38, 0);
    if (ValidPiece(Piece, false) || Put(TEXT("dye_mint"), 14, 38, 0)) return Fail(TEXT("a pot of paint was built"));

    // Five by three over one cell that is taken: fourteen at once, one undo.
    const auto Press = [&](int32 X, int32 Y, int32 Z, const TCHAR* Id)
    {
        if (!Put(Id, X, Y, Z)) return false;
        Drag = FDrag();
        Drag.Piece = Piece;
        Drag.Anchor = Piece.Cell;
        Drag.Serial = Serials;
        Drag.bReady = true;
        BrushHeld(true);
        return true;
    };
    if (!Put(TEXT("brick"), 16, 41, 0) || !Press(14, 40, 0, TEXT("oak"))) return Fail(TEXT("no room to draw"));
    Spread(FIntPoint(4, 2));
    if (!Dragging() || Drag.Cells.Num() != 13 || !Draft || Draft->GetInstanceCount() != 13 || Count != Before + 2) return Fail(TEXT("a pull is not fourteen pieces"));
    BrushHeld(false);
    if (Dragging() || Draft || Count != Before + 15) return Fail(TEXT("the floor did not land"));
    Undo();
    if (Count != Before + 1) return Fail(TEXT("one undo does not take the whole floor"));
    Redo();
    if (Count != Before + 15) return Fail(TEXT("one redo does not bring the floor back"));
    // The same way out again, and that is one step too.
    Drag = FDrag();
    Drag.Anchor = FIntVector(14, 40, 0);
    Drag.bErase = Drag.bReady = true;
    if (!GuestErase(Drag.Anchor)) return Fail(TEXT("cannot begin to erase"));
    Drag.Serial = Serials;
    BrushHeld(true);
    Spread(FIntPoint(4, 2));
    BrushHeld(false);
    if (Count != Before) return Fail(TEXT("a pull does not erase"));
    Undo();
    if (Count != Before + 15) return Fail(TEXT("one undo does not bring back what a pull erased"));
    Undo();
    Undo();
    // Somebody else in between keeps a step of his own, and letting go lands nothing.
    if (!Press(14, 40, 0, TEXT("oak"))) return Fail(TEXT("no room for two"));
    Spread(FIntPoint(2, 0));
    if (!PlaceAt([] { FSnazPiece Other; Other.Id = TEXT("brick"); Other.Cell = FIntVector(6, 44, 0); return Other; }(), true)) return Fail(TEXT("no room for player two"));
    BrushHeld(false);
    if (Count != Before + 4) return Fail(TEXT("two at once lost a piece"));
    Undo();
    if (Count != Before + 2) return Fail(TEXT("two builders share a step"));
    Undo();
    Undo();
    if (!Press(14, 40, 0, TEXT("oak"))) return Fail(TEXT("no room to change her mind"));
    Spread(FIntPoint(3, 0));
    DropBrush();
    BrushHeld(false);
    if (Count != Before + 1) return Fail(TEXT("a row landed that was called off"));
    Undo();

    // A room of five by five around her: walls two high, then the roof.
    for (int32 Z : {0, 2}) for (int32 I = -3; I < 3; ++I)
        if (!Put(TEXT("brick"), 12 + I, 35, Z) || !Put(TEXT("brick"), 15, 38 + I, Z) || !Put(TEXT("brick"), 12 - I, 41, Z) || !Put(TEXT("brick"), 9, 38 - I, Z))
            return Fail(TEXT("no room for a house"));
    if (!Put(TEXT("sofa"), 13, 39, 0)) return Fail(TEXT("no room for a chair"));
    ShowPieces();
    if (!Press(9, 35, 4, TEXT("deck"))) return Fail(TEXT("no room for a roof"));
    Spread(FIntPoint(6, 6));
    BrushHeld(false);
    // The clock stands still in here, and so would whatever is hidden for a moment.
    const auto Look = [&]()
    {
        for (auto& Pair : Pieces) Pair.Value.HideUntil = 0.;
        UpdateCamera(0.f, true);
        ShowPieces();
    };
    const auto Shown = [&](int32 X, int32 Y, int32 Z) { const FPlaced* Placed = Pieces.Find(FIntVector(X, Y, Z)); return Placed && !Placed->bHidden && Placed->Root->IsVisible(); };
    ShowPieces();
    if (Count != Before + 98 || !Shown(12, 38, 4) || !Shown(9, 38, 0)) return Fail(TEXT("the roof went away while she was laying it"));
    SetActorLocation(FSnazHome::Center() + FVector(100, 0, 0));
    ShowPieces();
    if (Shown(12, 38, 4)) return Fail(TEXT("the roof stays on over her head"));
    for (int32 Turn = 0; Turn < 4; ++Turn)
    {
        RotateView(1);
        Look();
        // Whatever is left of the walls stands behind the room.
        const FVector Way = -Camera->GetForwardVector();
        // Not even when she points at the floor.
        AimWay = -Way;
        AimFrom = GetActorLocation();
        bAimed = true;
        ShowPieces();
        int32 Walls = 0;
        for (const auto& Pair : Pieces)
        {
            if (FMath::Abs(Pair.Key.X - 12) > 3 || FMath::Abs(Pair.Key.Y - 38) > 3) continue;
            const bool bRoof = Pair.Key.Z == 4, bChair = Pair.Key == FIntVector(13, 39, 0);
            const bool bNear = (FMath::Abs(Pair.Key.X - 12) == 3 && (Pair.Key.X - 12) * Way.X > 0.) || (FMath::Abs(Pair.Key.Y - 38) == 3 && (Pair.Key.Y - 38) * Way.Y > 0.);
            const bool bCorner = FMath::Abs(Pair.Key.X - 12) == 3 && FMath::Abs(Pair.Key.Y - 38) == 3;
            if (bRoof && !Pair.Value.bHidden) return Fail(TEXT("a piece of the roof hangs over the room"));
            if (bChair && Pair.Value.bHidden && FVector::Dist2D(Pair.Value.Hull.GetCenter(), GetActorLocation()) > 200.) return Fail(TEXT("the chair left with the roof"));
            if (!bRoof && !bChair && !bCorner && Pair.Value.bHidden != bNear) return Fail(TEXT("the wrong wall stepped aside"));
            Walls += !bRoof && !bChair && !Pair.Value.bHidden;
        }
        if (Walls < 20) return Fail(TEXT("no wall is left"));
    }
    bAimed = false;
    SetGolfCamera(true, FSnazHome::Center());
    ShowPieces();
    if (Shown(12, 35, 0) || Shown(15, 38, 0) || Shown(12, 41, 0)) return Fail(TEXT("a house stands on the green"));
    SetGolfCamera(false, FSnazHome::Center());
    ShowPieces();
    if (Shown(12, 38, 4) || (!Shown(12, 35, 0) && !Shown(12, 41, 0))) return Fail(TEXT("golf forgot what was hidden"));
    bBuilding = false;
    SetActorLocation(FSnazHome::Center() - FVector(0, 700, 0));
    Indoors[0].bUnder = false;
    Look();
    if (!Shown(12, 38, 4) || !Shown(9, 38, 2)) return Fail(TEXT("the roof does not come back"));
    // Close behind each of the four walls in turn she stays in sight.
    for (int32 Turn = 0; Turn < 4; ++Turn)
    {
        RotateView(1);
        const FVector Way = -FRotator(0, DesiredYaw, 0).Vector();
        SetActorLocation(FSnazHome::Center() - FVector(FMath::Sign(Way.X) * 390., FMath::Sign(Way.Y) * 390., 0));
        Look();
        const FVector Head = GetActorLocation() + FVector(0, 0, 130);
        for (const auto& Pair : Pieces)
            if (!Pair.Value.bHidden && SnazHouse::Between(Head, -Camera->GetForwardVector(), Pair.Value.Hull.Min, Pair.Value.Hull.Max))
                return Fail(TEXT("she is lost behind her own house"));
    }
    // The same while she builds, but whatever she points at is there at once.
    {
        bBuilding = true;
        const FVector Way = -Camera->GetForwardVector(), Head = GetActorLocation() + FVector(0, 0, 130);
        const auto Covers = [&](bool bWant)
        {
            int32 Total = 0;
            for (const auto& Pair : Pieces)
                if (SnazHouse::Between(Head, Way, Pair.Value.Hull.Min, Pair.Value.Hull.Max)) Total += Pair.Value.bHidden == bWant;
            return Total;
        };
        AimWay = -Way;
        AimFrom = GetActorLocation() + Camera->GetRightVector() * 900.;
        bAimed = true;
        Look();
        if (!Covers(true) || Covers(false)) return Fail(TEXT("she is lost behind her own house while she builds"));
        AimFrom = Head;
        ShowPieces();
        if (Covers(true)) return Fail(TEXT("a wall is not there when she points at it"));
        bAimed = bBuilding = false;
    }
    while (Count > Before && !UndoHistory.IsEmpty()) Undo();

    DesiredYaw = WasYaw;
    TeleportToSpot(WasAt);
    SetActorRotation(WasFacing);
    Selected = WasSelected;
    QuarterTurns = WasTurn;
    Singles = WasSingles;
    bErasePreview = bWasErasing;
    SetBuilding(bWasBuilding);
    bOverHUD = bWasOver;
    Game.Toast.Reset();
    if (Count != Before || Game.Shop.Credits() != Credits) return Fail(TEXT("the check left something behind"));
    UE_LOG(LogTemp, Display, TEXT("Snazzikopia building passed"));
    return true;
}
