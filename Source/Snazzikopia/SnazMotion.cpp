#include "SnazMotion.h"
#include "SnazController.h"
#include "SnazMeshBatch.h"
#include "SnazHome.h"
#include "SnazPawn.h"
#include "SnazPerformance.h"
#include "SnazStreetLife.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"

namespace SnazRail
{
    FVector Along(const TArray<FVector>& Points,const TArray<double>& Arc,double S)
    {
        if (Points.Num()<2 || Arc.Num()!=Points.Num()+1 || Arc.Last()<=0.) return FVector::ZeroVector;
        S=FMath::Fmod(S,Arc.Last());
        if (S<0.) S+=Arc.Last();
        const int32 I=SegmentAt(Arc,S);
        const double Fraction=(S-Arc[I])/FMath::Max(.0001,Arc[I+1]-Arc[I]);
        return Points[I]+(Points[(I+1)%Points.Num()]-Points[I])*Fraction;
    }

    TSharedPtr<FSnazVoyage> Chart(const TSharedPtr<FJsonObject>& Group)
    {
        const TArray<TSharedPtr<FJsonValue>> *Line=nullptr, *Waits=nullptr;
        double Speed=1.;
        if (!Group.IsValid() || !Group->TryGetArrayField(TEXT("path"),Line)) return nullptr;
        Group->TryGetNumberField(TEXT("speed"),Speed);
        auto Voyage=MakeShared<FSnazVoyage>();
        std::vector<SnazVoyage::Spot> Points;
        for (const auto& P : *Line)
        {
            const FVector At=SnazData::Point(P->AsArray());
            Points.push_back({At.X,At.Y});
        }
        if (!Voyage->Route.Set(std::move(Points),Speed*100.)) return nullptr;
        if (Group->TryGetArrayField(TEXT("waits"),Waits))
            for (int32 I=0; I<Waits->Num() && I<Line->Num(); ++I)
                if (const double Wait=(*Waits)[I]->AsNumber(); Wait>0.) Voyage->Route.Calls.push_back({Voyage->Route.Arc[I],Wait});
        bool bRails=false;
        Group->TryGetBoolField(TEXT("rails"),bRails);
        Voyage->bAfloat=!bRails;
        return Voyage;
    }
}

FVector ASnazCity::PointOnTrack(double Distance) const
{
    return SnazRail::Along(Track,Arc,Distance);
}

FVector ASnazCity::SeatAt(int32 Index) const
{
    const auto& Entry=Attractions[Index];
    const auto* Hub=Pivots.FindRef(Entry.Group);
    return Hub?Hub->GetComponentTransform().TransformPosition(Entry.SeatOffset):Entry.Position;
}

// Position and heading along the line. Afloat it also rises four centimetres
// and falls again, rolls slowly and nods. Built with the bow to the east.
static void Sail(const FSnazVoyage& Voyage,USceneComponent& Hub,double Level,double Clock)
{
    const double S=Voyage.Route.Travelled(Clock);
    const auto At=Voyage.Route.On(S);
    FVector Spot(At.North,At.East,Level);
    FQuat Facing=FQuat::Identity;
    if (Voyage.bAfloat)
    {
        Spot.Z+=4.*FMath::Sin(Clock*1.9);
        Facing=FQuat(FVector::UpVector,Voyage.Route.Heading(S)-HALF_PI)*
            FQuat(FVector::RightVector,.021*FMath::Sin(Clock*1.35+1.))*FQuat(FVector::ForwardVector,.01*FMath::Sin(Clock*1.9+.9));
    }
    Hub.SetWorldLocationAndRotation(Spot,Facing);
}

