// The street camera, close-ups for conversations, and where the cursor points.
#include "SnazPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "SnazActivities.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazIntro.h"
#include "SnazPartner.h"
#include "SnazPawnParts.h"
#include "SnazPets.h"

// How a conversation is filmed. Marks and the middle of the picture are in
// centimetres from the stop's marker, +X north and +Y east, and the ticket
// covers the bottom third.
namespace SnazStage
{
    // Rob asks his question at this gate, so that is where he stands: on her
    // right, an arm's length away. Across is to the right in the picture.
    constexpr double RobAcross=-94., RobAway=4.;

    struct FShot
    {
        const TCHAR* Place;
        FVector Hero, Friend, Middle;
        double Yaw=-9., Pitch=-21., Width=770., Near=200.;
        // Where nobody else is standing she looks into the lens, and the pets
        // line up around her: how far to the right in the picture, and how
        // far behind her.
        bool bAlone=false;
        FVector2D Pets[SnazCompanions::Count]={};
    };

    // The friends all wait at the same place beside their marker. She stops an
    // arm's length away and the pets sit down on her other side.
    static FShot For(const FSnazPlace& Spot,bool bRob=false)
    {
        FShot Shot={*Spot.Name,FVector(-6,-38,0),FVector(27,116,0),FVector(-3,33,12)};
        const FName Id=Spot.Id;
        if (Id==TEXT("home"))
        {
            // Between the two cats, with the bench and the tree behind.
            Shot.Hero=Shot.Middle=FVector::ZeroVector;
            Shot.Friend=FVector(34,100,0);
            Shot.Yaw=-17.;
            Shot.Width=736.;
            Shot.Near=676.;
        }
        else if (Id==TEXT("lot"))
        {
            // At the open gate, with the snow they are about to build on and
            // the lit shops along its far side.
            Shot.Hero=FVector(120,170,0);
            Shot.bAlone=true;
            Shot.Yaw=38.;
            Shot.Pitch=-13.;
            Shot.Width=760.;
            Shot.Middle=Shot.Hero+FVector(0,0,62);
            Shot.Pets[SnazCompanions::Fleur]={-86.,-40.};
            Shot.Pets[SnazCompanions::Molly]={82.,-34.};
            Shot.Pets[SnazCompanions::Ada]={176.,14.};
            Shot.Pets[SnazCompanions::Spook]={-214.,40.};
            if (bRob)
            {
                // The two of them in the middle, and the family around them.
                Shot.Middle+=FRotator(0,Shot.Yaw,0).RotateVector(FVector(0,.5*RobAcross,0));
                Shot.Pets[SnazCompanions::Fleur]={-182.,-34.};
                Shot.Pets[SnazCompanions::Spook]={-284.,44.};
            }
        }
        else if (Id==TEXT("golf"))
        {
            // "Is that a toilet?" Room for the obstacle in question.
            Shot.Middle=FVector(60,36,34);
            Shot.Pitch=-17.;
            Shot.Width=1040.;
        }
        else if (Id==TEXT("bowery"))
        {
            // Low and a little wider, with the whole band between them.
            Shot.Middle=FVector(30,36,42);
            Shot.Pitch=-9.;
            Shot.Width=1080.;
        }
        else if (!Spot.Act.IsEmpty())
        {
            Shot.Hero=FVector(0,-10,0);
            Shot.Middle=FVector(180,0,0);
            Shot.Pitch=-23.;
            Shot.Width=1370.;
            Shot.Near=301.;
        }
        return Shot;
    }

    // "That name in lights." So show the lights.
    static void Lights(FShot& Shot)
    {
        Shot.Middle=FVector(120,0,176);
        Shot.Pitch=-12.;
        Shot.Yaw=0.;
        Shot.Width=1700.;
    }
}

struct FSnazScene
{
    FName Place;
    FVector Spot=FVector::ZeroVector;
    SnazStage::FShot Shot;
    TArray<TWeakObjectPtr<USceneComponent>> Extras;
    struct FRob
    {
        TWeakObjectPtr<USceneComponent> Body;
        TMap<FName,TWeakObjectPtr<USceneComponent>> Parts;
        TArray<TWeakObjectPtr<USceneComponent>> Cups;
        FVector Feet=FVector::ZeroVector;
        double Yaw=0., Clock=0., Look=0., Hand=0., Unseen=0.;
        SnazPartnerRules::FIdle Musing;
        SnazActing::FBlink Blink;

