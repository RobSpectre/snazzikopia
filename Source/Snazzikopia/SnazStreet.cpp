#include "SnazStreet.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazStreetMap.h"
#include "SnazStreetPeople.h"
#include "SnazStreetRules.h"
#include "SnazStreetVehicles.h"

namespace SnazRoad
{
    using namespace SnazStreetMap;
    namespace Cars = SnazStreetVehicles;
    using Mesh = TWeakObjectPtr<USceneComponent>;

    static FVector World(SnazStreetMap::Point P) { return FVector(-100.*P.South,100.*P.East,0.); }

    static bool Blocked(const ASnazPawn& Pawn,FVector At,FVector Unit,FVector Size)
    {
        if (!Pawn.Count) return false;
        return SnazStreetRules::Obstructed(Size.X,Size.Y,[&](double X,double R){
            return Pawn.StreetBlocked(At+Unit*X,float(R),float(Size.Z));
        });
    }

    static void Remove(ASnazCity& City,Mesh& Part)
    {
        Cars::Scrap(City,Part.Get());
        Part.Reset();
    }

    static void Avoid(FSnazStreetPeople& People,FVector At,FVector Unit,FVector Size)
    {
        const FVector Offset=Unit*((Size.X-Size.Y)*.5);
        People.Avoid(At-Offset,float(Size.Y*.5));
        People.Avoid(At+Offset,float(Size.Y*.5));
        if (Size.X>Size.Y*1.95) People.Avoid(At,float(Size.Y*.5));
    }

    struct Car
    {
        int32 Lane=INDEX_NONE, Kind=Cars::Sedan, Paint=0;
        double Along=0., Cruise=0., Speed=0., Respawn=0.;
        FVector At=FVector::ZeroVector, Unit=FVector::ForwardVector, Size=FVector::ZeroVector;
        Mesh Body;
        bool bVisible=false;
        double Drawn=-1.; // where along the lane the body and tyres last were
        void Position(const Path& Track)
        {
            At=World(Track.At(Along));
            Unit=World(Track.Facing(Along))*.01;
        }
        // Only a car in the picture has a body to move. Everything else on the
        // road is a few numbers.
        void Show(ASnazCity& City,bool bShow)
        {
            if (bShow && !Body.IsValid()) Body=Cars::Build(City,Kind,Paint,At,true);
            if (bShow && (!bVisible || Drawn!=Along))
            {
                Body->SetWorldLocationAndRotation(At,Unit.Rotation());
                // Lanes measure in metres and tyres in centimetres.
                const FRotator Roll(-FMath::Fmod(FMath::RadiansToDegrees(100.*Along/Cars::Radius(Kind)),360.),0.,0.);
                if (Lane!=INDEX_NONE)
                    for (USceneComponent* Tyre : Body->GetAttachChildren()) Tyre->SetRelativeRotation(Roll);
                Drawn=Along;
            }
            if (Body.IsValid() && bVisible!=bShow) Body->SetVisibility(bShow,true);
            bVisible=bShow;
        }
        // Whether any of it could reach the edge of the frame.
        bool Framed(const UCameraComponent& Camera) const
        {
            if (Camera.ProjectionMode!=ECameraProjectionMode::Orthographic) return true;
            const double Half=Camera.OrthoWidth*.5, Margin=Size.X*.5+200.;
            const FVector Offset=At-Camera.GetComponentLocation();
            return FMath::Abs(FVector::DotProduct(Offset,Camera.GetRightVector()))<Half+Margin &&
                FMath::Abs(FVector::DotProduct(Offset,Camera.GetUpVector()))<Half*.75+Margin;
        }
        double Distance(FVector Feet) const
        {
            const FVector Local=Feet-At;
            return SnazStreetRules::Edge(FVector::DotProduct(Local,Unit),
                FVector::CrossProduct(Unit,Local).Z,Size.X,Size.Y);
        }
        bool Covers(FVector Point,FVector Ray) const
        {
            const FVector Delta=Point-At-FVector(0,0,Size.Z*.5);
            const FVector From(FVector::DotProduct(Delta,Unit),FVector::CrossProduct(Unit,Delta).Z,Delta.Z);
            const FVector View(FVector::DotProduct(Ray,Unit),FVector::CrossProduct(Unit,Ray).Z,Ray.Z);
            const FVector Extent=Size*.5+FVector(14,14,12);
            return FMath::LineBoxIntersection(FBox(-Extent,Extent),From,From+View,View);
        }
    };