void ASnazCity::Spin(const FSpin& Motion)
{
    const double Phase=Clock*Motion.Speed;
    auto* Hub=Motion.Node;
    if (Motion.Axis==TEXT("y"))
        Hub->SetRelativeRotation(FQuat(FVector::UpVector,-Phase));
    else if (Motion.Axis==TEXT("lift"))
        Hub->SetWorldLocation(Motion.Origin+FVector(0,0,250.*(1.-FMath::Cos(Phase))));
    else if (Motion.Axis==TEXT("swing"))
        Hub->SetRelativeRotation(FQuat(FVector::ForwardVector,.785398*FMath::Sin(Phase)));
    else if (Motion.Axis==TEXT("shuttle") && Attractions.IsValidIndex(Motion.Route))
    {
        const auto& A=Attractions[Motion.Route];
        const double S=Phase*100.;
        const FVector Front=SnazRail::Along(A.Circuit,A.Arc,S+38.);
        const FVector Back=SnazRail::Along(A.Circuit,A.Arc,S-38.);
        Hub->SetWorldLocationAndRotation(SnazRail::Along(A.Circuit,A.Arc,S),
            FRotator(0,(Front-Back).Rotation().Yaw-90.,0));
    }
    else if (Motion.Axis==TEXT("path"))
    {
        if (Motion.Voyage.IsValid()) Sail(*Motion.Voyage,*Hub,Motion.Origin.Z,Clock);
    }
    else Hub->SetRelativeRotation(FQuat(FVector::ForwardVector,Phase));
}

void FSnazShore::Load(ASnazCity& City,ASnazPawn* Player,const TSharedPtr<FJsonObject>& Data)
{
    Hero=Player;
    Train=City.Pivots.FindRef(TEXT("seven"));
    if (Train.IsValid())
    {
        TArray<USceneComponent*> Parts;
        Train->GetChildrenComponents(true,Parts);
        for (const auto* Part : Parts) if (const auto* Body=Cast<UPrimitiveComponent>(Part)) Cars+=Body->Bounds.GetBox();
        if (Cars.IsValid)
        {
            // The girder right under the floor of the cars, where they stand now.
            const FVector Floor(Cars.GetCenter().X,Cars.GetCenter().Y,Cars.Min.Z-40.);
            for (int32 I=0; I<City.Slices.Num(); ++I) if (City.Slices[I].Bounds.IsInside(Floor)) Deck.Add(I);
            Cars=Cars.ShiftBy(-Train->GetComponentLocation());
        }
    }
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if (!Data->TryGetArrayField(TEXT("shore"),Rows)) return;
    for (const auto& V : *Rows)
    {
        const auto& Row=V->AsObject();
        const TArray<TSharedPtr<FJsonValue>>* At=nullptr;
        FString Kind, Mesh, Group;
        double Yaw=0., Scale=1.;
        if (!Row.IsValid() || !Row->TryGetStringField(TEXT("kind"),Kind) || !Row->TryGetStringField(TEXT("mesh"),Mesh) ||
            !Row->TryGetArrayField(TEXT("pos"),At) || At->Num()!=3) continue;
        Row->TryGetNumberField(TEXT("yaw"),Yaw);
        Row->TryGetNumberField(TEXT("scale"),Scale);
        auto* Body=City.Sculpt(FName(*Mesh),SnazData::Point(*At));
        if (!Body) continue;
        Body->SetWorldRotation(FQuat(FVector::UpVector,-Yaw));
        Body->SetWorldScale3D(FVector(Scale));
        const bool bRider=Kind==TEXT("rider"), bFloe=Kind==TEXT("floe"), bSeal=Kind==TEXT("seal");
        // Float 8 is Star in M_Snaz: soft light on the cast.
        if (!bFloe && Mesh!=TEXT("prop/ferry-hull")) Body->SetCustomPrimitiveDataFloat(8,1.f);
        if (SnazQuality::Handheld() && (bFloe || bSeal || Kind==TEXT("duck"))) Body->SetCastShadow(false);
        if (bRider)
        {
            // Built on the group's own spot, before anything has moved.
            Row->TryGetStringField(TEXT("group"),Group);
            if (auto* Hub=City.Pivots.FindRef(FName(*Group))) Body->AttachToComponent(Hub,FAttachmentTransformRules::KeepWorldTransform);
            continue;
        }
        auto& Guest=Guests.AddDefaulted_GetRef();
        Guest.Kind=FName(*Kind);
        Guest.Body=Body;
        Guest.Yaw=Guest.Turn=Yaw;
        if (bFloe) { Floe=Body; Ice=Body->GetComponentLocation(); }
        if (Kind==TEXT("duck")) Pool=Body->GetComponentLocation();
        if (bSeal)
        {
            // Whatever the floe does, they do.
            if (Floe.IsValid()) Body->AttachToComponent(Floe.Get(),FAttachmentTransformRules::KeepWorldTransform);
            Guest.Rest=Body->GetStaticMesh();
            Guest.Open=SnazMesh::Find(TEXT("prop/seal-open"));
            Guest.Shut=SnazMesh::Find(TEXT("prop/seal-shut"));
        }
        Guest.Home=Body->GetRelativeLocation();
    }
}