        void Go(ASnazCity& City)
        {
            for (const auto& Cup : Cups) City.RemoveBlock(Cup.Get());
            for (const auto& Part : Parts) City.RemoveBlock(Part.Value.Get());
            City.RemoveBlock(Body.Get());
            *this = FRob();
        }
    } Rob;
    bool bRob=false; // in the scene that is on now
    // A short look at something small: Ada being scratched, a cat on her sill.
    FVector Detail=FVector::ZeroVector;
    float DetailWidth=0.f, DetailLeft=0.f;
    bool bLights=false;
};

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
    ShowPieces();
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
    ShowPieces();
    if (!bEnabled) TeleportToSpot(GetActorLocation());
}

void ASnazPawn::SetRideView(bool bEnabled)
{
    bRideView = bEnabled;
    Camera->ProjectionMode = bEnabled ? ECameraProjectionMode::Perspective : ECameraProjectionMode::Orthographic;
    if (!bEnabled) UpdateCamera(0.f,true);
}

float ASnazPawn::LotFloor(FVector Feet) const
{
    // Use the actual tread and slab heights rather than rounding to a full
    // block. Non-solid decorations never raise the guest off the floor.
    // A ceiling two metres up leaves him room to stand and to take one step.
    const double Head = Feet.Z + 200.;
    double Top = 0.;
    static const FName Door(TEXT("stoopdoor")), Fanlight(TEXT("fanlight"));
    for (const auto& Pair : Pieces)
    {
        const FPlaced& Placed = Pair.Value;
        // Her front door lets him in too, with or without the fanlight on top.
        if (!Placed.bSolid || Placed.Data.Id == Door) continue;
        if (Placed.Data.Id == Fanlight)
        {
            const FPlaced* Below = Pieces.Find(Pair.Key - FIntVector(0, 0, 2));
            if (Below && Below->Data.Id == Door) continue;
        }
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
    ShowPieces();
    UpdateCamera(0.f, true);
}

double ASnazPawn::StandBack(FName Scene, FVector Middle, FRotator Angle, double Width, double Near,
    FVector Left, FVector Right, float Blend)
{
    int32 W = 0, H = 0;
    if (const auto* PC = Cast<APlayerController>(GetController())) PC->GetViewportSize(W, H);
    const double Height = W > 0 ? Width * H / W : Width * 9. / 16.;
    // The street does not move, so look at it once and again only if the
    // actors or the window do.
    if (Stage.Scene != Scene || FVector::DistSquared(Stage.Focus, Middle) > 625. ||
        FMath::Abs(Stage.Width - Width) > 5. || FMath::Abs(Stage.Height - Height) > 5.)
    {
        // Her own walls step aside by themselves. See ShowPieces.
        const double Limit = City->StandBack({Middle, Angle, Width, Height, Left, Right}, Near, {});
        // Cut to the first distance, ease to any later one.
        Stage = {Scene, Middle, Width, Height, Limit, Stage.Distance > 0. ? Stage.Distance : Limit};
    }
    Stage.Distance += (Stage.Limit - Stage.Distance) * Blend;
    return Stage.Distance;
}

void ASnazPawn::LeaveStage()
{
    if (Stage.Scene.IsNone()) return;
    Stage = {};
    if (City) City->EndCloseUp();
}

void ASnazPawn::UpdateCamera(float Dt, bool bSnap)
{
    const FName Subject = OnStage();
    if (!Subject.IsNone() && (!Scene.IsValid() || Scene->Place != Subject)) StageTalk(Subject);
    else if (Subject.IsNone() && Scene.IsValid() && !Scene->Place.IsNone()) StageTalk(NAME_None);
    TickRob(Dt);
    const bool bCloseUp = !Subject.IsNone();
    if (!bCloseUp && !Peeking()) LeaveStage();
    // Left alone, the engine moves an orthographic lens forward by its height
    // above the ground, and whatever is tall and near loses its front.
    Camera->SetUseCameraHeightAsViewTarget(false);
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
        const FVector Paws(DogFocus.X,DogFocus.Y,0.);
        const double Distance=StandBack(TEXT("ada"),DogFocus,Angle,Camera->OrthoWidth,139.,Paws,Paws,1.f);
        Camera->SetWorldLocationAndRotation(DogFocus-Angle.Vector()*Distance,Angle);
        bLeavingPortrait=true;
        return;
    }
    if (Peeking())
    {
        TakeDetail(Dt);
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
        Camera->OrthoWidth = FMath::Max(2420.f, 1440.f * Aspect);
        // Low enough to see her face when she looks up from a putt.
        const FRotator Angle(-52, 0, 0);
        Camera->SetWorldLocationAndRotation(GolfCenter + FVector(100,0,0) - Angle.Vector() * 5600.0, Angle);
        return;
    }
    FVector DesiredFocus = GetActorLocation() + FVector(0, 0, 95);
    float YawTarget = DesiredYaw;
    float WidthTarget = DesiredWidth;
    float PitchTarget = -37.f;
    double CameraDistance = 5600.;
    float Blend = bSnap ? 1.f : 1.f - FMath::Exp(-10.f * Dt);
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
    else if (bCloseUp)
    {
        const FName Place = Scene.IsValid() && !Scene->Place.IsNone() ? Scene->Place : City->Talking;
        if (const auto* Spot = City->FindPlace(Place))
        {
            auto Shot = SnazStage::For(*Spot, Scene.IsValid() && Scene->bRob);
            int32 ScreenW = 0, ScreenH = 0;
            const auto* PC = Cast<ASnazController>(GetController());
            const bool bLights = Place == TEXT("sideshow") && PC && PC->Screen == TEXT("Talk") &&
                PC->Line.Contains(TEXT("name in lights"));
            if (bLights) SnazStage::Lights(Shot);
            if (Scene.IsValid() && Scene->bLights != bLights)
            {
                Scene->bLights = bLights;
                Blend = 1.f;
            }
            if (PC) PC->GetViewportSize(ScreenW, ScreenH);
            const float Aspect = ScreenH > 0 ? float(ScreenW) / ScreenH : 16.f / 9.f;
            const FVector Astray = (GetActorLocation() - Spot->Position - Shot.Hero) * FVector(1, 1, 0);
            FName Take = bLights ? FName(TEXT("lights")) : Place;
            FVector Left = GetActorLocation(), Right = Spot->Position + Shot.Friend;
            DesiredFocus = Spot->Position + Shot.Middle + Astray * .5;
            // Nobody may be cut off at the sides where the ticket is tall.
            WidthTarget = FMath::Max(Shot.Width + Astray.Size(), Shot.Width * .5625 * Aspect);
            PitchTarget = Shot.Pitch;
            YawTarget = Shot.Yaw;
            CameraDistance = Shot.Near;
            if (Shot.bAlone && !RobAt(Right, true)) Right = Left;
            if (PC && PC->Screen == TEXT("Battle"))
            {
                // Keep the arc of a throw and the top of the hat in view.
                WidthTarget = FMath::Max(765.f, 432.f * Aspect);
                PitchTarget = -21.f;
                YawTarget = -9.f;
                FVector Middle = (Spot->Position + GetActorLocation()) * .5;
                Middle.Z = Spot->Position.Z;
                DesiredFocus = Middle + FVector(0, 44, 61);
                CameraDistance = 147.;
                Take = PC->Screen;
                // The marks FSnazBattle::Begin puts them on.
                Left = Middle + FVector(0, -73, 0);
                Right = Left + FVector(27, 249, 0);
            }
            // Step back until the bottom of the picture rests on the snow,
            // or as near to that as the street allows.
            CameraDistance = StandBack(Take, DesiredFocus, FRotator(PitchTarget, YawTarget, 0), WidthTarget,
                CameraDistance, Left, Right, Blend);
            Watch(Left, Right);
        }
    }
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
    if (CursorRay(Origin, Direction, Distance))
    {
        // A board of her own floor is where it looks to be, not on the street
        // far behind it. Anything higher than one step she cannot walk onto.
        const auto At = [&](double Z) { return Origin + Direction * ((Z - Origin.Z) / Direction.Z); };
        double Top = bGolfCamera || bFlying || bDriving ? 0. : GetActorLocation().Z + SnazMotion::StepHeight + 2.;
        if (Top > 0. && !StreetBlocked(At(Top), 3.f, 3.f))
            for (; Top > 2.; Top -= 4.)
                if (StreetBlocked(At(Top), 3.f, 3.f))
                {
                    if (!StreetBlocked(At(Top + 8.), 3.f, 90.f)) return At(Top);
                    break;
                }
        return Origin + Direction * Distance;
    }
    FVector Here = GetActorLocation();
    Here.Z = 0.0;
    return Here;
}

