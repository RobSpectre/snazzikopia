#include "SnazTracks.h"
#include "SnazCity.h"
#include "SnazHome.h"
#include "SnazMeshBatch.h"
#include "SnazPawn.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

// One small flat mesh per kind of print, and a fixed number of copies of each.
// A new print moves the oldest copy, so walking all night costs what the first
// minute did. The mesh colours fake a dent: a bright lip on the far side, a
// shaded wall and a flat floor.
struct FSnazTracks
{
    struct FBed
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
        SnazTracks::Ring Ring;
        TArray<FTransform> At;
    };
    FBed Beds[SnazTracks::Kinds][2]; // on snow, on sand
    FTimerHandle Timer;

    static constexpr double Ground=1.6; // above the paving in front of her home

    // An oval pressed into the snow. Angle is its turn in degrees.
    static void Press(SnazData::FBatch& Batch,FVector2D Middle,FVector2D Half,double Angle,bool bSand,bool bBig)
    {
        const FColor Lip=bSand?FColor(250,224,178):FColor(238,244,255);
        const FColor Wall=bSand?FColor(190,142,102):FColor(150,170,204);
        const FColor Floor=bSand?FColor(208,166,124):FColor(174,193,221);
        const int32 Around=bBig?14:8, Start=Batch.Vertices.Num();
        const FVector2D X(FMath::Cos(FMath::DegreesToRadians(Angle)),FMath::Sin(FMath::DegreesToRadians(Angle)));
        const double Rim=bBig?3.2:1.1, Slope=bBig?5.:1.8;
        auto Ring=[&](double Grow,double Lean,double Height,FColor Color)
        {
            for (int32 I=0; I<Around; ++I)
            {
                const double U=2.*UE_DOUBLE_PI*I/Around;
                const FVector2D Out(FMath::Cos(U),FMath::Sin(U));
                const FVector2D Edge((Half.X+Grow)*Out.X,(Half.Y+Grow)*Out.Y);
                const FVector2D Way=(X*Out.X+FVector2D(-X.Y,X.X)*Out.Y)*Lean;
                const FVector2D At=Middle+X*Edge.X+FVector2D(-X.Y,X.X)*Edge.Y;
                Batch.Emit(FVector(At,Height),FVector(Way,1.),FVector(X,0.),Color,false);
            }
        };
        // The floor lies highest, so where two ovals meet they become one dent.
        const int32 Rings=bBig?4:3;
        if (bBig) Ring(Rim*2.,.5,.1,bSand?FColor(242,206,158):FColor(222,232,247));
        Ring(Rim,bBig?.2:.4,.3,Lip);
        Ring(0.,-1.1,.6,Wall);
        Ring(-FMath::Min(Slope,.6*Half.GetMin()),-.15,.9,Floor);
        for (int32 J=0; J+1<Rings; ++J) for (int32 I=0; I<Around; ++I)
        {
            const int32 K=(I+1)%Around, A=Start+J*Around, B=A+Around;
            for (int32 T : {A+I,B+I,B+K,A+I,B+K,A+K}) Batch.Indices.Add(T);
        }
        const int32 Last=Start+(Rings-1)*Around;
        for (int32 I=1; I+1<Around; ++I) for (int32 T : {Last,Last+I+1,Last+I}) Batch.Indices.Add(T);
    }

    static void Shape(SnazData::FBatch& Batch,ETrack Kind,bool bSand)
    {
        switch (Kind)
        {
        case ETrack::Boot:
            // A left boot. The sole turns out a little and the heel is square.
            Press(Batch,{4.5,-.6},{8.6,5.2},-6.,bSand,false);
            Press(Batch,{-9.5,.2},{4.2,3.7},0.,bSand,false);
            break;
        case ETrack::Paw:
            Press(Batch,{-1.4,0.},{2.9,3.4},0.,bSand,false);
            for (int32 I=0; I<4; ++I)
                Press(Batch,{I%3?4.6:2.9,(I-1.5)*2.7},{1.7,1.15},(I-1.5)*14.,bSand,false);
            break;
        case ETrack::Snake:
            // Half a wave. The next one bends the other way.
            for (int32 I=-1; I<=1; ++I)
                Press(Batch,{I*11.,I?-1.8:3.6},{7.6,2.9},I*-34.,bSand,false);
            break;
        case ETrack::Tyre:
            for (int32 I=0; I<4; ++I) for (int32 Side : {-1,1})
                Press(Batch,{I*10.-15.,Side*3.6},{4.4,1.5},Side*38.,bSand,false);
            break;
        }
    }

    static UInstancedStaticMeshComponent* Bed(ASnazCity& City,UMaterialInterface* Paint,const SnazData::FBatch& Batch)
    {
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(&City);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetupAttachment(City.GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->bReceivesDecals=false;
        const SnazMesh::FGeometry* Lod=&Batch;
        Mesh->SetStaticMesh(SnazMesh::Finish(SnazMesh::Cook(MakeArrayView(&Lod,1)),Paint));
        return Mesh;
    }

    // The right-hand print is a turned copy, never a mirrored one: the paint is
    // one-sided, and a copy with a negative scale is not drawn at all.
    static FTransform Print(ETrack Kind,FVector Feet,double Yaw,bool bLeft)
    {
        const double Aside=Kind==ETrack::Boot?9.:Kind==ETrack::Paw?6.5:0.;
        const FVector Right(-FMath::Sin(FMath::DegreesToRadians(Yaw)),FMath::Cos(FMath::DegreesToRadians(Yaw)),0.);
        FVector At=Feet+Right*(bLeft?-Aside:Aside);
        At.Z=Ground;
        // Toes point outwards. Half a wave turned about is the other half.
        const double Turn=bLeft?0.:Kind==ETrack::Boot?12.:Kind==ETrack::Snake?180.:0.;
        return FTransform(FRotator(0.,Yaw+Turn,0.),At);
    }

    void Age(double Now)
    {
        bool bAny=false;
        for (auto& Pair : Beds) for (auto& Bed : Pair)
        {
            if (!Bed.Mesh.IsValid()) continue;
            Bed.Ring.Age(Now,[&](int32 Slot,double Size)
            {
                FTransform At=Bed.At[Slot];
                At.SetScale3D(At.GetScale3D()*FMath::Max(Size,.001));
                Bed.Mesh->UpdateInstanceTransform(Slot,At,false,false,true);
            });
            bAny|=Bed.Ring.Live>0;
        }
        if (!bAny) if (const auto* City=Owner.Get()) City->GetWorldTimerManager().ClearTimer(Timer);
    }
    TWeakObjectPtr<ASnazCity> Owner;
    TWeakObjectPtr<UMaterialInterface> Paint;
};

