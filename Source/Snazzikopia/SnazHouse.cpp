#include "SnazHouse.h"

#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazPawn.h"
#include "SnazPerformance.h"
#include "SnazPets.h"

namespace
{
    using SnazHouse::EUse;

    EUse Tag(FName Use) { return Use.IsNone() ? EUse::None : SnazHouse::Tag(TCHAR_TO_ANSI(*Use.ToString())); }

    FVector Base(FIntVector Cell)
    {
        return FVector(Cell.X*SnazGrid::Width,Cell.Y*SnazGrid::Width,Cell.Z*SnazGrid::Rise);
    }

    bool Burns(FName Id)
    {
        return Id==TEXT("candle") || Id==TEXT("candelabra") || Id==TEXT("menorah") || Id==TEXT("pumpkin");
    }

    // Pieces that do nothing for her and everything for somebody smaller.
    bool Lair(FName Id)
    {
        static const TSet<FName> Known={TEXT("sill_fleur"),TEXT("sill_molly"),TEXT("cat"),TEXT("bed"),TEXT("bigbed"),
            TEXT("hide"),TEXT("kennel"),TEXT("heatrock"),TEXT("scratcher")};
        return Known.Contains(Id);
    }
    bool IsCouch(FName Id) { return Id==TEXT("couch") || Id==TEXT("couchL") || Id==TEXT("couchR"); }
}

void FSnazHouse::Init(ASnazController& Game)
{
    City=Game.City;
    Builder=Game.Builder;
}

const FSnazHouse::FLive* FSnazHouse::At(FIntVector Cell) const
{
    return Pieces.FindByPredicate([Cell](const FLive& Piece){return Piece.Cell==Cell;});
}

FString FSnazHouse::Verb(const FLive& Piece) const
{
    const bool bZero=Piece.State==0;
    switch (Tag(Piece.Use))
    {
    case EUse::Lamp:
        if (Burns(Piece.Id)) return bZero ? TEXT("Blow it out") : TEXT("Light it");
        return bZero ? TEXT("Switch it off") : TEXT("Switch it on");
    case EUse::Fire: return bZero ? TEXT("Let the fire rest") : TEXT("Light the fire");
    case EUse::Record:
        if (Piece.Id==TEXT("radio"))
            return bZero ? TEXT("Turn on the radio") : Piece.State<SnazHouse::Songs ? TEXT("Next station") : TEXT("Turn it off");
        if (Piece.Id==TEXT("jukebox"))
            return bZero ? TEXT("Pick a song") : Piece.State<SnazHouse::Songs ? TEXT("Next song") : TEXT("Let it rest");
        return bZero ? TEXT("Put a record on") : Piece.State<SnazHouse::Songs ? TEXT("Next record") : TEXT("Lift the needle");
    case EUse::Gift: return bZero ? TEXT("Open it") : TEXT("Wrap it back up");
    // A full dish needs nothing more from her, so Enter is free for Ada.
    case EUse::Dish: return bZero ? TEXT("Fill Ada’s dish") : FString();
    // Somebody is on their way to it already.
    // Nor while Ada is waiting to be told that it was very good barking.
    case EUse::Knock: return (Clock-Knocked<7. && Piece.Cell==Door) || City->CanPetAda() ? FString() : TEXT("Knock");
    case EUse::Sit: return IsCouch(Piece.Id) ? TEXT("Sit on the couch") : TEXT("Take a seat");
    case EUse::Piano: return Clock-Played<SnazHouse::TuneRest && Note>0 ? TEXT("Next note") : TEXT("Play the piano");
    default: return FString();
    }
}

const FSnazHouse::FLive* FSnazHouse::Find(const ASnazController& Game,bool bGuest) const
{
    if (Pieces.IsEmpty() || Game.Screen!=TEXT("Play") || Game.bActivity || !Game.Builder ||
        Game.Builder->bDriving || Game.Builder->bEnclosed || (bGuest && !Game.Home.Active())) return nullptr;
    const ASnazPawn& Pawn=*Game.Builder;
    // A shop door and the next stop of the date always come first, even while
    // a cursor rests on a piece. The prompt on screen names them too.
    if (!bGuest && (!Game.Shop.Prompt().IsEmpty() || (!Game.Home.Active() && !Game.Nearby.IsNone() &&
        Game.City->Date.IsValidIndex(Game.DateStep) && Game.Nearby==Game.City->Date[Game.DateStep]))) return nullptr;
    // Otherwise whatever a cursor rests on while building is meant.
    FIntVector Cell;
    if (bGuest ? Game.Home.Pointed(Cell) : Pawn.bBuilding && Pawn.Pointed(Cell))
        if (const FLive* Piece=At(Cell); Piece && !Verb(*Piece).IsEmpty() && Vacant(Game,*Piece,bGuest) &&
            // The guest sits down where he stands. He would fly to a seat across the lot.
            (!bGuest || Tag(Piece->Use)!=EUse::Sit || FVector::Dist(Game.Home.Feet,Piece->At)<220.)) return Piece;

    SnazHouse::Reach Limit=bGuest ? SnazHouse::Guest : SnazHouse::Usual;
    if (!bGuest)
    {
        // Company comes first. Beside anybody she has to stand right in front
        // of a piece.
        const bool bOurs=Game.Nearby==TEXT("lot") && Game.DateStep==Game.DateTotal;
        if (!Game.Home.Active() && !Game.Nearby.IsNone() && !bOurs) Limit=SnazHouse::Polite;
        else if (Game.NearbyAttraction!=INDEX_NONE || !Game.Evening.Prompt(Game).IsEmpty()) Limit=SnazHouse::Polite;
    }
    const FVector Feet=bGuest ? Game.Home.Feet : Pawn.GetActorLocation();
    const FVector Facing=Pawn.GetActorForwardVector().GetSafeNormal2D();
    const FLive* Best=nullptr;
    double Least=1.e12;
    for (const FLive& Piece : Pieces)
    {
        const FVector Way=Piece.At-Feet;
        const double Rank=SnazHouse::Rank(Way.X,Way.Y,Way.Z,Facing.X,Facing.Y,Limit);
        if (Rank<0. || Rank>=Least || Verb(Piece).IsEmpty() || !Vacant(Game,Piece,bGuest)) continue;
        Least=Rank;
        Best=&Piece;
    }
    return Best;
}