// Whose conversation or duel is on screen. Her own lot has no other speaker,
// so City->Talking stays empty there.
FName ASnazPawn::OnStage() const
{
    if (!City) return NAME_None;
    const auto* PC = Cast<ASnazController>(GetController());
    if (!PC || bOpening || bRideView) return NAME_None;
    // The help page may be opened in the middle of a sentence.
    if (PC->Screen == TEXT("Help") && Scene.IsValid()) return Scene->Place;
    if (City->Talking.IsNone() && PC->Screen == TEXT("Talk")) return PC->Conversation;
    return City->Talking;
}

void ASnazPawn::StageTalk(FName Place)
{
    if (!City) return;
    if (!Scene.IsValid()) Scene = MakeShared<FSnazScene>();
    if (Scene->Place == Place) return;
    // Strike the old scene. Everybody walks on from where they stood.
    if (!Scene->Place.IsNone())
    {
        for (const auto& Extra : Scene->Extras) if (Extra.IsValid()) City->RemoveBlock(Extra.Get());
        Scene->Extras.Reset();
        if (Scene->Shot.bAlone && City->Pets.IsValid()) City->Pets->Release();
    }
    Scene->bRob = false;
    StagePoints.Reset();
    Scene->Place = Place;
    Scene->DetailLeft = 0.f;
    const auto* Spot = City->FindPlace(Place);
    if (!Spot) { Scene->Place = NAME_None; return; }
    // The next scene starts without him. If he has a line, he is back below.
    Scene->Rob.Go(*City);
    Scene->Spot = Spot->Position;
    Scene->Shot = SnazStage::For(*Spot);
    const auto& Shot = Scene->Shot;
    const auto* PC = Cast<ASnazController>(GetController());
    // A duel has already put everybody on marks of its own.
    if (bDriving || City->bOnRide || (PC && PC->Screen == TEXT("Battle"))) return;
    StandUp();

    // Her mark, or the nearest free ground that is not on somebody's toes.
    const FVector Mark = Spot->Position + Shot.Hero, Friend = Spot->Position + Shot.Friend;
    FVector Feet = Mark;
    bool bFree = !Blocked(Feet);
    for (int32 Ring = 1; Ring <= 6 && !bFree; ++Ring)
        for (int32 I = 0; I < 12 && !bFree; ++I)
        {
            Feet = Mark + FRotator(0, 180. + (I % 2 ? 15. : -15.) * I, 0).Vector() * (Ring * 40.);
            bFree = !Blocked(Feet) && (Shot.bAlone || FVector::DistSquared2D(Feet, Friend) > FMath::Square(105.));
        }
    const FRotator Lens(0, Shot.Yaw, 0);
    if (bFree)
    {
        TeleportToSpot(Feet);
        SetActorRotation(FRotator(0, Shot.bAlone ? Shot.Yaw + 180. : 133., 0));
    }
    // Only where he has the line. The note on the gate and the cats' statement
    // are about somebody who is not there.
    if (Shot.bAlone && PC && (PC->AfterTalk == TEXT("lot") || PC->AfterTalk == TEXT("lotAgain")))
    {
        MeetRob(PC->AfterTalk == TEXT("lotAgain"));
        if (Scene->bRob)
        {
            Scene->Shot = SnazStage::For(*Spot, true);
            // Turned towards each other, with both faces to the lens.
            SetActorRotation(FRotator(0, Shot.Yaw + 180. + 20., 0));
        }
    }
    if (Place == TEXT("golf"))
    {
        // The course is laid out when the game begins. Its throne is what
        // they are talking about, so it is here for as long as they talk.
        TArray<FSnazPart> Parts;
        FSnazActivities::Throne(Parts, FVector::ZeroVector);
        Scene->Extras.Add(City->Prop(Parts, Spot->Position + FVector(235, 205, 0)));
        Scene->Extras.Add(City->Sculpt(TEXT("prop/golf-throne"), Spot->Position + FVector(235, 205, 35)));
    }
    // A cut, not a move, so nobody sees them hurry to their marks.
    UpdateCamera(0.f, true);
}

