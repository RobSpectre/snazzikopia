#include "SnazActivities.h"

#include "Components/SceneComponent.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "Camera/CameraComponent.h"

namespace SnazFair
{
    // Moments in one putt, in seconds, and how far she stands from the ball.
    constexpr float Backswing = .24f, Contact = .36f, SwingEnds = .95f;
    constexpr double Reach = 56., Tall = 1.22;
    constexpr float PartyTime = 7.f;

    double Ease(double U)
    {
        U = FMath::Clamp(U, 0., 1.);
        return U * U * (3. - 2. * U);
    }

    // Spookerton has seen the card. Par is nine.
    const TCHAR* Verdict(int32 Strokes)
    {
        return Strokes < 9 ? TEXT("Under par. I shall have the course made harder by morning.") :
            Strokes < 14 ? TEXT("A royal score. Not my royalty. Some smaller, nearby royalty.") :
            Strokes < 40 ? TEXT("You visited every corner of the estate. Most guests skip the gutters.") :
            TEXT("I ran out of numbers. A lesser guest would have run out of patience.");
    }

    // A pink putter, held at the origin with its shaft along -Z and the face to +X.
    TArray<FSnazPart> Club(double Length)
    {
        TArray<FSnazPart> Parts;
        auto Add = [&](FVector At, FVector Size, FColor Color, uint8 Shape)
        {
            Parts.Emplace_GetRef(At, Size, Color).Shape = Shape;
        };
        auto& Grip = Parts.Emplace_GetRef(FVector(0,0,-6), FVector(6,30,6), FColor(34,24,53));
        Grip.Shape = 2;
        Grip.Rotation = FQuat(FVector::ForwardVector, UE_DOUBLE_PI*.5);
        auto& Shaft = Parts.Emplace_GetRef(FVector(0,0,-Length*.5-8), FVector(3.6,Length-16,3.6), FColor(255,240,207));
        Shaft.Shape = 2;
        Shaft.Rotation = FQuat(FVector::ForwardVector, UE_DOUBLE_PI*.5);
        Add(FVector(1,5,-Length+3), FVector(9,27,9), FColor(255,54,133), 3);
        Add(FVector(6.2,5,-Length+3), FVector(2,22,6), FColor(255,192,55), 3);
        return Parts;
    }
    const FColor Ink(34, 24, 53), Pink(255, 54, 133), Paper(255, 240, 207);
    const FColor Mint(58, 236, 199), Gold(255, 192, 55), Blue(33, 75, 167);

    FString RaceTime(int32 Ticks)
    {
        return FString::Printf(TEXT("%02d:%02d.%02d"), Ticks / 6000, (Ticks / 100) % 60, Ticks % 100);
    }

    bool NewBest(int32 Score, int32& Best)
    {
        if (Score <= 0 || (Best > 0 && Score >= Best)) return false;
        Best = Score;
        return true;
    }

    FVector Pos(SnazPutt::Point P, double Z)
    {
        return FVector(P.X, P.Y, Z);
    }

    // A seven-segment race number is legible even when a gate is viewed obliquely.
    void Digit(TArray<FSnazPart>& Parts, int32 Number, double Y)
    {
        constexpr int32 Masks[] = {63,6,91,79,102,109,125,7,127,111};
        const FVector Centers[] = {{0,0,32},{0,16,16},{0,16,-16},{0,0,-32},
                                   {0,-16,-16},{0,-16,16},{0,0,0}};
        for (int32 I = 0; I < 7; ++I)
        {
            if (!(Masks[Number % 10] & (1 << I))) continue;
            const FVector Dims = Centers[I].Y == 0 ? FVector(5,30,7) : FVector(5,7,30);
            Parts.Emplace(FVector(-21,Y,322) + Centers[I], Dims, Paper, true);
        }
    }

    void Hazard(TArray<FSnazPart>& Parts, const SnazPutt::Hazard& H)
    {
        using SnazPutt::Kind;
        const FVector P = Pos(H.Center, 5);
        const double X = H.Half.X * 2;
        const double Y = H.Half.Y * 2;
        if (H.Type == Kind::Rail)
        {
            Parts.Emplace(P + FVector(0,0,28), FVector(X,Y,56), Ink);
            Parts.Emplace(P + FVector(0,0,58), FVector(X-12,Y-12,5), Pink);
            Parts.Emplace(P + FVector(0,0,61), FVector(X-37,Y-37,3), Ink);
        }
        else if (H.Type == Kind::Amp)
        {
            // Scuffed black speaker cabinet, ivory knobs, hot-pink power lamp.
            Parts.Emplace(P + FVector(0,0,52), FVector(X,Y,104), Ink);
            Parts.Emplace(P + FVector(0,0,105), FVector(X-16,Y-16,5), FColor(112,92,126));
            Parts.Emplace(P + FVector(-15,0,110), FVector(X-56,Y-29,8), Ink);
            for (int32 I : {-1,1})
            {
                const FVector Speaker = P + FVector(-15,I*Y*.222,118);
                Parts.Emplace(Speaker, FVector(80,54,11), FColor(65,53,77));
                Parts.Emplace(Speaker, FVector(54,80,11), FColor(65,53,77));
                Parts.Emplace(Speaker + FVector(0,0,9), FVector(34,34,10), Paper);
            }
            for (int32 I = -3; I <= 3; ++I)
                Parts.Emplace(P + FVector(X*.39,I*25,112), FVector(17,15,12), I == 3 ? Pink : Gold, I == 3);
        }
        else
        {
            // The plinth is exactly what the ball bounces off. The throne on it
            // is a sculpt, prop/golf-throne in src/shoreprops.js.
            Parts.Emplace(P + FVector(0,0,13), FVector(X,Y,26), Ink);
            Parts.Emplace(P + FVector(0,0,28), FVector(X-16,Y-16,5), Pink);
        }
    }
}

