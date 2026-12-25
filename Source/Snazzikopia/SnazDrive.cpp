#include "SnazDrive.h"
#include "SnazCity.h"
#include "SnazStreetVehicles.h"
#include "Components/PrimitiveComponent.h"

void FSnazDrive::Reset()
{
    Body={};
    bActive=bTracing=bOnGround=false;
    SmokeDelay=0.;
}

void FSnazDrive::SetVehicle(int32 Kind)
{
    Reset();
    if (Kind<0 || Kind>=SnazStreetVehicles::Count) Kind=SnazStreetVehicles::Prius;
    const FVector Size=SnazStreetVehicles::Size(Kind);
    Hull.Configure(Size.X,Size.Y,Size.Z);
    const FVector Front=SnazStreetVehicles::Axle(Kind,0);
    const FVector Rear=SnazStreetVehicles::Axle(Kind,2);
    Wheelbase=FMath::Abs(Front.X-Rear.X);
    RearX=Rear.X;
    HalfTrack=FMath::Abs(Rear.Y);
}

FString FSnazDrive::Status() const
{
    switch (Body.Action)
    {
    case SnazDriveModel::Trick::Burnout: return TEXT("Burnout");
    case SnazDriveModel::Trick::Donut: return TEXT("Donut");
    case SnazDriveModel::Trick::Drift: return TEXT("Drift");
    default: return FString();
    }
}

double FSnazDrive::Step(float Dt, FVector Direction, FVector2D MoveInput, bool bRunning,
                        bool bHandbrake, bool bFollowing, double Yaw, FVector& Motion)
{
    // Rolling off a built platform must not steer or leave rubber in mid-air.
    if (bActive && !bOnGround) return Yaw;
    bActive=true;
    SnazDriveModel::Vec V{Motion.X,Motion.Y};
    const SnazDriveModel::Input Input{{Direction.X,Direction.Y},{MoveInput.X,MoveInput.Y},
                                       bRunning,bHandbrake,bFollowing};
    Heading=Body.Step(Dt,Input,Yaw,V,Wheelbase);
    Motion.X=V.X;
    Motion.Y=V.Y;
    return Heading;
}

void FSnazDrive::Resolve(float Dt, FVector Previous, FVector Feet, FVector& Motion, bool bGrounded)
{
    SnazDriveModel::Vec V{Motion.X,Motion.Y};
    Body.Resolve(V,{Feet.X-Previous.X,Feet.Y-Previous.Y},Dt);
    Motion.X=V.X;
    Motion.Y=V.Y;
    LastFeet=Feet;
    bOnGround=bGrounded;
    if (!bGrounded)
    {
        Body={};
        bTracing=false;
    }
}

namespace SnazDriveArt
{
    // Every stamp or puff is one small, non-shadowing mesh. No timers, actors,
    // decals, external textures or collision are needed for the tire effects.
    static USceneComponent* Make(ASnazCity& City,bool bSmoke)
    {
        TArray<FSnazPart> Parts;
        if (bSmoke)
        {
            // Three irregular ice-grey lobes, lit by the existing street lamps.
            auto Lobe=[&](double X,double Y,double Z,double Diameter,FColor Color)
            {
                Parts.Emplace(FVector(X,Y,Z),FVector(Diameter,Diameter*.91,Diameter*.83),Color);
                Parts.Last().Shape=1;
            };
            Lobe(-.16,.06,.15,.72,FColor(199,207,226));
            Lobe(.21,-.1,.04,.59,FColor(155,172,193));
            Lobe(.14,.19,.32,.41,FColor(224,224,232));
        }
        else
        {
            // One solid stripe per wheel keeps snow from showing through
            // the middle as old sections narrow on a repeated donut.
            Parts.Emplace(FVector::ZeroVector,FVector(1.,.83,.35),FColor(42,42,61));
        }
        auto* Mesh=CastChecked<UPrimitiveComponent>(City.Prop(Parts,FVector::ZeroVector));
        Mesh->SetCastShadow(false);
        return Mesh;
    }
}

void FSnazDrive::Puff(ASnazCity& City,FVector At,FVector Way,int32 Count)
{
    for (int32 I=0; I<Count; ++I)
    {
        auto& Puff=Puffs[NextPuff];
        NextPuff=(NextPuff+1)%PuffCount;
        if (!Puff.Mesh.IsValid()) Puff.Mesh=SnazDriveArt::Make(City,true);
        const FVector Out=Way.IsNearlyZero() ? FRotator(0.,I*360./Count+Random.FRandRange(-20.f,20.f),0.).Vector()
            : FRotator(0.,Way.Rotation().Yaw+Random.FRandRange(-38.f,38.f),0.).Vector();
        Puff.Age=0.;
        Puff.Lifetime=Random.FRandRange(.26f,.38f);
        Puff.Width=Random.FRandRange(22.f,34.f);
        Puff.Origin=At+Out*Random.FRandRange(16.f,30.f)+FVector(0.,0.,5.);
        Puff.Velocity=Out*Random.FRandRange(95.f,175.f)+FVector(0.,0.,Random.FRandRange(30.f,70.f));
        Puff.Mesh->SetWorldTransform(FTransform(FRotator(0.,Random.FRandRange(0.f,360.f),0.),Puff.Origin,FVector(Puff.Width*.36)));
        Puff.Mesh->SetVisibility(true);
    }
}