    struct Pursuit
    {
        struct Mark { FVector At; double Along; };
        TArray<Mark> Trail;
        Mesh Body[3],Lamp[3][2];
        bool Holding[3]={};
        double Along=0., Roll[3]={};
        void Clear(ASnazCity& City)
        {
            for (auto& Pair:Lamp) for (auto& Light:Pair) Remove(City,Light);
            for (auto& CarBody:Body) Remove(City,CarBody);
            for (bool& Held:Holding) Held=false;
            Trail.Reset();
            Along=0.;
        }
        void Tick(ASnazCity& City,ASnazPawn& Pawn,const SnazStreetRules::Wanted& Wanted,
                  FSnazStreetPeople& People,const TArray<Car>& Fleet)
        {
            const FVector Feet=Pawn.GetActorLocation();
            // A teleport is not a road. Never draw a pursuit across the river.
            if (!Trail.IsEmpty() && FVector::Dist2D(Trail.Last().At,Feet)>450.) Clear(City);
            if (Trail.IsEmpty()) Trail.Add(Mark{Feet,0.});
            const double Gap=FVector::Dist2D(Trail.Last().At,Feet);
            if (Gap>=28.)
            {
                Along+=Gap;
                Trail.Add(Mark{Feet,Along});
                while (Trail.Num()>2 && Trail[1].Along<Along-2550.) Trail.RemoveAt(0,1,EAllowShrinking::No);
            }
            const FVector Size=Cars::Size(Cars::Police);
            const bool bCircling=Pawn.StreetSpeed()<620. && (Pawn.Drive.SpinSpeed()>90. || Pawn.StreetSpeed()<85.);
            for (int32 I=0;I<3;++I)
            {
                const double Behind=FMath::Max(430.,725.-43.*Wanted.Stars-90.*Wanted.Stopped)+I*452.;
                const double Target=Along-Behind;
                int32 K=1;
                while (K<Trail.Num() && Trail[K].Along<Target) ++K;
                const bool bRespond=I*2<Wanted.Stars && Wanted.Time>3.1+I;
                auto ClearSpot=[&](FVector P,FVector Heading)
                {
                    if (FVector::Dist2D(P,Feet)<405. || Blocked(Pawn,P,Heading,Size)) return false;
                    if (bCircling && I==0 && !Holding[I])
                    {
                        const double Width=Pawn.Camera->OrthoWidth;
                        const FVector Delta=P-Feet;
                        if (FMath::Abs(FVector::DotProduct(Delta,Pawn.Camera->GetRightVector()))>Width*.405 ||
                            FMath::Abs(FVector::DotProduct(Delta,Pawn.Camera->GetUpVector()))>Width*.197) return false;
                    }
                    for (double X : {-77.,0.,77.})
                    {
                        const FVector Sample=P+Heading*X;
                        if (!City.IsLand(Sample) || City.IsBlocked(Sample,80,145)) return false;
                        for (const auto& Passing:Fleet)
                            if (Passing.bVisible && Passing.Distance(Sample)<85.) return false;
                    }
                    for (int32 J=0;J<I;++J)
                        if (Body[J].IsValid() && Body[J]->IsVisible() &&
                            FVector::Dist2D(P,Body[J]->GetComponentLocation())<345.) return false;
                    return true;
                };
                bool bVisible=false;
                FVector At=Feet,Unit=FVector::ForwardVector;
                // Once a driver spins in place, the length along the trail
                // no longer describes a safe separation. Pull up at the edge
                // of the circle instead of following through the driver's car.
                if (bRespond && bCircling && Body[I].IsValid() && Body[I]->IsVisible())
                {
                    At=Body[I]->GetComponentLocation();
                    Unit=Body[I]->GetForwardVector();
                    const double Radius=FVector::Dist2D(At,Feet);
                    bVisible=Radius>=(Holding[I]?405.:490.) && Radius<805.+I*350. && ClearSpot(At,Unit);
                }
                if (!bVisible && bRespond && K<Trail.Num() && Target>=Trail[0].Along)
                {
                    const Mark& A=Trail[K-1];
                    const Mark& B=Trail[K];
                    At=FMath::Lerp(A.At,B.At,(Target-A.Along)/(B.Along-A.Along));
                    Unit=(B.At-A.At).GetSafeNormal2D();
                    bVisible=ClearSpot(At,Unit);
                }
                if (!bVisible && bRespond && bCircling && Feet.Z<10.)
                {
                    // Prefer a clear point on the actual approach road.
                    for (int32 J=Trail.Num()-1;J>0 && !bVisible;--J)
                    {
                        At=Trail[J].At;
                        const double Radius=FVector::Dist2D(At,Feet);
                        if (Radius<565. || Radius>740.) continue;
                        Unit=(At-Trail[J-1].At).GetSafeNormal2D();
                        bVisible=ClearSpot(At,Unit);
                    }
                    // A stationary burnout has no approach trail. Only deploy
                    // in open space, with an unobstructed path to the driver.
                    const FVector Ahead=Pawn.Camera->GetForwardVector().GetSafeNormal2D();
                    const FVector Right=FVector::CrossProduct(FVector::UpVector,Ahead);
                    for (double Side : {-1.,1.})
                    {
                        if (bVisible) break;
                        At=Feet+Ahead*330.+Right*(Side*489.);
                        Unit=(Feet-At).GetSafeNormal2D();
                        bVisible=ClearSpot(At,Unit);
                        for (double X=160.;bVisible && X<525.;X+=110.)
                        {
                            const FVector P=At+Unit*X;
                            bVisible=City.IsLand(P) && !City.IsBlocked(P,76,145) && !Pawn.StreetBlocked(P,76,145);
                        }
                    }
                }
                Holding[I]=bVisible && bCircling;
                if (bVisible && !Body[I].IsValid())
                {
                    Body[I]=Cars::Build(City,Cars::Police,0,At,true);
                    for (int32 J=0;J<2;++J)
                    {
                        TArray<FSnazPart> Lens;
                        // A little larger than the glass in src/vehicles.js.
                        Lens.Emplace(FVector(8,J?31:-31,136),FVector(22,44,17),J?FColor(47,174,255):FColor(255,43,68),true);
                        Lamp[I][J]=City.Prop(Lens,FVector::ZeroVector);
                        Lamp[I][J]->AttachToComponent(Body[I].Get(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
                    }
                }
                if (!Body[I].IsValid()) continue;
                // Only one lamp is lit, so waking both each frame would rebuild them.
                if (Body[I]->IsVisible()!=bVisible) Body[I]->SetVisibility(bVisible,true);
                for (int32 J=0;J<2;++J) Lamp[I][J]->SetVisibility(bVisible && ((int32(Wanted.Time*7.)+I)%2==J));
                if (!bVisible) continue;
                const double Rolled=FVector::DotProduct(At-Body[I]->GetComponentLocation(),Unit);
                Roll[I]=FMath::Fmod(Roll[I]-FMath::RadiansToDegrees(Rolled/Cars::Radius(Cars::Police)),360.);
                Body[I]->SetWorldLocationAndRotation(At,Unit.Rotation());
                for (USceneComponent* Tyre : Body[I]->GetAttachChildren())
                    if (Tyre!=Lamp[I][0] && Tyre!=Lamp[I][1]) Tyre->SetRelativeRotation(FRotator(Roll[I],0.,0.));
                Avoid(People,At,Unit,Size);
            }
        }
    };
}

struct FSnazStreetState
{
    using Path = SnazStreetMap::Path;
    TArray<SnazRoad::Car> Fleet;
    Path Tracks[std::size(SnazStreetMap::Lanes)],Route;
    FSnazStreetPeople People;
    SnazStreetRules::Wanted Wanted;
    SnazRoad::Pursuit Police;
    SnazRoad::Mesh Body,Tires[4],Signs[8];
    int32 Driver=INDEX_NONE,Origin=0,Destination=INDEX_NONE;
    double Elapsed=0.,Duration=0.,Roll=0.,RearRoll=0.;
    void Populate();
    void Simulate(ASnazCity& City,ASnazPawn& Pawn,double Dt,bool bActive);
};

void FSnazStreetState::Populate()
{
    using namespace SnazStreetVehicles;
    constexpr int Counts[]={5,5,4,1,6,8,2,3,2,2};
    constexpr int Types[]={Sedan,Hatch,SUV,Prius,Limo,AMG,Sedan,Combine,Hatch,SUV};
    static_assert(std::size(Counts)==std::size(SnazStreetMap::Lanes));
    for (int32 I=0;I<int32(std::size(Tracks));++I)
    {
        Tracks[I]=SnazStreetMap::Circuit(I);
        for (int32 J=0;J<Counts[I];++J)
        {
            auto& Car=Fleet.AddDefaulted_GetRef();
            Car.Lane=I;
            Car.Kind=(I==5 && J==1)?Bus:Types[(I*3+J)%std::size(Types)];
            Car.Paint=(I*5+J+5)%6;
            Car.Size=SnazStreetVehicles::Size(Car.Kind);
            Car.Cruise=4.3+(I%4)*.6;
            Car.Along=Tracks[I].Total()*(J+.27)/Counts[I];
            Car.Position(Tracks[I]);
        }
    }
    for (const auto& Stall:SnazStreetMap::Parking)
    {
        auto& Car=Fleet.AddDefaulted_GetRef();
        Car.Kind=Fleet.Num()%2?Sedan:Hatch;
        Car.Paint=(Fleet.Num()+2)%6;
        Car.Size=SnazStreetVehicles::Size(Car.Kind);
        Car.At=SnazRoad::World(Stall.Spot);
        Car.Unit=FRotator(0,Stall.Yaw,0).Vector();
    }
}

void FSnazStreetState::Simulate(ASnazCity& City,ASnazPawn& Pawn,double Dt,bool bActive)
{
    using namespace SnazRoad;
    const FVector Feet=Pawn.GetActorLocation();
    const bool bTransit=Destination!=INDEX_NONE;
    const FVector Sight=Pawn.Camera->GetForwardVector()*-800.;
    for (int32 I=0;I<Fleet.Num();++I)
    {
        Car& C=Fleet[I];
        if (C.Respawn>0. && I!=Driver && (C.Lane!=INDEX_NONE || FVector::Dist2D(Feet,C.At)>1300.))
            C.Respawn=FMath::Max(0.,C.Respawn-Dt);
        const bool bAway=I==Driver || C.Respawn>0.;
        if (C.Lane!=INDEX_NONE && Dt>0.)
        {
            const auto& Track=Tracks[C.Lane];
            const double ToPlayer=FVector::DotProduct(C.Unit,Feet-C.At);
            const double Lateral=FMath::Abs(FVector::CrossProduct(C.Unit,Feet-C.At).Z);
            // Her pets sit an arm's length away, so the bumper comes to rest beyond them,
            // however fast the car was. It is still close enough to steal.
            const double Halt=Pawn.bDriving ? 260. : 126.+C.Cruise*C.Cruise*100./44.;
            // Hidden traffic rolls on, so no queue is waiting at her heels when a talk ends.
            bool bWait=!bAway && C.bVisible && !Pawn.bFlying && !bTransit && Lateral<C.Size.Y*.5+(Pawn.bDriving?108.:45.) &&
                ToPlayer>0. && ToPlayer<C.Size.X*.5+Halt;
            if (!bAway && !bWait)
            {
                for (const auto& Other:Fleet)
                {
                    if (&C==&Other || Other.Respawn>0. || Other.Lane==INDEX_NONE) continue;
                    const double Clearance=(C.Size.X+Other.Size.X)*.005+.72;
                    if (Other.Lane==C.Lane)
                    {
                        double Ahead=Other.Along-C.Along;
                        if (Ahead<0.) Ahead+=Track.Total();
                        if (Ahead<Clearance) { bWait=true; break; }
                    }
                    else if (FVector::DistSquared2D(C.At,Other.At)<FMath::Square(Clearance*100.) &&
                             FVector::DotProduct(C.Unit,Other.At-C.At)>0. &&
                             (Other.Lane<C.Lane || FVector::DotProduct(Other.Unit,C.At-Other.At)<0.))
                    { bWait=true; break; }
                }
            }
            C.Speed=FMath::FInterpConstantTo(C.Speed,bWait?0.:C.Cruise,Dt,bWait?22.:6.);
            C.Along=FMath::Fmod(C.Along+Dt*C.Speed,Track.Total());
            C.Position(Track);
        }
        const double D=FVector::Dist2D(Feet,C.At);
        bool bSee=bActive && !bAway && D<3300. && C.Framed(*Pawn.Camera) && !Blocked(Pawn,C.At,C.Unit,C.Size);
        if (bSee && (Pawn.bDriving || bTransit))
        {
            const double Gap=bTransit?112.:88.;
            const FVector Front=Pawn.GetActorForwardVector()*(bTransit?170.:85.);
            if (C.Distance(Feet)<Gap || C.Distance(Feet+Front)<Gap || C.Distance(Feet-Front)<Gap) bSee=false;
        }
        if (bSee && D<740. && C.Covers(Feet+FVector(0,0,123),Sight)) bSee=false;
        // Nothing drives into being on top of her or the pets.
        if (bSee && !C.bVisible && C.Lane!=INDEX_NONE && !Pawn.bDriving && !bTransit && C.Distance(Feet)<190.) bSee=false;
        if (bSee && Pawn.bBuilding && Pawn.bCanPlace && C.Covers(Pawn.Target+FVector(0,0,50),Sight)) bSee=false;
        C.Show(City,bSee);
        if (!bSee) continue;
        Avoid(People,C.At,C.Unit,C.Size);
    }
}

void FSnazStreet::Init(ASnazController* Controller)
{
    Host=Controller;
    State=MakeShared<FSnazStreetState>();
    State->Populate();
    State->People.Init(Host->City,Host->Builder);
    for (int32 I=0;I<BusCount();++I)
    {
        const auto& Stop=SnazStreetMap::Stops[I];
        State->Signs[I]=SnazStreetVehicles::BuildPole(*Host->City,SnazRoad::World(Stop.Pole));
        State->Signs[I]->SetWorldRotation(SnazRoad::World(Stop.Road-Stop.Pole).Rotation());
        State->Signs[I]->SetVisibility(false);
    }
}

int32 FSnazStreet::Heat() const { return State ? State->Wanted.Stars : 0; }
bool FSnazStreet::Stolen() const { return State && State->Driver!=INDEX_NONE; }
FString FSnazStreet::VehicleName() const
{
    if (!Stolen()) return FString();
    const auto& Car=State->Fleet[State->Driver];
    if (Car.Kind==SnazStreetVehicles::Sedan && Car.Paint==5) return TEXT("Checker cab");
    return SnazStreetVehicles::Name(Car.Kind);
}

FString FSnazStreet::BusName(int32 Index)
{
    static const TCHAR* const Names[]={
        TEXT("Tribeca"),TEXT("Lower East Side"),TEXT("Coney Island"),TEXT("Staten Island"),
        TEXT("Queens"),TEXT("East Village"),TEXT("Midtown"),TEXT("Central Park")
    };
    static_assert(std::size(Names)==BusCount() && std::size(SnazStreetMap::Stops)==BusCount());
    return Index>=0 && Index<BusCount()?Names[Index]:TEXT("");
}

FVector FSnazStreet::BusPosition(int32 Index)
{
    if (Index<0 || Index>=BusCount()) return FVector::ZeroVector;
    return SnazRoad::World(SnazStreetMap::Landing(Index));
}

int32 FSnazStreet::NearestStop() const
{
    int32 Best=0;
    double Distance=1.e15;
    const FVector Feet=Host->Builder->GetActorLocation();
    for (int32 I=0;I<BusCount();++I)
    {
        const double D=FVector::DistSquared2D(Feet,BusPosition(I));
        if (D<Distance) { Distance=D; Best=I; }
    }
    return Best;
}

int32 FSnazStreet::BusStop() const
{
    if (!State) return 0;
    return OnBus() || Host->Screen==TEXT("Bus") ? State->Origin : NearestStop();
}
int32 FSnazStreet::BusDestination() const { return State?State->Destination:INDEX_NONE; }
bool FSnazStreet::OnBus() const { return BusDestination()!=INDEX_NONE; }
float FSnazStreet::BusProgress() const
{
    return OnBus()?float(SnazStreetRules::Progress(State->Elapsed,State->Duration)):0.f;
}

void FSnazStreet::OpenBus()
{
    ExitCar(false);
    if (Host->Shop.IsDriving()) Host->Shop.Park();
    auto& Pawn=*Host->Builder;
    bWasBuilding=Pawn.bBuilding;
    Pawn.SetBuilding(false);
    Host->bEraser=false;
    // She only walks to the stop once she has picked another one.
    State->Origin=NearestStop();
    Host->Screen=TEXT("Bus");
}

void FSnazStreet::CloseBus()
{
    if (bWasBuilding) Host->Builder->SetBuilding(true);
    bWasBuilding=false;
}

void FSnazStreet::Ride(int32 Index)
{
    using namespace SnazRoad;
    if (Index<0 || Index>=BusCount() || Index==State->Origin) return;
    auto& Pawn=*Host->Builder;
    const auto Route=BusRoute(State->Origin,Index);
    if (!Route.Total()) return;
    const FVector Size=Cars::Size(Cars::Bus);
    // No editing during transit. Preflight the entire journey before boarding
    // so a wall on a bridge never leaves either player stranded mid-ride.
    if (Pawn.Count>0)
    {
        const int32 Steps=FMath::CeilToInt(Route.Total()/.38);
        for (int32 I=0;I<=Steps;++I)
        {
            const double D=Route.Total()*I/Steps;
            if (Blocked(Pawn,World(Route.At(D)),World(Route.Facing(D))*.01,Size+FVector(36,32,0)))
            {
                Host->Notify(TEXT("A build blocks the M14. Try another stop or use the map."));
                return;
            }
        }
    }
    State->Route=Route;
    State->Duration=SnazStreetRules::TripTime(Route.Total());
    State->Elapsed=0.;
    State->Destination=Index;
    Pawn.TeleportToSpot(World(Route.At(0.)));
    Pawn.SetActorRotation(World(Route.Facing(0.)).Rotation());
    Pawn.bEnclosed=true;
    State->Body=Cars::Build(*Host->City,Cars::Bus,0,FVector::ZeroVector,true);
    State->Body->AttachToComponent(Pawn.GetRootComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Host->Screen=TEXT("Play");
}

void FSnazStreet::ExitBus(bool bArrived)
{
    if (!OnBus()) return;
    auto& Pawn=*Host->Builder;
    const int32 To=State->Destination;
    State->Destination=INDEX_NONE;
    SnazRoad::Remove(*Host->City,State->Body);
    Pawn.bEnclosed=false;
    Pawn.TeleportToSpot(bArrived?BusPosition(To):Pawn.GetActorLocation());
    State->Origin=NearestStop();
    if (bArrived) Host->Notify(FString::Printf(TEXT("M14  •  %s"),*BusName(To)));
    Host->Refresh();
}

int32 FSnazStreet::ReachableCar(bool bLimitRange) const
{
    using namespace SnazRoad;
    if (!State) return INDEX_NONE;
    const auto& Pawn=*Host->Builder;
    const FVector Feet=Pawn.GetActorLocation();
    double Best=1.e12;
    int32 Result=INDEX_NONE;
    for (int32 I=0;I<State->Fleet.Num();++I)
    {
        const auto& Car=State->Fleet[I];
        if (Car.Kind==Cars::Bus || Car.Kind==Cars::Police || Car.Respawn>0. || I==State->Driver) continue;
        const double Dist=Car.Distance(Feet);
        // A smoke/map target must still be there after walking over to it.
        if (!bLimitRange && Car.Lane!=INDEX_NONE) continue;
        if (bLimitRange && (Dist>132. || Feet.Z>60. || (!Car.bVisible && Car.Lane!=INDEX_NONE))) continue;
        if (Dist>=Best || Blocked(Pawn,Car.At,Car.Unit,Car.Size)) continue;
        if (bLimitRange)
        {
            bool bReach=true;
            const int32 Steps=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(Feet,Car.At)/32.));
            for (int32 K=1;K<=Steps && bReach;++K) bReach=Pawn.PetCanStand(FMath::Lerp(Feet,Car.At,double(K)/Steps));
            if (!bReach) continue;
        }
        Result=I;
        Best=Dist;
    }
    return Result;
}

bool FSnazStreet::Occupied(FVector Feet) const
{
    if (!State || Feet.Z>60.) return false;
    for (const auto& Car:State->Fleet)
        if (Car.bVisible && FVector::DistSquared2D(Feet,Car.At)<FMath::Square(Car.Size.X) && Car.Distance(Feet)<16.) return true;
    return false;
}

FVector FSnazStreet::NearestCar() const
{
    const int32 I=ReachableCar(false);
    if (I==INDEX_NONE) return FVector::ZeroVector;
    const auto& Car=State->Fleet[I];
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Car.Unit)*135.;
    for (double Sign : {-1.,1.})
        if (Host->Builder->PetCanStand(Car.At+Side*Sign)) return Car.At+Side*Sign;
    return Car.At;
}