USceneComponent* FSnazActivities::AddProp(const TArray<FSnazPart>& Parts, FVector Origin)
{
    USceneComponent* Component = Host->City->Prop(Parts, Origin);
    Props.Add(Component);
    return Component;
}

void FSnazActivities::ClearProps()
{
    if (Host && IsValid(Host->City))
        for (const auto& Item : Props)
            if (Item.IsValid()) Host->City->RemoveBlock(Item.Get());
    Props.Reset();
    Dots.Reset();
    BallMesh.Reset();
}

void FSnazActivities::Start(FName Id, ASnazController* PC)
{
    if (!PC || !PC->City || !PC->Builder) return;
    if (Id != TEXT("golf") && Id != TEXT("marathon")) return;
    if (Id == TEXT("marathon") && PC->City->Race.Num() < 2) return;
    Stop();
    Host = PC;
    Mode = Id;
    Host->bActivity = true;
    Host->bGoal = !IsGolf();
    Host->Builder->SetBuilding(false);
    if (IsGolf())
    {
        ReturnSpot = Host->Builder->GetActorLocation();
        Strokes = HoleIndex = 0;
        Host->Builder->SetGolfCamera(true, Host->City->Golf);
        Host->Builder->TeleportToSpot(Host->City->Golf + FVector(-755,-835,0));
        CreateHole();
    }
    else
    {
        const auto& Stops = Host->City->Race;
        Gate = 1;
        Elapsed = 0.f;
        bStarted = false;
        CompletedDistance = RunLength = 0.0;
        for (int32 I = 1; I < Stops.Num(); ++I)
            RunLength += FVector::Dist2D(Stops[I - 1].Position, Stops[I].Position);
        Host->Builder->SetRacing(true);
        Host->Builder->TeleportToSpot(Stops[0].Position);
        CreateGate();
#if !UE_BUILD_SHIPPING
        // -SnazFinish starts one gate from the end, to look at the finish.
        if (FParse::Param(FCommandLine::Get(), TEXT("SnazFinish")))
        {
            Gate = Stops.Num() - 1;
            CompletedDistance = RunLength - FVector::Dist2D(Stops[Gate-1].Position, Stops[Gate].Position);
            Host->Builder->TeleportToSpot(FMath::Lerp(Stops[Gate].Position, Stops[Gate-1].Position, .35));
            CreateGate();
        }
#endif
        Host->Activity = Host->bGamepad ? TEXT("Staten Island   /   Left stick to start   /   Hold RT to run") :
            TEXT("Staten Island   /   Move to start the clock");
    }
}

void FSnazActivities::Stop()
{
    if (!Host) return;
    ClearProps();
    if (IsGolf() && IsValid(Host->Builder) && IsValid(Host->City))
    {
        Putter.Reset();
        for (auto& Rig : Host->City->Rigs)
            if (Rig.Kind == TEXT("hero")) Rig.Base->SetRelativeScale3D(FVector::OneVector);
        Host->Builder->SetGolfCamera(false, Host->City->Golf);
        Host->Builder->TeleportToSpot(ReturnSpot);
    }
    else if (Mode == TEXT("marathon") && IsValid(Host->Builder))
        Host->Builder->SetRacing(false);
    if (IsValid(Host->Builder)) Host->Builder->CancelMove();
    Host->bActivity = false;
    Host->bGoal = false;
    Host->Activity.Reset();
    Mode = NAME_None;
    Host = nullptr;
}

void FSnazActivities::AutoFinish()
{
    for (int32 Turn = 0; Turn < 90 && Host; ++Turn)
    {
        if (!IsGolf())
        {
            Host->Builder->TeleportToSpot(Host->Goal);
            Tick(.5f);
            continue;
        }
        // Try every direction on paper and take whatever ends nearest the cup.
        // Down the course counts double, or she would never leave a corner.
        SnazPutt::Point Best = Green.Cup;
        double Least = 1.e9;
        for (int32 I = 0; I < 1440 && !Ball.Sunk; ++I)
        {
            const double Angle = 2. * UE_DOUBLE_PI * (I / 8) / 180., Length = 325. * (1 + I % 8);
            const SnazPutt::Point Aim = Ball.Position + SnazPutt::Point{FMath::Cos(Angle), FMath::Sin(Angle)} * Length;
            SnazPutt::Ball Trial = Ball;
            if (!Trial.Strike(Aim)) continue;
            for (int32 Step = 0; Step < 900 && Trial.Moving(); ++Step) Trial.Step(Green);
            const auto Left = Trial.Position - Green.Cup;
            const double Cost = Trial.Sunk ? -1. : 2. * FMath::Abs(Left.Y) + FMath::Abs(Left.X);
            if (Cost < Least) { Least = Cost; Best = Aim; }
        }
        Putt(Best);
        for (int32 I = 0; I < 400 && Host; ++I)
        {
            Tick(1.f / 30.f);
            if (!bAsked && !Ball.Moving() && !Ball.Sunk) break;
        }
    }
}