void FSnazShore::Tick(ASnazCity& City,float Dt)
{
    const auto* PC=Hero.IsValid() ? Cast<ASnazController>(Hero->GetController()) : nullptr;
    if (Guests.IsEmpty() || !PC || City.bOpening) return;
    Clear(City);
    const double Step=FMath::Clamp(double(Dt),0.,.1);
    Time+=Step;
    Applause-=Step;
    const bool bFree=PC->Screen==TEXT("Play") && !PC->bActivity && City.Talking.IsNone() && !City.bOnRide &&
        City.ShowTime<0.f && !PC->Home.Active() && !Hero->bFlying && !Hero->bDriving;
    // A close-up has a lens that sees far, so distance counts there as well.
    const FVector Feet=Hero->GetActorLocation();
    const auto Seen=[&](const FVector& At,double Margin)
    {
        return FVector::DistSquared2D(Feet,At)<FMath::Square(4500.) && SnazLife::InView(*Hero,At,Margin);
    };
    if (Seen(Pool,450.)) Bears(City,bFree);
    if (Seen(Ice,260.)) Seals(City,bFree,Step);
}

void FSnazShore::Clear(const ASnazCity& City)
{
    if (!Train.IsValid() || !Cars.IsValid) return;
    const FVector Feet=Hero->GetActorLocation(), At=Train->GetComponentLocation();
    bool bHides=false;
    if (Hero->Camera && !City.bOnRide && FVector::DistSquared2D(Feet,At)<FMath::Square(4000.))
    {
        // As in SnazCutaway.cpp: rays towards the lens from her face, her belt
        // and her knees, and a little more room to come back than to go.
        const bool bFlat=Hero->Camera->ProjectionMode==ECameraProjectionMode::Orthographic;
        const FVector Way=bFlat ? -Hero->Camera->GetForwardVector()*7000. : Hero->Camera->GetComponentLocation()-Feet-FVector(0,0,98);
        const FBox Now=Cars.ShiftBy(At).ExpandBy(bAside ? 60. : 25.);
        for (const double Up : {158.,98.,40.})
        {
            const FVector From=Feet+FVector(0.,0.,Up);
            bHides|=!Now.IsInside(From) && FMath::LineBoxIntersection(Now,From,From+Way,Way);
        }
        // On her own lot the whole floor counts, since she may build on any of it.
        constexpr double MinX=FSnazHome::MinX*100.,MaxX=FSnazHome::MaxX*100.+100.,MinY=FSnazHome::MinY*100.,MaxY=FSnazHome::MaxY*100.+100.;
        const double Edge=bAside ? 220. : 60.;
        if (Feet.X>MinX-Edge && Feet.X<MaxX+Edge && Feet.Y>MinY-Edge && Feet.Y<MaxY+Edge)
            for (int32 I=0; I<25 && !bHides; ++I)
            {
                const FVector From(FMath::Lerp(MinX,MaxX,(I%5)*.25),FMath::Lerp(MinY,MaxY,(I/5)*.25),20.);
                bHides=FMath::LineBoxIntersection(Now,From,From+Way,Way);
            }
    }
    for (const int32 I : Deck) bHides|=City.Slices.IsValidIndex(I) && City.Slices[I].bCut;
    if (bHides==bAside) return;
    bAside=bHides;
    Train->SetVisibility(!bHides,true);
}