SnazStreetRules::Intent FSnazStreet::Context(int32& Target) const
{
    using namespace SnazStreetRules;
    Target=INDEX_NONE;
    if (!State || Host->Screen!=TEXT("Play") || Host->bActivity || Host->Home.Active() ||
        Host->City->bOpening || !Host->City->Talking.IsNone() || OnBus()) return Intent::Idle;
    const auto& Pawn=*Host->Builder;
    if (Stolen()) return Intent::Exit;
    if (Pawn.bDriving || Pawn.bFlying || Pawn.bBuilding || !Pawn.bGrounded) return Intent::Idle;
    const FVector Feet=Pawn.GetActorLocation();
    const bool AtStop=FVector::Dist(Feet,SnazRoad::World(SnazStreetMap::Stops[NearestStop()].Pole))<=162.;
    bool NearBus=false;
    for (const auto& Car:State->Fleet)
        if (Car.Kind==SnazStreetVehicles::Bus && Car.bVisible && Car.Distance(Feet)<=132. && Feet.Z<60.) NearBus=true;
    Target=ReachableCar(true);
    const bool Parked=Target!=INDEX_NONE && State->Fleet[Target].Lane==INDEX_NONE;
    return Choose(true,false,AtStop,NearBus,Parked,Target!=INDEX_NONE);
}