void FSnazDrive::Tick(ASnazCity* City,float DeltaSeconds,bool bDriving)
{
    if (!bDriving && bActive) Reset();
    if (!IsValid(City) || DeltaSeconds<=0.f) return;
    const double Dt=DeltaSeconds;
    for (auto& Puff : Puffs)
    {
        if (Puff.Lifetime<=0. || !Puff.Mesh.IsValid()) continue;
        Puff.Age+=Dt;
        if (Puff.Age>=Puff.Lifetime)
        {
            Puff.Mesh->SetVisibility(false);
            Puff.Lifetime=0.;
            continue;
        }
        const double T=Puff.Age/Puff.Lifetime;
        const double Size=Puff.Width*(.36+1.14*T)*(1.-FMath::SmoothStep(.45,1.,T));
        Puff.Mesh->SetWorldLocation(Puff.Origin+Puff.Velocity*Puff.Age);
        Puff.Mesh->SetWorldScale3D(FVector(FMath::Max(.01,Size)));
    }
    for (auto& Track : Tracks)
    {
        if (Track.Lifetime<=0. || !Track.Mesh.IsValid()) continue;
        Track.Age+=Dt;
        if (Track.Age>=Track.Lifetime)
        {
            Track.Mesh->SetVisibility(false);
            Track.Lifetime=0.;
        }
        else if (Track.Age>Track.Lifetime-.8)
        {
            const double Width=Track.Width*(Track.Lifetime-Track.Age)/.8;
            Track.Mesh->SetWorldScale3D(FVector(Track.Length,FMath::Max(.01,Width),1.));
        }
    }
    if (bActive && bOnGround && Body.Slip>.22) Effects(*City,FMath::Min(.15,Dt));
    else
    {
        bTracing=false;
        SmokeDelay=0.;
        // Rolling along, the back wheels only press a pattern into the snow.
        if (!bActive || !bOnGround) return;
        const FVector Forward=FRotator(0.,Heading,0.).Vector(), Right(-Forward.Y,Forward.X,0.);
        for (int32 I=0; I<2; ++I)
        {
            const FVector Patch=LastFeet+Forward*RearX+Right*((I?1.:-1.)*HalfTrack);
            if (FVector::DistSquared2D(Patch,Tire[I])<1600.) continue;
            City->Stamp(ETrack::Tyre,Patch,Heading,I==0);
            Tire[I]=Patch;
        }
    }
}

void FSnazDrive::Effects(ASnazCity& City,double Dt)
{
    const FVector Forward=FRotator(0.,Heading,0.).Vector();
    const FVector Right(-Forward.Y,Forward.X,0.);
    const FVector Axle=LastFeet+Forward*RearX;
    SmokeDelay-=Dt;
    const bool bSmoke=SmokeDelay<=0.;
    if (bSmoke) SmokeDelay=.138-.076*Body.Slip;

    for (int32 I=0; I<2; ++I)
    {
        const double Side=I?1.:-1.;
        const FVector Patch=Axle+Right*(Side*HalfTrack);
        const FVector Chord=Patch-Tire[I];
        const double Length=Chord.Size2D();
        const bool bMark=bTracing && Length>=29. && Length<220. && FMath::Abs(Chord.Z)<5.;
        const bool bScorch=!bTracing && Body.Action==SnazDriveModel::Trick::Burnout;
        if ((bMark || bScorch) && City.IsLand(Patch))
        {
            auto& Track=Tracks[NextTrack];
            NextTrack=(NextTrack+1)%TrackCount;
            if (!Track.Mesh.IsValid()) Track.Mesh=SnazDriveArt::Make(City,false);
            Track.Lifetime=2.9;
            Track.Age=0.;
            Track.Width=FMath::Clamp(HalfTrack*.27,9.,21.)*(.6+.4*Body.Slip);
            // Overlap the outside corners of adjoining chords on tight turns.
            Track.Length=bScorch?28.:Length+Track.Width*.42;
            const FVector Point=(bScorch?Patch:(Tire[I]+Patch)*.5)+FVector(0.,0.,3.6);
            const FRotator Angle=(bScorch?Forward:Chord).Rotation();
            Track.Mesh->SetWorldTransform(FTransform(Angle,Point,FVector(Track.Length,Track.Width,1.)));
            Track.Mesh->SetVisibility(true);
        }
        if (!bTracing || Length>=29.) Tire[I]=Patch;
        if (!bSmoke) continue;
        auto& Puff=Puffs[NextPuff];
        NextPuff=(NextPuff+1)%PuffCount;
        if (!Puff.Mesh.IsValid()) Puff.Mesh=SnazDriveArt::Make(City,true);
        Puff.Age=0.;
        Puff.Lifetime=.33+.16*Body.Slip;
        Puff.Width=Random.FRandRange(29.f,43.f)*(.58+.63*Body.Slip);
        Puff.Origin=Patch-Forward*12.+FVector(0.,0.,9.);
        Puff.Velocity=Right*(Side*Random.FRandRange(25.f,65.f))-Forward*Random.FRandRange(50.f,90.f)
                     +FVector(0.,0.,Random.FRandRange(55.f,100.f));
        Puff.Mesh->SetWorldTransform(FTransform(FRotator(0.,Heading,0.),Puff.Origin,FVector(Puff.Width*.36)));
        Puff.Mesh->SetVisibility(true);
    }
    bTracing=true;
}
