#include "SnazPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazHouseRules.h"
#include "SnazIntro.h"
#include "SnazPawnParts.h"
#include "SnazSave.h"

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
    Belt.Reset();
    Revision = 0;
    bDirty = false;
    bTemporary = !bLoadBuilds;
    City = InCity;
    Shadow.Reset();
    Ripple.Reset();
    Harbour = FBox2D(ForceInit);
    if (City) for (const FBox2D& Area : City->Land) Harbour += Area;
    Harbour = Harbour.ExpandBy(900.);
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
    if (IsValid(City.Get()) && TickSeat(Dt))
    {
        // A chair has her. See the end of this file.
    }
    else if (IsValid(City.Get()) && bInputEnabled)
    {
        const int32 Steps = FMath::Max(1, FMath::CeilToInt(Dt * 100.f));
        for (int32 I = 0; I < Steps; ++I) Simulate(Dt / Steps);
    }
    else
    {
        CancelMove();
    }
    if (City) Drive.Tick(City.Get(),Dt,bDriving);
    Shade();
    UpdateCamera(Dt, false);
    RefreshTarget();
    if (bDirty)
    {
        SaveDelay -= DeltaSeconds;
        if (SaveDelay <= 0.f) WriteSave(false);
    }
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
    Wedged = Rolling = 0.f;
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
    StandUp();
    CancelMove();
    bHoming = false;
    Waypoint = 0;
    StuckTime = 0.f;
    const FVector Start = GetActorLocation();
    const double Z = Start.Z;
    const auto Near = Company();
    // Her own floors are one step up. She goes round everything else.
    const auto Open = [this, Z, &Near, &Start](double X, double Y)
    {
        // Already nose to nose with somebody, she may still step back.
        for (const FVector2D& Friend : Near)
            if (const double Range = FVector2D::Distance(Friend, FVector2D(X, Y));
                Range < 66. && Range < FVector2D::Distance(Friend, FVector2D(Start)) - 1.) return false;
        const FVector At(X, Y, Z);
        if (!Barred(At)) return true;
        return !bFlying && !bDriving && City->IsLand(At) && !City->IsBlocked(At, SnazMotion::Radius, SnazMotion::Height) &&
            !Barred(At + FVector(0, 0, SnazMotion::StepHeight));
    };
    const auto Route = SnazGrid::Route({Start.X, Start.Y}, {Feet.X, Feet.Y}, Open);
    for (const SnazGrid::Point& P : Route) Path.Emplace(P.X, P.Y, Z);
    if (Path.IsEmpty()) City->Notify(TEXT("Try a little closer, or fly over."));
}