bool ASnazPawn::RobAt(FVector& Feet, bool bTalking) const
{
    if (!Scene.IsValid() || !Scene->Rob.Body.IsValid() || (bTalking && !Scene->bRob)) return false;
    Feet = Scene->Rob.Feet;
    return true;
}

bool ASnazPawn::PawsFit(FVector Feet) const
{
    if (!PetCanStand(Feet)) return false;
    FVector Rob;
    if (!RobAt(Rob)) return true;
    // His boots, and the space in front of him where his hands are. His model
    // looks down -X.
    const FVector Middle = Rob - FRotator(0, Scene->Rob.Yaw, 0).Vector() * 24.;
    return FVector::DistSquared2D(Feet, Middle) >= FMath::Square(78.);
}

void ASnazPawn::MeetRob(bool bCoffee)
{
    auto& Rob = Scene->Rob;
    Rob.Go(*City);
    const FRotator Lens(0, Scene->Shot.Yaw, 0);
    const FVector Here = GetActorLocation(), Across = Lens.RotateVector(FVector::RightVector), Away = Lens.Vector();
    // His mark, or a step nearer to the lens or further from it.
    bool bFree = false;
    for (const double Step : {0., -40., 40., -80., 80.})
    {
        Rob.Feet = Here + Across * SnazStage::RobAcross + Away * (SnazStage::RobAway + Step);
        if ((bFree = !Blocked(Rob.Feet))) break;
    }
    if (!bFree) return;
    USceneComponent* Body = City->Prop({}, FVector::ZeroVector);
    TMap<FName, USceneComponent*> Joints;
    TMap<FName, FVector> Rest;
    City->Assemble(City->Partner, Body, Joints, Rest);
    for (const auto& Joint : Joints) Rob.Parts.Add(Joint.Key, Joint.Value);
    if (bCoffee)
        for (const TCHAR* Id : {TEXT("armL"), TEXT("armR")})
            if (USceneComponent* Arm = Joints.FindRef(FName(Id)))
            {
                // One each. A paper cup, a sleeve and a lid.
                TArray<FSnazPart> Parts = {{FVector(0,0,0), FVector(9.6,13.,9.6), FColor(255,242,216)},
                    {FVector(0,0,-.4), FVector(10.4,5.6,10.4), FColor(134,220,35)}, {FVector(0,0,7.), FVector(10.4,2.2,10.4), FColor(38,28,44)}};
                // Tubes lie from west to east. These stand.
                for (auto& Part : Parts) { Part.Shape = 2; Part.Rotation = FQuat(FVector::ForwardVector, UE_HALF_PI); }
                USceneComponent* Cup = City->Prop(Parts, FVector::ZeroVector);
                Cup->AttachToComponent(Arm, FAttachmentTransformRules::KeepRelativeTransform);
                // Between his fingers and his thumb.
                Cup->SetRelativeLocation(FVector(-12., Rob.Cups.IsEmpty() ? -1.5 : 1.5, -51.));
                Rob.Cups.Add(Cup);
            }
    // His model looks down -X. Turned to her, with his face to the lens.
    Rob.Yaw = Scene->Shot.Yaw - 24.;
    Body->SetWorldLocationAndRotation(Rob.Feet, FRotator(0, Rob.Yaw, 0));
    Rob.Body = Body;
    Rob.Musing.Start(uint32(GFrameCounter));
    Rob.Blink.Start(uint32(GFrameCounter) + 7u);
    Scene->bRob = true;
}