FString FSnazStreet::Prompt() const
{
    using namespace SnazStreetRules;
    int32 I;
    const Intent Use=Context(I);
    if (Use==Intent::Exit) return TEXT("Leave car");
    if (Use==Intent::Transit) return TEXT("Ride M14");
    if (Use!=Intent::Take) return FString();
    return FString::Printf(TEXT("Steal %s"),SnazStreetVehicles::Name(State->Fleet[I].Kind));
}

void FSnazStreet::TakeCar(int32 Index)
{
    using namespace SnazRoad;
    auto& Car=State->Fleet[Index];
    auto& Pawn=*Host->Builder;
    auto& City=*Host->City;
    const FRotator Previous=Pawn.GetActorRotation();
    Pawn.Drive.SetVehicle(Car.Kind);
    Pawn.SetActorRotation(Car.Unit.Rotation());
    Pawn.bDriving=true;
    Pawn.bEnclosed=!Cars::IsKart(Car.Kind);
    if (!Pawn.PetCanStand(Car.At))
    {
        Pawn.bDriving=Pawn.bEnclosed=false;
        Pawn.SetActorRotation(Previous);
        Pawn.Drive.Reset();
        Host->Notify(TEXT("Give the car a little more space."));
        return;
    }
    Pawn.TeleportToSpot(Car.At);
    State->Driver=Index;
    State->Roll=State->RearRoll=0.;
    State->Wanted.Theft();
    Car.Show(City,false);
    Car.Respawn=12.;
    State->Body=Cars::Build(City,Car.Kind,Car.Paint,FVector::ZeroVector);
    State->Body->AttachToComponent(Pawn.GetRootComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    for (int32 I=0;I<4;++I) State->Tires[I]=Cars::BuildWheel(City,Car.Kind,I,*State->Body);
    Host->Notify(TEXT("Car stolen! Keep moving or ditch it to lose heat."));
}

void FSnazStreet::ExitCar(bool bCaught)
{
    if (!Stolen()) return;
    auto& Pawn=*Host->Builder;
    auto& City=*Host->City;
    Pawn.CancelMove();
    Pawn.bDriving=Pawn.bEnclosed=false;
    State->Driver=INDEX_NONE;
    for (auto& Wheel:State->Tires) SnazRoad::Remove(City,Wheel);
    SnazRoad::Remove(City,State->Body);
    State->Police.Clear(City);
    if (bCaught) Host->Notify(TEXT("Car impounded. The streets are quiet again."));
}

bool FSnazStreet::Action(FName Id,int32 Value)
{
    if (!State || !Host->Builder || !Host->City) return false;
    if (OnBus())
    {
        if (Id==TEXT("Stop") || Id==TEXT("StreetUse")) ExitBus(false);
        return true;
    }
    const bool bPlay=Host->Screen==TEXT("Play");
    const bool bAvailable=!Host->bActivity && !Host->Home.Active() && !Host->City->bOpening && Host->City->Talking.IsNone();
    if (Id==TEXT("Bus"))
    {
        if (bAvailable && (bPlay || Host->Screen==TEXT("Map"))) OpenBus();
        return true;
    }
    if (Id==TEXT("BusRide"))
    {
        if (bAvailable && Host->Screen==TEXT("Bus")) Ride(Value);
        return true;
    }
    if (Id==TEXT("StreetUse") || (Stolen() && Id==TEXT("ShopRide")))
    {
        int32 Target;
        const auto Use=Context(Target);
        if (Use==SnazStreetRules::Intent::Exit) ExitCar(false);
        else if (Use==SnazStreetRules::Intent::Transit) OpenBus();
        else if (Use==SnazStreetRules::Intent::Take) TakeCar(Target);
        return true;
    }
    if (Stolen() && (Id==TEXT("Shop") || Id==TEXT("ShopTravel") || Id==TEXT("Travel") ||
        Id==TEXT("Build") || Id==TEXT("Select") || Id==TEXT("Fly") || Id==TEXT("Join") ||
        Id==TEXT("Attraction") || Id==TEXT("Rematch") || Id==TEXT("Board") || Id==TEXT("Sideshow") ||
        Id==TEXT("PetAda") || Id==TEXT("ReplayDate") || (Id==TEXT("Talk") && !Host->Prompt.IsEmpty())))
        ExitCar(false);
    if (Id==TEXT("ReplayDate")) State->Wanted={};
    return false;
}

void FSnazStreet::Tick(float DeltaSeconds)
{
    using namespace SnazRoad;
    if (!State || !Host->Builder || !Host->City) return;
    auto& Pawn=*Host->Builder;
    auto& City=*Host->City;
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,.15f);
    const bool bActive=!City.bOpening && !Host->bActivity && City.Talking.IsNone() && Host->Screen!=TEXT("Talk") && !Host->Home.Active();
    const bool bPlay=bActive && Host->Screen==TEXT("Play");
    if (Stolen() && (!bActive || !Pawn.bDriving || Pawn.bBuilding || Pawn.bFlying)) ExitCar(false);
    if (bPlay && OnBus())
    {
        State->Elapsed+=Dt;
        const double D=State->Route.Total()*BusProgress();
        Pawn.SetActorLocationAndRotation(World(State->Route.At(D)),World(State->Route.Facing(D)).Rotation());
        const FRotator Turned(-FMath::Fmod(FMath::RadiansToDegrees(100.*D/Cars::Radius(Cars::Bus)),360.),0.,0.);
        for (USceneComponent* Tyre : State->Body->GetAttachChildren()) Tyre->SetRelativeRotation(Turned);
        if (State->Elapsed>=State->Duration) ExitBus(true);
        else Avoid(State->People,Pawn.GetActorLocation(),Pawn.GetActorForwardVector(),Cars::Size(Cars::Bus));
    }
    if (bPlay && Heat()>0)
    {
        const bool bTrick=Pawn.Drive.SpinSpeed()>60. || Pawn.Drive.Slip()>.35;
        const double Previous=State->Wanted.Stopped;
        if (State->Wanted.Step(Dt,Stolen(),Pawn.StreetSpeed(),bTrick)) ExitCar(true);
        else if (Previous<=0. && State->Wanted.Stopped>0.)
            Host->Notify(TEXT("Police closing in! Drive or leave the car."));
    }
    if (bPlay && Stolen())
    {
        const auto& Car=State->Fleet[State->Driver];
        const double Roll=FMath::RadiansToDegrees(Dt/Cars::Radius(Car.Kind));
        State->Roll=FMath::Fmod(State->Roll-Pawn.StreetSpeed()*Roll,360.);
        State->RearRoll=FMath::Fmod(State->RearRoll-(Pawn.StreetSpeed()+Pawn.Drive.SpinSpeed())*Roll,360.);
        const double Steer=FMath::Clamp(.09*Pawn.Drive.YawRate()-.45*Pawn.Drive.SlipAngle(),-31.,31.);
        for (int32 I=0;I<4;++I)
            State->Tires[I]->SetRelativeRotation(FRotator(I<2?State->Roll:State->RearRoll,I<2?Steer:0.,0.));
        Avoid(State->People,Pawn.GetActorLocation(),Pawn.GetActorForwardVector(),Car.Size);
        State->Police.Tick(City,Pawn,State->Wanted,State->People,State->Fleet);
    }
    State->Simulate(City,Pawn,bPlay?Dt:0.,bActive);
    for (int32 I=0;I<BusCount();++I)
    {
        const FVector At=World(Stops[I].Pole);
        State->Signs[I]->SetVisibility(bActive && FVector::DistSquared2D(Pawn.GetActorLocation(),At)<FMath::Square(3300.) &&
            !Pawn.StreetBlocked(At,32,260));
    }
    State->People.Tick(Dt);
}