void FSnazActivities::Throne(TArray<FSnazPart>& Parts, FVector At)
{
    TArray<FSnazPart> Own;
    SnazFair::Hazard(Own, {SnazPutt::Kind::Toilet, {0,0}, {150,135}});
    for (auto& Part : Own)
    {
        Part.Center += At;
        Parts.Add(Part);
    }
}

void FSnazActivities::Leave()
{
    if (!Host) return;
    ASnazController* PC = Host;
    FString Kind;
    if (IsGolf()) Kind = Strokes ? TEXT("The course will wait. So will the throne.") : TEXT("Another time. The throne keeps.");
    else if (const double Run = Miles(); Run >= .1)
        Kind = FString::Printf(TEXT("%.1f miles. The rest of it will still be there tomorrow."), Run);
    else Kind = TEXT("The starter will hold your spot.");
    Stop();
    PC->Notify(Kind);
}

void FSnazActivities::Finish(const FString& Result)
{
    ASnazController* PC = Host;
    const FName Id = Mode;
    Stop();
    PC->City->Celebrate(PC->Builder->GetActorLocation());
    PC->City->Sound(TEXT("cheer"));
    PC->CompleteActivity(Id, Result);
}

void FSnazActivities::Tick(float Dt)
{
    if (!Host || Dt <= 0.f) return;
    if (IsGolf()) TickGolf(Dt);
    else TickRace(Dt);
}

FString FSnazActivities::Clock() const
{
    return SnazFair::RaceTime(FMath::FloorToInt(Elapsed * 100.f));
}

double FSnazActivities::Miles() const
{
    const auto& Stops = Host->City->Race;
    if (!bStarted || !Stops.IsValidIndex(Gate)) return 0.0;
    const double Leg = FVector::Dist2D(Stops[Gate-1].Position, Host->Goal);
    const double Left = FVector::Dist2D(Host->Builder->GetActorLocation(), Host->Goal);
    return 26.2 * (CompletedDistance + FMath::Max(0.0, Leg - Left)) / FMath::Max(1.0, RunLength);
}

void FSnazActivities::CreateGate()
{
    using namespace SnazFair;
    ClearProps();
    Closest = 1.e9;
    Warned = -100.f;
    const auto& Stops = Host->City->Race;
    Host->Goal = Stops[Gate].Position;
    const bool bFinish = Gate == Stops.Num() - 1;
    const FColor Accent = bFinish ? Gold : Mint;
    TArray<FSnazPart> Arch;
    for (int32 Side : {-1,1})
    {
        Arch.Emplace(FVector(0,Side*175,144), FVector(28,28,288), Blue);
        Arch.Emplace(FVector(0,Side*175,27), FVector(54,49,54), Ink);
        for (int32 I = 0; I < 4; ++I)
            Arch.Emplace(FVector(0,Side*175,77+I*59), FVector(32,32,16), Accent, true);
        for (int32 Row = 0; Row < 3; ++Row)
        for (int32 Col = 0; Col < 5; ++Col)
            Arch.Emplace(FVector(-20,Side*(72+25*Col),297+25*Row), FVector(3,25,25),
                         (Row+Col) % 2 ? Ink : Paper);
    }
    Arch.Emplace(FVector(0,0,322), FVector(38,390,92), Blue);
    Arch.Emplace(FVector(0,0,373), FVector(41,395,10), Accent, true);
    Digit(Arch, Gate / 10, -26);
    Digit(Arch, Gate, 26);
    for (int32 I = -6; I < 6; ++I)
        Arch.Emplace(FVector(0,13+26*I,2), FVector(34,26,3), I % 2 ? Ink : Accent);
    auto* Root = AddProp(Arch, Host->Goal);
    const FVector Forward = Host->Goal - Stops[Gate-1].Position;
    Root->SetWorldRotation(FRotator(0, Forward.Rotation().Yaw, 0));
}

