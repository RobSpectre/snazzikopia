#include "SnazShop.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazShopKarts.h"
#include "SnazStreetVehicles.h"
#include "SnazShopMaterials.h"
#include "SnazShopStations.h"
#include "SnazShopWardrobe.h"
#include "Components/SceneComponent.h"

FVector FSnazShop::Entrance(int32 Index)
{
    if (Index < 0 || Index > 2) return FVector::ZeroVector;
    return SnazShopStations::Counter(Index) - FVector(165., 0., 0.);
}

FString FSnazShop::StationName(int32 Index)
{
    if (Index < 0 || Index > 2) return FString();
    return SnazShopStations::Name(Index);
}

FString FSnazShop::ItemName(int32 Index, int32 Item)
{
    if (!Price(Index, Item)) return FString();
    if (Index == 0) return SnazShopMaterials::Block(Item).Name;
    if (Index == 1) return SnazShopWardrobe::Name(Item);
    return SnazShopKarts::Name(Item);
}

void FSnazShop::Init(ASnazController* Controller)
{
    Host = Controller;
}

void FSnazShop::PlaceCounters()
{
    // Only introduce the new footprints after loading existing creations.
    // No old save should be rejected because a stall now occupies its site.
    ASnazCity& City = *Host->City;
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector Center = SnazShopStations::Counter(I);
        USceneComponent* Stall = City.Prop(SnazShopStations::Model(I), Center);
        const FBox Box(Center - FVector(70,140,0), Center + FVector(70,140,360));
        // The close-up camera has to know about it before it can move it.
        City.Blockers.Add({FBox3f(Box), City.Slices.Num()});
        City.Slices.Add({Stall, Box});
        // Same 5 m broad-phase grid and padding as ASnazCity::LoadCity.
        for (int32 X = FMath::FloorToInt32((Box.Min.X-100.)/500.); X <= FMath::FloorToInt32((Box.Max.X+100.)/500.); ++X)
            for (int32 Y = FMath::FloorToInt32((Box.Min.Y-100.)/500.); Y <= FMath::FloorToInt32((Box.Max.Y+100.)/500.); ++Y)
                City.Obstacles.FindOrAdd(FIntPoint(X,Y)).Add(Box);
    }
    bPlaced = true;
}

FString FSnazShop::Serialize() const
{
    return FString::Printf(TEXT("v1:%d:%d:%d:%d"), Credits(), Ledger.Unlocks, Outfit()+1, Kart()+1);
}

void FSnazShop::Restore(const FString& Data)
{
    if (!Host || !Host->City || !Ledger.Load(*Data)) return;
    // Register each recipe before the pawn validates individual saved cells.
    for (int32 I=0; I<3; ++I) if (Owned(0,I)) AddMaterial(I);
    Dress();
    // Restore the key, but always arrive on foot for the opening dialogue.
}

void FSnazShop::AddMaterial(int32 Item)
{
    FSnazBlock Block = SnazShopMaterials::Block(Item);
    if (!Host->City->FindBlock(Block.Id)) Host->City->Blocks.Add(MoveTemp(Block));
}

int32 FSnazShop::Nearest(bool bWithinReach) const
{
    if (!Host || !Host->Builder || !Host->City) return INDEX_NONE;
    const FVector Feet = Host->Builder->GetActorLocation();
    if (bWithinReach && (Feet.Z >= 200. || Host->Builder->bFlying)) return INDEX_NONE;
    int32 Result = INDEX_NONE;
    double Best = bWithinReach ? 195. : 1.e9;
    for (int32 I=0; I<3; ++I)
    {
        const double Range = FVector::Dist2D(Feet, Entrance(I));
        if (Range < Best)
        {
            Best = Range;
            Result = I;
        }
    }
    if (bWithinReach && Result != INDEX_NONE)
    {
        for (const auto& Place : Host->City->Places)
            if (FVector::Dist2D(Feet, Place.Position) < Best) return INDEX_NONE;
    }
    return Result;
}

FString FSnazShop::Prompt() const
{
    if (!Host || Host->Screen != TEXT("Play") || Host->bActivity) return FString();
    const int32 Index = Nearest(true);
    if (Index == INDEX_NONE) return FString();
    return FString::Printf(TEXT("Visit %s"), *StationName(Index));
}

