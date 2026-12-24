#include "SnazPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazIntro.h"

namespace SnazMotion
{
    constexpr float Radius = 29.f;
    constexpr float Height = 166.f;
    constexpr float Gravity = 2300.f;
    constexpr double StepHeight = 51.0;
    constexpr int32 HistoryLimit = 256;

    FVector Base(const FIntVector& Cell)
    {
        return FVector(Cell.X * SnazGrid::Width, Cell.Y * SnazGrid::Width, Cell.Z * SnazGrid::Rise);
    }

    int32 Levels(const FSnazBlock& Block)
    {
        return Block.Height <= SnazGrid::Rise + 0.01f ? 1 : 2;
    }

    static bool Inside(const FIntVector& Cell, FIntPoint Min, FIntPoint Max)
    {
        return Cell.X >= Min.X && Cell.X <= Max.X && Cell.Y >= Min.Y && Cell.Y <= Max.Y;
    }

    // Exact old-land cells made unavailable by the new waterfront. Restrict
    // the exception to loading saved pieces, including later resaves. The
    // old bridge already blocked the bottom two levels at (24,35).
    static bool LegacyWaterfront(const FIntVector& Cell, int32 Levels)
    {
        const bool Rail = (Cell.X == 4 && Cell.Y >= 31 && Cell.Y <= 35) ||
            (Cell.Y == 30 && Cell.X >= 5 && Cell.X <= 10);
        if (Rail) return Cell.Z <= 1 && Cell.Z + Levels >= 2;
        if (Cell.X == 8 && Cell.Y == 28) return Cell.Z <= 2;
        if (Cell.X < 22 || Cell.X > 24 || Cell.Y < 31 || Cell.Y > 35 || Cell.Z > 18) return false;
        return Cell.X != 24 || Cell.Y != 35 || Cell.Z >= 2;
    }

    static FSnazPiece KitPart(const FSnazPiece& Kit, const FSnazKitMember& Member)
    {
        FIntVector Offset = Member.Offset;
        SnazGrid::RotateOffset(Offset.X, Offset.Y, Kit.Turn);
        FSnazPiece Part;
        Part.Id = Member.Id;
        Part.Cell = Kit.Cell + Offset;
        Part.Turn = (Member.Turn + Kit.Turn) % 4;
        return Part;
    }

    FString Slot(int64 Revision)
    {
        // Keep the previous complete snapshot until a newer save succeeds.
        return (Revision & 1) ? TEXT("Snazzikopia_Builds_A") : TEXT("Snazzikopia_Builds_B");
    }
}

ASnazPawn::ASnazPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Feet")));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("IsometricCamera"));
    Camera->SetupAttachment(GetRootComponent());
    Camera->SetAbsolute(true, true, false);
    Camera->ProjectionMode = ECameraProjectionMode::Orthographic;
    Camera->bConstrainAspectRatio = false;
    Camera->bAutoCalculateOrthoPlanes = false;
    Camera->bUpdateOrthoPlanes = false;
    Camera->OrthoNearClipPlane = 1.f;
    Camera->OrthoFarClipPlane = 30000.f;
    Camera->OrthoWidth = DesiredWidth;
}

void ASnazPawn::BeginPlay()
{
    Super::BeginPlay();
    UpdateCamera(0.f, true);
}

void ASnazPawn::SetCity(ASnazCity* InCity, bool bLoadBuilds)
{
    if (InCity == City) return;
    if (bDirty) WriteSave(false);
    ClearGhost();
    ClearPieces();
    UndoHistory.Reset();
    RedoHistory.Reset();
    Revision = 0;
    bDirty = false;
    bTemporary = !bLoadBuilds;
    City = InCity;
    if (!City || City->Blocks.IsEmpty()) return;
    Selected = City->Blocks[0].Id;
    if (bLoadBuilds) ReadSave(false);
}

void ASnazPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bDirty) WriteSave(false);
    ClearGhost();
    ClearPieces();
    Super::EndPlay(Reason);
}

void ASnazPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // Bounded substeps keep a missed frame from sending the player through a wall.
    const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.15f);
    if (IsValid(City.Get()) && bInputEnabled)
    {
        const int32 Steps = FMath::Max(1, FMath::CeilToInt(Dt * 100.f));
        for (int32 I = 0; I < Steps; ++I) Simulate(Dt / Steps);
    }
    else
    {
        CancelMove();
    }
    if (City) Drive.Tick(City.Get(),Dt,bDriving);
    UpdateCamera(Dt, false);
    RefreshTarget();
    if (bDirty)
    {
        SaveDelay -= DeltaSeconds;
        if (SaveDelay <= 0.f) WriteSave(false);
    }
}

