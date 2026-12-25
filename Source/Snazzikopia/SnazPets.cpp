#include "SnazPets.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazIntro.h"
#include "SnazMesh.h"
#include "SnazPawn.h"
#include "SnazPerformance.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"

namespace
{
    // Pad and toe ellipsoids in the baked leg's local centimetres. Project
    // their centres and radii onto world up, sharing the three toes' radius.
    double PawBottom(bool bDog,const FVector& Up)
    {
        const FVector Pad=bDog?FVector(-2.4,0,-29.6):FVector(-3.1,0,-28.7);
        const FVector PadRadius=bDog?FVector(7.8,6.55,5.3):FVector(9.2,7.75,6.2);
        const FVector ToeRadius=bDog?FVector(1.55,.85,1.05):FVector(4.6,2.95,4.15);
        const double Heel=FVector::DotProduct(Up,Pad)-(Up*PadRadius).Size();
        const double Side=(bDog?-8.6:-8.8)*Up.X-(bDog?3.4:4.4)*FMath::Abs(Up.Y);
        const double Toe=FMath::Min(Side,-9.7*Up.X)+(bDog?-31.9:-30.4)*Up.Z-(Up*ToeRadius).Size();
        return FMath::Min(Heel,Toe);
    }

    // A cell and one of its places in a single number that is never 0.
    int32 Key(const FIntVector& Cell,int32 Slot) { return 1+Slot+8*(Cell.Z+128*((Cell.Y+512)+1024*(Cell.X+512))); }
    FIntVector CellOf(int32 Key)
    {
        const int32 Whole=(Key-1)/8;
        return FIntVector(Whole/128/1024-512,Whole/128%1024-512,Whole%128);
    }

    SnazCompanions::Point Where(const FVector& V) { return {V.X,V.Y,V.Z}; }
    FVector Where(const SnazCompanions::Point& P) { return FVector(P.X,P.Y,P.Z); }

    // A short pulse at uneven intervals, for ears and eyelids.
    double Twitch(double T,double Every,double Length)
    {
        const double Turn=FMath::FloorToDouble(T/Every);
        const double Start=(Every-Length)*FMath::Frac(FMath::Sin(Turn*12.9898)*43758.5453);
        const double U=(T-Turn*Every-Start)/Length;
        return U>0. && U<1. ? FMath::Sin(UE_DOUBLE_PI*U) : 0.;
    }
}