bool ASnazCity::Soft(FVector Feet) const
{
    return IsLand(Feet) && !SnazTracks::Hardened(Feet.Y*.01,-Feet.X*.01);
}

void ASnazCity::Stamp(ETrack Kind, FVector Feet, double Yaw, bool bLeft)
{
    if (Feet.ContainsNaN() || Feet.Z>5. || !Soft(Feet) || !GetWorld()) return;
    // Prints would hide the grid while somebody builds.
    if (Hero && Hero->bBuilding && SnazTracks::Inside(SnazTracks::Lot,Feet.Y*.01,-Feet.X*.01)) return;
    if (!Prints) Prints=MakeShared<FSnazTracks>();
    Prints->Owner=this;
    const bool bSand=SnazTracks::OnSand(Feet.Y*.01,-Feet.X*.01);
    auto& Bed=Prints->Beds[int32(Kind)][bSand];
    const FTransform At=FSnazTracks::Print(Kind,Feet,Yaw,bLeft);
    if (!Bed.Mesh.IsValid())
    {
        SnazData::FBatch Batch;
        FSnazTracks::Shape(Batch,Kind,bSand);
        auto* Mesh=FSnazTracks::Bed(*this,Paint,Batch);
        Bed.Ring={};
        Bed.Ring.Size=SnazTracks::Slots[int32(Kind)];
        Bed.At.Init(FTransform(FQuat::Identity,At.GetLocation(),FVector(.001)),Bed.Ring.Size);
        Mesh->AddInstances(Bed.At,false);
        Mesh->RegisterComponent();
        Bed.Mesh=Mesh;
    }
    const int32 Slot=Bed.Ring.Stamp(GetWorld()->GetTimeSeconds());
    Bed.At[Slot]=At;
    Bed.Mesh->UpdateInstanceTransform(Slot,At,false,false,true);
    auto& Timers=GetWorldTimerManager();
    if (!Timers.IsTimerActive(Prints->Timer))
        Timers.SetTimer(Prints->Timer,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            if (Prints && GetWorld()) Prints->Age(GetWorld()->GetTimeSeconds());
        }),SnazTracks::Pass,true);
}