void ASnazPawn::RotateView(int32 Steps)
{
    float& Yaw = bLotView ? LotYaw : DesiredYaw;
    Yaw = FRotator::NormalizeAxis(Yaw + Steps * 90.f);
}

void ASnazPawn::Zoom(float WheelDelta)
{
    const float Factor = FMath::Pow(.84f, WheelDelta);
    if (bLotView) LotZoom = FMath::Clamp(LotZoom * Factor, .45f, 1.65f);
    else DesiredWidth = FMath::Clamp(DesiredWidth * Factor, 850.f, 4800.f);
}

FVector ASnazPawn::GetCameraLocation() const
{
    return Camera->GetComponentLocation();
}

void ASnazPawn::SetOpening(bool bEnabled)
{
    if (bOpening == bEnabled) return;
    bOpening = bEnabled;
    // Saved construction may cover the lens or the cast's opening marks.
    // Only visibility changes, exactly as for the marathon.
    for (const auto& Pair : Pieces)
        if (Pair.Value.Root.IsValid()) Pair.Value.Root->SetVisibility(!bEnabled, true);
    if (bOpening)
    {
        IntroTime = 0.f;
        if (City)
            if (const auto* Home = City->FindPlace(TEXT("home"))) SetActorLocation(Home->Position);
        UpdateCamera(0.f, true);
    }
    else
    {
        Camera->ProjectionMode = ECameraProjectionMode::Orthographic;
        Camera->SetFieldOfView(90.f);
        if (!Pieces.IsEmpty()) TeleportToSpot(GetActorLocation());
        // A direct start during a close-up must not inherit a telephoto lens.
        if (IntroTime < SnazIntro::Duration) UpdateCamera(0.f,true);
    }
}

void ASnazPawn::SetRacing(bool bEnabled)
{
    // A creative build can span a whole bridge. Clear the race route without
    // editing any saved pieces or changing the undo stack.
    bRacing = bEnabled;
    for (const auto& Pair : Pieces)
        if (Pair.Value.Root.IsValid()) Pair.Value.Root->SetVisibility(!bEnabled, true);
    if (!bEnabled) TeleportToSpot(GetActorLocation());
}