// The middle of the cushion's top, a little forward of the backrest.
FVector FSnazHouse::Cushion(const FLive& Piece) const
{
    const auto* Block=City.IsValid() ? City->FindBlock(Piece.Id) : nullptr;
    const double Forward=IsCouch(Piece.Id) || Piece.Id==TEXT("sofa") ? 11. : 0.;
    return Piece.At+FRotator(0,180.+90.*Piece.Turn,0).Vector()*Forward+FVector(0,0,Block ? Block->Seat : 50.f);
}

bool FSnazHouse::Taken(const ASnazController& Game,FVector Seat,bool bGuest) const
{
    return bGuest ? Game.Home.Active() && Game.Home.bSat && FVector::DistSquared(Game.Home.SeatAt,Seat)<900. :
        Game.Builder->bSitting && FVector::DistSquared(Game.Builder->SeatMiddle(),Seat)<900.;
}

// The seat itself, or the nearest cushion of the same couch that is free.
const FSnazHouse::FLive* FSnazHouse::Vacant(const ASnazController& Game,const FLive& Wanted,bool bGuest) const
{
    if (Tag(Wanted.Use)!=EUse::Sit || !Taken(Game,Cushion(Wanted),!bGuest)) return &Wanted;
    if (!IsCouch(Wanted.Id)) return nullptr;
    const FIntVector Along=Wanted.Turn%2 ? FIntVector(1,0,0) : FIntVector(0,1,0);
    for (int32 I=1; I<4; ++I)
        for (const int32 Way : {-1,1})
        {
            const FLive* Next=At(Wanted.Cell+Along*(I*Way));
            if (Next && IsCouch(Next->Id) && Next->Turn==Wanted.Turn && !Taken(Game,Cushion(*Next),!bGuest)) return Next;
        }
    return nullptr;
}

double FSnazHouse::Top(const FLive& Piece) const
{
    double High=0.;
    if (const auto* Block=City.IsValid() ? City->FindBlock(Piece.Id) : nullptr)
        for (const auto& Part : Block->Parts) High=FMath::Max(High,Part.Center.Z+Part.Size.Z*.5);
    return High;
}

bool FSnazHouse::OnCouch(FVector Seat) const
{
    return Pieces.ContainsByPredicate([&](const FLive& Piece){return IsCouch(Piece.Id) && FVector::DistSquared(Cushion(Piece),Seat)<900.;});
}

bool FSnazHouse::HasSeat(FVector Seat) const
{
    return Pieces.ContainsByPredicate([&](const FLive& Piece){return Tag(Piece.Use)==EUse::Sit && FVector::DistSquared(Cushion(Piece),Seat)<900.;});
}

const FSnazHouse::FLive* FSnazHouse::Answer() const
{
    return !bAnswered && Clock-Knocked>.5 && Clock-Knocked<9. ? At(Door) : nullptr;
}