// He listens, he looks at her, and he stays where he is while she starts to
// build. Nobody sees him go: he does that once he is out of the picture, or
// when the second player takes over as Rob.
void ASnazPawn::TickRob(float Dt)
{
    if (!Scene.IsValid() || !Scene->Rob.Body.IsValid()) return;
    auto& Rob = Scene->Rob;
    const auto* PC = Cast<ASnazController>(GetController());
    const FVector Feet = GetActorLocation();
    const auto* Trunk = Rob.Parts.Find(TEXT("body"));
    const auto* Skin = Trunk ? Cast<UPrimitiveComponent>(Trunk->Get()) : nullptr;
    Rob.Unseen = Skin && Skin->WasRecentlyRendered(.3f) ? 0. : Rob.Unseen + Dt;
    if (!Scene->bRob && (!PC || PC->Home.Active() || bOpening || bRideView || bGolfCamera ||
        FVector::DistSquared2D(Feet, Rob.Feet) > FMath::Square(4500.) || Rob.Unseen > 1.))
    {
        Rob.Go(*City);
        return;
    }
    const double Step = FMath::Clamp(double(Dt), 0., .1);
    Rob.Clock += Step;
    const bool bTalk = Scene->bRob, bHis = bTalk && PC && PC->Speaker.StartsWith(TEXT("Rob"));
    const double Said = bHis && !City->Speaking.IsEmpty() ? City->GetWorld()->GetTimeSeconds() - City->SpokeAt : 100.;
    auto Pose = SnazPartner::Pose(Rob.Clock, 0., 0., 0.);
    Rob.Musing.Step(Step, !bTalk && Rob.Cups.IsEmpty());
    const double Hers = FMath::Clamp(FMath::FindDeltaAngleDegrees(Rob.Yaw + 180., (Feet - Rob.Feet).Rotation().Yaw), -36., 36.);
    // Her face, and now and then a look at the empty square behind the lens.
    const double Away = bTalk && !bHis ? 0. : SnazActing::Window(FMath::Fmod(Rob.Clock, 9.), 6.4, 6.9, 7.7, 8.3);
    Rob.Look += ((bTalk ? 1. - .55 * Away : .35) - Rob.Look) * (1. - FMath::Exp(-Step * 4.));
    Pose.Head = Pose.Head * (1. - .85 * Rob.Look) + FRotator(3., Hers, Hers < 0. ? 3. : -3.) * Rob.Look;
    if (bHis && Said < 3.)
    {
        // An open hand while he says it, and a small nod with the words.
        const double Length = SnazActing::Speech(PC->Line.Len());
        Rob.Hand = SnazActing::Window(Said, .15, .6, FMath::Max(.9, Length - .3), Length + .5);
        Pose.Head.Pitch += 1.8 * Rob.Hand * FMath::Sin(Said * 7.);
    }
    else Rob.Hand *= FMath::Exp(-Step * 6.);
    if (Rob.Cups.IsEmpty())
    {
        Pose.Arms[1] = Pose.Arms[1] * (1. - Rob.Hand) + FRotator(-32., 0., -9.) * Rob.Hand;
        SnazPartner::Idle(Pose, Rob.Musing, Hers);
    }
    else
    {
        // Two coffees, and hers is held out a little further.
        const double Breath = FMath::Sin(Rob.Clock * 3.2);
        Pose.Arms[0] = FRotator(-44. + Breath, 0., 4.);
        Pose.Arms[1] = FRotator(-50. - 8. * Rob.Hand + Breath, 0., -4.);
        for (int32 I = 0; I < Rob.Cups.Num(); ++I)
            if (USceneComponent* Cup = Rob.Cups[I].Get()) Cup->SetRelativeRotation(Pose.Arms[I].GetInverse());
    }
    Rob.Body->SetWorldLocation(Rob.Feet + FVector(0, 0, Pose.Rise));
    const auto Bend = [&](const TCHAR* Id, const FRotator& Angle)
    {
        if (const auto* Node = Rob.Parts.Find(FName(Id)); Node && Node->IsValid()) Node->Get()->SetRelativeRotation(Angle);
    };
    Bend(TEXT("head"), Pose.Head);
    Bend(TEXT("armL"), Pose.Arms[0]);
    Bend(TEXT("armR"), Pose.Arms[1]);
    Bend(TEXT("legL"), Pose.Legs[0]);
    Bend(TEXT("legR"), Pose.Legs[1]);
    if (const auto* Lids = Rob.Parts.Find(TEXT("lids")); Lids && Lids->IsValid())
        Lids->Get()->SetHiddenInGame(!Rob.Blink.Step(Step, Rob.Musing.Weight() > .5 ? Rob.Musing.Pose(0.).Smile : 0.));
}