void ASnazPawn::TeleportToSpot(FVector Feet)
{
    if (Feet.ContainsNaN()) return;
    bSitting = Seat.bRising = false;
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
    bFlying = bHoming = false;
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
    StandUp();
    CancelMove();
    if (bFlying && !City->IsLand(GetActorLocation()) && FindShore())
    {
        if (!bHoming) City->Notify(TEXT("The river is no place to land. Back to shore."));
        bHoming = true;
        HomingStuck = 0.f;
        return;
    }
    bHoming = false;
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
    const auto* PC = Cast<ASnazController>(GetController());
    City->Notify(!bFlying ? TEXT("Back to walking") : PC && PC->bGamepad ? TEXT("Flying  ·  A up, B down") : TEXT("Flying  ·  Space up, Ctrl down"));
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

bool ASnazPawn::Barred(FVector Feet) const
{
    if (!bFlying || City->IsLand(Feet)) return Blocked(Feet);
    return Feet.Z < 0.0 || Feet.Z > SnazGrid::Ceiling || !Harbour.IsInside(FVector2D(Feet)) ||
        City->IsBlocked(Feet, SnazMotion::Radius, SnazMotion::Height);
}

TArray<FVector2D, TInlineAllocator<8>> ASnazPawn::Company() const
{
    TArray<FVector2D, TInlineAllocator<8>> Result;
    if (bFlying || bDriving || bRacing || bGolfCamera || !City->Talking.IsNone()) return Result;
    for (const auto& Rig : City->Rigs)
        if (Rig.Base && Rig.Anchor.Z < 30. && FSnazBattle::IsFriend(Rig.Stop))
            Result.Add(FVector2D(Rig.Base->GetComponentLocation()));
    if (FVector Rob; RobAt(Rob)) Result.Add(FVector2D(Rob));
    return Result;
}

// Walking straight at a stall would stop her dead. Go round it instead, and
// round a corner of her own walls when she nearly cleared it.
FVector ASnazPawn::Around(FVector Feet, FVector Way, float Dt)
{
    if (!bFlying && !bGrounded) return Way;
    const auto Shut = [&](double X, double Y)
    {
        const FVector Spot(X, Y, Feet.Z);
        return Barred(Spot) && (bFlying || Barred(Spot + FVector(0, 0, SnazMotion::StepHeight)));
    };
    const FVector Front = Feet + (FMath::Abs(Way.X) >= FMath::Abs(Way.Y) ?
        FVector(FMath::Sign(Way.X), 0, 0) : FVector(0, FMath::Sign(Way.Y), 0)) * SnazStride::Feeler;
    const bool bTown = City->IsBlocked(Front, SnazMotion::Radius, SnazMotion::Height);
    const auto Turned = SnazStride::Round({Feet.X, Feet.Y}, {Way.X, Way.Y}, Dt,
        bFlying ? 120. : bTown ? 260. : 34., Detour, Shut);
    return FVector(Turned.X, Turned.Y, 0);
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
        // A front door lets people and pets in, and so does the fanlight on top of it.
        static const FName Door(TEXT("stoopdoor")), Fanlight(TEXT("fanlight"));
        if (Radius < 50.f && Placed->Data.Id == Door) continue;
        if (Radius < 50.f && Placed->Data.Id == Fanlight)
        {
            const FPlaced* Below = Pieces.Find(FIntVector(X, Y, Z - 2));
            if (Below && Below->Data.Id == Door) continue;
        }
        for (const FBox& Box : Placed->Bounds)
            if (SnazGrid::TouchesPlayer(Feet, Clearance, Height, Box.Min, Box.Max))
                return true;
    }
    return false;
}

bool ASnazPawn::StepVertical(FVector& Feet, double Delta) const
{
    const FVector Travel(0, 0, Delta);
    if (!Barred(Feet + Travel))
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
        if (Barred(Feet + Travel * Mid)) High = Mid;
        else Low = Mid;
    }
    Feet += Travel * Low;
    return false;
}

void ASnazPawn::StepSideways(FVector& Feet, FVector Delta) const
{
    if (Delta.IsNearlyZero()) return;
    if (!Barred(Feet + Delta))
    {
        Feet += Delta;
        return;
    }
    if (bFlying || bDriving || !bGrounded) return;
    FVector Raised = Feet + FVector(0, 0, SnazMotion::StepHeight);
    if (Barred(Raised) || Barred(Raised + Delta)) return;
    Raised += Delta;
    StepVertical(Raised, -SnazMotion::StepHeight);
    Feet = Raised;
}