int32 FSnazHouse::Content(const ASnazController& Game) const
{
    if (!City.IsValid() || !City->Pets || Pieces.IsEmpty()) return 0;
    const FSnazPets& Pets=*City->Pets;
    static const FName All[]={TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")};
    // Settled there, and not just on the way past.
    const auto Rests=[&](FName Kind,const FLive& Piece,double Range,double Low,double High)
    {
        const FVector Way=Pets.Position(Kind)-Piece.At;
        return Pets.Lodged(Kind) && Way.SizeSquared2D()<FMath::Square(Range) && Way.Z>=Low && Way.Z<=High;
    };
    int32 Out=0;
    const bool bCosy=Builder.IsValid() && Builder->bSitting && Builder->OnSeat() && OnCouch(Builder->SeatMiddle());
    uint32 Squeezed=0;
    for (const FLive& Piece : Pieces)
    {
        if (!FSnazEvening::OnLot(Piece.At)) continue;
        const auto Now=[&](SnazHouse::EWish Wish) { Out|=1<<Wish; };
        if (Piece.Id==TEXT("sill_fleur") && Pets.Holds(Piece.Cell) && Rests(All[0],Piece,40.,80.,125.)) Now(SnazHouse::FleurSill);
        else if (Piece.Id==TEXT("sill_molly") && Pets.Holds(Piece.Cell) && Rests(All[1],Piece,40.,80.,125.)) Now(SnazHouse::MollySill);
        else if (Piece.Id==TEXT("hide") && Pets.Holds(Piece.Cell) && Rests(All[3],Piece,135.,-20.,40.)) Now(SnazHouse::Cave);
        else if (Tag(Piece.Use)==EUse::Fire && Piece.State==0)
        {
            int32 Warm=0;
            for (const FName Kind : All) Warm+=Rests(Kind,Piece,150.,-20.,40.);
            if (Warm>1) Now(SnazHouse::Hearth);
        }
        else if (Tag(Piece.Use)==EUse::Record && Piece.State>0)
        {
            if (Pets.Beside(All[3]) && FVector::DistSquared2D(Pets.Position(All[3]),Piece.At)<FMath::Square(900.)) Now(SnazHouse::Record);
        }
        else if (bCosy && IsCouch(Piece.Id))
            for (int32 I=0; I<4; ++I) if (Rests(All[I],Piece,135.,-20.,85.)) Squeezed|=1u<<I;
    }
    if (Squeezed==15u) Out|=1<<SnazHouse::Couch;
    return Out;
}

void FSnazHouse::Emptied(ASnazController& Game,FIntVector Cell)
{
    const FLive* Dish=At(Cell);
    if (!Dish || Dish->State!=1 || Tag(Dish->Use)!=EUse::Dish) return;
    const FVector Where=Dish->At;
    Switch(Cell,0);
    City->Sound(TEXT("dog"),1.08f,.8f);
    Game.Evening.Tell(TEXT("dish"),Where);
}

FString FSnazHouse::Prompt(const ASnazController& Game) const
{
    // Ada's head comes before getting up. Nobody has ever wanted to get up.
    if (Game.Builder && Game.Builder->bSitting && Game.Screen==TEXT("Play"))
        return Game.City->CanPetAda() ? FString() : FString(TEXT("Get up"));
    const FLive* Piece=Find(Game,false);
    return Piece ? Verb(*Piece) : FString();
}

FString FSnazHouse::GuestPrompt(const ASnazController& Game,FVector* Spot) const
{
    if (Game.Home.Active() && Game.Home.bSat)
    {
        if (Spot) *Spot=Game.Home.SeatAt;
        return TEXT("Get up");
    }
    const FLive* Piece=Find(Game,true);
    if (Piece && Spot) *Spot=Piece->At;
    return Piece ? Verb(*Piece) : FString();
}

bool FSnazHouse::Touch(ASnazController& Game,bool bGuest)
{
    if (bGuest && Game.Home.Active() && Game.Home.bSat) { Game.Home.Stand(); return true; }
    if (!bGuest && Game.Builder->bSitting && Game.Screen==TEXT("Play"))
    {
        if (Game.City->CanPetAda()) return false;
        Game.Builder->StandUp();
        return true;
    }
    const FLive* Piece=Find(Game,bGuest);
    if (!Piece) return false;
    if (!bGuest) bErrand=false;
    return Use(Game,FIntVector(Piece->Cell),bGuest);
}

bool FSnazHouse::Click(ASnazController& Game)
{
    bErrand=false;
    ASnazPawn& Pawn=*Game.Builder;
    FIntVector Cell;
    if (Pieces.IsEmpty() || Pawn.bDriving || Pawn.bBuilding || Game.bActivity || !Pawn.Pointed(Cell)) return false;
    const FLive* Piece=At(Cell);
    if (!Piece || Verb(*Piece).IsEmpty()) return false;
    const FVector Feet=Pawn.GetActorLocation(), Spot=Piece->At;
    if (FVector::Dist2D(Feet,Spot)<=220. && FMath::Abs(Feet.Z-Spot.Z)<=160.) return Use(Game,Cell);
    // The free side of it that is nearest to her.
    FVector Mark=Spot;
    double Least=1.e12;
    for (int32 I=0; I<8; ++I)
    {
        const FVector Side=FVector(Spot.X,Spot.Y,Feet.Z)+FRotator(0,I*45.,0).Vector()*(I&1 ? 112. : 88.);
        const double Range=FVector::DistSquared2D(Side,Feet);
        // It may stand on a floor of its own, one step up from her.
        const double Up=Spot.Z-Feet.Z;
        if (Range<Least && (Pawn.PetCanStand(Side) || (Up>0. && Up<52. && Pawn.PetCanStand(FVector(Side.X,Side.Y,Spot.Z+.5)))))
        {
            Least=Range;
            Mark=Side;
        }
    }
    if (Least>=1.e12) return false;
    Pawn.MoveTo(Mark);
    bErrand=Pawn.Walking();
    Errand=Cell;
    return true;
}

void FSnazHouse::Switch(FIntVector Cell,uint8 State)
{
    if (const FSnazPiece* Piece=Builder->PieceAt(Cell)) Builder->Restyle(Cell,Piece->Dye,State);
}

void FSnazHouse::Pop(FIntVector Cell)
{
    USceneComponent* Root=Builder->PieceRoot(Cell);
    if (!Root) return;
    // Pressing twice in a hurry must not make it grow.
    for (FPop& Old : Pops) if (Old.Root==Root) { Old.Age=0.f; return; }
    Pops.Add({Root,Builder->PieceSize(Cell)});
}

bool FSnazHouse::Use(ASnazController& Game,FIntVector Cell,bool bGuest)
{
    const FLive* Found=At(Cell);
    if (!Found || !City.IsValid() || !Builder.IsValid()) return false;
    const FLive Piece=*Found; // the arrays move as pieces change
    const EUse What=Tag(Piece.Use);
    const uint8 Next=SnazHouse::Next(What,Piece.State);
    Pop(Cell);
    switch (What)
    {
    case EUse::Lamp:
        Switch(Cell,Next);
        City->Sound(TEXT("select"),Next ? .86f : 1.08f,1.f);
        break;
    case EUse::Fire:
        Switch(Cell,Next);
        City->Sound(Next ? TEXT("erase") : TEXT("place"),.8f,.7f);
        break;
    case EUse::Record:
    {
        // One song at a time. The last one touched has the room.
        TArray<FIntVector> Others;
        for (const FLive& Other : Pieces)
            if (Other.Cell!=Cell && Other.State>0 && Tag(Other.Use)==EUse::Record) Others.Add(Other.Cell);
        for (FIntVector Other : Others) Switch(Other,0);
        Switch(Cell,Next);
        City->Sound(TEXT("select"),.92f,1.f);
        if (Next)
        {
            const FString* Title=City->TrackTitles.Find(City->TrackFor(FName(SnazHouse::Song(Next))));
            Game.Notify(Title ? TEXT("Now playing    /    ")+*Title : FString(TEXT("Now playing")));
        }
        if (Next==1) Game.Evening.Tell(TEXT("record"),Piece.At);
        break;
    }
    case EUse::Gift:
        Switch(Cell,Next);
        if (Next==0) { City->Sound(TEXT("place")); break; }
        City->Celebrate(Piece.At,.5f);
        City->Sound(TEXT("curtain"),1.35f,1.f);
        // It is in her hand and nowhere else until she sets it down.
        for (int32 I=0, First=SnazHouse::Surprise(Cell.X,Cell.Y,Cell.Z,Opened); I<UE_ARRAY_COUNT(SnazHouse::Surprises); ++I)
        {
            const auto* Inside=City->FindBlock(FName(SnazHouse::Surprises[(First+I)%UE_ARRAY_COUNT(SnazHouse::Surprises)]));
            if (!Inside) continue;
            if (bGuest) Game.Home.Index=int32(Inside-City->Blocks.GetData());
            else Builder->Selected=Inside->Id;
            FString Text=TEXT("Inside    /    ")+Inside->Name;
            if (!Builder->bBuilding) Text+=Game.bGamepad ? TEXT("    ·    X to build") : TEXT("    ·    B to build");
            Game.Notify(Text);
            break;
        }
        ++Opened;
        Game.Evening.Tell(TEXT("present"),Piece.At);
        break;
    case EUse::Dish:
        if (Next==0) break; // Ada empties it herself
        Switch(Cell,Next);
        City->Sound(TEXT("place"),1.15f,1.f);
        break;
    case EUse::Sit:
    {
        const FLive* Free=Vacant(Game,Piece,bGuest);
        if (!Free) return false;
        const FVector Seat=Cushion(*Free);
        const double Yaw=180.+90.*Free->Turn;
        const bool bSat=bGuest ? Game.Home.Sit(Seat,Yaw) : Builder->SitAt(Seat,Yaw);
        if (bSat) City->Sound(TEXT("place"),.72f,.6f);
        return bSat;
    }
    case EUse::Piano:
    {
        // Both of them share the tune, so two can play it together.
        if (Clock-Played>=SnazHouse::TuneRest) Note=0;
        Played=Clock;
        const int32 Step=SnazHouse::TuneStep(Note);
        City->Sound(TEXT("piano"),SnazHouse::TunePitch(Step),1.f);
        City->HoldMusic(3.2f);
        if (++Note<SnazHouse::TuneNotes) break;
        // The last note gets both hands.
        Note=0;
        for (const int32 Low : {-12,-8,-5}) City->Sound(TEXT("piano"),SnazHouse::TunePitch(Low),.6f);
        City->Celebrate(Piece.At,.5f);
        break;
    }
    case EUse::Knock:
        if (Clock-Knocked<SnazHouse::KnockRest) break;
        Knocked=Clock;
        bAnswered=false;
        Door=Cell;
        ++Revision;
        Knocks=UE_ARRAY_COUNT(SnazHouse::Knocks);
        Game.Evening.Tell(TEXT("knock"),Piece.At);
        break;
    default: return false;
    }
    return true;
}

void FSnazHouse::Headroom(FIntVector Cell)
{
    for (FLive& Piece : Pieces)
        if (Piece.Cell.X==Cell.X && Piece.Cell.Y==Cell.Y) Piece.bAboveFree=Builder->Clear(Piece.Cell);
}

void FSnazHouse::Spawned(const FSnazPiece& Piece,const FSnazBlock& Block,USceneComponent* Root)
{
    if (!City.IsValid() || !Builder.IsValid()) return;
    ++Revision;
    // Where it is drawn, which on a rug or a table is not quite its cell.
    const FVector Foot=Root ? Root->GetComponentLocation()-(Block.Mesh.IsNone() ? FVector::ZeroVector :
        FRotator(0,90.*Piece.Turn,0).RotateVector(Block.MeshAt)) : Base(Piece.Cell);
    if (!Block.Use.IsNone() || Lair(Piece.Id))
    {
        FLive& Live=Pieces.AddDefaulted_GetRef();
        Live.Cell=Piece.Cell;
        Live.Id=Piece.Id;
        Live.Use=Block.Use;
        Live.Turn=Piece.Turn;
        Live.State=Piece.State;
        Live.At=Foot;
    }
    if (Block.ShineRange>0.f)
    {
        const EUse What=Tag(Block.Use);
        FShine& Shine=Shines.AddDefaulted_GetRef();
        Shine.Cell=Piece.Cell;
        Shine.At=Foot+FVector(0,0,Block.ShineHeight);
        Shine.Color=FLinearColor::FromSRGBColor(Block.Shine);
        Shine.Range=Block.ShineRange;
        // A dyed neon sign shines in its dye. A dyed lantern has new iron
        // around the same old flame.
        const FLinearColor Gap=FLinearColor(Block.Key)-FLinearColor(Block.Shine);
        Shine.bTinted=Gap.R*Gap.R+Gap.G*Gap.G+Gap.B*Gap.B<.12f;
        Shine.bFire=What==EUse::Fire;
        Shine.Power=SnazHouse::LampPower*(Shine.bFire ? 1.2f : 1.f);
    }
    Restyled(Piece);
    Headroom(Piece.Cell);
}

void FSnazHouse::Restyled(const FSnazPiece& Piece)
{
    ++Revision;
    Painted+=Piece.Dye && Builder.IsValid() && Builder->bBuilding && Builder->Selected.ToString().StartsWith(TEXT("dye_"));
    for (FLive& Live : Pieces) if (Live.Cell==Piece.Cell) Live.State=Piece.State;
    for (FShine& Shine : Shines)
    {
        if (Shine.Cell!=Piece.Cell) continue;
        const auto* Block=City.IsValid() ? City->FindBlock(Piece.Id) : nullptr;
        const FLinearColor Glow=Piece.Dye && Shine.bTinted ? FLinearColor::FromSRGBColor(FColor(SnazHouse::DyeColor(Piece.Dye)|0xff000000u)) : Shine.Color;
        const bool bOn=Block && SnazHouse::Shines(Tag(Block->Use),Piece.State);
        if (Shine.Slot!=INDEX_NONE && (!bOn || !Glow.Equals(Shine.Dyed))) Dark(Shine);
        Shine.Dyed=Glow;
        Shine.bOn=bOn;
        bRelight=true;
    }
}

void FSnazHouse::Dark(FShine& Shine)
{
    if (City.IsValid()) City->FreeHouseLamp(Shine.Slot);
    Shine.Slot=INDEX_NONE;
    bRelight=true;
}

void FSnazHouse::Removed(FIntVector Cell)
{
    ++Revision;
    Pieces.RemoveAll([Cell](const FLive& Piece){return Piece.Cell==Cell;});
    for (int32 I=Shines.Num()-1; I>=0; --I)
        if (Shines[I].Cell==Cell)
        {
            Dark(Shines[I]);
            Shines.RemoveAt(I);
        }
    if (Builder.IsValid()) Headroom(Cell);
}

void FSnazHouse::Cleared()
{
    for (FShine& Shine : Shines) if (Shine.Slot!=INDEX_NONE) Dark(Shine);
    ++Revision;
    Shines.Reset();
    Pieces.Reset();
    Pops.Reset();
    bErrand=false;
    Knocks=0;
}

void FSnazHouse::Placed(ASnazController& Game,int32 Before)
{
    if (Before>0 || !Pieces.ContainsByPredicate([this](const FLive& Piece){return !Verb(Piece).IsEmpty();})) return;
    Game.Notify(TEXT("That one does something. Walk up and see."));
}

// Hand out lights. A house with more lamps than that lights the nearest ones.
void FSnazHouse::Relight(FVector Feet)
{
    TArray<FShine*> Wanted;
    TArray<int32> Others;
    for (FShine& Shine : Shines)
    {
        if (!Shine.bOn) continue;
        const int32 Beside=Wanted.IndexOfByPredicate([&](const FShine* Lead)
        {
            return Lead->bFire==Shine.bFire && Lead->Dyed.Equals(Shine.Dyed) && FVector::Dist(Lead->At,Shine.At)<SnazHouse::Together;
        });
        if (Beside==INDEX_NONE)
        {
            Wanted.Add(&Shine);
            Others.Add(0);
            Shine.Share=1.f;
            continue;
        }
        Wanted[Beside]->Share=float(SnazHouse::Joined(++Others[Beside]));
        if (Shine.Slot!=INDEX_NONE) Dark(Shine);
    }
    if (Wanted.Num()>SnazHouse::MaxLamps)
    {
        Wanted.Sort([&](const FShine& A,const FShine& B)
        {
            return FVector::DistSquared2D(A.At,Feet)<FVector::DistSquared2D(B.At,Feet);
        });
        for (int32 I=SnazHouse::MaxLamps; I<Wanted.Num(); ++I) if (Wanted[I]->Slot!=INDEX_NONE) Dark(*Wanted[I]);
        Wanted.SetNum(SnazHouse::MaxLamps);
    }
    for (FShine* Shine : Wanted)
    {
        double Crowd=0.;
        for (const FShine* Other : Wanted) if (Other!=Shine) Crowd+=SnazHouse::Crowd(FVector::Dist(Other->At,Shine->At));
        Shine->Share*=float(SnazHouse::Share(Crowd));
        if (Shine->Slot==INDEX_NONE) Shine->Slot=City->HouseLamp(Shine->At,Shine->Dyed,Shine->Range,Shine->Power*Shine->Share);
        else City->DimHouseLamp(Shine->Slot,Shine->Power*Shine->Share);
    }
    bRelight=false;
}

FName FSnazHouse::Record(FVector Feet) const
{
    const FLive* Best=nullptr;
    double Least=FMath::Square(SnazHouse::SongReach);
    for (const FLive& Piece : Pieces)
    {
        if (Piece.State==0 || Tag(Piece.Use)!=EUse::Record) continue;
        const double Range=FVector::DistSquared2D(Piece.At,Feet);
        if (Range>=Least) continue;
        Least=Range;
        Best=&Piece;
    }
    return Best ? FName(SnazHouse::Song(Best->State)) : NAME_None;
}

void FSnazHouse::Tick(ASnazController& Game,float Dt)
{
    if (!City.IsValid() || !Builder.IsValid()) return;
    Clock+=Dt;
    for (int32 I=Pops.Num()-1; I>=0; --I)
    {
        FPop& Item=Pops[I];
        Item.Age+=Dt;
        const double Scale=SnazHouse::Pop(Item.Age);
        if (Item.Root.IsValid()) Item.Root->SetRelativeScale3D(Item.Size*Scale);
        if (Scale==1. || !Item.Root.IsValid()) Pops.RemoveAtSwap(I);
    }
    if (Pieces.IsEmpty() && Shines.IsEmpty()) return;

    const FVector Feet=Builder->GetActorLocation();
    // Once a second is often enough to notice that she walked to the far end
    // of a very bright house.
    Rest-=Dt;
    if (bRelight || (Rest<=0.f && Shines.Num()>SnazHouse::MaxLamps))
    {
        Relight(Feet);
        Rest=1.f;
    }
    double Warmth=900.;
    for (const FShine& Shine : Shines)
    {
        if (!Shine.bFire || !Shine.bOn) continue;
        const double Range=FVector::Dist2D(Shine.At,Feet);
        Warmth=FMath::Min(Warmth,Range);
        if (Range<2600.) City->DimHouseLamp(Shine.Slot,Shine.Power*Shine.Share*float(SnazHouse::Flicker(Clock+Shine.At.X*.013+Shine.At.Y*.007)));
    }
    // One log at a time, so the twelve voices stay free for everybody else.
    if (Warmth<900. && (Crackle-=Dt)<=0.f)
    {
        Crackle=FMath::FRandRange(.12f,.6f);
        City->Sound(TEXT("step"),FMath::FRandRange(1.9f,2.6f),FMath::Lerp(.7f,.35f,float(Warmth/900.)),.18f);
    }
    if (Knocks>0)
    {
        constexpr int32 Total=UE_ARRAY_COUNT(SnazHouse::Knocks);
        const int32 Now=Total-Knocks;
        if (Clock-Knocked>=SnazHouse::Knocks[Now])
        {
            // A slow footstep is a fist on wood. The putt is the brass on it.
            City->Sound(TEXT("step"),SnazHouse::KnockTone[Now]*.9f,3.f,.16f);
            City->Sound(TEXT("putt"),SnazHouse::KnockTone[Now],.16f);
            --Knocks;
        }
    }
    if (bErrand && !Builder->Walking())
    {
        bErrand=false;
        const FLive* Piece=At(Errand);
        if (Piece && Game.Screen==TEXT("Play") && !Builder->bBuilding && !Builder->bDriving && FVector::Dist2D(Piece->At,Feet)<=150.)
        {
            const FVector Way=Piece->At-Feet;
            Builder->SetActorRotation(FRotator(0,Way.Rotation().Yaw,0));
            Use(Game,Errand);
        }
    }
}

bool FSnazHouse::Smoke(ASnazController& Game)
{
    ASnazPawn& Pawn=*Game.Builder;
    ASnazCity& Town=*Game.City;
    const auto Fail=[](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("Snazzikopia house: %s"),Why);
        return false;
    };
    // Ada may well be near, and a rehearsal must not grant her anything.
    TGuardValue<bool> Unpaid(Game.Evening.bRehearsal,true);
    const int32 Before=Pawn.Count, Credits=Game.Shop.Credits(), Others=Pieces.Num(), Glowing=Shines.Num();
    // A real pointer over the window must not choose a piece for the check.
    const bool bWasOver=Pawn.bOverHUD;
    Pawn.bOverHUD=true;
    const bool bWasBuilding=Pawn.bBuilding;
    const FName WasSelected=Pawn.Selected;
    const FVector WasAt=Pawn.GetActorLocation();
    const FRotator WasFacing=Pawn.GetActorRotation();
    Pawn.SetBuilding(false);
    Pawn.TeleportToSpot(FSnazHome::Center());
    Pawn.SetActorRotation(FRotator::ZeroRotator);
    FSnazPiece Piece;
    Piece.Cell=FIntVector(13,38,0);
    const auto Put=[&](const TCHAR* Id) { Piece.Id=Id; return Pawn.PlaceAt(Piece); };
    const auto Enter=[&]()
    {
        Game.Refresh();
        const bool bOffered=!Game.Prompt.IsEmpty() && Game.Prompt==Prompt(Game);
        Game.Action(TEXT("Talk"));
        return bOffered && Game.Screen==TEXT("Play");
    };
    const auto State=[&]() { const auto* Now=Pawn.PieceAt(Piece.Cell); return Now ? int32(Now->State) : -1; };
    const auto Dim=[&]()
    {
        const auto* Skin=Cast<UPrimitiveComponent>(Pawn.PieceRoot(Piece.Cell));
        return Skin && Skin->GetCustomPrimitiveData().Data.Num() ? Skin->GetCustomPrimitiveData().Data[0] : 0.f;
    };
    const auto Lights=[&]() { return Town.HouseLamps-Town.FreeLamps.Num(); };
    for (const TCHAR* Id : {TEXT("lantern"),TEXT("fireplace"),TEXT("gift"),TEXT("bowl"),TEXT("stoopdoor"),TEXT("turntable")})
    {
        const auto* Block=Town.FindBlock(Id);
        if (!Block || Block->Use.IsNone()) return Fail(*FString::Printf(TEXT("%s has no use in City.json"),Id));
    }

    // A lamp: on, off, away and back as it was, and on again.
    if (Prompt(Game).Len() || !Put(TEXT("lantern"))) return Fail(TEXT("no room for a lantern"));
    const int32 Usual=Lights();
    Relight(WasAt);
    if (Lights()!=Usual+1) return Fail(TEXT("the lantern gives no light"));
    if (!Enter() || State()!=1 || Dim()!=1.f || Lights()!=Usual) return Fail(TEXT("the lantern does not switch off"));
    Pawn.Undo();
    if (Pawn.Count!=Before || Pieces.Num()!=Others) return Fail(TEXT("undo left something behind"));
    Pawn.Redo();
    if (State()!=1 || Dim()!=1.f) return Fail(TEXT("redo forgot that the lantern was off"));
    // Through the real save format and back.
    auto* Page=CastChecked<USnazBuildSave>(UGameplayStatics::CreateSaveGameObject(USnazBuildSave::StaticClass()));
    Page->Pieces.Add(*Pawn.PieceAt(Piece.Cell));
    Page->Pieces[0].Dye=3;
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(Page,Bytes)) return Fail(TEXT("cannot write a build"));
    const auto* Read=Cast<USnazBuildSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Read || Read->Pieces.Num()!=1 || Read->Pieces[0].State!=1 || Read->Pieces[0].Dye!=3 || Read->Pieces[0].Id!=Piece.Id)
        return Fail(TEXT("a saved build forgets its switches"));
    if (!Enter() || State()!=0 || Dim()!=0.f) return Fail(TEXT("the lantern does not switch on"));
    Relight(WasAt);
    if (Lights()!=Usual+1) return Fail(TEXT("the lantern came back dark"));
    Pawn.Undo();
    if (Lights()!=Usual) return Fail(TEXT("a light outlived its lantern"));
    // Numbers nobody wrote become the piece as it always was.
    Piece.Dye=200;
    Piece.State=9;
    if (!Put(TEXT("lantern")) || State()!=0 || Pawn.PieceAt(Piece.Cell)->Dye!=0) return Fail(TEXT("a wrong number was believed"));
    Pawn.Undo();
    Piece.Dye=Piece.State=0;

    // A present shows what was in it, and wraps up again.
    if (!Put(TEXT("gift")) || !Enter() || State()!=1) return Fail(TEXT("the present does not open"));
    bool bListed=false;
    for (const char* Id : SnazHouse::Surprises) bListed|=Pawn.Selected==FName(Id);
    if (!bListed || Pawn.bBuilding || !Enter() || State()!=0) return Fail(TEXT("the present holds nothing, or stays open"));
    Pawn.Undo();
    // Full is full, and Enter is free for whoever is standing beside it.
    if (!Put(TEXT("bowl")) || !Enter() || State()!=1 || !Prompt(Game).IsEmpty()) return Fail(TEXT("Ada's dish does not fill"));
    Emptied(Game,Piece.Cell);
    if (State()!=0 || Prompt(Game).IsEmpty()) return Fail(TEXT("Ada's dish does not empty"));
    Pawn.Undo();

    // Enter to sit, Enter to get up, and the couch can go while she is on it.
    if (Town.FindBlock(TEXT("couch")))
    {
        const auto Wait=[&](float Seconds) { for (float T=0.f; T<Seconds; T+=.05f) Pawn.Tick(.05f); };
        if (!Put(TEXT("couch")) || !Enter() || !Pawn.bSitting) return Fail(TEXT("she cannot sit on the couch"));
        Wait(.5f);
        if (!Pawn.OnSeat() || FMath::Abs(Pawn.GetActorLocation().Z-50.)>12. || Town.bSeated) return Fail(TEXT("she misses the couch"));
        if (!Enter() || Pawn.bSitting || !Pawn.PetCanStand(Pawn.GetActorLocation())) return Fail(TEXT("she cannot get up"));
        Pawn.TeleportToSpot(FSnazHome::Center());
        Pawn.SetActorRotation(FRotator::ZeroRotator);
        if (!Enter()) return Fail(TEXT("she cannot sit down twice"));
        Wait(.5f);
        if (!Pawn.GuestErase(Piece.Cell)) return Fail(TEXT("the couch cannot be taken away"));
        Wait(.1f);
        if (Pawn.bSitting || Pawn.Count!=Before || !Pawn.PetCanStand(Pawn.GetActorLocation())) return Fail(TEXT("she sits on a couch that is gone"));
        Pawn.Undo();
        if (Pawn.Count!=Before+1) return Fail(TEXT("she stands where the couch belongs"));
        Pawn.Undo();
        if (Pawn.Count!=Before) return Fail(TEXT("the couch is one too many"));
        Pawn.TeleportToSpot(FSnazHome::Center());
        Pawn.SetActorRotation(FRotator::ZeroRotator);
    }

    // Touched while it is still hopping into place, it keeps its size.
    if (!Put(TEXT("lantern"))) return Fail(TEXT("no room for one more lantern"));
    {
        const FVector Size=Pawn.PieceRoot(Piece.Cell)->GetRelativeScale3D();
        Pawn.PieceRoot(Piece.Cell)->SetRelativeScale3D(Size*.02);
        if (!Enter()) return Fail(TEXT("the last lantern does not switch"));
        for (FPop& Item : Pops) Item.Age=1.f;
        Tick(Game,0.f);
        if (!Pawn.PieceRoot(Piece.Cell)->GetRelativeScale3D().Equals(Size,.001)) return Fail(TEXT("a piece shrank for good"));
    }
    Pawn.Undo();

    // From the street she can be sent to something that stands on a floor.
    {
        FSnazPiece Deck;
        Deck.Id=TEXT("deck");
        int32 Laid=0;
        for (int32 X=12; X<=14; ++X) for (int32 Y=37; Y<=39; ++Y) { Deck.Cell=FIntVector(X,Y,0); Laid+=Pawn.PlaceAt(Deck); }
        const FIntVector Usual=Piece.Cell;
        const FVector Far=FSnazHome::Center()-FVector(0,500,0);
        Pawn.TeleportToSpot(Far);
        for (int32 X=12; X<=14; ++X) for (int32 Y=37; Y<=39; ++Y) { Deck.Cell=FIntVector(X,Y,0); Laid+=!Pawn.PieceAt(Deck.Cell) && Pawn.PlaceAt(Deck); }
        const bool bWasEnabled=Pawn.bInputEnabled;
        Pawn.bInputEnabled=true;
        Pawn.MoveTo(FVector(Usual.X*100.,Usual.Y*100.-100.,0));
        for (int32 I=0; I<90 && Pawn.Walking(); ++I) Pawn.Tick(.033f);
        Pawn.bInputEnabled=bWasEnabled;
        const FVector Now=Pawn.GetActorLocation();
        if (Laid!=9 || FMath::Abs(Now.Z-50.)>2. || FVector::Dist2D(Now,FVector(Usual.X*100.,Usual.Y*100.-100.,0))>12.)
            return Fail(*FString::Printf(TEXT("she cannot be sent up a step: %d boards, she is at %s"),Laid,*Now.ToCompactString()));
        for (int32 I=0; I<9; ++I) Pawn.Undo();
        Pawn.TeleportToSpot(FSnazHome::Center());
        Pawn.SetActorRotation(FRotator::ZeroRotator);
    }

    // Three knocks, and then she waits for somebody to come.
    if (!Put(TEXT("stoopdoor")) || !Enter() || Knocks!=UE_ARRAY_COUNT(SnazHouse::Knocks)) return Fail(TEXT("nobody can knock on the door"));
    Knocks=0;
    if (Use(Game,Piece.Cell) && Knocks!=0) return Fail(TEXT("the door is knocked on twice in a breath"));
    Pawn.Undo();

    // The record player has the lot, and the street has everything else.
    for (const auto& Block : Town.Blocks)
    {
        if (Tag(Block.Use)!=EUse::Record) continue;
        const FName Id=Block.Id;
        for (int32 Song=1; Song<=SnazHouse::Songs; ++Song)
            if (!Town.HasSong(FName(SnazHouse::Song(Song)))) return Fail(TEXT("a record is missing"));
        if (!Put(*Id.ToString()) || !Enter()) return Fail(TEXT("the record player does not start"));
        Game.Refresh();
        if (State()!=1 || Town.RequestedCue!=TEXT("music_date")) return Fail(TEXT("the record player is silent"));
        Pawn.TeleportToSpot(FSnazHome::Center()-FVector(0,SnazHouse::SongReach+150.,0));
        Game.Refresh();
        if (Town.RequestedCue==TEXT("music_date")) return Fail(TEXT("the record follows her down the street"));
        Pawn.TeleportToSpot(FSnazHome::Center());
        Pawn.SetActorRotation(FRotator::ZeroRotator);
        for (int32 Song=0; Song<SnazHouse::Songs; ++Song) if (!Enter()) return Fail(TEXT("the record player is stuck"));
        if (State()!=0) return Fail(TEXT("the record player never stops"));
        Pawn.Undo();
    }

    // Sixty lamps share the lights there are, and give all of them back.
    int32 Set=0;
    Piece.Id=TEXT("lantern");
    for (int32 I=0; I<64 && Set<60; ++I)
    {
        Piece.Cell=FIntVector(5+I%8*2,31+I/8*2,0);
        Set+=Pawn.PlaceAt(Piece);
    }
    Relight(FSnazHome::Center());
    for (int32 I=0; I<30; ++I) Town.UpdateLights(FSnazHome::Center(),.05f);
    int32 Burning=0;
    for (const auto* Lamp : Town.Lamps) Burning+=Lamp->IsVisible();
    const int32 Limit=SnazQuality::Handheld() ? 8 : 24;
    if (Set!=60 || Lights()!=SnazHouse::MaxLamps || Burning>Limit || Burning<Limit/2) return Fail(TEXT("sixty lanterns broke the light budget"));
    const int32 Slots=Town.Lamps.Num();
    Pawn.Undo();
    for (int32 I=0; I<10; ++I) Town.UpdateLights(FSnazHome::Center(),.05f);
    Burning=0;
    for (const auto* Lamp : Town.Lamps) Burning+=Lamp->IsVisible();
    if (Burning>Limit) return Fail(TEXT("an undo broke the light budget"));
    while (--Set>0) Pawn.Undo();
    if (Lights()!=Usual || Town.Lamps.Num()!=Slots || Shines.Num()!=Glowing) return Fail(TEXT("sixty lanterns left a light on"));

    // Two bulbs on one string are one light, and either of them keeps it on.
    Piece.Cell=FIntVector(13,38,0);
    if (!Put(TEXT("lantern"))) return Fail(TEXT("no room for a pair"));
    const FIntVector First=Piece.Cell;
    ++Piece.Cell.Y;
    if (!Put(TEXT("lantern"))) return Fail(TEXT("no room for a pair"));
    Relight(WasAt);
    if (Lights()!=Usual+1) return Fail(TEXT("two lanterns side by side take two lights"));
    Switch(First,1);
    Relight(WasAt);
    if (Lights()!=Usual+1) return Fail(TEXT("one of a pair put out the other"));
    Pawn.Undo();
    Pawn.Undo();
    if (Lights()!=Usual) return Fail(TEXT("a pair left a light on"));

    // Two at home: B for him, Enter for her, and nobody starts a conversation.
    if (!Game.Home.CanJoin(Game)) return Fail(TEXT("nobody can join at the lot"));
    Game.Action(TEXT("Join"));
    Piece.Cell=FIntVector(SnazGrid::Snap(Game.Home.Feet.X),SnazGrid::Snap(Game.Home.Feet.Y)+1,0);
    if (!Game.Home.Active() || !Put(TEXT("lantern"))) return Fail(TEXT("no lantern for two"));
    if (GuestPrompt(Game).IsEmpty() || !Touch(Game,true) || State()!=1) return Fail(TEXT("player two cannot switch a lantern"));
    Game.Action(TEXT("Talk"));
    if (Game.Screen!=TEXT("Play") || State()!=1) return Fail(TEXT("co-op opened a conversation, or reached too far"));
    Pawn.TeleportToSpot(FVector(Piece.Cell.X*100.+100.,Piece.Cell.Y*100.,0));
    Pawn.SetActorRotation(FRotator(0,180,0));
    if (!Enter() || State()!=0) return Fail(TEXT("player one cannot switch it back"));
    Pawn.Undo();
    // Her couch, his seat. Nothing is built on his lap, and he does not stay
    // sitting on thin air when the couch goes.
    if (Town.FindBlock(TEXT("couch")))
    {
        if (!Put(TEXT("couch")) || !Touch(Game,true) || !Game.Home.bSat) return Fail(TEXT("player two cannot sit down"));
        FSnazPiece Lap;
        Lap.Id=TEXT("brick");
        Lap.Cell=Piece.Cell+FIntVector(0,0,2);
        if (Pawn.PlaceAt(Lap)) return Fail(TEXT("a brick on player two's lap"));
        Game.Home.Walk(Game,FVector2D::ZeroVector,.05f);
        if (!Game.Home.bSat) return Fail(TEXT("player two cannot stay seated"));
        Pawn.Undo();
        Game.Home.Walk(Game,FVector2D::ZeroVector,.05f);
        if (Game.Home.bSat) return Fail(TEXT("player two sits on a couch that is gone"));
    }
    Game.Action(TEXT("Join"));

    Pawn.TeleportToSpot(WasAt);
    Pawn.SetActorRotation(WasFacing);
    Pawn.Selected=WasSelected;
    Pawn.SetBuilding(bWasBuilding);
    Pawn.bOverHUD=bWasOver;
    Game.Toast.Reset();
    Game.Refresh();
    if (Game.Home.Active() || Pawn.Count!=Before || Pieces.Num()!=Others || Game.Shop.Credits()!=Credits)
        return Fail(TEXT("the check left something behind"));
    return true;
}