void FSnazShop::Open(int32 Index, bool bTravel)
{
    if (Index < 0 || Index > 2) return;
    Park();
    ASnazPawn& Pawn = *Host->Builder;
    // Switching counters is still the same errand.
    if (Host->Screen != TEXT("Shop"))
    {
        bErrand = bTravel;
        bWasBuilding = Pawn.bBuilding;
        bWasFlying = Pawn.bFlying;
        CameFrom = Pawn.GetActorLocation();
        Faced = Pawn.GetActorRotation();
    }
    Pawn.SetBuilding(false);
    Host->bEraser = false;
    if (bTravel)
    {
        Pawn.TeleportToSpot(Entrance(Index));
        Pawn.SetActorRotation(FRotator::ZeroRotator);
    }
    Counter = Index;
    Feedback.Reset();
    Host->Screen = TEXT("Shop");
    Host->Refresh();
}

void FSnazShop::Leave()
{
    ASnazPawn& Pawn = *Host->Builder;
    if (bErrand)
    {
        Pawn.TeleportToSpot(CameFrom);
        Pawn.SetActorRotation(Faced);
        Pawn.bFlying = bWasFlying;
    }
    if (bWasBuilding) Pawn.SetBuilding(true);
    bErrand = bWasBuilding = bWasFlying = false;
    Host->Refresh();
}

void FSnazShop::Select(int32 Item)
{
    if (!Price(Counter, Item)) return;
    const bool bNew = !Owned(Counter, Item);
    if (!Ledger.Choose(Counter, Item))
    {
        const int32 Short = Price(Counter, Item) - Credits();
        Feedback = FString::Printf(TEXT("You need %d more credit%s. Finish a conversation or activity to earn 10."),
                                   Short, Short == 1 ? TEXT("") : TEXT("s"));
        return;
    }

    ASnazPawn& Pawn = *Host->Builder;
    Host->Screen = TEXT("Play");
    const FString Label = ItemName(Counter, Item);
    bool bInSeat = false;
    if (Counter == 0)
    {
        AddMaterial(Item);
        // Straight back to the wall she was in the middle of, with the new tiles.
        if (bWasBuilding) Leave();
        Pawn.Select(SnazShopMaterials::Block(Item).Id);
    }
    else if (Counter == 1)
    {
        Dress();
        // Face the street so the player can see the new outfit immediately.
        Pawn.SetActorRotation(FRotator(0.,135.,0.));
    }
    else
    {
        // Someone walking up to the till may be too close to fit a car.
        // Deliver it in the clear forecourt, pointing away from the counter.
        Pawn.TeleportToSpot(Entrance(2));
        Pawn.SetActorRotation(FRotator(0.,180.,0.));
        bInSeat = Drive();
    }

    Host->Refresh();
    if (bNew)
    {
        Host->City->Celebrate(Pawn.GetActorLocation());
        Host->City->Sound(TEXT("cheer"));
    }
    else if (Counter != 0) Host->City->Sound(TEXT("select"));
    if (Counter == 2 && !bInSeat)
        Host->Notify(Host->bGamepad ? TEXT("Keys in your bag. Find open ground and press R3.") : TEXT("Keys in your bag. Find open ground and press K."));
    else
    {
        const TCHAR* Hint = Counter == 0 ? TEXT("Unlimited in Boutique") :
            Counter == 1 ? TEXT("Outfit on") : Host->bGamepad ? TEXT("R3 to park") : TEXT("K to park");
        Host->Notify(FString::Printf(TEXT("%s   /   %s"), *Label, Hint));
    }
    Host->SaveDate();
}

bool FSnazShop::Action(FName Id, int32 Value)
{
    if (!Host || !Host->Builder || !Host->City) return false;
    const bool bPlay = Host->Screen == TEXT("Play");
    const bool bShopping = Host->Screen == TEXT("Shop");

    if (Id == TEXT("Shop") || Id == TEXT("ShopTravel"))
    {
        if (!Host->bActivity && (bPlay || bShopping))
            Open(Id == TEXT("Shop") ? Nearest(false) : Value, true);
        return true;
    }
    if (Id == TEXT("ShopItem") || Id == TEXT("ShopOff"))
    {
        if (!bShopping || Host->bActivity) return true;
        if (Id == TEXT("ShopItem")) Select(Value);
        else
        {
            if (Counter == 1)
            {
                Ledger.Wardrobe = INDEX_NONE;
                Dress();
                Host->Notify(TEXT("Back in your original outfit."));
            }
            else if (Counter == 2) Park();
            Host->Screen = TEXT("Play");
            Host->Refresh();
            Host->SaveDate();
        }
        return true;
    }
    if (Id == TEXT("ShopRide"))
    {
        if (!bPlay || Host->bActivity) return true;
        if (IsDriving())
        {
            Park();
            Host->Notify(Host->bGamepad ? TEXT("Parked. Press R3 to drive again.") : TEXT("Parked. Press K to drive again."));
        }
        else if (Kart() == INDEX_NONE) Open(2, true);
        else if (!Drive()) Host->Notify(TEXT("Find a little more open ground to drive."));
        else Host->Notify(ItemName(2, Kart()) + (Host->bGamepad ? TEXT("   /   R3 to park") : TEXT("   /   K to park")));
        return true;
    }
    if (Id == TEXT("Talk") && bPlay && !Host->bActivity)
    {
        const int32 Index = Nearest(true);
        if (Index != INDEX_NONE)
        {
            Open(Index, false);
            return true;
        }
    }
    if (IsDriving() && (Id == TEXT("Select") || Id == TEXT("Build") || Id == TEXT("Fly") ||
        Id == TEXT("Travel") || Id == TEXT("Attraction") || Id == TEXT("Board") ||
        Id == TEXT("Sideshow") || Id == TEXT("ReplayDate") || Id == TEXT("PetAda") ||
        (Id == TEXT("Talk") && !Host->Prompt.IsEmpty()))) Park();
    // Modal close, help, save, movement and ordinary interactions remain controller actions.
    return false;
}