// The trails and the snow angels that are there before she arrives. They never
// change, so they are part of the ground.
void SnazTracks::Lay(ASnazCity& City,UMaterialInterface* Paint)
{
    for (ETrack Kind : {ETrack::Boot,ETrack::Paw})
    {
        SnazData::FBatch Batch;
        FSnazTracks::Shape(Batch,Kind,false);
        auto* Mesh=FSnazTracks::Bed(City,Paint,Batch);
        Mesh->SetMobility(EComponentMobility::Static);
        FRandomStream RNG(2412);
        for (const Trail& T : Trails)
        {
            if (T.Kind!=Kind) continue;
            const FVector From(-T.South*100.,T.East*100.,0.), Way(-T.ToSouth*100.-From.X,T.ToEast*100.-From.Y,0.);
            const double Stride=Kind==ETrack::Boot?56.:23., Long=Way.Size();
            const int32 Steps=FMath::RoundToInt(Long/Stride);
            const FVector Side(-Way.Y/Long,Way.X/Long,0.);
            for (int32 I=0; I<=Steps; ++I)
            {
                const double Along=double(I)/Steps;
                const FVector At=From+Way*Along+Side*(16.*FMath::Sin(Along*5.+T.East)+RNG.FRandRange(-1.5,1.5));
                if (City.Soft(At))
                    Mesh->AddInstance(FSnazTracks::Print(Kind,At,Way.Rotation().Yaw+RNG.FRandRange(-7.,7.),I%2==0));
            }
        }
        Mesh->RegisterComponent();
    }

    // Four snow angels in Central Park. Local X runs up the picture.
    SnazData::FBatch Batch;
    struct FOval { double X, Y, Long, Wide, Turn; };
    auto Angel=[&](double East,double South,double Turn,double Size,TConstArrayView<FOval> Ovals)
    {
        const FRotator Facing(0.,-45.+Turn,0.);
        for (const FOval& O : Ovals)
        {
            const FVector At=FVector(-South*100.,East*100.,0.)+Facing.RotateVector(FVector(O.X,O.Y,0.))*Size;
            FSnazTracks::Press(Batch,FVector2D(At),FVector2D(O.Long,O.Wide)*.5*Size,Facing.Yaw+O.Turn,false,true);
        }
    };
    // Each limb was swept back and forth, so it left a fan.
    static const FOval Cat[]={{0,0,50,30,0},{37,0,28,33,0},{53,-11,17,9,-18},{53,11,17,9,18},
        {17,-27,34,13,-62},{12,-26,34,13,-84},{17,27,34,13,62},{12,26,34,13,84},
        {-26,-15,30,12,-152},{-26,15,30,12,152},{-37,24,30,9,120},{-34,45,26,9,62}};
    static const FOval Dog[]={{0,0,66,46,0},{50,0,40,42,0},{44,-29,32,17,-98},{44,29,32,17,98},
        {17,-37,40,17,-58},{9,-38,40,17,-82},{17,37,40,17,58},{9,38,40,17,82},
        {-37,-19,34,17,-155},{-37,19,34,17,155},{-46,-7,30,11,-160},{-49,0,30,11,180},{-46,7,30,11,160}};
    static const FOval Goblin[]={{0,0,38,27,0},{29,0,25,27,0},{33,-22,27,9,-106},{33,22,27,9,106},
        {10,-25,30,12,-64},{5,-25,30,12,-88},{10,25,30,12,64},{5,25,30,12,88},
        {-26,-12,30,12,-158},{-29,-5,30,12,-172},{-26,12,30,12,158},{-29,5,30,12,172},
        // His hat landed on its own.
        {66,34,13,46,24},{79,40,28,24,24},{94,47,20,12,24}};
    TArray<FOval> Snake;
    for (int32 I=0; I<19; ++I)
    {
        const double T=I*.72;
        Snake.Add({-165.+I*17.,20.*FMath::Sin(T),24.,12.,FMath::RadiansToDegrees(FMath::Atan2(20.*.72*FMath::Cos(T),17.))});
    }
    Snake.Add({160,20.*FMath::Sin(18*.72)+4,22,18,10});
    Angel(-9.6,-56.,14.,1.,Cat);
    Angel(-3.,-56.2,-12.,1.,Dog);
    Angel(-15.2,-52.6,84.,1.,Snake);
    Angel(-12.4,-53.9,-4.,1.1,Goblin);
    const SnazMesh::FGeometry* Lod=&Batch;
    auto* Mesh=NewObject<UStaticMeshComponent>(&City);
    Mesh->SetupAttachment(City.GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Static);
    Mesh->SetRelativeLocation(FVector(0.,0.,.9));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->bReceivesDecals=false;
    Mesh->SetStaticMesh(SnazMesh::Finish(SnazMesh::Cook(MakeArrayView(&Lod,1)),Paint));
    Mesh->RegisterComponent();
}