void FSnazActivities::TickRace(float Dt)
{
    const auto& Stops = Host->City->Race;
    if (Host->Builder->bFlying) Host->Builder->ToggleFlight();
    const FVector Feet = Host->Builder->GetActorLocation();
    if (!bStarted)
    {
        if (FVector::Dist2D(Feet, Stops[0].Position) < 5.0) return;
        bStarted = true;
    }
    Elapsed += Dt;
    const double Remaining = FVector::Dist2D(Feet, Host->Goal);
    const double Leg = FVector::Dist2D(Stops[Gate-1].Position, Host->Goal);
    // A post brushed on the outside still counts. This is a fun run.
    const FVector Along = (Host->Goal - Stops[Gate-1].Position).GetSafeNormal2D(), Off = Feet - Host->Goal;
    const double Through = FVector::DotProduct(Off, Along), Wide = FMath::Abs(FVector::CrossProduct(Off, Along).Z);
    if ((Remaining <= 180.0 || (Wide <= 260.0 && FMath::Abs(Through) <= 90.0)) && Feet.Z < Host->Goal.Z + 210.0)
    {
        CompletedDistance += Leg;
        Host->City->Celebrate(Host->Goal);
        Host->City->Sound(TEXT("gate"));
        if (++Gate == Stops.Num())
        {
            // Compare at the same precision shown on the race clock.
            const int32 Time = FMath::FloorToInt(Elapsed * 100.f);
            const FString Record = SnazFair::NewBest(Time, Host->BestMarathonCentiseconds)
                ? FString(TEXT("New personal best"))
                : FString::Printf(TEXT("Best %s"), *SnazFair::RaceTime(Host->BestMarathonCentiseconds));
            const FString Shown = Clock(), Result = FString::Printf(TEXT("26.2 miles  /  %s  /  %s"), *Shown, *Record);
            ASnazController* Runner = Host;
            // Nobody stops dead on a finish line. A few more steps, into the open.
            Tape = Feet;
            Mark = Host->Goal + Along * 250.;
            if (!Host->Builder->PetCanStand(Mark)) Mark = Tape;
            Finish(Result);
            StartParty(Runner, Shown, Record, Result);
            return;
        }
        CreateGate();
        return;
    }
    // Well past it, or wandering off. Say so once, then leave her be for a bit.
    Closest = FMath::Min(Closest, Remaining);
    if (Remaining > Closest + (Closest < 700.0 ? 420.0 : 1100.0) && Elapsed > Warned + 14.f)
    {
        Warned = Elapsed;
        Host->Notify(Closest < 700.0 ? TEXT("You ran past a gate. It’s the lit one behind you.") :
            TEXT("The next gate is the other way. The little arrow knows."));
    }
    Host->Activity = FString::Printf(TEXT("%s   /   %.1f mi   /   %s"), *Clock(), Miles(), *Stops[Gate].Name);
}

void FSnazActivities::CreateHole()
{
    using namespace SnazFair;
    ClearProps();
    Green = SnazPutt::Hole(HoleIndex);
    Ball = {Green.Tee, {}};
    HoleShots = 0;
    Accumulator = 0.0;
    Transition = 0.f;
    const FVector Origin = Host->City->Golf;
    TArray<FSnazPart> Course;
    constexpr double X = SnazPutt::HalfX;
    constexpr double Y = SnazPutt::HalfY;
    for (int32 I = 0; I < 12; ++I)
        Course.Emplace(FVector(0,-Y+Y*(I+.5)/6.,3), FVector(2*X,Y/6.,4),
                       I%2 ? FColor(27,130,108) : FColor(28,140,112));
    for (int32 Side : {-1,1})
    {
        Course.Emplace(FVector(Side*(X+16),0,20), FVector(32,2*Y+64,40), Ink);
        Course.Emplace(FVector(0,Side*(Y+16),20), FVector(2*X,32,40), Ink);
        for (int32 I=0; I<24; ++I)
            Course.Emplace(FVector(Side*(X+16),-Y+Y*(I+.5)/12.,41), FVector(23,Y/12.,4), I%2 ? Pink : Paper);
        for (int32 I=0; I<14; ++I)
            Course.Emplace(FVector(-X+X*(I+.5)/7.,Side*(Y+16),41), FVector(X/7.,23,4), I%2 ? Paper : Pink);
    }
    for (const auto& Item : Green.Hazards)
    {
        Hazard(Course, Item);
        if (Item.Type == SnazPutt::Kind::Toilet)
            Props.Add(Host->City->Sculpt(TEXT("prop/golf-throne"), Origin + Pos(Item.Center, 35)));
    }
    Course.Emplace(Pos(Green.Tee,6), FVector(77,77,2), Paper);
    Course.Emplace(Pos(Green.Cup,8), FVector(112,75,4), Gold);
    Course.Emplace(Pos(Green.Cup,8), FVector(75,112,4), Gold);
    Course.Emplace(Pos(Green.Cup,12), FVector(92,64,5), Ink);
    Course.Emplace(Pos(Green.Cup,12), FVector(64,92,5), Ink);
    Course.Emplace(Pos(Green.Cup,95)+FVector(48,0,0), FVector(8,8,180), Paper);
    Course.Emplace(Pos(Green.Cup,166)+FVector(48,50,0), FVector(10,95,48), Pink);
    Course.Emplace(Pos(Green.Cup,166)+FVector(48,100,0), FVector(10,22,23), Pink);
    AddProp(Course, Origin);

    TArray<FSnazPart> Pearl;
    Pearl.Emplace(FVector::ZeroVector, FVector(42,28,28), Paper);
    Pearl.Emplace(FVector::ZeroVector, FVector(28,42,28), Paper);
    Pearl.Emplace(FVector::ZeroVector, FVector(28,28,42), Paper, true);
    Pearl.Emplace(FVector(4,3,22), FVector(10,10,3), Pink);
    BallMesh = AddProp(Pearl, Origin + Pos(Ball.Position, 27));

    TArray<FSnazPart> Dot;
    Dot.Emplace(FVector::ZeroVector, FVector(13,13,7), Mint, true);
    for (int32 I=0; I<24; ++I)
    {
        auto* Particle = AddProp(Dot, Origin);
        Particle->SetVisibility(false);
        Dots.Add(Particle);
    }
    // She is already standing at the tee when the hole comes up.
    Swing = -1.f;
    bAsked = bStruck = false;
    Mood = EMood::Calm;
    Mooded = 0.f;
    Side = 1;
    Address(Green.Cup);
    Spot = Stance;
    Facing = FMath::RadiansToDegrees(FMath::Atan2(Ball.Position.Y - Spot.Y, Ball.Position.X - Spot.X));
    Hop = Lift = 0.0;
    bThere = true;
    Putter = AddProp(Club(92.), Origin);
    TickGolf(0.f);
}