void FSnazShop::Dress()
{
    for (const auto& Rig : Host->City->Rigs)
        if (Rig.Kind == TEXT("hero")) SnazShopWardrobe::Wear(Outfit(), Rig);
}

bool FSnazShop::Drive()
{
    ASnazPawn& Pawn = *Host->Builder;
    if (!Owned(2, Kart()) || Pawn.bFlying || !Pawn.bGrounded || Host->bActivity) return false;
    Park();
    LastPosition = Pawn.GetActorLocation();
    Pawn.bDriving = true;
    if (!Pawn.PetCanStand(LastPosition))
    {
        Pawn.bDriving = false;
        return false;
    }
    Pawn.SetBuilding(false);
    Host->bEraser = false;
    ASnazCity& City = *Host->City;
    Pawn.CancelMove();
    Pawn.Drive.SetVehicle(SnazStreetVehicles::Prius + Kart());
    const int32 Kind = SnazStreetVehicles::Prius + Kart();
    auto* Chassis = SnazStreetVehicles::Build(City, Kind, 0, FVector::ZeroVector);
    Chassis->AttachToComponent(Pawn.GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Body = Chassis;
    for (int32 I=0; I<4; ++I) Wheels[I] = SnazStreetVehicles::BuildWheel(City, Kind, I, *Chassis);
    LastHeading = Pawn.GetActorRotation().Yaw;
    Roll = RearRoll = Steering = 0.;
    return true;
}

void FSnazShop::Park()
{
    if (Body.IsValid()) Host->Builder->CancelMove();
    Host->Builder->bDriving = false;
    for (auto& Wheel : Wheels)
    {
        if (Wheel.IsValid()) Host->City->RemoveBlock(Wheel.Get());
        Wheel.Reset();
    }
    if (Body.IsValid()) Host->City->RemoveBlock(Body.Get());
    Body.Reset();
}

void FSnazShop::Tick(float Dt)
{
    if (!Host || !Host->City || !Host->Builder) return;
    if (!bPlaced) PlaceCounters();
    if (!IsDriving()) return;
    const ASnazPawn& Pawn = *Host->Builder;
    if (Host->bActivity || Pawn.bBuilding || Pawn.bFlying || !Host->City->Talking.IsNone())
    {
        Park();
        return;
    }
    const FVector Feet = Pawn.GetActorLocation();
    const double Distance = FVector::Dist2D(Feet, LastPosition);
    const double Heading = Pawn.GetActorRotation().Yaw;
    const double Turn = FMath::FindDeltaAngleDegrees(LastHeading, Heading);
    Steering = FMath::FInterpTo(Steering, FMath::Clamp(Turn * 0.09 / FMath::Max(.001, double(Dt)), -28., 28.),
                               double(Dt), 12.);
    Roll = FMath::Fmod(Roll - FMath::RadiansToDegrees(Distance / SnazShopKarts::Radius(Kart())), 360.);
    RearRoll = FMath::Fmod(RearRoll - FMath::RadiansToDegrees((Distance + Pawn.Drive.SpinSpeed()*Dt) /
        SnazShopKarts::Radius(Kart())), 360.);
    for (int32 I=0; I<4; ++I)
        if (Wheels[I].IsValid()) Wheels[I]->SetRelativeRotation(FRotator(I<2 ? Roll : RearRoll,
            I<2 ? FMath::Clamp(Steering-Pawn.Drive.SlipAngle()*.45, -30.,30.) : 0., 0.));
    LastPosition = Feet;
    LastHeading = Heading;
}