void ASnazPawn::Simulate(float Dt)
{
    if (bHoming)
    {
        // Any key of hers takes over again.
        if (bFlying && MoveInput.IsNearlyZero() && VerticalInput <= 0.f)
        {
            GlideHome(Dt);
            return;
        }
        bHoming = false;
    }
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
    // Only her own keys make her slip. A clicked path still ends on its point.
    const bool bIce = !bFollowing && !bDriving && bGrounded && City->OnIce(Feet);
    if (!bFollowing && !bDriving && !MoveInput.IsNearlyZero()) Direction = Around(Feet, Direction, Dt);
    if (bDriving)
    {
        const FRotator Before=GetActorRotation();
        if (bFollowing || !RollOut(Dt,Feet,Direction))
        {
            const double Yaw=Drive.Step(Dt,Direction,MoveInput,bRunning,bHandbrake,bFollowing,Before.Yaw,Motion);
            SetActorRotation(FRotator(0,Yaw,0));
            if (bEnclosed && Blocked(Feet)) SetActorRotation(Before);
        }
    }
    else
    {
        // Turning on her heel at a run throws up a little snow.
        if (bRunning && bGrounded && !bIce && PuffRest <= 0.f && Motion.SizeSquared2D() > FMath::Square(560.) &&
            FVector::DotProduct(Motion.GetSafeNormal2D(), Direction) < .1 && !Direction.IsNearlyZero() && City->Soft(Feet))
        {
            PuffRest = .28f;
            Drive.Puff(*City, Feet, Motion.GetSafeNormal2D(), 3);
        }
        const double Blend = bFollowing ? 1.0 : SnazStride::Grip(bIce, !Direction.IsNearlyZero(), Dt, Motion.Size2D());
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
    PuffRest = FMath::Max(0.f, PuffRest - Dt);
    EdgeNote = FMath::Max(0.f, EdgeNote - Dt);
    StepSideways(Feet, FVector(Motion.X * Dt, 0, 0));
    StepSideways(Feet, FVector(0, Motion.Y * Dt, 0));
    // Nobody walks through a friend. She slips past his elbow.
    if (!Direction.IsNearlyZero())
        for (const FVector2D& Friend : Company())
        {
            const FVector2D Away = FVector2D(Feet) - Friend;
            const double Range = Away.Size();
            if (Range < 62. && Range > 1.) StepSideways(Feet, FVector(Away / Range * FMath::Min(62. - Range, 900. * Dt), 0));
        }
    if (Motion.Z != 0.0 && !StepVertical(Feet, Motion.Z * Dt))
    {
        bGrounded = !bFlying && Motion.Z < 0.0;
        // Coming down from a jump, she lands in a puff of snow.
        if (bGrounded && !bDriving && Motion.Z < -600.0 && PuffRest <= 0.f && Feet.Z < 5. && City->Soft(Feet))
        {
            PuffRest = .2f;
            Drive.Puff(*City, Feet, FVector::ZeroVector, 7);
        }
        Motion.Z = 0.0;
    }
    if (bDriving) Drive.Resolve(Dt,Previous,Feet,Motion,bGrounded);
    SetActorLocation(Feet);

    if (bFollowing && FVector::DistSquared2D(Feet, Path[Waypoint]) < 1.) ++Waypoint;
    const FVector Travel = Feet - Previous;
    if (bDriving && bEnclosed && !Direction.IsNearlyZero() && !bHandbrake && Travel.Size2D() < 25. * Dt) Wedged += Dt;
    else if (Rolling <= 0.f) Wedged = 0.f;
    if (bIce)
    {
        // Whatever stops her on the ice takes her speed as well.
        if (FMath::Abs(Travel.X) < .2 * FMath::Abs(Motion.X * Dt)) Motion.X = 0.;
        if (FMath::Abs(Travel.Y) < .2 * FMath::Abs(Motion.Y * Dt)) Motion.Y = 0.;
    }
    if (bFlying && EdgeNote <= 0.f && !Direction.IsNearlyZero() &&
        !Harbour.IsInside(FVector2D(Feet + Direction.GetSafeNormal2D() * 20.)))
    {
        EdgeNote = 12.f;
        City->Notify(TEXT("Nothing out there but water and New Jersey."));
    }
    // Gliding with her feet still is not walking.
    bMoving = Travel.SizeSquared2D() > 1.e-5 && !(bIce && Direction.IsNearlyZero());
    if (bMoving && !bDriving)
    {
        const double Yaw = GetActorRotation().Yaw;
        const double Turn = FMath::FindDeltaAngleDegrees(Yaw, Travel.Rotation().Yaw);
        SetActorRotation(FRotator(0, Yaw + Turn * (1.0 - FMath::Exp(-18.0 * Dt)), 0));
        if (bGrounded)
        {
            StepDistance += Travel.Size2D();
            PrintDistance += Travel.Size2D();
            if (bIce) PrintDistance = StepDistance = 0.0;
            if (PrintDistance > 74.0)
            {
                PrintDistance = 0.0;
                bLeftFoot = !bLeftFoot;
                City->Stamp(ETrack::Boot, Feet, Travel.Rotation().Yaw, bLeftFoot);
            }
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

bool ASnazPawn::RollOut(float Dt, FVector& Feet, FVector Direction)
{
    if (!bEnclosed || Direction.IsNearlyZero() || bHandbrake) { Rolling = Wedged = 0.f; return false; }
    const double Yaw = GetActorRotation().Yaw;
    const FVector Nose = FRotator(0, Yaw, 0).Vector();
    if (Rolling <= 0.f)
    {
        // Pushing straight at a wall is not being stuck.
        if (Wedged < .3f || FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Direction.Rotation().Yaw)) < 25.) return false;
        // Towards where she steers if that is free, backwards if not.
        const double Wish = FVector::DotProduct(Direction, Nose) > .3 ? 1. : -1.;
        RollSide = !Blocked(Feet + Nose * Wish * 14.) ? Wish : !Blocked(Feet - Nose * Wish * 14.) ? -Wish : 0.;
        if (RollSide == 0.)
        {
            if (Wedged < .9f) return false;
            // Boxed in at both ends. The nearest place that fits will do.
            for (int32 Ring = 1; Ring <= 9; ++Ring) for (int32 I = 0; I < 12; ++I)
            {
                const FVector Spot = Feet + FRotator(0, Yaw + I * 30., 0).Vector() * (Ring * 20.);
                if (Blocked(Spot)) continue;
                Feet = Spot;
                Wedged = 0.f;
                return true;
            }
            return false;
        }
        Rolling = 1.4f;
    }
    Rolling = FMath::Max(0.f, Rolling - Dt);
    // As soon as the nose can swing round, the car drives like any other.
    const double Error = FMath::FindDeltaAngleDegrees(Yaw, Direction.Rotation().Yaw);
    bool bRoom = Rolling < 1.2f;
    for (double Turn = 12.; Turn <= FMath::Min(48., FMath::Abs(Error)) && bRoom; Turn += 12.)
    {
        SetActorRotation(FRotator(0, Yaw + FMath::Sign(Error) * Turn, 0));
        bRoom = !Blocked(Feet);
    }
    SetActorRotation(FRotator(0, Yaw, 0));
    if (bRoom || Blocked(Feet + Nose * RollSide * 4.)) Rolling = 0.f;
    if (Rolling <= 0.f) { Wedged = 0.f; return false; }
    Motion.X = Nose.X * RollSide * 240.;
    Motion.Y = Nose.Y * RollSide * 240.;
    return true;
}

bool ASnazPawn::FindShore()
{
    struct FArea { double X0, Y0, X1, Y1; };
    TArray<FArea> Areas;
    // The bridges are land too, and the nearest railing would do, but a pier
    // or a street is a kinder place to arrive.
    for (const FBox2D& Area : City->Land)
        Areas.Add({Area.Min.X, Area.Min.Y, Area.Max.X, Area.Max.Y});
    const FVector Feet = GetActorLocation();
    SnazStride::Way Spot;
    if (!SnazStride::Shore({Feet.X, Feet.Y}, Areas.GetData(), Areas.Num(), 110., Spot,
        [this](double X, double Y) { return Blocked(FVector(X, Y, 0)); })) return false;
    Shore = FVector(Spot.X, Spot.Y, 0.);
    return true;
}

void ASnazPawn::GlideHome(float Dt)
{
    FVector Feet = GetActorLocation();
    const FVector Previous = Feet, Way(Shore.X - Feet.X, Shore.Y - Feet.Y, 0.);
    const double Range = Way.Size();
    const double Speed = FMath::Clamp(Range * 3.2, 260., 1250.);
    const FVector Want = Way.GetSafeNormal() * FMath::Min(Speed, Range / FMath::Max(Dt, .001f));
    const double Blend = 1. - FMath::Exp(-7. * Dt);
    Motion.X += (Want.X - Motion.X) * Blend;
    Motion.Y += (Want.Y - Motion.Y) * Blend;
    // Lose height on the way in, and climb over whatever stands there.
    const double Low = 40. + FMath::Min(Range * .35, 700.);
    Motion.Z = HomingStuck > .12f ? 900. : FMath::Clamp((Low - Feet.Z) * 2.4, -900., 260.);
    StepSideways(Feet, FVector(Motion.X * Dt, 0, 0));
    StepSideways(Feet, FVector(0, Motion.Y * Dt, 0));
    StepVertical(Feet, Motion.Z * Dt);
    SetActorLocation(Feet);
    const FVector Travel = Feet - Previous;
    HomingStuck = Range > 60. && Travel.Size2D() < .25 * Speed * Dt ? HomingStuck + Dt : FMath::Max(0.f, HomingStuck - 2.f * Dt);
    bGrounded = false;
    bMoving = Travel.SizeSquared2D() > 1.e-5;
    if (Range > 40.)
    {
        const double Yaw = GetActorRotation().Yaw;
        SetActorRotation(FRotator(0, Yaw + FMath::FindDeltaAngleDegrees(Yaw, Way.Rotation().Yaw) * (1. - FMath::Exp(-10. * Dt)), 0));
    }
    if (Range < 26. && City->IsLand(Feet))
    {
        // Feet down. Gravity does the last few centimetres.
        bHoming = bFlying = false;
        CancelMove();
        City->Sound(TEXT("flight"));
    }
}

void ASnazPawn::Shade()
{
    const bool bShow = bFlying && IsValid(City.Get()) && !bOpening && !bRideView;
    if (!bShow)
    {
        for (const auto& Spot : {Shadow, Ripple}) if (Spot.IsValid() && Spot->IsVisible()) Spot->SetVisibility(false);
        return;
    }
    const bool bWater = !City->IsLand(GetActorLocation());
    TWeakObjectPtr<USceneComponent>& Spot = bWater ? Ripple : Shadow;
    if (const auto& Other = bWater ? Shadow : Ripple; Other.IsValid() && Other->IsVisible()) Other->SetVisibility(false);
    if (!Spot.IsValid())
    {
        // Printed dots, dense in the middle and thin at the rim, so that it
        // looks soft on snow and streets without a transparent layer.
        TArray<FSnazPart> Dots;
        for (int32 Row = -7; Row <= 7; ++Row) for (int32 I = -7; I <= 7; ++I)
        {
            const FVector At(Row * 9.6, (I + (Row & 1) * .5) * 11., 0.);
            const double Out = At.Size2D() / 74.;
            if (Out > 1. || (bWater && Out < .5)) continue;
            const double Wide = bWater ? 3. + 6. * FMath::Max(0., 1. - 5. * FMath::Abs(Out - .8))
                : 11.4 * FMath::Sqrt(1. - Out * Out * .86) - 1.;
            Dots.Emplace(At, FVector(Wide, Wide, 1.), bWater ? FColor(128, 184, 220) : FColor(60, 70, 118));
            Dots.Last().Rotation = FQuat(FVector::UpVector, UE_DOUBLE_PI * .25);
        }
        Spot = City->Prop(Dots, FVector::ZeroVector);
        if (auto* Mesh = Cast<UPrimitiveComponent>(Spot.Get())) Mesh->SetCastShadow(false);
    }
    const FVector Feet = GetActorLocation();
    const auto Solid = [&](double Z)
    {
        const FVector At(Feet.X, Feet.Y, Z);
        return City->IsBlocked(At, 10.f, 8.f) || StreetBlocked(At, 10.f, 8.f);
    };
    double High = Feet.Z, Low = bWater ? -100. : 0.;
    for (double Z = High - 24.; Z > 0.; Z -= 24.)
    {
        if (!Solid(Z)) { High = Z; continue; }
        Low = Z;
        for (int32 I = 0; I < 5; ++I)
        {
            const double Middle = (High + Low) * .5;
            (Solid(Middle) ? Low : High) = Middle;
        }
        Low = High;
        break;
    }
    // A little smaller from high up, never gone.
    const double Size = FMath::GetMappedRangeValueClamped(FVector2D(100., 1800.), FVector2D(1., .72), Feet.Z - Low);
    Spot->SetWorldLocationAndRotation(FVector(Feet.X, Feet.Y, Low + 2.6), FRotator::ZeroRotator);
    Spot->SetWorldScale3D(FVector(Size, Size, 1.));
    if (!Spot->IsVisible()) Spot->SetVisibility(true);
}

// Middle is the middle of the cushion's top, and Yaw is where she looks. Her
// origin goes right there, and SnazActing.cpp lowers the figure to match.
bool ASnazPawn::SitAt(FVector Middle, double Yaw)
{
    if (!City || bDriving || bFlying || bRacing || bGolfCamera || bRideView || bOpening ||
        Middle.ContainsNaN() || FVector::DistSquared(Middle, GetActorLocation()) > FMath::Square(420.)) return false;
    // From one cushion to the next, the way out is still where she came in.
    const FVector Entry = bSitting ? Seat.Entry : GetActorLocation();
    CancelMove();
    Motion = FVector::ZeroVector;
    Seat = FSeat();
    Seat.Entry = Entry;
    Seat.From = GetActorLocation();
    Seat.FromYaw = GetActorRotation().Yaw;
    Seat.Yaw = Yaw;
    Seat.To = Middle;
    Seat.bHeld = StreetBlocked(Middle - FVector(0, 0, 14), 12.f, 8.f);
    bSitting = true;
    bGrounded = true;
    return true;
}

// The nearest free floor beside the seat, on the side she wants to go. Never
// through a wall: a body carried there above the armrests has to fit as well.
bool ASnazPawn::WayOut(FVector Way, FVector& Feet) const
{
    const FVector Middle(Seat.To.X, Seat.To.Y, Seat.Entry.Z);
    const FVector Wish = Way.IsNearlyZero() ? FRotator(0, Seat.Yaw, 0).Vector() : Way.GetSafeNormal2D();
    double Best = 1.e9;
    for (int32 I = 0; I < 16; ++I)
    {
        const FVector Side = FRotator(0, I * 22.5, 0).Vector();
        // Clear of the seat first, so that undo can bring it back.
        for (const double Range : {82., 104., 130., 64.})
        {
            FVector Spot = Middle + Side * Range;
            if (Blocked(Spot)) Spot.Z += SnazMotion::StepHeight;
            if (Blocked(Spot)) continue;
            bool bClear = true;
            for (double Along = 0.; Along <= Range && bClear; Along += 16.)
                bClear = !Blocked(FVector(Middle.X, Middle.Y, Spot.Z + 101.) + Side * Along);
            const double Score = Range + 150. * (1. - FVector::DotProduct(Side, Wish)) + (bClear ? 0. : 1000.);
            if (Score < Best)
            {
                Best = Score;
                Feet = Spot;
            }
            break;
        }
    }
    // The way she came in needs no proof, only that it is still free.
    if (Best > 900. && !Blocked(Seat.Entry))
    {
        Feet = Seat.Entry;
        return true;
    }
    return Best < 1.e8;
}

void ASnazPawn::StandUp()
{
    if (!bSitting) return;
    bSitting = Seat.bRising = false;
    Motion = FVector::ZeroVector;
    FVector Feet = Seat.Entry;
    if (!WayOut(FVector::ZeroVector, Feet))
    {
        TeleportToSpot(Seat.Entry);
        return;
    }
    StepVertical(Feet, -SnazMotion::StepHeight);
    SetActorLocation(Feet);
}

// True while a chair has her, so that nothing else moves her.
bool ASnazPawn::TickSeat(float Dt)
{
    if (!bSitting && !Seat.bRising) return false;
    if (bSitting && (bDriving || bRacing || bGolfCamera || bRideView || bOpening || !City->Talking.IsNone() ||
        (Seat.bHeld && !StreetBlocked(Seat.To + FVector(0, 0, -14), 12.f, 8.f))))
    {
        // Somebody spoke to her, or took the chair away.
        StandUp();
        return false;
    }
    if (bSitting && bInputEnabled && (!MoveInput.IsNearlyZero() || VerticalInput > 0.f || JumpBuffer > 0.f))
    {
        const FVector Forward = FRotator(0, ViewYaw, 0).Vector();
        const FVector Way = Forward * MoveInput.Y + FVector(-Forward.Y, Forward.X, 0) * MoveInput.X;
        FVector Feet = Seat.Entry;
        if (!WayOut(Way, Feet)) { StandUp(); return false; }
        bSitting = false;
        Seat.bRising = true;
        Seat.From = GetActorLocation();
        Seat.To = Feet;
        Seat.FromYaw = GetActorRotation().Yaw;
        Seat.Yaw = (Feet - Seat.From).Rotation().Yaw;
        Seat.Time = 0.f;
        JumpBuffer = 0.f;
    }
    Seat.Time += Dt;
    const double Length = Seat.bRising ? .15 : .3;
    const double T = FMath::Clamp(Seat.Time / Length, 0., 1.), Along = T * T * (3. - 2. * T);
    FVector At = FMath::Lerp(Seat.From, Seat.To, Along);
    At.Z += (Seat.bRising ? 10. : 26.) * FMath::Sin(UE_DOUBLE_PI * T);
    SetActorLocationAndRotation(At, FRotator(0,
        Seat.FromYaw + FMath::FindDeltaAngleDegrees(Seat.FromYaw, Seat.Yaw) * Along, 0));
    bGrounded = true;
    bMoving = false;
    Coyote = .1f;
    if (Seat.bRising && T >= 1.) Seat.bRising = false;
    return true;
}