SnazPutt::Point FSnazActivities::Cursor() const
{
    const FVector Offset = Host->Builder->CursorGround() - Host->City->Golf;
    return {Offset.X, Offset.Y};
}

void FSnazActivities::DrawAim()
{
    SnazPutt::Ball Preview = Ball;
    int32 Used = 0;
    if (Preview.Strike(Cursor()))
    {
        double SinceDot = 0.0;
        for (int32 I = 0; I < 480 && Preview.Moving() && Used < Dots.Num(); ++I)
        {
            const auto Last = Preview.Position;
            Preview.Step(Green);
            SinceDot += (Preview.Position - Last).Length();
            if (SinceDot < 53.0 && Preview.Moving()) continue;
            SinceDot = 0;
            if (auto* Dot = Dots[Used++].Get())
            {
                Dot->SetWorldLocation(Host->City->Golf + SnazFair::Pos(Preview.Position, 24));
                Dot->SetVisibility(true);
            }
        }
    }
    for (int32 I = Used; I < Dots.Num(); ++I)
        if (Dots[I].IsValid()) Dots[I]->SetVisibility(false);
}

void FSnazActivities::Click()
{
    if (IsGolf()) Putt(Cursor());
}

// The ball leaves when the club gets to it, a third of a second from now.
void FSnazActivities::Putt(SnazPutt::Point To)
{
    SnazPutt::Ball Trial = Ball;
    if (!IsGolf() || bAsked || !Trial.Strike(To)) return;
    bAsked = true;
    bStruck = false;
    Target = To;
    Mood = EMood::Calm;
    Address(To);
}

// Beside the ball with her face to the camera, so that it stays in view, and
// on whichever side there is room to stand.
void FSnazActivities::Address(SnazPutt::Point Aim)
{
    using namespace SnazPutt;
    const SnazPutt::Point Delta = Aim - Ball.Position;
    if (Delta.Length() >= Radius) Way = Delta * (1.0 / Delta.Length());
    const auto Beside = [this](int32 Which)
    {
        return Ball.Position + SnazPutt::Point{-Way.Y * Which, Way.X * Which} * SnazFair::Reach;
    };
    const auto Room = [this](SnazPutt::Point P)
    {
        if (FMath::Abs(P.X) > HalfX - 12. || FMath::Abs(P.Y) > HalfY - 12.) return false;
        for (const auto& H : Green.Hazards)
            if (FMath::Abs(P.X - H.Center.X) < H.Half.X + 24. && FMath::Abs(P.Y - H.Center.Y) < H.Half.Y + 24.) return false;
        return true;
    };
    // Changing sides over every wobble of the mouse would look like a dance.
    if (-Way.Y * Side < -.38) Side = -Side;
    if (!Room(Beside(Side)) && Room(Beside(-Side))) Side = -Side;
    Stance = Beside(Side);
}