int32 FSnazPets::Index(FName Kind)
{
    static const FName Names[]={TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")};
    for (int32 I=0; I<SnazCompanions::Count; ++I) if (Kind==Names[I]) return I;
    return INDEX_NONE;
}

void FSnazPets::SetTail(FName Kind,const TArray<FSnazPart>& Samples,USceneComponent* Limb)
{
    if (Samples.Num()<2 || (Kind!=TEXT("fleur") && Kind!=TEXT("molly"))) return;
    FBrush& Brush=Brushes[Index(Kind)];
    Brush.Rest.Reset(Samples.Num());
    for (const auto& Sample : Samples) Brush.Rest.Add(Sample.Center);
    Brush.Pose=Brush.Rest;
    Brush.Comb(Limb,Samples,Kind==TEXT("molly"));
    Brush.LastUpdate=-1.;
}

void FSnazPets::FBrush::Comb(USceneComponent* Limb,const TArray<FSnazPart>& Samples,bool bLush)
{
    // Every second side is a crease. The sides between them are locks that
    // stand a little further out until they end in a point, half a lock ahead
    // of their neighbours. Molly's plume is all locks, Fleur's lie close.
    auto* Mesh=Cast<UProceduralMeshComponent>(Limb);
    const int32 Count=Samples.Num(), Last=Count-1;
    Sides=bLush ? 20 : 16;
    Round=bLush ? 1.3 : .8;
    Circle.Reset(Sides);
    for (int32 J=0; J<Sides; ++J)
    {
        const double A=2.*UE_DOUBLE_PI*J/Sides;
        Circle.Emplace(FMath::Cos(A),FMath::Sin(A));
    }
    TArray<double> Along={0.};
    for (int32 I=1; I<Count; ++I) Along.Add(Along.Last()+FVector::Dist(Samples[I].Center,Samples[I-1].Center));
    const double Long=FMath::Max(1.,Along.Last());
    const double Period=bLush ? 23. : 16., Relief=bLush ? .25 : .13, Ragged=bLush ? 3. : 1.4;
    SnazMesh::FGeometry Tail;
    Reach.Reset(Count*Sides);
    for (int32 I=0; I<Count; ++I)
    {
        const double U=Along[I]/Long;
        const double Full=Relief*(bLush ? FMath::Min(1.,U/.2)*FMath::Min(1.,(1.-U)/.08) : FMath::Min(1.,(1.-U)/.1));
        for (int32 J=0; J<Sides; ++J)
        {
            const int32 Lock=J/2;
            const double F=FMath::Frac(Along[I]/Period+.5*(Lock&1)+.09*FMath::Sin(Lock*1.7)+1.);
            // A lock of the plume rounds off instead of ending in a step, or
            // its outline turns into a bottle brush.
            const double Lift=bLush ? FMath::Sin(UE_DOUBLE_HALF_PI*(F<.72 ? F/.72 : (1.-F)/.28))
                                    : F<.82 ? F/.82 : (1.-F)/.18;
            const double Out=J&1 ? -.36 : 1.3*Lift-.4;
            Reach.Add(Samples[I].Size.Z*.5*(1.+Full*Out));
            // Two coats meet in points: each side changes a little sooner or
            // later than the next.
            static constexpr double Point[]={-1.,.35,1.,-.2};
            const double Want=Along[I]+Ragged*(Point[J&3]+.35*FMath::Sin(J*2.3));
            int32 From=I;
            while (From>0 && Along[From]>Want) --From;
            while (From<Last && Along[From]<Want) ++From;
            auto& V=Tail.Vertices.AddZeroed_GetRef();
            V.UV[0]=FVector2f(.16f,.9f);
            V.UV[1]=FVector2f(1.f,1.f);
            V.Color=Samples[From].Color;
            if (!I) continue;
            const uint32 A=(I-1)*Sides+J, B=(I-1)*Sides+(J+1)%Sides;
            Tail.Indices.Append({A,B+Sides,B,A,A+Sides,B+Sides});
        }
    }
    for (int32 J=2; J<Sides; ++J)
    {
        const uint32 Tip=Last*Sides;
        Tail.Indices.Append({0u,uint32(J-1),uint32(J),Tip,Tip+J,Tip+J-1});
    }
    Skin.SetNumUninitialized(Count*Sides);
    Radial.SetNumUninitialized(Count*Sides);
    Normals.SetNumUninitialized(Count*Sides);
    Flow.SetNum(Count*Sides);
    Bend();
    for (int32 V=0; V<Tail.Vertices.Num(); ++V)
    {
        Tail.Vertices[V].Pos=FVector3f(Skin[V]);
        Tail.Vertices[V].Normal=FVector3f(Normals[V]);
        Tail.Vertices[V].Tangent=FVector3f(Flow[V].TangentX);
    }
    // Replace section zero on the existing limb, keeping its material,
    // parent, pose and visibility. The topology stays fixed from here on.
    if (Mesh) SnazMesh::Section(*Mesh,0,Tail);
}

void FSnazPets::FBrush::Bend()
{
    // Carry the first side along the tail, so the locks never twist.
    const int32 Last=Pose.Num()-1;
    FVector Across=FVector::ZeroVector;
    for (int32 I=0; I<=Last; ++I)
    {
        const FVector Tangent=(Pose[FMath::Min(Last,I+1)]-Pose[FMath::Max(0,I-1)]).GetSafeNormal();
        if (!I) Across=FMath::Abs(Tangent.Z)<.9 ? FVector::UpVector : FVector::RightVector;
        const FVector Side=FVector::CrossProduct(Tangent,Across).GetSafeNormal();
        Across=FVector::CrossProduct(Side,Tangent);
        for (int32 J=0; J<Sides; ++J)
        {
            const int32 V=I*Sides+J;
            Radial[V]=Across*Circle[J].X+Side*Circle[J].Y;
            Skin[V]=Pose[I]+Radial[V]*Reach[V];
            Flow[V].TangentX=Tangent;
        }
    }
    for (int32 I=0; I<=Last; ++I)
        for (int32 J=0; J<Sides; ++J)
        {
            const int32 V=I*Sides+J, Row=I*Sides;
            const FVector Around=Skin[Row+(J+1)%Sides]-Skin[Row+(J+Sides-1)%Sides];
            const FVector Down=Skin[FMath::Min(Last,I+1)*Sides+J]-Skin[FMath::Max(0,I-1)*Sides+J];
            FVector Face=FVector::CrossProduct(Around,Down).GetSafeNormal();
            if (FVector::DotProduct(Face,Radial[V])<0.) Face=-Face;
            Normals[V]=(Face+Radial[V]*Round).GetSafeNormal();
        }
}

void FSnazPets::FBrush::Curl(USceneComponent* Limb,double Time,double Motion,bool bMolly,bool bNear)
{
    // Keep the unchanging ring layout and vertex buffers. The small tip
    // movement only needs a reduced update rate across the square.
    if (Rest.Num()<2 || Time-LastUpdate<(bNear?1./45.:1./12.)) return;
    LastUpdate=Time;
    const double Beat=Time*(bMolly?1.45:1.89);
    const double Side=bMolly ? 1. : -1.;
    for (int32 I=1; I<Rest.Num(); ++I)
    {
        const double U=double(I)/(Rest.Num()-1);
        const double Wave=FMath::Sin(Beat-3.7*U);
        const double Tip=U*U*FMath::Sin(2.17*Beat-4.3*U);
        const FRotator Bend(U*(4.+2.*Motion)*Wave,
                            Side*(U*6.*Wave+8.*Tip),
                            Side*(U*7.*FMath::Cos(Beat-3.*U)+11.*Tip));
        // Integrating rotations of individual chords conserves arc length.
        Pose[I]=Pose[I-1]+Bend.RotateVector(Rest[I]-Rest[I-1]);
    }
    Bend();
    if (auto* Mesh=Cast<UProceduralMeshComponent>(Limb))
        Mesh->UpdateMeshSection(0,Skin,Normals,TArray<FVector2D>(),TArray<FColor>(),Flow);
}

bool ASnazCity::CanPetAda() const
{
    return Pets.IsValid() && (Pets->Waiting() || Pets->Cuddly(*Hero)) && !bOpening && !bOnRide && Talking.IsNone()
        && IsValid(Hero.Get()) && !Hero->bFlying && !Hero->bMoving && !Hero->bBuilding
        && FVector::DistSquared2D(Pets->Head,Hero->GetActorLocation())<FMath::Square(145.);
}

FVector ASnazCity::AdaHead() const
{
    return Pets.IsValid()?Pets->Head:FVector::ZeroVector;
}

void ASnazCity::PetAda()
{
    if (!CanPetAda()) return;
    Pets->Request();
    Sound(TEXT("dog"));
    Hero->Peek(Pets->Head,420.f,2.4f);
    Notify(TEXT("That’s the spot.     /     Ada loves you."));
}

void FSnazPets::FStride::Move(ASnazPawn& Hero,FVector Target,double Speed,double Dt,bool bDog)
{
    Target.Z=0.;
    FVector Travel=Target-At;
    const double D=Travel.Size2D();
    const double Step=FMath::Min(Speed*Dt,D);
    const FVector Last=At;
    if (Step>0.001)
    {
        const FVector Delta=Travel*(Step/D);
        if (Hero.PawsFit(At+Delta)) At+=Delta;
        else
        {
            // Slide alongside the player's walls. Never put a paw through a
            // newly built wall in order to complete a greeting.
            for (double Turn : {45.,-45.,90.,-90.})
            {
                const FVector Trial=At+FRotator(0,Turn,0).RotateVector(Delta);
                if (Hero.PawsFit(Trial)) { At=Trial; break; }
            }
        }
    }
    const double Moved=FVector::Dist2D(At,Last);
    const double Left=FVector::Dist2D(At,Target);
    Blocked=Step>.01 && Left>D-Step*.25 ? Blocked+Dt : 0.;
    bArrived=Left<(bDog?10.:13.);
    const double Intensity=FMath::Min(1.,Moved/FMath::Max(.001,Dt*(bDog?240.:34.)));
    Motion=FMath::Lerp(Motion,Intensity,1.-FMath::Exp(-Dt*11.));
    Phase+=FMath::Min(Moved*(bDog?.087:.123),Dt*26.);
    if (Moved>.025)
    {
        const double Goal=(Last-At).Rotation().Yaw;
        Facing+=FMath::FindDeltaAngleDegrees(Facing,Goal)*(1.-FMath::Exp(-Dt*(bDog?18.:5.5)));
    }
}

bool FSnazPets::Following(FName Kind) const
{
    const int32 Who=Index(Kind);
    return Who!=INDEX_NONE && bOut[Who] && Group.Pets[Who].Active;
}

bool FSnazPets::Nearby(const FVector& Feet,double Reach,FVector& Where) const
{
    double Best=Reach*Reach;
    bool bAny=false;
    for (int32 Who=0; Who<SnazCompanions::Count; ++Who)
    {
        const auto& P=Group.Pets[Who];
        if (!bOut[Who] || !P.Active || P.Gone || P.Appear<1. || FMath::Abs(P.At.Z-Feet.Z)>30.) continue;
        const FVector At(P.At.X,P.At.Y,P.At.Z);
        const double Far=FVector::DistSquared2D(At,Feet);
        if (Far>=Best) continue;
        Best=Far; Where=At; bAny=true;
    }
    return bAny;
}

FVector FSnazPets::Position(FName Kind) const
{
    const int32 Who=Index(Kind);
    if (Who==INDEX_NONE) return FVector::ZeroVector;
    return bOut[Who] ? Where(Group.Pets[Who].At) : Who<SnazCompanions::Spook && Walk[Who].bLive ? Walk[Who].At : Home[Who];
}

bool FSnazPets::Lodged(FName Kind) const
{
    const int32 Who=Index(Kind);
    return Who!=INDEX_NONE && bOut[Who] && Group.Pets[Who].Active && Group.Pets[Who].Lodged();
}

bool FSnazPets::Holds(const FIntVector& Cell) const
{
    for (int32 Who=0; Who<SnazCompanions::Count; ++Who)
        if (bOut[Who] && Group.Pets[Who].Lodged() && CellOf(Group.Pets[Who].Nest.Key)==Cell) return true;
    return false;
}

bool FSnazPets::Cuddly(const ASnazPawn& Hero) const
{
    const auto& Pal=Group.Pets[SnazCompanions::Ada];
    return bOut[SnazCompanions::Ada] && Hero.bSitting && Pal.Nestled() && Pal.Nested>1. && Pal.Nest.Kind==SnazCompanions::Den::Couch &&
        Lap<=0. && FVector::DistSquared2D(Where(Pal.At),Hero.GetActorLocation())<FMath::Square(135.);
}

void FSnazPets::Stage(FName Kind,FVector Mark,double Yaw)
{
    if (Following(Kind)) Group.Stage(Index(Kind),Where(Mark),Yaw);
}

void FSnazPets::Release()
{
    // The next step walks everybody back to her, or brings them if it can't.
    bRelease=true;
    bDuel=false;
}

void FSnazPets::Cheer(FName Kind)
{
    if (Following(Kind)) Group.Cheer(Index(Kind));
}

bool FSnazPets::Invited(const ASnazCity& City,const FVector& Feet,const FSnazRig& Rig,int32 Who) const
{
    // The cats come along after the first conversation. Ada and Spookerton
    // join once they have been met and she has walked on.
    const int32 Met=Who<SnazCompanions::Ada ? 1 : Rig.Unlock+1;
    if (City.bOpening) return false;
    if (bDuel && Who<SnazCompanions::Ada) return true;
    if (Who<SnazCompanions::Ada && (Train==ETrain::Waving || Train==ETrain::Aboard)) return false;
    if (City.Progress<Met || City.Talking==Rig.Stop) return false;
    // At the end of the date the cats run ahead to host in Tribeca.
    const bool bReturn=Who<SnazCompanions::Ada && City.Progress==City.Date.Num()-2;
    // Both live more than 1390 from the firehouse, so neither misses the catch.
    const double Near=bReturn ? 1300. : bOut[Who] ? 430. : 650.;
    return FVector::DistSquared2D(Feet,Rig.Anchor)>FMath::Square(Near);
}

bool FSnazPets::OnScreen(const ASnazPawn& Hero,const FVector& At)
{
    const UCameraComponent* Lens=Hero.Camera;
    if (!Lens || Lens->ProjectionMode!=ECameraProjectionMode::Orthographic) return true;
    const FVector Offset=At-Lens->GetComponentLocation();
    const double Half=Lens->OrthoWidth*.5+230.;
    return FMath::Abs(FVector::DotProduct(Offset,Lens->GetRightVector()))<Half &&
        FMath::Abs(FVector::DotProduct(Offset,Lens->GetUpVector()))<Half*.8;
}

// Off in a car, on a ride or at the golf course. Sharing the lot with Rob
// counts too: nobody naps in the middle of a two-player building site.
bool FSnazPets::Away(const ASnazCity& City,const ASnazPawn& Hero)
{
    const auto* PC=Cast<ASnazController>(Hero.GetController());
    return Hero.bDriving || Hero.bEnclosed || City.bOnRide || City.ShowTime>=0.f ||
        (PC && (PC->Street.OnBus() || PC->bActivity || PC->Home.Active()));
}

void FSnazPets::Furnish(ASnazCity& City,ASnazPawn& Hero,ASnazController& PC)
{
    using namespace SnazCompanions;
    const auto Seated=[&](const FVector& At)
    {
        return (Hero.bSitting && FVector::DistSquared(Hero.SeatMiddle(),At)<1600.) ||
            (PC.Home.Active() && PC.Home.bSat && FVector::DistSquared(PC.Home.SeatAt,At)<1600.);
    };
    uint32 Now=Hero.bSitting ? GetTypeHash(Hero.SeatMiddle()) : 1u;
    if (PC.Home.Active() && PC.Home.bSat) Now=HashCombine(Now,GetTypeHash(PC.Home.SeatAt));
    if (PC.House.Answer()) Now=HashCombine(Now,7u);
    if (Counted==PC.House.Revision && Seating==Now) return;
    Counted=PC.House.Revision;
    Seating=Now;

    TArray<Berth> List;
    const auto Fits=[&](const FVector& At){return Hero.PetCanStand(At+FVector(0,0,.1)) && (At.Z<2. || !Hero.PetCanStand(At-FVector(0,0,2.)));};
    // The floor below a spot, looking down from the piece it belongs to.
    const auto Floor=[&](FVector& At)
    {
        for (const double High : {At.Z,At.Z-25.,At.Z-50.,At.Z-75.,At.Z-100.,0.})
            if (High>=0. && Fits(FVector(At.X,At.Y,High))) { At.Z=High; return true; }
        return false;
    };
    const auto Live=PC.House.Live();
    const auto Couch=[](FName Id){return Id==TEXT("couch") || Id==TEXT("couchL") || Id==TEXT("couchR");};
    for (const auto& Piece : Live)
    {
        if (List.Num()>=Pack::Places-4) break;
        const FVector Out=FRotator(0,180.+90.*Piece.Turn,0).Vector(), Across(-Out.Y,Out.X,0.);
        // Up on something. Forward and Side are centimetres from its middle.
        const auto Up=[&](Den Kind,double High,double Forward,double Side=0.,int32 Owner=-1,int32 Slot=0)
        {
            if (!Piece.bAboveFree) return;
            Berth B;
            const FVector Seat=Piece.At+Out*Forward+Across*Side+FVector(0,0,High);
            if (Seated(Seat)) return;
            FVector Door=Piece.At;
            B.Open=false;
            for (const FVector& Way : {Out,Across*(Side<0. ? -1. : 1.),Across*(Side<0. ? 1. : -1.),-Out})
            {
                Door=Piece.At+Way*97.+(FMath::Abs(FVector::DotProduct(Way,Out))>.5 ? Across*Side*.5 : FVector::ZeroVector);
                if ((B.Open=Floor(Door))) break;
            }
            if (!B.Open) Door=Piece.At+Out*97.;
            B.Seat=Where(Seat);
            B.Door=Where(Door);
            B.Yaw=Out.Rotation().Yaw;
            B.Kind=Kind;
            B.Owner=Owner;
            B.Key=Key(Piece.Cell,Slot);
            List.Add(B);
        };
        // On the floor nearby. Turn is how far they look away from the front.
        const auto Down=[&](Den Kind,double Forward,double Side,double Turn,int32 Slot=0)
        {
            Berth B;
            FVector Seat=Piece.At+Out*Forward+Across*Side;
            if (!Floor(Seat)) return false;
            B.Seat=B.Door=Where(Seat);
            B.Yaw=Out.Rotation().Yaw+Turn;
            B.Kind=Kind;
            B.Key=Key(Piece.Cell,Slot);
            List.Add(B);
            return true;
        };
        const FName Id=Piece.Id;
        if (Id==TEXT("sill_fleur")) Up(Den::Sill,92.5,4.,0.,Fleur);
        else if (Id==TEXT("sill_molly")) Up(Den::Sill,92.5,4.,0.,Molly);
        else if (Id==TEXT("cat")) Up(Den::Perch,92.,4.);
        else if (Id==TEXT("bed")) Up(Den::Cushion,23.,2.);
        else if (Id==TEXT("sofa")) Up(Den::Bed,49.,14.);
        else if (Id==TEXT("bigbed"))
        {
            Up(Den::Bed,55.,12.);
            // She did say right next to it.
            if (!Down(Den::Beside,104.,0.,0.,1)) Down(Den::Beside,0.,104.,90.,1);
        }
        else if (Id==TEXT("hide")) Down(Den::Cave,112.,0.,0.);
        else if (Id==TEXT("kennel")) Down(Den::Kennel,94.,0.,0.);
        else if (Id==TEXT("heatrock") && Piece.State==0) Up(Den::Rock,PC.House.Top(Piece)-2.,0.);
        else if (Id==TEXT("fireplace") && Piece.State==0)
        {
            Down(Den::Hearth,122.,-34.,-38.);
            Down(Den::Hearth,96.,74.,40.,1);
        }
        else if (Id==TEXT("bowl") && Piece.State==1)
        {
            if (!Down(Den::Dish,62.,0.,180.) && !Down(Den::Dish,0.,62.,-90.) && !Down(Den::Dish,0.,-62.,90.)) Down(Den::Dish,-62.,0.,0.);
        }
        else if (Couch(Id))
        {
            // Whoever sits next to her sits right up against her.
            const double Way=Hero.bSitting ? FVector::DotProduct(Hero.SeatMiddle()-Piece.At,Across) : 0.;
            Up(Den::Couch,49.,13.,FMath::Abs(Way)>60. && FMath::Abs(Way)<130. ? FMath::Sign(Way)*13. : 0.);
            if (Id==TEXT("couchL")) Up(Den::Arm,68.,10.,49.,-1,1);
            if (Id==TEXT("couchR")) Up(Den::Arm,68.,10.,-49.,-1,1);
            Down(Den::Floor,118.,0.,0.,2);
        }
    }
    if (const auto* Door=PC.House.Answer())
    {
        // On her side of it. It is much easier to see who is there.
        const FVector Out=FRotator(0,180.+90.*Door->Turn,0).Vector(), Across(-Out.Y,Out.X,0.), Feet=Hero.GetActorLocation();
        const double Front=FVector::DotProduct(Feet-Door->At,Out)<0. ? -1. : 1.;
        for (const double Side : {82.,-82.,120.,-120.})
        {
            FVector Seat=Door->At+Out*Front*72.+Across*Side;
            if (!Floor(Seat) || FVector::Dist2D(Seat,Feet)<62.) continue;
            Berth B;
            B.Seat=B.Door=Where(Seat);
            B.Yaw=(Feet-Seat).Rotation().Yaw;
            B.Kind=Den::Door;
            B.Key=Key(Door->Cell,7);
            List.Add(B);
            break;
        }
    }
    Group.Furnish(List.GetData(),List.Num());
}

void FSnazPets::Homely(ASnazCity& City,ASnazPawn& Hero,ASnazController& PC,double Dt)
{
    using namespace SnazCompanions;
    Furnish(City,Hero,PC);
    int32 Crowd=0;
    for (int32 Who=0; Who<Count; ++Who)
    {
        const auto& Pet=Group.Pets[Who];
        if (!bOut[Who] || !Pet.Active || !Pet.Nestled())
        {
            bBlinked[Who]=false;
            continue;
        }
        const FVector At=Where(Pet.At);
        if (Pet.Doing!=Idle::Blink) bBlinked[Who]=false;
        // A slow blink is the nicest thing a cat can say.
        else if (!bBlinked[Who] && Pet.Pose.Shut>.8)
        {
            bBlinked[Who]=true;
            Love(City,At+FVector(0,0,112));
        }
        if (Pet.Nest.Kind==Den::Hearth && !bWarm && Pet.Nested>2.)
        {
            bWarm=true;
            PC.Evening.Tell(TEXT("hearth"),At);
        }
        if (Pet.Nest.Kind==Den::Door && Pet.Nested>2.4)
        {
            // It was her all along, so she had better come and say hello.
            PC.House.Answered();
            Dog=SnazDog::State{};
            Shy=0.;
            Keen=8.;
        }
        if (Pet.Nest.Kind==Den::Dish && Pet.Nested>4.1) PC.House.Emptied(PC,CellOf(Pet.Nest.Key));
        if (Group.Together && OnCouch(Pet.Nest.Kind) && Pet.Nested>.6) ++Crowd;
        // Her own windowsill, with her name on it, at last.
        if (Who<Ada && Pet.Nest.Owner==Who && !bThanked[Who] && Pet.Nested>.12)
        {
            bThanked[Who]=true;
            City.Celebrate(At,.35f);
            City.Sound(TEXT("cat"),Who==Fleur ? 1.06f : .94f,.7f);
            PC.Evening.Tell(Who==Fleur ? TEXT("sill_fleur") : TEXT("sill_molly"),At);
            // Both of them in the picture if they are doing this together.
            const auto& Other=Group.Pets[1-Who];
            const FVector Next=Where(Other.Nest.Seat);
            const bool bPair=bOut[1-Who] && Other.Lodged() && Other.Nest.Owner==1-Who && FVector::Dist(Next,At)<420.;
            if ((bPair || !Hero.Peeking()) && !Hero.bBuilding && !Hero.bMoving && !Hero.bFlying && !PC.Home.Active() && PC.Screen==TEXT("Play"))
                Hero.Peek((bPair ? (At+Next)*.5 : At)+FVector(0,0,46),bPair ? 480.f+FVector::Dist(Next,At) : 520.f,4.8f);
        }
    }
    if (Crowd==Count && !bCrowded)
    {
        // You, me, Ada. Everybody else trying to fit.
        bCrowded=true;
        City.Celebrate(Hero.GetActorLocation()+FVector(0,0,60),.8f);
        City.Sound(TEXT("cheer"),1.f,.4f);
        PC.Evening.Tell(TEXT("couch"),Hero.GetActorLocation());
        Hero.Peek(Hero.GetActorLocation()+FVector(0,0,34),760.f,6.f);
    }
}

void FSnazPets::Love(ASnazCity& City,FVector At)
{
    FHeart& H=Hearts[NextHeart];
    NextHeart=(NextHeart+1)%UE_ARRAY_COUNT(Hearts);
    if (!H.Mesh.IsValid())
    {
        // Two leaning ovals that meet at the point.
        TArray<FSnazPart> Parts;
        for (const double S : {-1.,1.})
        {
            auto& Half=Parts.Emplace_GetRef(FVector(0,S*2.35,0),FVector(3.6,6.6,11.6),FColor(255,78,128),true);
            Half.Shape=1;
            Half.Rotation=FRotator(0,0,S*38.).Quaternion();
        }
        H.Mesh=City.Prop(Parts,At);
        if (auto* Skin=Cast<UPrimitiveComponent>(H.Mesh.Get())) Skin->SetCastShadow(false);
    }
    H.At=At;
    H.Age=0.;
    H.Way=NextHeart%2 ? 1. : -1.;
}

void FSnazPets::Flutter(ASnazPawn& Hero,double Dt)
{
    constexpr double Life=1.7;
    for (FHeart& H : Hearts)
    {
        if (H.Age>=Life || !H.Mesh.IsValid()) continue;
        H.Age+=Dt;
        const double U=FMath::Min(1.,H.Age/Life);
        if (H.Mesh->IsVisible()!=(U<1.)) H.Mesh->SetVisibility(U<1.);
        if (U>=1.) continue;
        // Big enough to see from across the street, small enough up close.
        const double Size=FMath::Clamp(Hero.Camera->OrthoWidth/760.,.8,2.6)*SnazCompanions::Ease(U*6.)*SnazCompanions::Ease((1.-U)*3.5)*(1.+.12*FMath::Sin(17.*U));
        const FRotator View=Hero.Camera->GetComponentRotation();
        const FVector Side=View.RotateVector(FVector::RightVector);
        H.Mesh->SetWorldLocationAndRotation(H.At+FVector(0,0,46.*U*(2.-U))+Side*H.Way*7.*FMath::Sin(5.*U),FRotator(0,View.Yaw+180.,H.Way*9.*FMath::Sin(6.*U)));
        H.Mesh->SetWorldScale3D(FVector(FMath::Max(.02,Size)));
    }
}

// "Go on, we'll take the next train." And they do.
void FSnazPets::Ride(ASnazCity& City,ASnazPawn& Hero,ASnazController& PC,double Dt)
{
    const int32 Keys=City.Date.Num()-1;
    // Only right after the scene, never for a journal that was opened there.
    if (City.Progress==Keys && WasProgress==Keys-1 && !Hero.bDriving) { Train=ETrain::Waving; Trip=0.; bTold=false; }
    WasProgress=City.Progress;
    if (Train==ETrain::None) return;
    const auto* Gate=City.FindPlace(TEXT("lot"));
    const auto* Tree=City.FindPlace(TEXT("home"));
    if (City.Progress!=Keys || !Gate || !Tree || bDuel || City.bOpening)
    {
        if (Train==ETrain::Waiting) bRelease=true;
        Train=ETrain::None;
        return;
    }
    // Rob's questions at the gate are staged by the lens, faces first.
    if (!City.Talking.IsNone() || PC.Screen==TEXT("Talk")) return;
    Trip+=Dt;
    const FVector Feet=Hero.GetActorLocation();
    const double Left=FVector::Dist2D(Feet,Tree->Position), Ahead=FVector::Dist2D(Feet,Gate->Position);
    const auto Tell=[&]
    {
        if (bTold || Ahead>=520.) return;
        bTold=true;
        PC.Evening.Tell(TEXT("train"),Gate->Position);
        Trip=0.;
    };
    if (Train==ETrain::Waving && Left>1150.) Train=ETrain::Aboard;
    if (Train!=ETrain::Waiting)
    {
        // She had other plans, so they come along like any other evening.
        if (Trip>45.) Train=ETrain::None;
        else if (Ahead<FMath::Min(1900.,Left)) 
        {
            Train=ETrain::Waiting;
            Trip=0.;
            // Before anybody gets a word in about something else.
            Tell();
        }
        return;
    }
    // One on each side of the way in, sitting down, as if they had been
    // there for hours.
    for (const int32 Who : {0,1})
    {
        FVector Mark=Gate->Position+FVector(-46.,Who ? 128. : -128.,0.);
        for (int32 I=0; I<4 && !Hero.PetCanStand(Mark); ++I) Mark.Y+=Who ? 34. : -34.;
        const bool bNear=Ahead<900.;
        Group.Stage(Who,Where(Mark),bNear ? (Feet-Mark).Rotation().Yaw : 180.+(Who ? -24. : 24.),true);
    }
    Tell();
    if (Ahead>(bTold ? 900. : 2600.) || Trip>(bTold ? 26. : 60.))
    {
        bRelease=true;
        Train=ETrain::None;
    }
}

void FSnazPets::LineUp(const ASnazCity& City,const ASnazPawn& Hero,const ASnazController& PC,double Dt)
{
    using namespace SnazCompanions;
    const auto* Gate=City.FindPlace(TEXT("lot"));
    if (PC.Screen!=TEXT("Talk") || !City.Talking.IsNone() || City.bOpening || !PC.PlayerCameraManager || !Gate ||
        FVector::DistSquared2D(Hero.GetActorLocation(),Gate->Position)>FMath::Square(900.))
    {
        Posing=0.;
        return;
    }
    // The lens has first call on everybody, see ASnazPawn::Watch.
    if ((Posing+=Dt)<.07) return;
    // Right of her in the picture, and behind her.
    FVector Rob;
    const bool bRob=Hero.RobAt(Rob,true);
    const double Marks[Count][2]={{bRob ? -182. : -86.,bRob ? -34. : -40.},{82.,-34.},{176.,14.},{bRob ? -284. : -214.,bRob ? 44. : 40.}};
    const FRotator Lens(0,PC.PlayerCameraManager->GetCameraRotation().Yaw,0);
    const FVector Across=Lens.RotateVector(FVector::RightVector), Away=Lens.Vector(), Her=Hero.GetActorLocation();
    for (int32 Who=0; Who<Count; ++Who)
    {
        if (!bOut[Who] || Group.Pets[Who].Staged) continue;
        FVector Best=Her+Across*Marks[Who][0]+Away*Marks[Who][1];
        double Least=1.e9;
        for (int32 X=bRob ? -336 : -272; X<=272; X+=16) for (int32 Y=-72; Y<=88; Y+=16)
        {
            // Never behind her or him, nor behind one another.
            bool bRoom=FMath::Abs(X)>=74 && (!bRob || FMath::Abs(X-((Rob-Her)|Across))>=74.);
            for (int32 Other=0; Other<Count && bRoom; ++Other)
                if (Other!=Who && bOut[Other] && Group.Pets[Other].Staged)
                    bRoom=FMath::Abs(X-((Where(Group.Pets[Other].Bound())-Her)|Across))>=(Who==Spook || Other==Spook ? 112. : 84.);
            const double Far=FMath::Abs(X-Marks[Who][0])+1.4*FMath::Abs(Y-Marks[Who][1]);
            const FVector At=Her+Across*X+Away*Y;
            if (bRoom && Far<Least && Hero.PawsFit(At)) { Least=Far; Best=At; }
        }
        // Nothing free at all: the lens takes her pieces out of the picture anyway.
        Group.Stage(Who,Where(Best),(Her-Away*420.-Best).Rotation().Yaw);
    }
}

// One step for the whole group, before the first pet is posed.
void FSnazPets::Tick(ASnazCity& City,ASnazPawn& Hero,int32 Who,double Dt)
{
    using namespace SnazCompanions;
    if (Stepped && !(Stepped>>Who&1)) { Stepped|=1<<Who; return; }
    Stepped=1<<Who;
    auto* PC=Cast<ASnazController>(Hero.GetController());
    const FVector Feet=Hero.GetActorLocation();
    Group.Hide=Away(City,Hero);
    const bool bTwo=PC && PC->Home.Active();
    if (PC && PC->City)
    {
        Ride(City,Hero,*PC,Dt);
        // What is theirs stays theirs with two at home. Rides, shows, games
        // and conversations across town come first.
        Group.Welcome=!City.bOpening && City.Talking.IsNone() && !City.bOnRide && City.ShowTime<0.f && !PC->bActivity && !bDuel &&
            !PC->Street.OnBus() && PC->Screen!=TEXT("Battle");
        Group.Busy=Hero.bBuilding || Hero.bSitting || bTwo;
        Group.AtEase=Group.Busy || (Group.Quiet>2.5 && !Hero.bFlying && !Hero.bDriving && !Hero.bEnclosed);
        const FVector Seat=Hero.bSitting ? Hero.SeatMiddle() : FVector::ZeroVector;
        Group.Together=Hero.OnSeat() && PC->House.OnCouch(Seat);
        Homely(City,Hero,*PC,Dt);
    }
    Flutter(Hero,Dt);
    Admire(Hero,Dt);
    const bool bAway=City.bOpening || Hero.bFlying || Hero.bDriving || Hero.bEnclosed || City.bOnRide ||
        City.ShowTime>=0.f || (PC && PC->Street.OnBus());
    const bool bHold=bAway || Group.Hide || Group.Watching(Hero.bBuilding,Where(Feet)) || !City.Talking.IsNone();
    const auto Free=[&Hero,PC](double X,double Y,double Z)
    {
        const FVector Spot(X,Y,Z);
        return Hero.PawsFit(Spot) && !(PC && PC->Street.Occupied(Spot));
    };

    Follower& Pal=Group.Pets[Ada];
    if (bOut[Ada])
    {
        // She has only just been sitting on a boot. A hug can wait, unless it is asked for.
        if (Pal.Doing==Idle::Boot && Keen<=0.) Shy=FMath::Max(Shy,12.);
        // Same hug and head scratch as on the boardwalk, wherever they are.
        const bool bCalm=!bHold && !Pal.Staged && !Pal.Lodged() && !Hero.bSitting && Group.Quiet>.1 && Hero.bGrounded && (Shy-=Dt)<=0.;
        SinceHug=Dog.Hug>.5 ? 0. : SinceHug+Dt;
        Dog.Patience=Keen>0. ? .3 : 3.4;
        Keen=FMath::Max(0.,Keen-Dt);
        Dog.Rest=11.;
        Dog.Calm=SinceHug<50.;
        // On the couch nobody has to come over. She is there already.
        if (bPet && Cuddly(Hero)) Fondle=.001;
        if (Fondle>0. && (Fondle+=Dt)>2.6) Fondle=0.;
        if (!Hero.bSitting || !Pal.Nestled()) Fondle=0.;
        Lap=Fondle>0. ? Ease(Fondle/.2)*Ease((2.6-Fondle)/.35) : 0.;
        Dog.Step(Dt,true,bCalm,Pal.Reached(),bPet);
        bPet=false;
        bInvite=bCalm;
        Calling=Dog.ToHero && !Pal.Reached() && !Dog.Waiting ? Calling+Dt : 0.;
        Asking=Dog.Waiting ? Asking+Dt : 0.;
        if (Calling>3. || Asking>9.)
        {
            // Something is parked where she would sit, or nobody is scratching.
            // Find some other fun and try again in a while.
            Dog=SnazDog::State{};
            Shy=18.;
            Calling=Asking=0.;
        }
        // She waits beside Snazzica, not in front of her, and leans in under
        // the hand when it comes.
        Aside=(Dog.Calm && Dog.Hug<=0. ? 1. : Dog.Sit)*(1.-Dog.Scratch);
        const FVector Foot=Feet+FRotator(0,Hero.GetActorRotation().Yaw+180.,0).RotateVector(
            FVector(-46.-15.*Dog.Sit+8.*Dog.Hug,17.+15.*Dog.Sit+38.*Aside,0));
        Pal.Called=Dog.ToHero;
        Pal.Spot=Where(Foot);
    }
    else Lap=Fondle=0.;
    if (Stroking()>.5 && !Head.IsZero())
    {
        if ((Fluttered-=Dt)<=0.)
        {
            Fluttered=.5;
            Love(City,Head+FVector(0,0,16));
        }
    }
    else Fluttered=.12;
    if (bRelease)
    {
        Group.Release(Free);
        bRelease=false;
    }
    if (PC) LineUp(City,Hero,*PC,Dt);
    Group.Seated=!City.Talking.IsNone() && !bAway && !Group.Hide;
    Group.Step(Dt,Where(Feet),Hero.GetActorRotation().Yaw,!Hero.bGrounded,!bAway,bHold,Free);
}

bool FSnazPets::Shown(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,float Delta)
{
    using namespace SnazCompanions;
    const int32 Who=Index(Rig.Kind);
    const double Dt=FMath::Clamp(double(Delta),.00001,.10);
    const FVector Feet=Hero.GetActorLocation();
    const bool bUnlocked=City.Progress>=Rig.Unlock;
    Home[Who]=Rig.Anchor;
    // Nobody sets out while there is no place for them beside her.
    const bool bWant=bUnlocked && Invited(City,Feet,Rig,Who) && (bOut[Who] || !Away(City,Hero));
    const int32 Met=Who<Ada ? 1 : Rig.Unlock+1;
    if (City.Progress<Met) bSaid[Who]=false;
    if (bWant!=bOut[Who])
    {
        const auto Free=[&Hero](double X,double Y,double Z){return Hero.PawsFit(FVector(X,Y,Z));};
        if (Who==Ada)
        {
            Dog=SnazDog::State{};
            bInvite=bPet=false;
        }
        if (bWant)
        {
            const FVector From=Who<Spook && Walk[Who].bLive ? Walk[Who].At : Rig.Anchor;
            Group.Join(Who,Where(From),Rig.Base->GetComponentRotation().Yaw+180.,Free);
            if (!bDuel) Sparkles[Who].Seen=2*Group.Pets[Who].Pops;
            // Say so the first time, while it is still news.
            if (!bSaid[Who] && !bDuel && City.Progress==Met)
            {
                bSaid[Who]=true;
                if (Who==Fleur) City.Notify(TEXT("Fleur and Molly are coming with you."));
                if (Who==Ada) City.Notify(TEXT("The Wonder Wheel can wait.     /     Ada is coming with you."));
                if (Who==Spook) City.Notify(TEXT("Spookerton slithers along behind you."));
            }
        }
        else
        {
            const FVector From=Where(Group.Pets[Who].At);
            Group.Leave(Who);
            if (Who<Spook)
            {
                auto& Gait=Walk[Who];
                Gait=FStride{};
                Gait.At=FVector(From.X,From.Y,0.);
                Gait.Facing=Rig.Base->GetComponentRotation().Yaw;
                Gait.bLive=true;
                if (Who<Ada) Cats[Who]=SnazCat::State{};
            }
            // Home from far away, or wanted on the mark now for a scene.
            if (Who==Spook || FVector::DistSquared2D(From,Rig.Anchor)>FMath::Square(City.Talking==Rig.Stop ? 130. : 1100.))
            {
                if (Who<Spook) Walk[Who].bLive=false;
                Grow[Who]=0.;
                Sparkles[Who].Age=0.;
                Sparkles[Who].bNose=false;
            }
            if (Who==Spook)
            {
                Rig.Base->SetWorldLocationAndRotation(Rig.Anchor,Rig.Base->GetComponentRotation());
                Rig.Base->SetRelativeScale3D(FVector::OneVector);
                Serpent.Uncoiled=0.;
                if (auto* Skin=Serpent.Skin.Get()) Skin->SetVisibility(false);
                for (const TCHAR* Key : {TEXT("core"),TEXT("coil")})
                    if (auto* Part=Rig.Joints.FindRef(Key)) Part->SetVisibility(Rig.Base->IsVisible());
                for (const TCHAR* Key : {TEXT("head"),TEXT("tongue")})
                    if (auto* Part=Rig.Joints.FindRef(Key)) Part->SetRelativeLocation(Rig.Pivots.FindRef(Key));
            }
        }
        bOut[Who]=bWant;
        Unposed[Who]=1.;
    }
    Tick(City,Hero,Who,Dt);
    Dress(City,Rig,Who,Dt);
    if (!bUnlocked) return false;
    if (!bOut[Who]) return FVector::DistSquared2D(Feet,Rig.Anchor)<FMath::Square(4900.);
    const auto& Pet=Group.Pets[Who];
    return Pet.Appear>0. && FVector::DistSquared2D(Feet,Where(Pet.At))<FMath::Square(4900.);
}

bool FSnazPets::Animate(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,float Delta,bool bVisible)
{
    const int32 Who=Index(Rig.Kind);
    const bool bDog=Who==SnazCompanions::Ada, bSnake=Who==SnazCompanions::Spook;
    const double Dt=FMath::Clamp(double(Delta),.00001,.10);
    const double T=City.GetWorld()->GetTimeSeconds()+Rig.Phase;
    if (bDog && (bOut[Who] || !bVisible) && Toy.IsValid() && Toy->IsVisible()) Toy->SetVisibility(false,true);
    if (!bVisible)
    {
        if (!bOut[Who])
        {
            if (bDog)
            {
                bInvite=bPet=false;
                Dog=SnazDog::State{};
            }
            else if (!bSnake) Cats[Who]=SnazCat::State{};
            if (!bSnake) Walk[Who].bLive=false;
            Grow[Who]=1.;
        }
        if (bSnake && Serpent.Skin.IsValid() && Serpent.Skin->IsVisible()) Serpent.Skin->SetVisibility(false);
        // An Ada who isn't about has no head to find, scratch or frame.
        if (bDog) Head=FVector::ZeroVector;
        // Let the puff of a pet who just slipped away finish without them.
        Sparkle(City,Who,Where(Group.Pets[Who].At),bOut[Who] && Group.Pets[Who].Gone ? Dt : 10.);
        return true;
    }
    if (!bOut[Who])
    {
        Grow[Who]=FMath::Min(1.,Grow[Who]+Dt*2.9);
        Sparkle(City,Who,Rig.Anchor,Dt);
        if (bSnake)
        {
            if (Grow[Who]<1.) Rig.Base->SetRelativeScale3D(FVector(FMath::Max(.02,SnazCompanions::Ease(Grow[Who]))));
            else if (Rig.Base->GetRelativeScale3D().X!=1.) Rig.Base->SetRelativeScale3D(FVector::OneVector);
            Heed(City,Hero,Who,Rig.Anchor,Rig.Base->GetComponentRotation().Yaw,Dt);
            return false;
        }
        AtHome(City,Hero,Rig,Dt,T);
        return true;
    }

    const auto& Pet=Group.Pets[Who];
    const FVector At=Where(Pet.At);
    if (const int32 Trick=2*Pet.Pops+Pet.Gone; Sparkles[Who].Seen!=Trick)
    {
        Sparkles[Who].Seen=Trick;
        Sparkles[Who].Age=0.;
        Sparkles[Who].bNose=false;
        Unposed[Who]=1.;
    }
    if (Sneezed[Who]!=Pet.Sneezes)
    {
        Sneezed[Who]=Pet.Sneezes;
        Sparkles[Who].Age=0.;
        Sparkles[Who].bNose=true;
    }
    Sparkle(City,Who,Sparkles[Who].bNose ? At+FRotator(0.,Pet.Yaw,0.).RotateVector(FVector(38.,0.,26.)) : At,Dt);
    // Nobody counts whiskers off screen or from across the river.
    const bool bSeen=OnScreen(Hero,At);
    if (bSnake)
    {
        // His weight is on the snow a little way behind the raised neck.
        const auto Head=Group.Path.At(Pet.S), Belly=Group.Path.At(FMath::Max(Group.Path.Tail(),Pet.S-64.));
        Tread(City,Who,Where(Belly.P)+(At-Where(Head.P))*FVector(1,1,0),bSeen && Pet.Appear>=1. && !Pet.Staged && !Pet.Lodged() && Pet.Hop<=0. && !Belly.Air);
    }
    else Tread(City,Who,At,bSeen && Pet.Appear>=1. && Pet.Hop<=0. && Pet.Pose.Leap<.02 &&
        (Pet.Lodged() ? Pet.Stay==SnazCompanions::Follower::Going : !Group.Path.At(Pet.S).Air));
    const bool bNear=Hero.Camera->OrthoWidth<3300.f;
    const bool bStill=Pet.Motion<.03 && !Pet.Aloft() && Pet.Appear>=1. && Pet.Hop<=0. && Pet.Pose.Leap<.02 && Pet.Pose.Shake<.02;
    const double Every=!bSeen ? .22 : !bNear ? 1./24. : bStill && SnazQuality::Handheld() ? 1./26. : 0.;
    Unposed[Who]+=Dt;
    if (Unposed[Who]<Every) return true;
    const double Since=FMath::Min(Unposed[Who],.25);
    Unposed[Who]=0.;
    if (bSnake) Slither(City,Hero,Rig,Since,T,bSeen);
    else OutWalking(City,Hero,Rig,Since,T,bSeen);
    return true;
}

void FSnazPets::Sparkle(ASnazCity& City,int32 Who,FVector At,double Dt)
{
    auto& S=Sparkles[Who];
    constexpr double Life=.62;
    if (S.Age>=Life) return;
    if (!S.Mesh.IsValid())
    {
        // Two little rings of four-pointed stars, tilted toward the camera.
        TArray<FSnazPart> Stars;
        const FColor Tints[]={FColor(255,246,214),FColor(255,150,196),FColor(140,255,222),FColor(255,205,96)};
        for (int32 I=0; I<14; ++I)
        {
            const double A=I*2.39996, R=30.+9.*(I%3), Z=18.+13.*(I%5);
            const FVector Center(R*FMath::Cos(A),R*FMath::Sin(A),Z);
            const double Size=I%3 ? 3.2 : 5.;
            for (int32 Arm=0; Arm<2; ++Arm)
            {
                auto& Star=Stars.Emplace_GetRef(Center,Arm ? FVector(Size*.5,Size*.5,Size*3.) : FVector(Size*.5,Size*3.,Size*.5),Tints[I%4],true);
                Star.Rotation=FRotator(0.,FMath::RadiansToDegrees(A),I*17.).Quaternion();
            }
        }
        S.Mesh=City.Prop(Stars,At);
    }
    if (!S.Mesh.IsValid()) return;
    S.Age+=Dt;
    const double U=S.Age/Life;
    if (S.Mesh->IsVisible()!=(U<1.)) S.Mesh->SetVisibility(U<1.);
    if (U>=1.) return;
    const double Size=(S.bNose ? .38 : 1.)*(.35+1.15*FMath::Sqrt(U))*FMath::Min(1.,(1.-U)*3.2);
    S.Mesh->SetWorldLocationAndRotation(At+FVector(0,0,34.*U),FRotator(0,150.*U+90.*Who,0));
    S.Mesh->SetWorldScale3D(FVector(FMath::Max(.02,Size)));
}

// She has changed, so everybody has to change. Fleur first, obviously.
void FSnazPets::Admire(const ASnazPawn& Hero,double Dt)
{
    auto* PC=Cast<ASnazController>(Hero.GetController());
    if (!PC || !PC->City) return;
    const int32 Now=PC->Shop.Outfit();
    if (Now!=Suit)
    {
        // Whatever she had on when the game started, they had on too.
        const bool bNews=Suit!=Unseen;
        Suit=Now;
        for (int32 Who=0; Who<SnazCompanions::Count; ++Who) Worn[Who].Age=bNews ? -.12*Who : 100.;
        Remark=bNews && Suit!=INDEX_NONE ? 1.1 : 0.;
    }
    if (Remark<=0. || (Remark-=Dt)>0.) return;
    // Whoever owns the line has to be here to say it. Fleur always has a view.
    ++Changes;
    const FName Lines[]={TEXT("outfit_snow"),TEXT("outfit_encore"),TEXT("outfit_gala")};
    const FName Voices[]={TEXT("spook"),TEXT("fleur"),TEXT("molly")};
    if (Changes==2 && Following(TEXT("ada"))) PC->Evening.Tell(TEXT("outfit_ada"));
    else PC->Evening.Tell(Suit>=0 && Suit<3 && Following(Voices[Suit]) ? Lines[Suit] : FName(TEXT("outfit")));
}

void FSnazPets::Dress(ASnazCity& City,const FSnazRig& Rig,int32 Who,double Dt)
{
    using SnazCompanions::Ease;
    auto& W=Worn[Who];
    constexpr double Pop=.35, Off=.14;
    if (Suit==Unseen || (W.On==Suit && W.Age>Pop)) return;
    W.Age+=Dt;
    if (W.Age<0.) return;
    auto* Piece=W.Piece.Get();
    if (W.On!=Suit)
    {
        // The old one shrinks away before the new one arrives.
        if (Piece && W.On!=INDEX_NONE && W.Age<Off)
        {
            const double K=FMath::Max(.02,1.-Ease(W.Age/Off));
            const FVector Middle=Piece->GetStaticMesh() ? Piece->GetStaticMesh()->GetBounds().Origin : FVector::ZeroVector;
            Piece->SetRelativeLocationAndRotation(Middle*(1.-K),FRotator::ZeroRotator);
            Piece->SetRelativeScale3D(FVector(K));
            return;
        }
        W.On=Suit;
        if (W.Age<50.) W.Age=0.;
        const TCHAR* const Sets[]={TEXT("snow"),TEXT("encore"),TEXT("gala")};
        const TCHAR* const Names[]={TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")};
        UStaticMesh* Mesh=Suit>=0 && Suit<3 ? SnazMesh::Find(FName(*FString::Printf(TEXT("prop/wear-%s-%s"),Sets[Suit],Names[Who]))) : nullptr;
        // Sculpted in place, so it hangs on its joint without an offset. The
        // cats' bow ties are on their collars and Ada's is in her beard.
        USceneComponent* Host=Rig.Joints.FindRef(TEXT("head"));
        if (Suit==2 && Who<SnazCompanions::Ada) Host=Rig.Base;
        else if (Suit==2 && Who==SnazCompanions::Ada) Host=Rig.Joints.FindRef(TEXT("jaw"));
        if (!Host) Mesh=nullptr;
        if (!Piece)
        {
            if (!Mesh) return;
            Piece=NewObject<UStaticMeshComponent>(&City);
            Piece->SetupAttachment(Host);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetGenerateOverlapEvents(false);
            Piece->SetCanEverAffectNavigation(false);
            Piece->bReceivesDecals=false;
            Piece->SetCastShadow(false);
            Piece->RegisterComponent();
            Piece->SetCustomPrimitiveDataFloat(8,1.f); // Star, like the rest of the cast
            W.Piece=Piece;
        }
        else if (Mesh && Piece->GetAttachParent()!=Host) Piece->AttachToComponent(Host,FAttachmentTransformRules::KeepRelativeTransform);
        Piece->SetStaticMesh(Mesh);
        Piece->SetVisibility(Rig.Base->IsVisible());
    }
    if (!Piece || !Piece->GetStaticMesh()) return;
    // Up past its size and back, about its own middle.
    const double U=FMath::Min(1.,W.Age/Pop);
    const double K=FMath::Max(.02,U<.6 ? 1.15*Ease(U/.6) : FMath::Lerp(1.15,1.,Ease((U-.6)/.4)));
    Piece->SetRelativeLocationAndRotation(Piece->GetStaticMesh()->GetBounds().Origin*(1.-K),FRotator::ZeroRotator);
    Piece->SetRelativeScale3D(FVector(K));
}

void FSnazPets::AtHome(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,double Dt,double T)
{
    const bool bDog=Rig.Kind==TEXT("ada"), bMolly=Rig.Kind==TEXT("molly");
    const int32 Who=Index(Rig.Kind);
    auto& Gait=Walk[Who];
    if (!Gait.bLive)
    {
        Gait=FStride{};
        Gait.At=Rig.Anchor;
        Gait.Facing=bDog?26.:bMolly?-16.:-33.;
        Gait.bLive=true;
    }
    FVector Feet=Hero.GetActorLocation();
    const bool bGrounded=!Hero.bFlying && !Hero.bBuilding && Feet.Z<12. && !City.bOnRide && City.ShowTime<0.f;
    const bool bStill=!Hero.bMoving && bGrounded && !City.bOpening && City.Talking.IsNone();
    Feet.Z=0.;
    const bool bPortrait=City.bOpening || !City.Talking.IsNone();
    const bool bDelivery=City.bOpening && Rig.Kind==TEXT("fleur");
    const bool bClose=FVector::DistSquared2D(Feet,Rig.Anchor)<FMath::Square(bDog?450.:220.);
    const FRotator PlayerFrame(0,Hero.GetActorRotation().Yaw+180.,0);
    // Coming home from a walk is a run, not a stroll.
    const auto Hurry=[&](const FVector& Goal,double Speed)
    {
        const double Left=FVector::Dist2D(Gait.At,Goal);
        return Left>125. ? FMath::Clamp(Left*2.6,Speed,430.) : Speed;
    };
    FPose P;
    P.Scale=Grow[Who];
    if (bDog)
    {
        if (Gait.Blocked>.6 && !Dog.ToHero) Dog=SnazDog::State{};
        const bool bFree=bStill && bClose && Gait.Blocked<1.;
        Dog.Step(Dt,bClose,bFree,Gait.bArrived,bPet);
        bPet=false;
        bInvite=bFree;
        SinceHug=Dog.Hug>.5 ? 0. : SinceHug+Dt;
        P.Hug=Dog.Hug;
        P.Sit=Dog.Sit;
        const double Scratch=Dog.Scratch;
        const FVector Foot=Feet+PlayerFrame.RotateVector(FVector(-46.-15.*P.Sit+8.*P.Hug,17.+15.*P.Sit,0));
        const FVector Target=Dog.ToHero?Foot:Rig.Anchor+FVector(Dog.X,Dog.Y,0);
        Gait.Move(Hero,bPortrait?Rig.Anchor:Target,Dog.ToHero?FMath::Max(142.,Dog.Speed):Dog.Speed,Dt,true);
        if (Dog.ToHero && FVector::Dist2D(Gait.At,Foot)<48.)
        {
            const double Goal=PlayerFrame.Yaw+180.;
            Gait.Facing+=FMath::FindDeltaAngleDegrees(Gait.Facing,Goal)*(1.-FMath::Exp(-Dt*22.));
        }
        else if (bPortrait)
            Gait.Facing+=FMath::FindDeltaAngleDegrees(Gait.Facing,22.)*(1.-FMath::Exp(-Dt*9.));
        const double Bound=FMath::Abs(FMath::Sin(Gait.Phase));
        P.Lift=11.*P.Hug+Gait.Motion*Bound*7.+.6*(1.+FMath::Sin(5.*T));
        P.Pitch=-24.*P.Hug-6.*P.Sit+Gait.Motion*FMath::Cos(2.*Gait.Phase)*5.;
        P.Roll=3.*Gait.Motion*FMath::Sin(Gait.Phase);
        P.Low=P.Sit*.093;
        P.Lean=(Dog.Waiting?14.:4.)*FMath::Sin(2.8*T)+Scratch*9.;
        P.Look=P.Hug*17.-P.Sit*9.+Scratch*(19.+5.*FMath::Sin(12.*T))+Gait.Motion*4.;
        P.Glance=P.Sit*8.*FMath::Sin(3.2*T);
        P.Tail=(P.Sit>0.?52.:39.)*FMath::Sin((Scratch>0.?19.:14.)*T);
        P.Nuzzle=Scratch;
        P.Shut=Scratch;
        P.Brow=Dog.Waiting ? .5+.5*FMath::Sin(2.1*T) : 0.;
        P.Pant=1.-Scratch;
        if (!Toy.IsValid())
        {
            TArray<FSnazPart> Ball;
            Ball.Emplace(FVector::ZeroVector,FVector(20,20,20),FColor(255,112,26));
            Ball.Last().Shape=1;
            // A continuous royal-blue rubber stripe curves twice over the
            // orange shell. The short tubes overlap just beneath the surface.
            auto Stripe=[](int32 I)
            {
                const double A=I*(2.*UE_DOUBLE_PI/36.);
                const double Bend=.59*FMath::Sin(2.*A);
                const double R=8.43*FMath::Cos(Bend);
                return FVector(R*FMath::Cos(A),R*FMath::Sin(A),8.43*FMath::Sin(Bend));
            };
            for (int32 I=0; I<36; ++I)
            {
                const FVector A=Stripe(I), B=Stripe(I+1), Axis=B-A;
                const FRotator Direction=Axis.Rotation();
                Ball.Emplace((A+B)*.5,FVector(4.15,Axis.Size()+.68,4.15),FColor(33,84,214));
                Ball.Last().Shape=2;
                Ball.Last().Rotation=FRotator(0.,Direction.Yaw-90.,-Direction.Pitch).Quaternion();
            }
            Toy=City.Prop(Ball,Rig.Anchor+FVector(Dog.BallX,Dog.BallY,Dog.BallZ));
        }
        if (Toy.IsValid())
        {
            const FVector Ball=Rig.Anchor+FVector(Dog.BallX,Dog.BallY,Dog.BallZ);
            Toy->SetVisibility(!bPortrait && Hero.PetCanStand(FVector(Ball.X,Ball.Y,0)),true);
            ToyRoll+=FVector::Dist2D(Ball,Toy->GetComponentLocation())*5.73;
            Toy->SetWorldLocationAndRotation(Ball,FRotator(ToyRoll,33.,0));
        }
    }
    else if (bDelivery)
    {
        // Drive every mark from the film clock. The opening hides saved
        // buildings, so they must not deflect Fleur from Snazzica's hand.
        using namespace SnazIntro;
        const double Now=Hero.IntroTime;
        auto Ease=[Now](double Begin,double End)
        {
            const double U=FMath::Clamp((Now-Begin)/(End-Begin),0.,1.);
            return U*U*(3.-2.*U);
        };
        const double March=Ease(WalkAt,ArriveAt);
        const double Back=Ease(CraneAt,CraneAt+1.35);
        const double Turn=Ease(WalkAt-1.,WalkAt);
        const double Offer=Ease(ArriveAt-.15,OfferAt);
        const double Letting=Ease(TakeAt,ReadAt);
        const double Nod=FMath::Sin(UE_DOUBLE_PI*Letting);

        // Cubic path in centimetres. The first and last tangents turn the
        // face from the lens toward her hand. Take one step back as the
        // camera cranes out, ending on the original title mark, even on skip.
        const FVector A(-560,-220,0), B(-586,-173,0), C(-628,-139,0), D(-640,-84,0);
        const double V=1.-March;
        const FVector Path=A*(V*V*V)+B*(3.*V*V*March)+C*(3.*V*March*March)+D*(March*March*March);
        const FVector Heading=(A-B)*(V*V)+(B-C)*(2.*V*March)+(C-D)*(March*March);
        Gait.At=FMath::Lerp(Path,Rig.Anchor,Back);
        Gait.Facing=FMath::Lerp(-33.,FMath::Lerp(Heading.Rotation().Yaw,-78.,Offer),Turn*(1.-Back));
        Gait.bArrived=Back>=1.;
        Gait.Blocked=0.;
        Gait.Phase=2.*UE_DOUBLE_PI*(3.*March-Back);
        Gait.Motion=Ease(WalkAt,WalkAt+.32)*(1.-Ease(ArriveAt-.32,ArriveAt))+
                    Ease(CraneAt,CraneAt+.25)*(1.-Ease(CraneAt+1.1,CraneAt+1.35));

        // Keep the bite point steady for the handoff. A small nod on
        // release gives way to a curious, breathing pose under the tree.
        const double Breathe=1.-Offer+Letting;
        const double Wave=FMath::Sin(Gait.Phase);
        P.Lift=.37+.37*Breathe*FMath::Sin(2.4*T)+.85*Gait.Motion*FMath::Abs(Wave);
        P.Roll=Gait.Motion*2.6*Wave;
        P.Lean=Breathe*(5.*FMath::Sin(T)+2.*FMath::Sin(2.7*T));
        P.Look=-2.-23.*Offer*(1.-Back)+2.*Back+7.*Nod+Breathe*1.7*FMath::Sin(1.8*T);
        P.Glance=Breathe*(5.*FMath::Sin(T*1.11)-4.*Gait.Motion);
        P.Tail=17.*FMath::Sin(1.8*T)+9.*FMath::Sin(3.3*T)-8.*Gait.Motion*Wave;
        P.Scale=1.;
    }
    else
    {
        SnazCat::State& Cat=Cats[Who];
        Cat.Step(Dt,bMolly,bClose,bStill,Gait.bArrived);
        const FVector Target=(Cat.ToHero?Feet:Rig.Anchor)+FVector(Cat.X,Cat.Y,0);
        const FVector Goal=bPortrait || Train==ETrain::Waving ? Rig.Anchor : Target;
        Gait.Move(Hero,Goal,Hurry(Goal,bPortrait?82.:Cat.Speed),Dt,false);
        // Someone may have built between here and home while they were out.
        if (Gait.Blocked>1.2 && FVector::DistSquared2D(Gait.At,Rig.Anchor)>FMath::Square(260.))
        {
            Gait.At=Rig.Anchor;
            Gait.Blocked=0.;
            Grow[Who]=0.;
            Sparkles[Who].Age=0.;
            Sparkles[Who].bNose=false;
        }
        const double S=bMolly?1.:-1.;
        if ((bPortrait && FVector::DistSquared2D(Gait.At,Goal)<FMath::Square(60.)) || Cat.Cuddle>.1)
        {
            const double Turn=bPortrait?(bMolly?18.:-33.):S*12.;
            Gait.Facing+=FMath::FindDeltaAngleDegrees(Gait.Facing,Turn)*(1.-FMath::Exp(-Dt*5.));
        }
        const double Wave=FMath::Sin(Gait.Phase);
        P.Lift=.37*(1.+FMath::Sin(2.4*T))+.79*Gait.Motion*FMath::Abs(Wave);
        // Heads up from the snow while there is something to listen to.
        const double Crouch=Cat.Crouch*(1.-.9*Heeds[Who].Hush);
        P.Pitch=Crouch*4.;
        P.Low=.105*Crouch;
        P.Roll=Gait.Motion*3.2*Wave-S*Cat.Cuddle*8.;
        P.Lean=Cat.Tilt*13.;
        P.Look=Crouch*13.-Cat.Cuddle*23.+2.4*FMath::Sin(T*1.8);
        P.Glance=9.*FMath::Sin(T*1.11)+S*Cat.Cuddle*17.;
        P.Tail=Cat.Wag*26.+S*Cat.Cuddle*14.;
        // Rubbing against her leg is worth slow, heavy blinks. Between times
        // Molly nods off a little, and Fleur has formed a view of whoever is
        // standing there.
        P.Shut=Cat.Cuddle*(.5+.5*FMath::Sin(1.9*T+S));
        P.Soft=bPortrait ? 0. : FMath::Max(Cat.Cuddle,
            bMolly ? 1.6*Twitch(T,13.,4.2) : bClose && bStill ? 1.6*Twitch(T,8.,3.6) : 0.);
        if (Train==ETrain::Waving && !bPortrait)
        {
            // Off you go, then. A paw each, for as long as she can see them.
            const double Bye=SnazCompanions::Ease(Trip*1.6-(bMolly ? .7 : .2));
            const double Goal=(Gait.At-Feet).Rotation().Yaw;
            Gait.Facing+=FMath::FindDeltaAngleDegrees(Gait.Facing,Goal)*(1.-FMath::Exp(-Dt*5.))*Bye;
            P.Pitch=-19.*Bye;
            P.Lift-=3.4*Bye;
            P.Low*=1.-Bye;
            P.Sit=P.Paw=Bye;
            P.Look=8.*Bye;
            P.Soft=0.;
            P.bPlanted=Gait.Motion<.2;
        }
    }
    Heed(City,Hero,Who,Gait.At,Gait.Facing,Dt);
    if (!bDelivery) Heeds[Who].Colour(P);
    Tread(City,Who,Gait.At,P.Scale>=1. && P.Hug<.02 && OnScreen(Hero,Gait.At));
    P.At=Gait.At;
    P.Facing=Gait.Facing;
    P.Phase=Gait.Phase;
    P.Motion=Gait.Motion;
    // Keep the whole-tail wag at any distance. Re-upload the flexible tip
    // only when it can be seen on a handheld.
    const bool bHandheld=SnazQuality::Handheld();
    const bool bDetail=bClose || City.bOpening || City.Talking==Rig.Stop;
    if (!bDog && (!bHandheld || bDetail || FVector::DistSquared2D(Feet,Gait.At)<FMath::Square(1500.)))
        if (auto* Brush=Rig.Joints.FindRef(TEXT("tail")))
            Brushes[Who].Curl(Brush,T,Gait.Motion,bMolly,bDetail || (!bHandheld && bPortrait));
    Pose(City,Hero,Rig,P,T,bDelivery);
}

void FSnazPets::OutWalking(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,double Dt,double T,bool bSeen)
{
    using namespace SnazCompanions;
    const int32 Who=Index(Rig.Kind);
    const bool bDog=Who==Ada;
    const auto& Pet=Group.Pets[Who];
    const auto& Act=Pet.Pose;
    FPose P;
    P.At=Where(Pet.At);
    P.Floor=Pet.At.Z;
    P.Facing=Pet.Yaw+180.;
    P.Scale=Pet.Appear<1. ? 1.12*Ease(Pet.Appear*1.25)-.12*Ease(Pet.Appear*5.-4.) : 1.;
    P.Phase=Pet.Phase;
    P.Motion=Pet.Motion;
    P.Gallop=Pet.Gallop;
    P.bPlanted=Pet.Motion<.25 && Pet.Hop<=0. && Act.Leap<.02;
    const double Wave=FMath::Sin(Pet.Phase), Rock=FMath::Cos(Pet.Phase);
    // Fleur sways, Molly bounces on her toes, Ada throws her whole back in.
    const double Bounce=Who==Fleur ? 1.3 : Who==Molly ? 3.8 : 4.6;
    const double Sway=Who==Fleur ? 3.9 : 2.3;
    P.Lift=.37*(1.+FMath::Sin(2.4*T))+Pet.Motion*(1.-Pet.Gallop)*Bounce*FMath::Abs(Wave)
        +Pet.Gallop*(bDog ? 13. : 8.)*FMath::Max(0.,Wave)+Pet.Hop+44.*Act.Leap-4.*Act.Crouch;
    P.Pitch=Pet.Gallop*(bDog ? 8.5 : 6.5)*Rock+17.*Act.Bow-19.*Act.Sit+3.*Act.Crouch-13.*Pet.Skid;
    P.Lift-=3.4*Act.Sit+16.5*Act.Lie+4.5*Act.Bow+4.*Pet.Skid;
    P.Pitch-=11.*Act.Leap;
    P.Roll=Pet.Motion*(1.-Pet.Gallop)*Sway*Wave+5.*Act.Wiggle*FMath::Sin(17.*T)+12.*Act.Shake*FMath::Sin(47.*T);
    P.Facing+=7.*Act.Wiggle*FMath::Sin(17.*T+.6)+17.*Pet.Skid;
    if (Pet.Hop>0.) P.Facing+=(bDog ? 21. : 9.)*FMath::Sin(11.*T);
    P.Look=Act.Look+12.*Act.Sit-9.*Act.Bow+1.6*FMath::Sin(1.8*T)-.55*Pet.Gallop*(bDog ? 8.5 : 6.5)*Rock;
    // Chin up at a strut. She is aware of the audience.
    if (Who==Fleur) P.Look-=6.*Pet.Motion*(1.-Pet.Gallop);
    P.Glance=Act.Glance+4.*FMath::Sin(1.11*T);
    P.Lean=Act.Tilt+3.*FMath::Sin(T)-9.*Act.Shake*FMath::Sin(47.*T-.9);
    P.Sit=Act.Sit;
    P.Lie=Act.Lie;
    P.Bow=Act.Bow;
    P.Reach=Pet.Skid;
    P.Paw=Act.Paw;
    P.Leap=Act.Leap;
    P.Shut=Act.Shut;
    P.Soft=Who==Molly ? FMath::Max(Act.Lie,Act.Jaw) :
        Who==Fleur && Pet.Motion<.05 && (Pet.Doing==Idle::Sit || Pet.Doing==Idle::Swish) ? Act.Sit : 0.;
    // Bored is for the street. While anybody is talking she has her eyes open.
    if (const auto* PC=Cast<ASnazController>(Hero.GetController()); !City.Talking.IsNone() || (PC && PC->Screen==TEXT("Talk"))) P.Soft=0.;
    P.Jaw=Act.Jaw;
    P.Pant=Act.Pant;
    P.Flop=Act.Shake*FMath::Sin(47.*T-1.6);
    const double Amount=FMath::Min(1.5,Act.Wag);
    P.Tail=(bDog ? 37. : 25.)*Amount*FMath::Sin(Pet.Wag)+(bDog ? 20. : 54.)*Act.Lie;
    P.TailLift=(Who==Fleur ? 15. : Who==Molly ? 9. : 7.)*Pet.Motion-10.*Act.Lie+8.*Act.Bow+9.*Act.Sit;
    if (Pet.Nestled() && !bDog)
    {
        // Tail over the edge where there is one, and round the paws elsewhere.
        const double Side=Who==Molly ? 1. : -1.;
        const bool bLedge=Pet.Nest.Kind==Den::Sill || Pet.Nest.Kind==Den::Perch || Pet.Nest.Kind==Den::Arm;
        const double Settled=Ease((Pet.Nested-1.1)/1.2)*FMath::Max(Act.Sit,Act.Lie);
        P.Curl=Side*Settled*FMath::Lerp(bLedge ? 74. : 88.,30.,Act.Lie);
        P.Tail*=1.-.55*Settled;
        P.TailLift-=Settled*(bLedge ? 58. : 30.);
    }
    if (bDog && Pet.Nestled())
    {
        if (Pet.Doing==Idle::Eat) P.Tail*=1.2;
        if (Lap>0.)
        {
            // Eyes shut, and as much of her as possible into the hand.
            const double Side=FMath::Sign(FMath::FindDeltaAngleDegrees(Pet.Yaw,(Hero.GetActorLocation()-P.At).Rotation().Yaw));
            P.Look+=Lap*(11.+4.*FMath::Sin(12.*T));
            P.Glance+=Lap*Side*16.;
            P.Lean+=Lap*Side*13.;
            P.Roll-=Lap*Side*4.;
            P.Nuzzle=Lap;
            P.Shut=FMath::Max(P.Shut,Lap);
            P.Tail+=Lap*30.*FMath::Sin(19.*T);
            P.Pant*=1.-Lap;
        }
    }
    if (bDog && Pet.Called)
    {
        // The hug, the seat by her leg and the scratch belong to SnazDog.
        const double Scratch=Dog.Scratch, Still=1.-Pet.Motion;
        P.Hug=Dog.Hug;
        P.Sit=Dog.Sit;
        P.Lie=P.Bow=0.;
        P.bPlanted=Dog.Hug<.02 && Pet.Motion<.25;
        P.Pitch=-24.*Dog.Hug-19.*Dog.Sit+Pet.Gallop*8.5*Rock;
        P.Lift=11.*Dog.Hug-3.4*Dog.Sit+.4*(1.+FMath::Sin(5.*T));
        P.Look=Dog.Hug*17.+Dog.Sit*1.+Scratch*(19.+5.*FMath::Sin(12.*T));
        P.Glance=Dog.Sit*8.*FMath::Sin(3.2*T);
        P.Lean=(Dog.Waiting ? 14. : 4.)*FMath::Sin(2.8*T)+Scratch*14.;
        P.Roll+=Scratch*(5.+1.5*FMath::Sin(6.*T));
        P.Tail=Still*48.*FMath::Sin((Scratch>0. ? 19. : 14.)*T);
        P.Nuzzle=P.Shut=Scratch;
        P.Brow=Dog.Waiting ? .5+.5*FMath::Sin(2.1*T) : 0.;
        P.Pant=1.-Scratch;
        if (Pet.Reached() || Dog.Hug>0. || Dog.Sit>0.)
        {
            Settling+=FMath::FindDeltaAngleDegrees(Settling,Hero.GetActorRotation().Yaw-34.*Aside)*(1.-FMath::Exp(-Dt*13.));
            P.Facing=Settling;
        }
        else Settling=P.Facing;
    }
    Heed(City,Hero,Who,P.At,P.Facing,Dt);
    Heeds[Who].Colour(P);
    if (!bDog && bSeen)
        if (auto* Brush=Rig.Joints.FindRef(TEXT("tail")))
            Brushes[Who].Curl(Brush,T,Pet.Motion,Who==Molly,Hero.Camera->OrthoWidth<1500.f && !SnazQuality::Handheld());
    Pose(City,Hero,Rig,P,T,false);
}

void FSnazPets::Heed(const ASnazCity& City,const ASnazPawn& Hero,int32 Who,const FVector& At,double Facing,double Dt)
{
    using namespace SnazCompanions;
    auto& H=Heeds[Who];
    const auto* PC=Cast<ASnazController>(Hero.GetController());
    const bool bTalk=!City.Talking.IsNone();
    int32 Voice=INDEX_NONE;
    FString Text;
    double Said=0.;
    bool bTall=false;
    FVector From=At;
    if (!City.Speaking.IsEmpty())
    {
        // Most of the evening Rob is not there to look at. They hold still and
        // listen to him. At the gate he is, and everybody looks up.
        FVector Rob=At;
        const bool bRob=Hero.RobAt(Rob,true) && City.Speaking.StartsWith(TEXT("Rob"));
        Said=City.GetWorld()->GetTimeSeconds()-City.SpokeAt;
        if (PC) Text=PC->Line;
        const TCHAR* const Names[]={TEXT("Fleur"),TEXT("Molly"),TEXT("Ada"),TEXT("Spookerton")};
        for (int32 I=0; I<Count; ++I) if (City.Speaking.StartsWith(Names[I])) Voice=I;
        bTall=Voice==INDEX_NONE && (bRob || !City.Speaking.StartsWith(TEXT("Rob")));
        // Conversations are framed with the other speaker on her right.
        if (bTall) From=bRob ? Rob : Hero.GetActorLocation()+(City.Speaking==TEXT("Snazzica") ? FVector::ZeroVector : FVector(0.,110.,0.));
    }
    else if (const auto* Card=PC && !bTalk ? PC->Evening.Speaking() : nullptr)
    {
        // The same goes for a remark on the way.
        Said=Card->Age;
        Text=Card->Line;
        Voice=Index(Card->Kind);
    }
    if (Voice!=INDEX_NONE) From=Position(Voice==Fleur ? TEXT("fleur") : Voice==Molly ? TEXT("molly") : Voice==Ada ? TEXT("ada") : TEXT("spook"));
    const int32 Letters=Text.Len();
    const bool bHeard=Voice!=Who && (Voice!=INDEX_NONE || bTall);

    const uint32 Seed=uint32(Letters)*31u+uint32(Who);
    if (Voice==Who)
    {
        const double Length=SnazActing::Speech(Letters);
        // Seen from above, his long snout hides a small syllable.
        const double Open=SnazActing::Syllable(Said,Length,Seed) ? (Who==Spook ? 1.4 : 1.)*(.38+.3*SnazActing::Random(Seed,uint32(5.*Said))) : 0.;
        H.Mouth+=(Open-H.Mouth)*Blend(Open>H.Mouth ? 32. : 24.,Dt);
    }
    else H.Mouth-=H.Mouth*Blend(24.,Dt);
    if (H.Mouth<.01) H.Mouth=0.;
    H.Hush+=((bTalk || Voice==Who ? 1. : 0.)-H.Hush)*Blend(9.,Dt);

    // Nobody reacts at once, and no two at the same moment.
    if (!bHeard)
    {
        H.WantTurn=0.;
        H.WantTip=Voice==Who ? -6. : 0.; // everyone they talk to is taller
    }
    else if (Said>.15+.25*SnazActing::Random(Seed,7u))
    {
        const double Side=FMath::FindDeltaAngleDegrees(Facing+180.,(From-At).Rotation().Yaw);
        H.WantTurn=FVector::DistSquared2D(From,At)<100. ? 0. :
            FMath::Clamp(Side,-18.,18.)*(1.-SnazActing::Smooth(FMath::Abs(Side),130.,175.));
        H.WantTip=bTall ? -7. : 0.;
    }
    H.Turn.Step(H.WantTurn,1.7,.8,Dt);
    H.Tip.Step(H.WantTip,1.5,.9,Dt);
    // Ada means every question and every exclamation mark.
    double Ask=0., Glad=0.;
    if (Voice==Who && Who==Ada)
    {
        const double Length=SnazActing::Speech(Letters);
        if (Text.EndsWith(TEXT("?"))) Ask=SnazActing::Window(Said,.4*Length,.4*Length+.3,Length+.9,Length+1.3);
        else if (Text.EndsWith(TEXT("!"))) Ask=Glad=SnazActing::Window(Said,.1,.3,Length+.6,Length+1.);
    }
    H.Brow.Step(Ask,3.,.6,Dt);
    H.Perk.Step(Glad,3.,.55,Dt);
    // Fleur has doubts about every other thing anybody says.
    H.bJudging=Who==Fleur && bHeard && Letters%2 && Said>.8 && Said<3.6;
}

void FSnazPets::FHeed::Colour(FPose& P) const
{
    P.Glance=P.Glance*(1.-.6*FMath::Min(1.,FMath::Abs(Turn.X)/12.))+Turn.X;
    P.Look+=Tip.X-6.*Mouth;
    // In a conversation there is one open mouth at most. No yawns, no panting.
    P.Jaw=FMath::Max(P.Jaw*(1.-Hush),Mouth);
    P.Pant*=1.-Hush;
    P.Brow=FMath::Max(P.Brow,Brow.X);
    P.Perk+=Perk.X;
    if (bJudging) P.Soft=1.;
}

void FSnazPets::Speak(const FSnazRig& Rig) const
{
    if (auto* Jaw=Rig.Joints.FindRef(TEXT("jaw")))
        Jaw->SetRelativeRotation(FRotator(23.*Heeds[SnazCompanions::Spook].Mouth,0.,0.));
}

void FSnazPets::Tread(ASnazCity& City,int32 Who,const FVector& At,bool bDown)
{
    auto& Step=Treads[Who];
    const double Every=Who==SnazCompanions::Spook ? 30. : 22.5, Far=FVector::Dist2D(At,Step.Last);
    if (!bDown || !Step.bDown || Far>240.)
    {
        Step.Last=At;
        Step.bDown=bDown;
        return;
    }
    if (Far<Every) return;
    const FVector Way=(At-Step.Last).GetSafeNormal2D();
    for (int32 Left=FMath::Min(4,int32(Far/Every)); Left>0; --Left)
    {
        Step.Last+=Way*Every;
        Step.Last.Z=At.Z;
        City.Stamp(Who==SnazCompanions::Spook ? ETrack::Snake : ETrack::Paw,Step.Last,Way.Rotation().Yaw,Step.bLeft);
        Step.bLeft=!Step.bLeft;
    }
}

void FSnazPets::Pose(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,const FPose& P,double T,bool bDelivery)
{
    const int32 Who=Index(Rig.Kind);
    const bool bDog=Who==SnazCompanions::Ada;
    const double Size=FMath::Max(.02,P.Scale);
    Rig.Base->SetRelativeScale3D(FVector(Size,Size,Size*(1.-P.Low)));
    Rig.Base->SetWorldLocationAndRotation(P.At+FVector(0,0,P.Lift),FRotator(P.Pitch,P.Facing,P.Roll));
    const FTransform& Body=Rig.Base->GetComponentTransform();
    for (const auto& Joint:Rig.Joints)
    {
        const FName K=Joint.Key;
        USceneComponent* Limb=Joint.Value;
        FRotator R=FRotator::ZeroRotator;
        FVector DeltaJoint=FVector::ZeroVector;
        if (K==TEXT("head"))
        {
            R=FRotator(P.Look,P.Glance,P.Lean);
            DeltaJoint.Z-=P.Nuzzle*3.;
        }
        else if (K==TEXT("tail"))
        {
            if (bDog) R=FRotator(P.TailLift+9.*FMath::Cos(3.*T),P.Tail,0);
            else R=FRotator(P.TailLift+5.*FMath::Cos(2.3*T),P.Tail*.58+P.Curl,0.);
        }
        else if (K==TEXT("left")||K==TEXT("right")||K==TEXT("frontL")||K==TEXT("frontR"))
        {
            const FVector Pivot=Rig.Pivots.FindRef(K);
            const bool bFront=K==TEXT("frontL")||K==TEXT("frontR");
            const double S=(K==TEXT("left")||K==TEXT("frontL"))?-1.:1.;
            const double Beat=P.Phase+(S<0.?UE_DOUBLE_PI:0.)+(bFront?0.:bDog||bOut[Who]?UE_DOUBLE_PI:1.8);
            const bool bLifted=bFront && S>0. && P.Paw>.02;
            if (bDelivery)
            {
                // The legs swing about a hip 29 cm above the pad. Flatten
                // the sine into a near-linear planted stroke on each beat.
                const double Reach=P.Motion*(Hero.IntroTime<SnazIntro::CraneAt?10.7:8.)*
                                   (FMath::Sin(Beat)-FMath::Sin(3.*Beat)/9.);
                R.Pitch=FMath::RadiansToDegrees(FMath::Asin(Reach/29.));
            }
            else
            {
                // At a gallop the pairs gather and fly apart together, each
                // with one paw just ahead of the other.
                const double Bound=P.Phase+(bFront?0.:2.7)+S*.32;
                const double Trot=FMath::Sin(Beat), Gather=FMath::Sin(Bound);
                R.Pitch=P.Motion*FMath::Lerp(Trot*(bDog?31.:bOut[Who]?19.:13.),Gather*(bDog?47.:39.),P.Gallop);
                DeltaJoint.Z=P.Motion*FMath::Max(0.,FMath::Lerp(FMath::Cos(Beat),FMath::Cos(Bound),P.Gallop))*(bDog?4.:2.+1.6*P.Gallop);
            }
            if (bFront)
            {
                R.Pitch-=65.*P.Hug+47.*P.Bow+66.*P.Lie+31.*P.Reach+33.*P.Leap;
                R.Roll=S*(7.*P.Hug);
                DeltaJoint.Y-=S*P.Hug*3.;
                if (bLifted)
                {
                    R.Pitch-=P.Paw*(84.+9.*FMath::Sin(9.*T));
                    R.Yaw-=P.Paw*17.;
                    DeltaJoint.Z+=P.Paw*4.;
                }
            }
            else
            {
                R.Pitch-=58.*P.Sit+69.*P.Lie+27.*P.Reach-36.*P.Leap;
                if (!P.bPlanted) DeltaJoint.Z-=P.Sit*11.;
            }
            // Measure vertically in world space even mid-lean. For the
            // delivery, keep each pad on the snow through its support beat.
            const FTransform Leg=FTransform(R,Pivot+DeltaJoint)*Body;
            const FVector Up=Leg.GetRotation().UnrotateVector(FVector::UpVector)*Leg.GetScale3D();
            const double Lowest=Leg.GetTranslation().Z+PawBottom(bDog,Up)-P.Floor;
            if (bDelivery)
            {
                const double Swing=FMath::Max(0.,-FMath::Cos(Beat));
                DeltaJoint+=Body.InverseTransformVector(FVector(0.,0.,4.*P.Motion*Swing*Swing-Lowest));
            }
            // A resting paw also reaches down a little, so nobody hovers.
            else if (Lowest<0. || (P.bPlanted && !bLifted))
                DeltaJoint+=Body.InverseTransformVector(FVector(0.,0.,FMath::Max(-11.*Size,-Lowest)));
            Limb->SetRelativeLocationAndRotation(Pivot+DeltaJoint,R);
            continue;
        }
        else continue;
        Limb->SetRelativeLocationAndRotation(Rig.Pivots.FindRef(K)+DeltaJoint,R);
        if (bDog && K==TEXT("head"))
            Head=Limb->GetComponentTransform().TransformPosition(FVector(-10,0,33));
    }
    Face(Rig,P,T,Who);
}

// Ears, eyelids and jaw hang on the head and only exist on sculpted rigs.
void FSnazPets::Face(const FSnazRig& Rig,const FPose& P,double T,int32 Who) const
{
    if (auto* Lids=Rig.Joints.FindRef(TEXT("lids")))
    {
        const bool bOpen=P.Shut<.45 && Twitch(T,Who==SnazCompanions::Fleur ? 4.6 : 3.4,.13)<=0.;
        if (Lids->bHiddenInGame!=bOpen) Lids->SetHiddenInGame(bOpen);
        // Half-shut lids take over whenever the shut ones are away.
        if (auto* Soft=Rig.Joints.FindRef(TEXT("moodSoft")))
        {
            const bool bHide=!bOpen || (P.Soft<.4 && P.Shut<.14);
            if (Soft->bHiddenInGame!=bHide) Soft->SetHiddenInGame(bHide);
        }
    }
    if (auto* Jaw=Rig.Joints.FindRef(TEXT("jaw")))
        Jaw->SetRelativeRotation(FRotator(23.*P.Jaw+P.Pant*(1.-P.Shut)*(7.+4.*FMath::Sin(15.*T)),0,0));
    if (auto* Brow=Rig.Joints.FindRef(TEXT("brow")))
        Brow->SetRelativeLocation(Rig.Pivots.FindRef(TEXT("brow"))+FVector(.6,0.,2.)*FMath::Clamp(P.Brow,-.3,1.1));
    const bool bDog=Who==SnazCompanions::Ada;
    for (const double S : {-1.,1.})
        if (auto* Ear=Rig.Joints.FindRef(S<0. ? TEXT("earL") : TEXT("earR")))
        {
            const double Flick=Twitch(T+S*1.7,S<0. ? 3.1 : 4.3,.19);
            const double Bounce=P.Motion*(bDog ? 9. : 3.)*FMath::Sin(P.Phase*2.-1.1);
            Ear->SetRelativeRotation(FRotator(17.*P.Gallop+9.*P.Shut-15.*P.Perk+Bounce,-S*(13.*Flick+6.*P.Gallop),
                S*(12.*Flick+Bounce*.5)+21.*P.Flop));
        }
}

void FSnazPets::FSerpent::Build(ASnazCity& City,USceneComponent* Limb)
{
    // The resting coil from src/pets.js in fewer rings: two turns on the
    // ground, then two bends up into the head. Every colour change keeps the
    // ring on either side of it, so the stripes stay crisp as he moves.
    TArray<FSnazPart> All;
    double Along=0.;
    const auto Ring=[&](double X,double Y,double Z,double R)
    {
        const FVector Center(-100.*Z,100.*X,100.*Y);
        if (!All.IsEmpty()) Along+=FVector::Dist(Center,All.Last().Center)*.01;
        const double T=FMath::Fmod(Along+.144,.673);
        All.Emplace(Center,FVector(200.*R),T<.31 ? FColor(255,117,69) : T<.45 || T>=.545 ? FColor(42,33,56) : FColor(255,213,134));
    };
    const auto Ease=SnazCompanions::Ease;
    for (int32 K=0; K<=460; ++K)
    {
        const double Turn=K*1.65/460., A=Turn*2.*UE_DOUBLE_PI-1.31;
        const double R=.835-.306*Ease(Turn/.235)-.09*Ease((Turn-.7)/.49);
        const double Radius=.001+.103*Ease(Turn/.209);
        const double Y=Radius+.181*Ease((Turn-.646)/.471)+.119*Ease((Turn-1.414)/.36);
        Ring(FMath::Sin(A)*R-.043,Y,FMath::Cos(A)*R+.016,Radius);
    }
    using FBend=double[4];
    const auto Bend=[&](const FBend& A,const FBend& B,const FBend& End)
    {
        const FVector C=All.Last().Center;
        const FBend From={C.Y*.01,C.Z*.01,-C.X*.01,All.Last().Size.Z*.005};
        for (int32 K=1; K<=37; ++K)
        {
            const double T=K/37., S=1.-T;
            double V[4];
            for (int32 J=0; J<4; ++J) V[J]=S*S*S*From[J]+3.*S*T*(S*A[J]+T*B[J])+T*T*T*End[J];
            Ring(V[0],V[1],V[2],V[3]);
        }
    };
    Bend({-.05,.4,-.46,.102},{-.138,.555,-.358,.096},{-.094,.665,-.216,.086});
    Bend({-.05,.775,-.074,.076},{.173,.762,-.072,.07},{.18,.918,.021,.074});
    TArray<FSnazPart> Rings;
    for (int32 I=0; I<All.Num(); ++I)
        if (I%6==0 || I==All.Num()-1 || All[I].Color!=All[I-1].Color || All[I].Color!=All[I+1].Color) Rings.Add(All[I]);
    double Length=0.;
    for (int32 I=Rings.Num()-1; I>=0; --I)
    {
        if (I<Rings.Num()-1) Length+=FVector::Dist(Rings[I].Center,Rings[I+1].Center);
        Back.Insert(Length,0);
        Coil.Insert(Rings[I].Center,0);
        Radii.Insert(Rings[I].Size.Z*.5,0);
    }
    Pose=Coil;
    auto* Tube=NewObject<UProceduralMeshComponent>(&City);
    Tube->SetupAttachment(City.GetRootComponent());
    Tube->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Tube->SetCanEverAffectNavigation(false);
    if (const auto* Rest=Cast<UPrimitiveComponent>(Limb)) Tube->SetMaterial(0,Rest->GetMaterial(0));
    Tube->RegisterComponent();
    Mesh.Init(Tube,Rings);
    Tube->SetVisibility(false);
    Skin=Tube;
}

void FSnazPets::Slither(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,double Dt,double T,bool bSeen)
{
    using namespace SnazCompanions;
    const auto& Pet=Group.Pets[Spook];
    USceneComponent* Rest=Rig.Joints.FindRef(TEXT("coil"));
    if (Serpent.Coil.IsEmpty()) Serpent.Build(City,Rest);
    const FVector At=Where(Pet.At);
    // Slightly smaller on the street than on his throne at the golf course.
    const double Pop=Pet.Appear<1. ? 1.12*Ease(Pet.Appear*1.25)-.12*Ease(Pet.Appear*5.-4.) : 1.;
    const double K=.8*FMath::Max(.03,Pop);
    const bool bResting=Pet.Motion<.05 && Pet.Doing!=Idle::Stand;
    if (bResting && !Serpent.bRested)
    {
        // Curl up only where the coil fits. Otherwise he stays stretched out.
        Serpent.bRoom=true;
        if (!Pet.Lodged()) for (const FVector2D& Way : {FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
            Serpent.bRoom&=Hero.PetCanStand(At+FVector(Way.X*42.,Way.Y*42.,.1));
    }
    Serpent.bRested=bResting;
    // On a mark for an encounter he slides over in his coil, ready to strike.
    double Goal=Serpent.Uncoiled;
    if (Pet.Staged || Pet.Lodged() || (Pet.Motion<.05 && Pet.Appear<1.) || (bResting && Serpent.bRoom)) Goal=0.;
    else if (Pet.Motion>.05 || !Serpent.bRoom) Goal=1.;
    Serpent.Uncoiled=Pet.Appear<.2 ? Goal : FMath::Clamp(Serpent.Uncoiled+FMath::Sign(Goal-Serpent.Uncoiled)*Dt*(Goal>.5 ? 2.2 : .95),
        FMath::Min(Goal,Serpent.Uncoiled),FMath::Max(Goal,Serpent.Uncoiled));
    const double W=Ease(Serpent.Uncoiled);
    const double Sway=FMath::Sin(1.57*T);
    const FVector Top(-2.1,18.,91.8);
    const FVector Raised=FMath::Lerp(Top,FVector(-4.,11.*FMath::Sin(Pet.Phase*.5)+3.*Sway,79.+3.*FMath::Sin(2.1*T)),W);
    Rig.Base->SetRelativeScale3D(FVector(K));
    Rig.Base->SetWorldLocationAndRotation(At+FVector(0,0,Pet.Hop),FRotator(0,Pet.Yaw+180.,0));

    auto* Skin=Serpent.Skin.Get();
    const bool bTravel=W>.001;
    if (Rest && Rest->IsVisible()==bTravel) Rest->SetVisibility(!bTravel);
    // The golf ball he broods on stays at home.
    if (auto* Egg=Rig.Joints.FindRef(TEXT("core")); Egg && Egg->IsVisible()) Egg->SetVisibility(false);
    if (Skin && Skin->IsVisible()!=bTravel) Skin->SetVisibility(bTravel);
    if (Skin && bTravel && bSeen)
    {
        // His body follows the head down the same footsteps. The wave stays
        // where it is on the street and he pours through it, like a real one.
        const FTransform& Body=Rig.Base->GetComponentTransform();
        const Trail& Path=Group.Path;
        const FVector Lip=Body.TransformPosition(Raised);
        const FVector Side=FVector(Pet.At.X,Pet.At.Y,0)-Where(Path.At(Pet.S).P)*FVector(1,1,0);
        const double Neck=124.*K, Wave=2.*UE_DOUBLE_PI/(152.*K);
        const auto End=Path.At(Path.Tail());
        const FVector Knot=Where(End.P), Out(-End.Ty,End.Tx,0), Off(End.Tx,End.Ty,0);
        int32 Hint=Path.Find(Pet.S);
        for (int32 I=Serpent.Coil.Num()-1; I>=0; --I)
        {
            const double Down=Serpent.Back[I]*K, R=Serpent.Radii[I]*K;
            const double U=FMath::Min(1.,Down/Neck);
            const double Behind=Down<Neck ? Down*.46 : Neck*.46+(Down-Neck)*.69;
            const double S=Pet.S-Behind;
            FVector P;
            double Tx,Ty;
            if (S>=Path.Tail())
            {
                while (Hint>0 && Path.Get(Hint).S>S) --Hint;
                const auto C=Path.At(S,Hint);
                P=Where(C.P);
                Tx=C.Tx; Ty=C.Ty;
            }
            else
            {
                // Whatever has no footsteps to lie on yet is still coiled up
                // where he appeared, and pays out like a rope.
                const double Turn=(Path.Tail()-S)/(44.*K);
                P=Knot+(Out*(1.-FMath::Cos(Turn))-Off*FMath::Sin(Turn))*(44.*K);
                P.Z+=2.3*R*Turn/(2.*UE_DOUBLE_PI);
                Tx=Ty=0.;
            }
            const double Bend=35.*K*Ease((Down-Neck*.7)/(80.*K))*FMath::Sin(Wave*S);
            P+=FVector(-Ty*Bend,Tx*Bend,0)+Side*(1.-Ease(Behind/(330.*K)));
            P.Z+=R;
            // The last stretch rises off the ground into the head.
            P=FMath::Lerp(Lip,P,Down<Neck ? Ease(U)*FMath::Min(1.,.35+.65*U) : 1.);
            if (Down<Neck) P.Z=FMath::Lerp(Lip.Z,At.Z+R,Ease(U));
            Serpent.Pose[I]=(W<1. ? FMath::Lerp(Body.TransformPosition(Serpent.Coil[I]),P,W) : P)-At;
        }
        Skin->SetWorldLocation(At);
        Skin->SetWorldScale3D(FVector::OneVector);
        // Ring radii are fixed at the authored size, so scale the component.
        for (FVector& P : Serpent.Pose) P/=K;
        Skin->SetWorldScale3D(FVector(K));
        Serpent.Mesh.Update(Skin,Serpent.Pose);
    }
    const double Nod=FMath::Max(0.,FMath::Sin(3.14*T));
    if (Pet.Pose.Jaw>.8) Serpent.bYawned=true;
    else if (Serpent.bYawned && Pet.Pose.Jaw<.3)
    {
        Serpent.bYawned=false;
        Serpent.Proud=.8;
    }
    Serpent.Proud=FMath::Max(0.,Serpent.Proud-Dt);
    FPose Mood;
    Mood.Shut=Pet.Pose.Shut;
    Mood.Jaw=Pet.Pose.Jaw;
    Mood.Look=Pet.Pose.Look*.6-4.+4.*Nod+17.*Pet.Pose.Lie-6.*Ease(5.*Serpent.Proud)*Ease(5.*(.8-Serpent.Proud));
    Mood.Glance=Pet.Pose.Glance+7.*Sway;
    Heed(City,Hero,Spook,At,Pet.Yaw+180.,Dt);
    Heeds[Spook].Colour(Mood);
    const FRotator Tilt(Mood.Look,Mood.Glance,6.*FMath::Cos(1.57*T)+Pet.Pose.Tilt);
    const FVector Lift=Raised-Top, Neck=Rig.Pivots.FindRef(TEXT("head"))+Lift;
    if (auto* Part=Rig.Joints.FindRef(TEXT("head"))) Part->SetRelativeLocationAndRotation(Neck,Tilt);
    if (auto* Tongue=Rig.Joints.FindRef(TEXT("tongue")))
    {
        const FVector Mouth=Neck+Tilt.RotateVector(Rig.Pivots.FindRef(TEXT("tongue"))+Lift-Neck);
        const double Flick=Pet.Pose.Shut>.5 || Mood.Jaw>.1 ? 0. : FMath::Max(0.,FMath::Cos(2.65*T));
        const double Reach=Flick*Flick*(.68-.32*FMath::Cos(19.*T));
        if (Tongue->IsVisible()!=(Reach>.05)) Tongue->SetVisibility(Reach>.05);
        Tongue->SetRelativeScale3D(FVector(FMath::Max(.05,Reach),.2+.8*Reach,1.));
        Tongue->SetRelativeLocationAndRotation(Mouth,Tilt);
    }
    Face(Rig,Mood,T,Spook);
}