// Everybody whose face belongs in the picture.
void ASnazPawn::Watch(FVector Left, FVector Right)
{
    if (Scene.IsValid() && Scene->Shot.bAlone && City->Pets.IsValid())
    {
        // One of them may only just have caught up with her, so ask again.
        const FRotator Lens(0, Scene->Shot.Yaw, 0);
        const FVector Across = Lens.RotateVector(FVector::RightVector), Away = Lens.Vector();
        static const FName Kinds[] = {TEXT("fleur"), TEXT("molly"), TEXT("ada"), TEXT("spook")};
        for (int32 I = 0; I < SnazCompanions::Count; ++I)
        {
            const FVector At = Left + Across * Scene->Shot.Pets[I].X + Away * Scene->Shot.Pets[I].Y;
            // They glance at her and at the lens, never straight ahead.
            if (PawsFit(At)) City->Pets->Stage(Kinds[I], At, (Left - Away * 420. - At).Rotation().Yaw);
        }
    }
    StagePoints.Reset();
    StagePoints.Add(Left + FVector(0, 0, 150));
    if (!Right.Equals(Left)) StagePoints.Add(Right + FVector(0, 0, 150));
    if (!City->Pets.IsValid()) return;
    for (const TCHAR* Kind : {TEXT("fleur"), TEXT("molly"), TEXT("ada"), TEXT("spook")})
    {
        const FVector At = City->Pets->Position(Kind);
        if (FVector::DistSquared2D(At, Left) < FMath::Square(330.) || FVector::DistSquared2D(At, Right) < FMath::Square(330.))
            StagePoints.Add(At + FVector(0, 0, 62));
    }
}