// Walk to the ball, swing, watch it go and have an opinion.
void FSnazActivities::TickPlayer(float Dt)
{
    using namespace SnazPutt;
    using SnazFair::Ease;
    auto& Hero = *Host->Builder;
    if (Mood != EMood::Calm) Mooded += Dt;
    if (Mood == EMood::Shrug && Mooded > 1.1f && !Ball.Sunk) Mood = EMood::Calm;

    const bool bResting = !Ball.Moving() && !Ball.Sunk && Swing < 0.f;
    if (bResting && Mood == EMood::Calm && !bAsked) Address(Cursor());
    const SnazPutt::Point Gap = Stance - Spot;
    const double Left = Gap.Length();
    bThere = Left < 3.;
    if (!bThere && bResting && Mood == EMood::Calm)
    {
        // Something as tall as a throne in the way is jumped over.
        if (Hop <= 0.)
        {
            Lift = 0.;
            for (double U = 0.; U <= 1.; U += .05)
                for (const auto& H : Green.Hazards)
                {
                    const SnazPutt::Point P = Spot + Gap * U - H.Center;
                    if (FMath::Abs(P.X) < H.Half.X + 10. && FMath::Abs(P.Y) < H.Half.Y + 10.)
                        Lift = FMath::Max(Lift, H.Type == Kind::Toilet ? 290. : H.Type == Kind::Amp ? 165. : 95.);
                }
            Hop = FMath::Max(1., Left);
        }
        const double Pace = FMath::Min(Left, (bAsked ? 900. : 480.) * Dt);
        Spot = Spot + Gap * (Pace / Left);
        Paces += Pace;
    }
    else if (bThere) Hop = 0.;

    const bool bAddressing = bResting && Left < 40.;
    const SnazPutt::Point Look = (bAddressing || Swing >= 0.f || Left < 3. ? Ball.Position : Stance) - Spot;
    if (Look.Length() > 1.)
    {
        const double Goal = FMath::RadiansToDegrees(FMath::Atan2(Look.Y, Look.X));
        Facing += FMath::FindDeltaAngleDegrees(Facing, Mood == EMood::Calm ? Goal : 180.) * (1. - FMath::Exp(-14. * Dt));
    }
    if (bAsked && bThere && Swing < 0.f) Swing = 0.f;
    if (Swing >= 0.f)
    {
        Swing += Dt;
        if (!bStruck && Swing >= SnazFair::Contact)
        {
            bStruck = true;
            if (Ball.Strike(Target))
            {
                ++Strokes;
                ++HoleShots;
                Host->City->Sound(TEXT("putt"));
                DrawAim();
            }
        }
        if (Swing > SnazFair::SwingEnds)
        {
            Swing = -1.f;
            bAsked = false;
        }
    }
    const double Up = Hop > 0. ? Lift * FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(1. - Left / Hop, 0., 1.)) : 0.;
    Hero.SetActorLocationAndRotation(Host->City->Golf + SnazFair::Pos(Spot, 5. + Up), FRotator(0., Facing, 0.));
    PlacePutter();
}

// The club hangs from her hands. It lies along the ground beside the ball,
// rocks back, comes through and stays up while she watches.
void FSnazActivities::PlacePutter() const
{
    auto* Club = Putter.Get();
    if (!Club) return;
    const FVector Hero = Host->Builder->GetActorLocation(), Ahead = FRotator(0., Facing, 0.).Vector();
    const FVector Line(Way.X, Way.Y, 0.);
    const double Hands = 66. * SnazFair::Tall;
    FVector Shaft;
    if (Swing >= 0.f || (bThere && Mood == EMood::Calm && !Ball.Moving() && !Ball.Sunk))
    {
        const FVector Grip = Hero + Ahead * 20. + FVector(0, 0, Hands);
        const FVector Head = Host->City->Golf + SnazFair::Pos(Ball.Position, 9.) - Line * 23.;
        // The ball leaves, so the club keeps to where it was.
        static FVector Rest = FVector::DownVector;
        if (!bStruck) Rest = Head - Grip;
        const double S = Swing < 0.f ? 0. : Swing < SnazFair::Backswing ? -SnazFair::Ease(Swing / SnazFair::Backswing) :
            FMath::Lerp(-1., 1.35, SnazFair::Ease((Swing - SnazFair::Backswing) / (2. * (SnazFair::Contact - SnazFair::Backswing))));
        Shaft = (Rest.GetSafeNormal() + Line * (S * .62)).GetSafeNormal();
        Club->SetWorldLocationAndRotation(Grip, FRotationMatrix::MakeFromZX(-Shaft, Line).ToQuat());
        return;
    }
    // Over the shoulder between shots, and overhead for a good one.
    const FVector Hand = Hero + FVector::CrossProduct(FVector::UpVector, Ahead) * 27. + Ahead * 6. +
        FVector(0, 0, Mood == EMood::Cheer ? 178. * SnazFair::Tall : Hands - 6.);
    Shaft = Mood == EMood::Cheer ? FVector(0, 0, 1) + Ahead * .3 : FVector(0, 0, .75) - Ahead;
    Club->SetWorldLocationAndRotation(Hand, FRotationMatrix::MakeFromZX(-Shaft.GetSafeNormal(), Ahead).ToQuat());
}

