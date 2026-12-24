#include "SnazActivities.h"

#include "Components/SceneComponent.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"

namespace SnazFair
{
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
            // A giant porcelain throne on a checkerboard plinth, complete with
            // turquoise water, a chrome lever and a red rubber plunger.
            const FColor China(229,236,255);
            Parts.Emplace(P + FVector(0,0,13), FVector(X,Y,26), Ink);
            Parts.Emplace(P + FVector(0,0,28), FVector(X-16,Y-16,5), Pink);
            Parts.Emplace(P + FVector(-10,0,53), FVector(180,108,50), China);
            Parts.Emplace(P + FVector(-29,0,96), FVector(178,158,47), China);
            Parts.Emplace(P + FVector(-29,0,120), FVector(220,127,22), China);
            Parts.Emplace(P + FVector(-29,0,120), FVector(151,182,22), China);
            Parts.Emplace(P + FVector(-29,0,133), FVector(157,85,6), Blue);
            Parts.Emplace(P + FVector(-29,0,134), FVector(113,121,6), Mint);
            Parts.Emplace(P + FVector(104,0,133), FVector(79,204,201), China);
            Parts.Emplace(P + FVector(104,0,238), FVector(91,218,16), Paper);
            Parts.Emplace(P + FVector(58,-62,206), FVector(18,53,13), FColor(110,145,181));
            Parts.Emplace(P + FVector(-43,21,146), FVector(61,61,24), FColor(220,42,74));
            Parts.Emplace(P + FVector(-43,21,203), FVector(14,14,93), Gold);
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

void FSnazActivities::CreateGate()
{
    using namespace SnazFair;
    ClearProps();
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
    if (Remaining <= 180.0 && Feet.Z < Host->Goal.Z + 210.0)
    {
        CompletedDistance += Leg;
        Host->City->Celebrate(Host->Goal);
        Host->City->Sound(TEXT("gate"));
        if (++Gate == Stops.Num())
        {
            // Compare at the same precision shown on the race clock.
            const int32 Time = FMath::FloorToInt(Elapsed * 100.f);
            const FString Record = SnazFair::NewBest(Time, Host->BestMarathonCentiseconds)
                ? FString(TEXT("New personal best!"))
                : FString::Printf(TEXT("Best %s"), *SnazFair::RaceTime(Host->BestMarathonCentiseconds));
            Finish(FString::Printf(TEXT("26.2 miles  /  %s  /  %s"), *Clock(), *Record));
            return;
        }
        CreateGate();
        return;
    }
    const double Travelled = CompletedDistance + FMath::Max(0.0, Leg - Remaining);
    const double Miles = 26.2 * Travelled / FMath::Max(1.0, RunLength);
    Host->Activity = FString::Printf(TEXT("%s   /   %.1f mi   /   %s"), *Clock(), Miles, *Stops[Gate].Name);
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
    for (const auto& Item : Green.Hazards) Hazard(Course, Item);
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
    if (!IsGolf() || !Ball.Strike(Cursor())) return;
    ++Strokes;
    ++HoleShots;
    Host->City->Sound(TEXT("putt"));
    DrawAim();
}

void FSnazActivities::TickGolf(float Dt)
{
    if (Ball.Sunk)
    {
        Transition -= Dt;
        if (Transition > 0) return;
        if (++HoleIndex == 3)
        {
            const FString Record = SnazFair::NewBest(Strokes, Host->BestGolfStrokes)
                ? FString(TEXT("New personal best!"))
                : FString::Printf(TEXT("Best %d"), Host->BestGolfStrokes);
            Finish(FString::Printf(TEXT("Mini golf  /  %d shots (par 9)  /  %s"), Strokes, *Record));
            return;
        }
        CreateHole();
        return;
    }
    if (!Ball.Moving())
    {
        DrawAim();
        Host->Activity = FString::Printf(TEXT("Hole %d/3   /   Par %d   /   %d shots   /   %s"),
            HoleIndex + 1, Green.Par, Strokes,
            Host->bGamepad ? TEXT("Stick to aim   /   A to putt") : TEXT("Click farther for power"));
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
    Host->Activity = FString::Printf(TEXT("Hole %d/3   /   Shot %d"), HoleIndex + 1, HoleShots);
    if (Ball.Sunk)
    {
        if (BallMesh.IsValid()) BallMesh->SetVisibility(false);
        Host->City->Sound(TEXT("gate"));
        Host->City->Celebrate(Here);
        Transition = 1.8f;
        const TCHAR* Result = HoleShots < Green.Par ? TEXT("Under par!") : HoleShots == Green.Par ? TEXT("Par!") : TEXT("In the cup!");
        Host->Activity = FString::Printf(TEXT("%s   /   Hole %d in %d   /   %d total"), Result, HoleIndex+1, HoleShots, Strokes);
    }
}