void ASnazPawn::Peek(FVector At, float Width, float Seconds)
{
    const auto* PC = Cast<ASnazController>(GetController());
    // Only when nothing else is going on.
    if (!City || !PC || PC->Screen != TEXT("Play") || PC->bActivity || PC->Home.Active() || bBuilding || bFlying ||
        bDriving || bEnclosed || bOpening || bRideView || bLotView || bGolfCamera || bMoving || !OnStage().IsNone()) return;
    if (!Scene.IsValid()) Scene = MakeShared<FSnazScene>();
    Scene->Detail = At;
    Scene->DetailWidth = Width;
    Scene->DetailLeft = Seconds;
    Stage = {};
}

bool ASnazPawn::Peeking() const
{
    return Scene.IsValid() && Scene->DetailLeft > 0.f;
}

void ASnazPawn::TakeDetail(float Dt)
{
    Scene->DetailLeft -= Dt;
    const auto* PC = Cast<ASnazController>(GetController());
    // The first step, or anything she opens, ends it.
    if (bMoving || bBuilding || bFlying || !PC || PC->Screen != TEXT("Play")) Scene->DetailLeft = 0.f;
    if (Scene->DetailLeft <= 0.f) StagePoints.Reset();
    int32 W = 0, H = 0;
    if (PC) PC->GetViewportSize(W, H);
    const float Aspect = H > 0 ? static_cast<float>(W) / H : 16.f / 9.f;
    const float Width = FMath::Max(Scene->DetailWidth, Scene->DetailWidth * .5625f * Aspect);
    // From her usual side, but down among the pets.
    const FRotator Angle(-15., bLotView ? LotYaw : DesiredYaw, 0.);
    FVector& At = Scene->Detail;
    if (const FVector Head = City->AdaHead(); FVector::DistSquared(Head, At) < FMath::Square(90.)) At += (Head - At) * (1. - FMath::Exp(-6. * Dt));
    const FVector Middle = At + FVector(0, 0, 8), Ground(At.X, At.Y, 0.);
    Camera->OrthoWidth = Width;
    // Never so far that the elevated train runs through the picture.
    const double Distance = FMath::Min(520., StandBack(TEXT("detail"), Middle, Angle, Width, 160., Ground, Ground, 1.f));
    Camera->SetWorldLocationAndRotation(Middle - Angle.Vector() * Distance, Angle);
    if (Peeking()) StagePoints = {At};
}