void FSnazShore::Bears(ASnazCity& City,bool bFree)
{
    const double Beat=FMath::Fmod(Time,5.6);
    const auto Smooth=[](double F){ F=FMath::Clamp(F,0.,1.); return F*F*(3.-2.*F); };
    for (auto& Guest : Guests)
    {
        auto* Body=Guest.Body.Get();
        if (!Body) continue;
        // Lean and Step are forwards, in radians and centimetres.
        double Lean=0., Step=0., Hop=0., Turn=0.;
        if (Guest.Kind==TEXT("toe"))
        {
            // Closer, closer, contact, and back where he started.
            if (Beat<2.)
            {
                const double Nerve=Smooth(Beat/2.);
                Lean=.13*Nerve; Step=13.*Nerve;
                Turn=.014*Nerve*FMath::Sin(Time*37.);
            }
            else if (Beat<2.45)
            {
                const double F=(Beat-2.)/.45;
                Lean=FMath::Lerp(.13,-.15,F); Step=FMath::Lerp(13.,-16.,F); Hop=112.*F*(1.-F);
            }
            else
            {
                const double Calm=Smooth((Beat-2.9)/1.4);
                Lean=-.15*(1.-Calm); Step=-16.*(1.-Calm);
                Turn=.03*(1.-Calm)*FMath::Sin(Time*43.);
            }
        }
        else if (Guest.Kind==TEXT("host"))
        {
            // Please. He insists. Twice per attempt.
            const double Bow=FMath::Sin(PI*Smooth((Beat-3.3)/1.5));
            Lean=.17*Bow; Turn=.1*Bow+.02*FMath::Sin(Time*1.7);
        }
        else if (Guest.Kind==TEXT("towel"))
        {
            // He turns away when it gets to the hop, and shivers in bursts.
            Turn=-.3*Smooth((Beat-1.8)/.4)*(1.-Smooth((Beat-3.6)/1.));
            Turn+=.018*FMath::Sin(Time*47.)*FMath::Max(0.,FMath::Sin(Time*1.3));
            Lean=.03*FMath::Sin(Time*.9);
        }
        else if (Guest.Kind==TEXT("duck"))
        {
            // Laps.
            const double A=Time*.5;
            Body->SetWorldLocationAndRotation(Guest.Home+FVector(38.*FMath::Cos(A),38.*FMath::Sin(A),1.2*FMath::Sin(Time*2.6)),
                FQuat(FVector::UpVector,A-HALF_PI)*FQuat(FVector::ForwardVector,.05*FMath::Sin(Time*2.1)));
            continue;
        }
        else continue;
        const FQuat Facing(FVector::UpVector,-Guest.Yaw-Turn);
        Body->SetWorldLocationAndRotation(Guest.Home+Facing.RotateVector(FVector(-Step,0.,0.))+FVector(0.,0.,Hop),
            Facing*FQuat(FVector::RightVector,-Lean));
    }
    // Said once a session, when the ticket line is free.
    const auto* PC=Cast<ASnazController>(Hero->GetController());
    if (Heard>1 || !bFree || !PC || !PC->Toast.IsEmpty()) return;
    if (Heard==0 && FVector::DistSquared2D(Hero->GetActorLocation(),Pool)<FMath::Square(480.))
    {
        City.Notify(TEXT("Bear    /    After you."));
        Dared=Time;
        ++Heard;
    }
    else if (Heard==1 && Time>Dared+1.)
    {
        City.Notify(TEXT("Other bear    /    No, no. After you."));
        ++Heard;
    }
}