void FSnazActivities::Pose(FSnazRig& Rig) const
{
    if (Rig.Kind != TEXT("hero")) return;
    auto* ArmL = Rig.Joints.FindRef(TEXT("armL"));
    auto* ArmR = Rig.Joints.FindRef(TEXT("armR"));
    auto* Head = Rig.Joints.FindRef(TEXT("head"));
    const auto Cheer = [&](double T, FVector Feet, double Yaw)
    {
        // Up on her toes, two hops a second, slowly running out of breath.
        const double Up = SnazFair::Ease(T / .22), Bounce = FMath::Abs(FMath::Sin(UE_DOUBLE_PI * T / .46)) * FMath::Exp(-.22 * T);
        const double Wave = 7. * FMath::Sin(13. * T);
        Rig.Base->SetWorldLocationAndRotation(Feet + FVector(0, 0, 30. * Bounce * Up), FRotator(0., Yaw + 180., 2.5 * FMath::Sin(6.8 * T)));
        if (ArmR) ArmR->SetRelativeRotation(FRotator(-162. * Up, 0., -20. - 17. * Up + Wave));
        if (ArmL) ArmL->SetRelativeRotation(FRotator(-156. * Up, 0., 20. + 20. * Up + Wave));
        if (Head) Head->SetRelativeRotation(FRotator(-9. * Up, 0., 4. * FMath::Sin(6.8 * T)));
        for (const TCHAR* Leg : {TEXT("left"), TEXT("right")})
            if (auto* Limb = Rig.Joints.FindRef(Leg)) Limb->SetRelativeRotation(FRotator((Leg[0] == 'l' ? 34. : 15.) * Bounce, 0., 0.));
    };
    if (Partying())
    {
        Cheer(SnazFair::PartyTime - Party, Reveller->Builder->GetActorLocation(), Reveller->Builder->GetActorRotation().Yaw);
        return;
    }
    if (!Host) return;
    Rig.Base->SetRelativeScale3D(FVector(SnazFair::Tall));
    const FVector Feet = Host->Builder->GetActorLocation();
    if (Mood == EMood::Cheer) { Cheer(Mooded, Feet, Facing); return; }
    const double RigYaw = Facing + 180.;
    Rig.Base->SetWorldLocationAndRotation(Feet, FRotator(0., RigYaw, 0.));
    if (Mood == EMood::Shrug)
    {
        // Palms up, head on one side. It was the green.
        const double Up = SnazFair::Ease(Mooded / .2) * (1. - SnazFair::Ease((Mooded - .85) / .25));
        if (ArmR) ArmR->SetRelativeRotation(FRotator(-34. * Up, 0., -12. - 46. * Up));
        if (ArmL) ArmL->SetRelativeRotation(FRotator(-34. * Up, 0., 12. + 46. * Up));
        if (Head) Head->SetRelativeRotation(FRotator(4. * Up, 7. * FMath::Sin(9. * Mooded) * Up, 11. * Up));
        return;
    }
    const bool bClub = Swing >= 0.f || (bThere && !Ball.Moving() && !Ball.Sunk);
    if (bClub)
    {
        const double S = Swing < 0.f ? 0. : Swing < SnazFair::Backswing ? -SnazFair::Ease(Swing / SnazFair::Backswing) :
            FMath::Lerp(-1., 1.35, SnazFair::Ease((Swing - SnazFair::Backswing) / (2. * (SnazFair::Contact - SnazFair::Backswing))));
        // An arm that hangs straight down swings to -Y as the roll grows.
        const FVector Across = FRotator(0., RigYaw, 0.).RotateVector(FVector::RightVector);
        const double Roll = -20. * S * FMath::Sign(FVector::DotProduct(Across, FVector(Way.X, Way.Y, 0.)));
        if (ArmR) ArmR->SetRelativeRotation(FRotator(-34., 0., 15. + Roll));
        if (ArmL) ArmL->SetRelativeRotation(FRotator(-34., 0., -15. + Roll));
        if (Head) Head->SetRelativeRotation(FRotator(16., .3 * Roll, 0.));
        return;
    }
    // On the way to the ball, or watching it with a hand on the club.
    if (ArmL && !Ball.Moving()) ArmL->SetRelativeRotation(FRotator(-24. * FMath::Sin(Paces * .042), 0., 8.));
    if (!Ball.Moving() && !Ball.Sunk)
        for (const TCHAR* Leg : {TEXT("left"), TEXT("right")})
            if (auto* Limb = Rig.Joints.FindRef(Leg))
                Limb->SetRelativeRotation(FRotator((Leg[0] == 'l' ? 30. : -30.) * FMath::Sin(Paces * .042), 0., 0.));
}

void FSnazActivities::StartParty(ASnazController* PC, const FString& Time, const FString& Note, const FString& Result)
{
    Reveller = PC;
    Party = SnazFair::PartyTime;
    News = Result;
    PC->Banner = Time;
    PC->BannerNote = TEXT("26.2 miles   /   ") + Note;
    PC->Toast.Reset();
    // Face to face with whoever is watching, and a little nearer.
    PC->Builder->CancelMove();
    PC->Builder->SetActorRotation(FRotator(0., PC->Builder->Camera->GetComponentRotation().Yaw + 180., 0.));
    if (const float Wide = PC->Builder->ViewWidth(); Wide > 1200.f)
    {
        Closer = FMath::Loge(1080.f / Wide) / FMath::Loge(.84f);
        PC->Builder->Zoom(Closer);
    }
}