void ASnazPawn::SetRideView(bool bEnabled)
{
    bRideView = bEnabled;
    Camera->ProjectionMode = bEnabled ? ECameraProjectionMode::Perspective : ECameraProjectionMode::Orthographic;
    if (!bEnabled) UpdateCamera(0.f,true);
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

float ASnazPawn::LotFloor(FVector Feet) const
{
    // Use the actual tread and slab heights rather than rounding to a full
    // block. Non-solid decorations never raise the guest off the floor.
    const double Head = Feet.Z + 202.;
    double Top = 0.;
    for (const auto& Pair : Pieces)
    {
        const FPlaced& Placed = Pair.Value;
        if (!Placed.bSolid) continue;
        for (const FBox& Box : Placed.Bounds)
        {
            if (Box.Min.Z >= Head || Box.Max.Z <= Top || Box.Max.Z > SnazGrid::Ceiling) continue;
            Feet.Z = Box.Max.Z - .5;
            if (SnazGrid::TouchesPlayer(Feet, SnazMotion::Radius, SnazMotion::Height, Box.Min, Box.Max))
                Top = Box.Max.Z;
        }
    }
    return static_cast<float>(Top);
}

void ASnazPawn::SetLotView(bool bEnabled, FVector Center, float Span)
{
    if (bEnabled)
    {
        if (!bLotView)
        {
            LotYaw = 0.f;
            LotZoom = 1.f;
        }
        LotCenter = Center;
        LotSpan = FMath::Max(Span, 100.f);
    }
    bLotView = bEnabled;
    UpdateCamera(0.f, true);
}

void ASnazPawn::SetGolfCamera(bool bEnabled, FVector Center)
{
    bGolfCamera = bEnabled;
    GolfCenter = Center;
    // A player-built wall over the green should neither hide the game nor
    // disappear from the save. Restore its exact shape after the round.
    for (const auto& Pair : Pieces)
    {
        const FVector Offset = SnazMotion::Base(Pair.Key) - Center;
        if (Pair.Value.Root.IsValid() && FMath::Abs(Offset.X) < 1000 && FMath::Abs(Offset.Y) < 1300)
            Pair.Value.Root->SetVisibility(!bEnabled, true);
    }
    UpdateCamera(0.f, true);
}

void ASnazPawn::UpdateCamera(float Dt, bool bSnap)
{
    if (bRideView) return;
    if (bOpening)
    {
        const float Previous = IntroTime;
        IntroTime = FMath::Min(SnazIntro::Duration,IntroTime + FMath::Min(.1f,Dt));
        if (City && Previous<SnazIntro::ReadAt && IntroTime>=SnazIntro::ReadAt)
            City->Sound(TEXT("cat"));
        SnazIntro::Frame(*Camera,Cast<APlayerController>(GetController()),Previous,IntroTime,
                         Focus,ViewYaw,ViewPitch);
        return;
    }
    if (City && City->FramingAda())
    {
        int32 Width=0, Height=0;
        if (const auto* PC=Cast<APlayerController>(GetController()))
            PC->GetViewportSize(Width,Height);
        const float Aspect=Height>0 ? static_cast<float>(Width)/Height : 16.f/9.f;
        // Leave the lower third for the ticket on widescreen displays.
        // Use a short eye distance to keep foreground buildings out.
        const FRotator Angle(-7.,15.,0.);
        const FVector DogFocus=City->AdaHead()-FVector(0,0,39);
        Camera->OrthoWidth=FMath::Max(188.f,142.f*Aspect);
        Camera->SetWorldLocationAndRotation(DogFocus-Angle.Vector()*145.,Angle);
        bLeavingPortrait=true;
        return;
    }
    if (bLeavingPortrait)
    {
        bLeavingPortrait=false;
        bSnap=true;
    }
    if (bGolfCamera)
    {
        int32 Width = 0, Height = 0;
        if (const auto* PC = Cast<APlayerController>(GetController()))
            PC->GetViewportSize(Width, Height);
        const float Aspect = Height > 0 ? static_cast<float>(Width) / Height : 16.f / 9.f;
        Camera->OrthoWidth = FMath::Max(2730.f, 1790.f * Aspect);
        const FRotator Angle(-64, 0, 0);
        Camera->SetWorldLocationAndRotation(GolfCenter + FVector(100,0,0) - Angle.Vector() * 5600.0, Angle);
        return;
    }
    FVector DesiredFocus = GetActorLocation() + FVector(0, 0, 95);
    float YawTarget = DesiredYaw;
    float WidthTarget = DesiredWidth;
    float PitchTarget = -37.f;
    double CameraDistance = 5600.;
    if (bEnclosed && !bDriving)
    {
        WidthTarget=FMath::Max(2050.f,DesiredWidth);
        CameraDistance=2650.;
        PitchTarget=-39.f;
    }
    else if (bDriving)
    {
        // Absorb camera lag at speed without rotating the player's controls.
        // The normal isometric view stays put as the car spins beneath it.
        DesiredFocus+=Motion.GetClampedToMaxSize(1450.)*.16;
        WidthTarget=FMath::Max(1300.f,DesiredWidth)+float(Motion.Size2D()*.23);
        CameraDistance=2100.;
    }
    else if (bLotView)
    {
        int32 W = 0, H = 0;
        if (const auto* PC = Cast<APlayerController>(GetController())) PC->GetViewportSize(W, H);
        const float Aspect = H > 0 ? static_cast<float>(W) / H : 16.f / 9.f;
        // North up, west gate to the left. Leave room above and below for
        // both toolbars, even on a wide display. Keep the regular zoom intact.
        DesiredFocus = LotCenter + FVector(0, 0, -24);
        YawTarget = LotYaw;
        PitchTarget = -50.f;
        WidthTarget = LotSpan * LotZoom * FMath::Max(2.f, 1.35f * Aspect);
        CameraDistance = 1.22 * LotSpan;
    }
    else if (City && !City->Talking.IsNone())
    {
        // Put the actors in the upper two thirds, clear of the dialogue ticket.
        const auto* Spot = City->FindPlace(City->Talking);
        if (Spot)
        {
            const bool bWide = !Spot->Act.IsEmpty() && Spot->Id != TEXT("bowery");
            const bool bHome = Spot->Id == TEXT("home");
            const double Span = FVector::Dist2D(Spot->Position, GetActorLocation());
            // Keep the near plane inside the opposite storefront. Stages
            // focus 180 cm beyond Snazzica, so leave space for her head.
            CameraDistance=bHome?800.:(bWide?355.:220.)+Span*.5;
            const FVector Offset = bWide ? FVector(180,0,0) : FVector(0,bHome ? 0 : 52,12);
            DesiredFocus = (Spot->Position + GetActorLocation()) * .5 + Offset;
            WidthTarget = (bWide ? 1370.f : 736.f) + static_cast<float>(Span);
            PitchTarget = bWide ? -23.f : -21.f;
            YawTarget = bHome ? -17.f : -9.f;
            if (const ASnazController* PC=Cast<ASnazController>(GetController());
                PC && PC->Screen==TEXT("Battle"))
            {
                // Keep the arc of a throw and the top of the hat in view.
                // The short viewing distance clears the foreground lamps.
                int32 ScreenW=0,ScreenH=0;
                PC->GetViewportSize(ScreenW,ScreenH);
                const float Aspect=ScreenH>0 ? float(ScreenW)/ScreenH : 16.f/9.f;
                WidthTarget=FMath::Max(765.f,432.f*Aspect);
                DesiredFocus=(Spot->Position+GetActorLocation())*.5+FVector(0,44,61);
                CameraDistance=195.;
            }
        }
    }
    const float Blend = bSnap ? 1.f : 1.f - FMath::Exp(-10.f * Dt);
    ViewYaw = FRotator::NormalizeAxis(ViewYaw + FMath::FindDeltaAngleDegrees(ViewYaw, YawTarget) * Blend);
    Focus += (DesiredFocus - Focus) * Blend;
    Camera->OrthoWidth += (WidthTarget - Camera->OrthoWidth) * Blend;
    ViewPitch += (PitchTarget - ViewPitch) * Blend;
    const FRotator Angle(ViewPitch, ViewYaw, 0);
    if (bLotView)
    {
        // Keep foreground towers behind the near plane. Pull the lens back
        // only as high as needed for builds on the near side of the plot.
        const FVector Forward = Angle.Vector();
        CameraDistance = FMath::Max(CameraDistance, FVector::DotProduct(Focus-GetActorLocation(), Forward) + 205.);
        if (const ASnazController* PC=Cast<ASnazController>(GetController()); PC && PC->Home.Active())
            CameraDistance=FMath::Max(CameraDistance,FVector::DotProduct(Focus-PC->Home.Feet,Forward)+205.);
        for (const auto& Pair : Pieces)
        {
            FVector Roof = SnazMotion::Base(Pair.Key);
            if (FMath::Abs(Roof.X-LotCenter.X) > LotSpan*.5 ||
                FMath::Abs(Roof.Y-LotCenter.Y) > LotSpan*.5) continue;
            Roof.Z += Pair.Value.Levels * SnazGrid::Rise;
            CameraDistance = FMath::Max(CameraDistance, FVector::DotProduct(Focus-Roof, Forward) + 770.);
        }
    }
    Camera->SetWorldLocationAndRotation(Focus - Angle.Vector() * CameraDistance, Angle);
}

bool ASnazPawn::CursorRay(FVector& Origin, FVector& Direction, double& Distance,
    const FVector2D* ScreenPos) const
{
    const APlayerController* PC = Cast<APlayerController>(GetController());
    if (!ScreenPos && bPadCursor) ScreenPos = &PadCursor;
    if (!PC || !(ScreenPos ? PC->DeprojectScreenPositionToWorld(ScreenPos->X,ScreenPos->Y,Origin,Direction)
                              : PC->DeprojectMousePositionToWorld(Origin,Direction)) || Direction.Z >= -1.e-6)
        return false;
    Distance = -Origin.Z / Direction.Z;
    return Distance > 0.0;
}

FVector ASnazPawn::CursorGround() const
{
    FVector Origin, Direction;
    double Distance;
    if (CursorRay(Origin, Direction, Distance)) return Origin + Direction * Distance;
    FVector Here = GetActorLocation();
    Here.Z = 0.0;
    return Here;
}

void ASnazPawn::SetMoveInput(FVector2D RightForward, float Rise, bool bRun)
{
    MoveInput = RightForward.SizeSquared() > 1.0 ? RightForward.GetSafeNormal() : RightForward;
    VerticalInput = FMath::Clamp(Rise, -1.f, 1.f);
    bRunning = bRun;
    if (!MoveInput.IsNearlyZero()) Path.Reset();
}

void ASnazPawn::CancelMove()
{
    bHandbrake = false;
    Drive.Reset();
    Path.Reset();
    MoveInput = FVector2D::ZeroVector;
    VerticalInput = 0.f;
    Motion.X = Motion.Y = 0.0;
    if (bFlying) Motion.Z = 0.0;
    JumpBuffer = 0.f;
    bMoving = false;
}

void ASnazPawn::MoveTo(FVector Feet)
{
    if (!City || !bInputEnabled || Feet.ContainsNaN()) return;
    CancelMove();
    Waypoint = 0;
    StuckTime = 0.f;
    const FVector Start = GetActorLocation();
    const double Z = Start.Z;
    const auto Route = SnazGrid::Route({Start.X, Start.Y}, {Feet.X, Feet.Y},
        [this, Z](double X, double Y) { return !Blocked(FVector(X, Y, Z)); });
    for (const SnazGrid::Point& P : Route) Path.Emplace(P.X, P.Y, Z);
    if (Path.IsEmpty()) City->Notify(TEXT("Try a little closer, or fly over."));
}

void ASnazPawn::TeleportToSpot(FVector Feet)
{
    if (Feet.ContainsNaN()) return;
    Feet.Z = FMath::Clamp(Feet.Z, 0.0, static_cast<double>(SnazGrid::Ceiling));
    if (City && Blocked(Feet))
    {
        // A saved tower could cover an arrival marker. Prefer a clear spot on
        // the neighboring pavement, then try landing on the roof itself.
        bool bFound = false;
        const FVector Origin = Feet;
        for (int32 Ring = 1; Ring <= 8 && !bFound; ++Ring)
        {
            for (int32 I = 0; I < 16; ++I)
            {
                const FVector Offset = FRotator(0, I * 22.5, 0).Vector() * (Ring * 50.0);
                if (!Blocked(Origin + Offset))
                {
                    Feet = Origin + Offset;
                    bFound = true;
                    break;
                }
            }
        }
        while (!bFound && Feet.Z < SnazGrid::Ceiling)
        {
            Feet.Z = FMath::Min(Feet.Z + 50.0, static_cast<double>(SnazGrid::Ceiling));
            bFound = !Blocked(Feet);
        }
        if (!bFound)
        {
            City->Notify(TEXT("That landing is blocked."));
            return;
        }
    }
    CancelMove();
    Motion = FVector::ZeroVector;
    bFlying = false;
    bGrounded = Feet.Z <= 0.0 || (City && Blocked(Feet - FVector(0, 0, 1)));
    Coyote = bGrounded ? 0.1f : 0.f;
    SetActorLocation(Feet);
    UpdateCamera(0.f, true);
}

void ASnazPawn::Jump()
{
    if (bInputEnabled && !bFlying && !bDriving) JumpBuffer = 0.13f;
}

void ASnazPawn::ToggleFlight()
{
    if (!City || !bInputEnabled) return;
    CancelMove();
    bFlying = !bFlying;
    Motion.Z = 0.0;
    bGrounded = false;
    Coyote = 0.f;
    if (bFlying)
    {
        FVector Feet = GetActorLocation();
        StepVertical(Feet, 45.0);
        SetActorLocation(Feet);
    }
    City->Sound(TEXT("flight"));
    City->Notify(bFlying ? TEXT("Flying  ·  Space up, Ctrl down") : TEXT("Back to walking"));
}

bool ASnazPawn::Blocked(FVector Feet) const
{
    const double Clearance = bDriving ? 62. : SnazMotion::Radius;
    if (Feet.Z < 0.0 || Feet.Z > SnazGrid::Ceiling) return true;
    if (bDriving && bEnclosed)
        return Drive.Clearance(Feet, GetActorRotation().Yaw, [this](FVector At,double R,double H)
        {
            // Leave standing room for the driver if she exits a short car
            // under a half-block deck or the police impound it there.
            H=FMath::Max(H,double(SnazMotion::Height));
            return !City->IsLand(At) || City->IsBlocked(At,R,H) || StreetBlocked(At,R,H);
        });
    if (!City->IsLand(Feet) || City->IsBlocked(Feet, Clearance, SnazMotion::Height)) return true;
    return !bRacing && !bGolfCamera && StreetBlocked(Feet, Clearance, SnazMotion::Height);
}

bool ASnazPawn::StreetBlocked(FVector Feet, float Radius, float Height) const
{
    if (Pieces.IsEmpty()) return false;
    const double Clearance = Radius;
    // Only check the handful of build cells touching the character's cylinder.
    const int32 From = FMath::FloorToInt32(Feet.Z / SnazGrid::Rise) - 1;
    const int32 To = FMath::FloorToInt32((Feet.Z + Height) / SnazGrid::Rise);
    for (int32 X = SnazGrid::Snap(Feet.X - Clearance); X <= SnazGrid::Snap(Feet.X + Clearance); ++X)
    for (int32 Y = SnazGrid::Snap(Feet.Y - Clearance); Y <= SnazGrid::Snap(Feet.Y + Clearance); ++Y)
    for (int32 Z = From; Z <= To; ++Z)
    {
        const FPlaced* Placed = Pieces.Find(FIntVector(X, Y, Z));
        if (!Placed || !Placed->bSolid) continue;
        for (const FBox& Box : Placed->Bounds)
            if (SnazGrid::TouchesPlayer(Feet, Clearance, Height, Box.Min, Box.Max))
                return true;
    }
    return false;
}

bool ASnazPawn::StepVertical(FVector& Feet, double Delta) const
{
    const FVector Travel(0, 0, Delta);
    if (!Blocked(Feet + Travel))
    {
        Feet += Travel;
        return true;
    }
    // Stop flush with the floor/ceiling, even with a large frame delta.
    double Low = 0.0;
    double High = 1.0;
    for (int32 I = 0; I < 12; ++I)
    {
        const double Mid = (Low + High) * 0.5;
        if (Blocked(Feet + Travel * Mid)) High = Mid;
        else Low = Mid;
    }
    Feet += Travel * Low;
    return false;
}

void ASnazPawn::StepSideways(FVector& Feet, FVector Delta) const
{
    if (Delta.IsNearlyZero()) return;
    if (!Blocked(Feet + Delta))
    {
        Feet += Delta;
        return;
    }
    if (bFlying || bDriving || !bGrounded) return;
    FVector Raised = Feet + FVector(0, 0, SnazMotion::StepHeight);
    if (Blocked(Raised) || Blocked(Raised + Delta)) return;
    Raised += Delta;
    StepVertical(Raised, -SnazMotion::StepHeight);
    Feet = Raised;
}

void ASnazPawn::Simulate(float Dt)
{
    FVector Feet = GetActorLocation();
    const FVector Previous = Feet;
    const FVector Forward = FRotator(0, ViewYaw, 0).Vector();
    const FVector Right(-Forward.Y, Forward.X, 0);
    FVector Direction = Forward * MoveInput.Y + Right * MoveInput.X;
    const double Speed = bDriving ? (bRunning ? 1450.0 : 960.0) : bFlying ? (bRunning ? 1350.0 : 720.0) : (bRunning ? 810.0 : 420.0);
    const bool bFollowing = Path.IsValidIndex(Waypoint);
    if (bFollowing)
    {
        FVector Offset = Path[Waypoint] - Feet;
        Offset.Z = 0.0;
        const double Stride = Speed * Dt;
        Direction = Stride > 0 && Offset.SizeSquared() <= Stride*Stride
            ? Offset / Stride : Offset.GetSafeNormal();
    }
    if (bDriving)
    {
        const FRotator Before=GetActorRotation();
        const double Yaw=Drive.Step(Dt,Direction,MoveInput,bRunning,bHandbrake,bFollowing,Before.Yaw,Motion);
        SetActorRotation(FRotator(0,Yaw,0));
        if (bEnclosed && Blocked(Feet)) SetActorRotation(Before);
    }
    else
    {
        const double Blend = bFollowing ? 1.0 : 1.0 - FMath::Exp(-22.0 * Dt);
        Motion.X += (Direction.X * Speed - Motion.X) * Blend;
        Motion.Y += (Direction.Y * Speed - Motion.Y) * Blend;
    }

    bGrounded = !bFlying && Motion.Z <= 0.0 && Blocked(Feet - FVector(0, 0, 0.5));
    Coyote = bGrounded ? 0.1f : FMath::Max(0.f, Coyote - Dt);
    if (bFlying)
    {
        Motion.Z = VerticalInput * 525.0;
    }
    else if (JumpBuffer > 0.f && Coyote > 0.f)
    {
        Motion.Z = 765.0;
        JumpBuffer = Coyote = 0.f;
        bGrounded = false;
        City->Sound(TEXT("jump"));
    }
    else
    {
        Motion.Z = bGrounded ? 0.0 : FMath::Max(Motion.Z - SnazMotion::Gravity * Dt, -1500.0);
    }
    JumpBuffer = FMath::Max(0.f, JumpBuffer - Dt);
    StepSideways(Feet, FVector(Motion.X * Dt, 0, 0));
    StepSideways(Feet, FVector(0, Motion.Y * Dt, 0));
    if (Motion.Z != 0.0 && !StepVertical(Feet, Motion.Z * Dt))
    {
        bGrounded = !bFlying && Motion.Z < 0.0;
        Motion.Z = 0.0;
    }
    if (bDriving) Drive.Resolve(Dt,Previous,Feet,Motion,bGrounded);
    SetActorLocation(Feet);

    if (bFollowing && FVector::DistSquared2D(Feet, Path[Waypoint]) < 1.) ++Waypoint;
    const FVector Travel = Feet - Previous;
    bMoving = Travel.SizeSquared2D() > 1.e-5;
    if (bMoving && !bDriving)
    {
        const double Yaw = GetActorRotation().Yaw;
        const double Turn = FMath::FindDeltaAngleDegrees(Yaw, Travel.Rotation().Yaw);
        SetActorRotation(FRotator(0, Yaw + Turn * (1.0 - FMath::Exp(-18.0 * Dt)), 0));
        if (bGrounded)
        {
            StepDistance += Travel.Size2D();
            if (StepDistance > 148.0)
            {
                StepDistance = 0.0;
                City->Sound(TEXT("step"));
            }
        }
    }
    StuckTime = bFollowing && !bMoving ? StuckTime + Dt : 0.f;
    if (bFollowing && (StuckTime > 0.16f || !Path.IsValidIndex(Waypoint))) CancelMove();
}

void ASnazPawn::SetBuilding(bool bEnabled)
{
    bBuilding = bEnabled;
    CancelMove();
    RefreshTarget();
}

void ASnazPawn::Select(FName Id)
{
    if (!City || !City->FindBlock(Id)) return;
    Selected = Id;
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
        for (const FBox& Box : Placed.Bounds)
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
    Cell = Candidate.Cell;
    bPlaceOK = bValid && ResolvePlacement(Candidate, nullptr);
    return bValid;
}

void ASnazPawn::RefreshTarget()
{
    bCanPlace = bCanErase = false;
    FSnazPiece Candidate;
    Candidate.Id = Selected;
    Candidate.Turn = QuarterTurns;
    if (bOverHUD || !bBuilding || !bInputEnabled ||
        !TraceTarget(nullptr, Candidate, EraseCell, bCanErase))
    {
        ClearGhost();
        return;
    }
    PlaceCell = Candidate.Cell;
    if (bErasePreview)
    {
        // Keep the ray hit for the eraser without obscuring it with a new piece.
        Target = SnazMotion::Base(bCanErase ? EraseCell : PlaceCell);
        ClearGhost();
        return;
    }
    Target = SnazMotion::Base(PlaceCell);
    bCanPlace = ResolvePlacement(Candidate, nullptr);
    if (!bCanPlace)
    {
        ClearGhost();
        return;
    }
    if (!Ghost || Preview.Id != Selected || Preview.Turn != QuarterTurns)
    {
        ClearGhost();
        Ghost = City->MakeBlock(Selected, Target, QuarterTurns, true);
    }
    else if (Preview.Cell != PlaceCell)
    {
        Ghost->SetWorldLocation(Target);
    }
    Preview = Candidate;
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

bool ASnazPawn::ValidPiece(const FSnazPiece& Piece, bool bCheckPlayer) const
{
    const FSnazBlock* Block = City->FindBlock(Piece.Id);
    const FIntVector& Cell = Piece.Cell;
    // Validate addresses before multiplication, including imported save data.
    if (!Block || !Block->Members.IsEmpty() || Piece.Turn < 0 || Piece.Turn > 3 ||
        Cell.X < -10000 || Cell.X > 10000 || Cell.Y < -10000 || Cell.Y > 10000 ||
        Cell.Z < 0 || Cell.Z > SnazGrid::Ceiling / SnazGrid::Rise - SnazMotion::Levels(*Block))
        return false;

    const FVector Base = SnazMotion::Base(Cell);
    if (!City->IsLand(Base)) return false;
    if (City->IsBlocked(Base + FVector(0, 0, .5), 49.f, Block->Height - 1.f) &&
        (bCheckPlayer || !SnazMotion::LegacyWaterfront(Cell, SnazMotion::Levels(*Block)))) return false;
    if (bCheckPlayer && bLotView)
    {
        const ASnazController* PC=Cast<ASnazController>(GetController());
        if (PC && PC->Home.Active() && SnazGrid::TouchesPlayer(PC->Home.Feet, SnazMotion::Radius, 202.,
            Base - FVector(50, 50, 0), Base + FVector(50, 50, Block->Height))) return false;
    }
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
    const FVector Base = SnazMotion::Base(Piece.Cell);
    const FRotator Orientation(0, Piece.Turn * 90, 0);
    FPlaced& Placed = Pieces.Add(Piece.Cell);
    Placed.Data = Piece;
    Placed.Levels = SnazMotion::Levels(Block);
    Placed.bSolid = Block.bSolid;
    Placed.Root = City->MakeBlock(Piece.Id, Base, Piece.Turn);
    Placed.Bounds.Reserve(Block.Parts.Num());
    for (const FSnazPart& Part : Block.Parts)
    {
        const FVector Center = Base + Orientation.RotateVector(Part.Center);
        FVector Half = Part.Size * 0.5;
        if (Piece.Turn & 1) Swap(Half.X, Half.Y);
        Placed.Bounds.Emplace(Center - Half, Center + Half);
    }
    Count = Pieces.Num();
}

void ASnazPawn::DestroyPiece(const FIntVector& Cell)
{
    if (const FPlaced* Piece = Pieces.Find(Cell))
    {
        if (Piece->Root.IsValid()) City->RemoveBlock(Piece->Root.Get());
        Pieces.Remove(Cell);
    }
    Count = Pieces.Num();
}

void ASnazPawn::ClearPieces()
{
    if (IsValid(City.Get()))
        for (const auto& Pair : Pieces)
            if (Pair.Value.Root.IsValid()) City->RemoveBlock(Pair.Value.Root.Get());
    Pieces.Reset();
    Count = 0;
}

void ASnazPawn::Place()
{
    if (!City || !bBuilding || !bInputEnabled) return;
    RefreshTarget();
    if (!bCanPlace)
    {
        City->Notify(TEXT("Find an open spot on land or on a block."));
        return;
    }
    PlaceAt(Preview);
}

bool ASnazPawn::PlaceAt(const FSnazPiece& Candidate, bool bPartner)
{
    if (!City || Candidate.Turn<0 || Candidate.Turn>3) return false;
    FEdit Edit;
    Edit.bAdd = true;
    if (!ResolvePlacement(Candidate, &Edit)) return false;
    Commit(MoveTemp(Edit));
    if (bLotView)
        if (ASnazController* PC=Cast<ASnazController>(GetController()); PC && PC->Home.Active() &&
            InLot(Candidate,PC->Home.Min(),PC->Home.Max()))
            PC->Home.Placed(*PC,bPartner,SnazMotion::Base(Candidate.Cell));
    return true;
}

void ASnazPawn::Erase()
{
    if (!City || !bBuilding || !bInputEnabled) return;
    RefreshTarget();
    if (!bCanErase || !GuestErase(EraseCell))
        City->Notify(TEXT("Point at a block you placed."));
}

bool ASnazPawn::GuestErase(FIntVector Cell)
{
    if (!City) return false;
    const FPlaced* Piece = Pieces.Find(Cell);
    if (!Piece) return false;
    FEdit Edit;
    Edit.Pieces.Add(Piece->Data);
    Commit(MoveTemp(Edit));
    return true;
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

void ASnazPawn::Commit(FEdit Edit)
{
    RedoHistory.Reset();
    RedoHistory.Add(MoveTemp(Edit));
    Redo();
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
    const bool bInsert = Edit.bAdd != bReverse;
    if (bInsert)
    {
        // Validate the entire operation before changing the scene. In particular,
        // undoing a reset must never leave half the original structure behind.
        for (const FSnazPiece& Piece : Edit.Pieces)
        {
            if (!ValidPiece(Piece, true) || !FreeCell(Piece))
            {
                City->Notify(TEXT("Step out of the way, then try again."));
                return;
            }
        }
    }
    for (const FSnazPiece& Piece : Edit.Pieces)
    {
        if (bInsert) SpawnPiece(Piece);
        else DestroyPiece(Piece.Cell);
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
    Snapshot->Selected = Selected;
    Snapshot->QuarterTurns = QuarterTurns;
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
        if (!ValidSave(Snapshot)) bInvalid = true;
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
    if (City->FindBlock(Best->Selected)) Selected = Best->Selected;
    QuarterTurns = Best->QuarterTurns;
    for (const FSnazPiece& Piece : Best->Pieces) SpawnPiece(Piece);
    if (Blocked(GetActorLocation())) TeleportToSpot(GetActorLocation());
    RefreshTarget();
    if (bInvalid) City->Notify(TEXT("Recovered your blocks from the backup."));
    else if (bManual) City->Notify(TEXT("Welcome back to your build."));
    return true;
}