void FSnazShore::Seals(ASnazCity& City,bool bFree,double Dt)
{
    const FVector Feet=Hero->GetActorLocation();
    const bool bNear=FVector::DistSquared2D(Feet,Ice)<FMath::Square(650.);
    if (Clapping>=0. && (Clapping+=Dt)>3.4)
    {
        Clapping=-1.;
        Applause=20.;
    }
    if (Clapping<0. && Applause<=0. && bNear && bFree) Clapping=0.;
    if (Floe.IsValid())
        Floe->SetWorldLocationAndRotation(Ice+FVector(0.,0.,2.5*FMath::Sin(Time*1.3)),
            FQuat(FVector::RightVector,.014*FMath::Sin(Time*1.1))*FQuat(FVector::ForwardVector,.018*FMath::Sin(Time*.9+1.)));
    int32 Place=0;
    for (auto& Guest : Guests)
    {
        auto* Body=Guest.Body.Get();
        if (Guest.Kind!=TEXT("seal") || !Body) continue;
        // The small one starts late and claps faster to catch up.
        const double Beat=Clapping<0. ? -1. : (Clapping-.45*Place)*(1.+.22*Place);
        const bool bUp=Beat>=0. && Clapping<3.2;
        UStaticMesh* Pose=!bUp ? Guest.Rest : SnazVoyage::Clapped(Beat) ? Guest.Shut : Guest.Open;
        if (Pose && Body->GetStaticMesh()!=Pose)
        {
            Body->SetStaticMesh(Pose);
            if (Pose==Guest.Shut && bFree) City.Sound(TEXT("step"),1.35f+.4f*Place,.6f,.16f);
        }
        // They follow her with their noses, without turning their backs on the audience.
        double Turn=Guest.Yaw;
        if (bNear)
        {
            const FVector Way=Feet-Body->GetComponentLocation();
            const double Wish=FMath::Atan2(Way.Y,-Way.X);
            Turn+=FMath::Clamp(FMath::UnwindRadians(Wish-Guest.Yaw),-.4,.4);
        }
        Guest.Turn+=FMath::Clamp(FMath::UnwindRadians(Turn-Guest.Turn),-2.4*Dt,2.4*Dt);
        const double Bounce=bUp ? FMath::Abs(FMath::Sin(Beat*PI/.27)) : 0.;
        Body->SetRelativeLocationAndRotation(Guest.Home+FVector(0.,0.,4.*Bounce),
            FQuat(FVector::UpVector,-Guest.Turn)*FQuat(FVector::ForwardVector,bUp ? .07*FMath::Sin(Beat*PI/.54) : .02*FMath::Sin(Time*1.2+Place)));
        ++Place;
    }
}

// The ferry must be on the water for a whole lap, bow, stern and both sides,
// and everybody else must have turned up.
bool FSnazShore::Smoke(const ASnazCity& City)
{
    const FSnazShore* Mine=City.Shore.Get();
    if (!Mine || Mine->Guests.Num()<7 || !Mine->Train.IsValid() || Mine->Deck.IsEmpty()) return false;
    for (const auto& Guest : Mine->Guests) if (!Guest.Body.IsValid()) return false;
    for (const auto& W : City.Wheels)
    {
        if (!W.Voyage.IsValid() || !W.Voyage->bAfloat) continue;
        const auto& Route=W.Voyage->Route;
        for (int32 I=0; I<200; ++I)
        {
            const auto At=Route.On(I*Route.Lap()/200.);
            const double Course=Route.Heading(I*Route.Lap()/200.);
            for (const FVector2D& Edge : {FVector2D(300.,0.),FVector2D(-300.,0.),FVector2D(230.,140.),FVector2D(230.,-140.),FVector2D(-290.,140.),FVector2D(-290.,-140.)})
            {
                const FVector2D Out=Edge.GetRotated(FMath::RadiansToDegrees(Course));
                if (City.IsLand(FVector(At.North+Out.X,At.East+Out.Y,0.))) return false;
            }
        }
        return true;
    }
    return false;
}