void FSnazActivities::TickParty(float Dt, bool bEnough)
{
    if (!Reveller) return;
    const float Before = SnazFair::PartyTime - Party;
    Party -= Dt;
    const float Since = SnazFair::PartyTime - Party;
    if (Party <= 0.f || (bEnough && Since > 1.f)) { EndParty(); return; }
    auto& City = *Reveller->City;
    if (Before < .7f) Reveller->Builder->SetActorLocation(FMath::Lerp(Tape, Mark, SnazFair::Ease(Since / .7)));
    const FVector Feet = Reveller->Builder->GetActorLocation();
    for (const float Beat : {1.7f, 3.4f, 5.f})
        if (Before < Beat && Since >= Beat)
        {
            City.Celebrate(Feet);
            City.Sound(TEXT("gate"));
        }
    if (!City.Pets) return;
    City.Pets->Summon();
    // A half ring in front of her, so that nobody hides behind a dog.
    const FVector Front = Reveller->Builder->GetActorRotation().Vector(), Right(-Front.Y, Front.X, 0.);
    struct FMark { const TCHAR* Kind; double Across, Near; };
    static const FMark Marks[] = {{TEXT("fleur"),-92.,58.},{TEXT("molly"),88.,66.},{TEXT("ada"),-178.,18.},{TEXT("spook"),176.,-6.}};
    const bool bBeat = FMath::FloorToInt(Before / 1.15f) != FMath::FloorToInt(Since / 1.15f);
    for (const auto& M : Marks)
    {
        City.Pets->Stage(M.Kind, Feet + Right * M.Across + Front * M.Near, Front.Rotation().Yaw);
        if (bBeat) City.Pets->Cheer(M.Kind);
    }
}

void FSnazActivities::EndParty()
{
    ASnazController* PC = Reveller;
    Reveller = nullptr;
    PC->Banner.Reset();
    PC->BannerNote.Reset();
    if (Closer != 0.f) PC->Builder->Zoom(-Closer);
    Closer = 0.f;
    if (PC->City->Pets) PC->City->Pets->Release();
    PC->Notify(News);
}

void FSnazActivities::TickGolf(float Dt)
{
    const auto Shots = [](int32 N) { return FString::Printf(TEXT("%d shot%s"), N, N == 1 ? TEXT("") : TEXT("s")); };
    TickPlayer(Dt);
    if (Ball.Sunk)
    {
        Transition -= Dt;
        if (Transition > 0) return;
        if (++HoleIndex == 3)
        {
            const FString Record = SnazFair::NewBest(Strokes, Host->BestGolfStrokes)
                ? FString(TEXT("New personal best!"))
                : FString::Printf(TEXT("Best %d"), Host->BestGolfStrokes);
            ASnazController* PC = Host;
            Finish(FString::Printf(TEXT("Mini golf  /  %s, par 9  /  %s"), *Shots(Strokes), *Record));
            // The host only has an opinion once he is there to have it.
            if (PC->City->Progress >= 8)
                PC->Remark(TEXT("golf"), FString(TEXT("Spookerton Frightlord the Third|")) + SnazFair::Verdict(Strokes));
            return;
        }
        CreateHole();
        return;
    }
    if (!Ball.Moving())
    {
        if (!bAsked) DrawAim();
        const FString Hint = Host->bGamepad ? TEXT("Stick to aim   /   A to putt") : TEXT("Click farther for power");
        // Two scores that cannot be confused: this hole beside its par, then the round.
        FString Card = FString::Printf(TEXT("Hole %d of 3   /   "), HoleIndex + 1);
        Card += HoleShots ? FString::Printf(TEXT("%s, par %d"), *Shots(HoleShots), Green.Par) : FString::Printf(TEXT("Par %d"), Green.Par);
        if (Strokes > HoleShots) Card += FString::Printf(TEXT("   /   %d in all"), Strokes);
        Host->Activity = Card + TEXT("   /   ") + Hint;
        return;
    }
    Accumulator += FMath::Min(Dt, 0.25f);
    while (Accumulator >= SnazPutt::TimeStep && Ball.Moving())
    {
        Ball.Step(Green);
        Accumulator -= SnazPutt::TimeStep;
    }
    const FVector Here = Host->City->Golf + SnazFair::Pos(Ball.Position, 27);
    if (BallMesh.IsValid()) BallMesh->SetWorldLocation(Here);
    Host->Activity = FString::Printf(TEXT("Hole %d of 3   /   Shot %d, par %d"), HoleIndex + 1, HoleShots, Green.Par);
    if (!Ball.Moving() && !Ball.Sunk && HoleShots >= Green.Par)
    {
        Mood = EMood::Shrug;
        Mooded = 0.f;
    }
    if (Ball.Sunk)
    {
        Mood = HoleShots <= Green.Par ? EMood::Cheer : EMood::Shrug;
        Mooded = 0.f;
        if (BallMesh.IsValid()) BallMesh->SetVisibility(false);
        Host->City->Sound(TEXT("gate"));
        Host->City->Celebrate(Here);
        Transition = 2.1f;
        const TCHAR* Result = HoleShots < Green.Par ? TEXT("Under par!") : HoleShots == Green.Par ? TEXT("Par!") : TEXT("In the cup!");
        Host->Activity = FString::Printf(TEXT("%s   /   Hole %d in %s   /   %d in all"), Result, HoleIndex+1, *Shots(HoleShots), Strokes);
    }
}
