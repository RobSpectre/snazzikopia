#include "SnazStreetPeople.h"

#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazStreetMap.h"
#include "SnazStreetPeopleRoutes.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "SnazStreetPeopleStyle.inl"

namespace SnazStreetPeople
{
    static FVector Point(const FWalk& Walk, int32 Mark)
    {
        const auto& P=Mark==0 ? Walk.A : Mark==1 ? Walk.Stop : Walk.B;
        return FVector(-P.South*100.,P.East*100.,1.8);
    }

    static double LookAtStop(const FWalk& Walk, double Yaw)
    {
        for (const auto& Bus : SnazStreetMap::Stops)
        {
            const FVector ToPole(Walk.Stop.South-Bus.Pole.South,Bus.Pole.East-Walk.Stop.East,0.);
            if (ToPole.SizeSquared2D()<5.) return ToPole.Rotation().Yaw;
        }
        return Yaw+(Walk.Look%2 ? 68. : -68.);
    }
}

void FSnazStreetPeople::Init(ASnazCity* City, ASnazPawn* Player)
{
    using namespace SnazStreetPeople;
    // A fresh session never inherits an old crowd or last frame's cars.
    if (Town.IsValid())
    {
        for (FWalker& W : Walkers)
        {
            for (auto& Arm : W.Arms) Town->RemoveBlock(Arm.Get());
            for (auto& Leg : W.Legs) Town->RemoveBlock(Leg.Get());
            Town->RemoveBlock(W.Head.Get());
            Town->RemoveBlock(W.Body.Get());
        }
    }
    Walkers.Reset();
    Cars.Reset();
    Time=0.;
    Town=City;
    Hero=Player;
    if (!City || !Player) return;
    FRandomStream Random(22014);
    for (const FWalk& Walk : Walks)
    {
        auto& W=Walkers.AddDefaulted_GetRef();
        W.Scale=Random.FRandRange(.885f,1.045f);
        W.Direction=Random.RandRange(0,1) ? 1 : -1;
        W.Phase=Random.FRand()*2.*UE_DOUBLE_PI;
        W.Step=W.Phase;
        const FVector Stop=Point(Walk,1);
        const FVector Begin=Point(Walk,W.Direction>0 ? 0 : 2);
        W.At=Begin+(Stop-Begin)*Random.FRandRange(.05f,.92f);
        W.Yaw=(Stop-W.At).Rotation().Yaw;
        // A few commuters are already waiting as you turn the corner.
        if (Walk.Wait>3. && Walkers.Num()%2==0)
        {
            W.At=Stop;
            W.Goal=1+W.Direction;
            W.Yaw=LookAtStop(Walk,W.Yaw);
            W.WatchYaw=W.Yaw;
            W.Pause=Walk.Wait*.75;
        }
    }
}

void FSnazStreetPeople::Avoid(FVector Center, float Radius)
{
    if (Radius>0.f) Cars.Add(FObstacle{Center,Radius});
}

bool FSnazStreetPeople::Obstructed(FVector At) const
{
    // Independent of the player's current vehicle footprint. Both the coat
    // and the pom-pom must clear the scenery and player-built structures.
    return Town->IsBlocked(At,43.f,185.f) || Hero->StreetBlocked(At,43.f,185.f);
}

void FSnazStreetPeople::Spawn(FWalker& W, int32 Index)
{
    using namespace SnazStreetPeople;
    FTailor T(Walks[Index].Look,Index);
    T.Coat();
    W.Body=Town->Prop(T.Parts,W.At);
    W.Body->SetRelativeScale3D(FVector(W.Scale));
    auto Joint=[&](FVector Pivot)
    {
        USceneComponent* Limb=Town->Prop(T.Parts,Pivot);
        Limb->AttachToComponent(W.Body.Get(),FAttachmentTransformRules::KeepRelativeTransform);
        return Limb;
    };
    T.Head();
    W.Head=Joint(FVector(0,0,108));
    for (int32 I=0;I<2;++I)
    {
        const int S=I==0 ? -1 : 1;
        T.Arm(S);
        W.Arms[I]=Joint(FVector(0,S*27,98));
        T.Leg();
        W.Legs[I]=Joint(FVector(0,S*10.5,50));
    }
}

void FSnazStreetPeople::Advance(FWalker& W, int32 Index, double Dt, FVector Feet)
{
    using namespace SnazStreetPeople;
    const FWalk& Walk=Walks[Index];
    const FVector Delta=Point(Walk,W.Goal)-W.At;
    const double Distance=Delta.Size2D();
    const FVector Heading=Delta.GetSafeNormal2D();
    const FVector ToPlayer=Feet-W.At;
    const double Range=ToPlayer.Size2D();
    const bool Driver=Hero->bDriving;
    const bool Nearby=Range<(Driver ? 375. : 225.) && ToPlayer.Z<180.;
    const bool Ahead=Nearby && FVector::DotProduct(ToPlayer,Heading)>0.;
    W.Alarm=FMath::Max(0.,W.Alarm-Dt);
    W.Pause=FMath::Max(0.,W.Pause-Dt);
    if (Nearby && Driver && Range<295. && Hero->StreetSpeed()>185.)
    {
        W.Alarm=1.35;
        W.Pause=0.;
    }

    const double TargetYaw=Heading.Rotation().Yaw;
    const bool Turn=W.Pause<=.27;
    if (Turn)
    {
        const double Gap=FMath::FindDeltaAngleDegrees(W.Yaw,TargetYaw);
        W.Yaw=FRotator::NormalizeAxis(W.Yaw+FMath::Clamp(Gap,-430.*Dt,430.*Dt));
    }
    const double Glance=Nearby ? FMath::FindDeltaAngleDegrees(W.Yaw,ToPlayer.Rotation().Yaw) :
        (W.Pause>0. ? 24.*FMath::Sin(Time*2.+W.Phase) : 0.);
    W.Look+=(FMath::Clamp(Glance,-46.,46.)-W.Look)*(1.-FMath::Exp(-Dt*5.));
    const bool Hello=Nearby && !Driver && FMath::Abs(Glance)<70. && W.Motion<.35;
    W.Greet+=((Hello ? 1. : 0.)-W.Greet)*(1.-FMath::Exp(-Dt*6.));

    double Moved=0.;
    if (W.Pause<=0. && FMath::Abs(FMath::FindDeltaAngleDegrees(W.Yaw,TargetYaw))<35.)
    {
        const double Speed=Walk.Pace*(W.Alarm>0. ? 1.58 : 1.);
        const double Step=FMath::Min(Distance,Speed*Dt);
        const FVector Candidate=W.At+Heading*Step;
        const FVector Probe=W.At+Heading*FMath::Min(Distance,Step+24.);
        bool Yield=Ahead && Range<(Driver ? 275. : 143.);
        // Look ahead for a newly built wall or a car at the curb. Keep
        // evasive steps on the walker's own strip of sidewalk.
        if (!Yield && (Obstructed(Probe) || Obstructed(Candidate))) Yield=true;
        for (const FObstacle& Car : Cars)
        {
            if (FVector::DistSquared2D(Car.Center,Probe)<FMath::Square(Car.Radius+52.) &&
                FVector::DotProduct(Car.Center-W.At,Heading)>0.)
            {
                Yield=true;
                break;
            }
        }
        if (Yield)
        {
            W.Delay+=Dt;
            if (W.Delay>(W.Alarm>0. ? .08 : .8))
            {
                W.Goal-=W.Direction;
                W.Direction=-W.Direction;
                W.Delay=0.;
            }
        }
        else
        {
            W.Delay=0.;
            Moved=Step;
            W.At=Candidate;
            if (Distance<=Step+.01)
            {
                if (W.Goal==1)
                {
                    W.Pause=Walk.Wait;
                    if (W.Pause>0.) W.WatchYaw=LookAtStop(Walk,W.Yaw);
                }
                else
                {
                    W.Pause=1.15+.28*(Index%6);
                    W.WatchYaw=W.Yaw+(Index%2 ? 44. : -44.);
                    W.Direction=-W.Direction;
                }
                W.Goal+=W.Direction;
            }
        }
    }
    else if (!Turn)
    {
        const double Gap=FMath::FindDeltaAngleDegrees(W.Yaw,W.WatchYaw);
        W.Yaw=FRotator::NormalizeAxis(W.Yaw+FMath::Clamp(Gap,-180.*Dt,180.*Dt));
    }

    // Step phase follows travel, not wall time. Feet settle before turning.
    W.Step=FMath::Fmod(W.Step+Moved*(2.*UE_DOUBLE_PI)/(84.*W.Scale),2.*UE_DOUBLE_PI);
    W.Motion+=((Moved>.01 ? 1. : 0.)-W.Motion)*(1.-FMath::Exp(-Dt*16.));
}

void FSnazStreetPeople::Pose(FWalker& W, int32 Index)
{
    const int Style=SnazStreetPeople::Walks[Index].Look;
    const double Gait=FMath::Sin(W.Step)*W.Motion;
    const double Breathe=FMath::Sin(Time*2.7+W.Phase);
    const double Bob=.64*Breathe+1.95*FMath::Abs(Gait);
    const double Hurry=FMath::Min(1.,W.Alarm*2.);
    W.Body->SetWorldLocationAndRotation(W.At+FVector(0,0,Bob*W.Scale),FRotator(0,W.Yaw,0));
    W.Head->SetRelativeRotation(FRotator(2.*Breathe-4.*Hurry,W.Look,-2.6*Gait));
    for (int I=0;I<2;++I)
    {
        const int S=I==0 ? -1 : 1;
        const bool Gift=I==0 && (Style==2 || Style==7);
        const bool Cup=I==1 && (Style==0 || Style==3);
        const double Arm=Cup ? 13.-5.*Gait : -S*Gait*(Gift ? 6. : 23.);
        const bool FreeHand=I==((Style==0 || Style==3) ? 0 : 1);
        const double Wave=FreeHand ? W.Greet*(116.+13.*FMath::Sin(Time*9.)) : 0.;
        const double Lift=Gift || Cup ? 0. : FMath::Max(Wave,Hurry*52.);
        W.Arms[I]->SetRelativeRotation(FRotator(Arm+Lift,0,-S*(4.+Hurry*12.+Wave*.19)));

        // Keep the leading heel and trailing toe tangent to the snow.
        const double Pitch=S*Gait*(23.+4.*Hurry);
        const double Rad=FMath::DegreesToRadians(Pitch);
        const double Rise=FMath::Max(0.,S*FMath::Cos(W.Step))*W.Motion;
        const double Sole=50.*FMath::Cos(Rad)+(Pitch>0. ? 10. : -18.)*FMath::Sin(Rad);
        W.Legs[I]->SetRelativeLocationAndRotation(FVector(0,S*10.5,Sole+7.*Rise-Bob),FRotator(Pitch,0,0));
    }
}

void FSnazStreetPeople::Tick(float DeltaSeconds)
{
    if (!Town.IsValid() || !Hero.IsValid() || !Hero->Camera)
    {
        Cars.Reset();
        return;
    }
    const ASnazController* PC=Cast<ASnazController>(Hero->GetController());
    const bool Quiet=Town->bOpening || Town->bOnRide || Town->ShowTime>=0.f ||
        !Town->Talking.IsNone() || (PC && (PC->Home.Active() || PC->bActivity || PC->Screen==TEXT("Talk")));
    const FVector Feet=Hero->GetActorLocation();
    const auto& Camera=*Hero->Camera;
    const FVector Forward=Camera.GetForwardVector();
    const FVector Side=Camera.GetRightVector();
    const FVector Up=Camera.GetUpVector();
    const double HalfWidth=Camera.OrthoWidth*.5;
    const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.1);
    Time+=Dt;
    for (int32 I=0;I<Walkers.Num();++I)
    {
        FWalker& W=Walkers[I];
        bool Visible=!Quiet && FVector::DistSquared2D(Feet,W.At)<FMath::Square(HalfWidth+1750.);
        if (Visible)
        {
            Advance(W,I,Dt,Feet);
            const FVector ToHead=W.At-Feet;
            const double Across=FMath::Abs(FVector::DotProduct(ToHead,Side));
            const double Above=FMath::Abs(FVector::DotProduct(ToHead,Up));
            const bool Foreground=FVector::DotProduct(ToHead,Forward)<0. && Across<86. && Above<150.;
            const bool AtCursor=Hero->bBuilding && Hero->bCanPlace &&
                FVector::DistSquared2D(Hero->Target,W.At)<FMath::Square(154.);
            Visible=!Foreground && !AtCursor && Across<HalfWidth+145. && Above<HalfWidth+205. &&
                ToHead.SizeSquared2D()>FMath::Square(Hero->bDriving ? 162. : 94.) &&
                !Obstructed(W.At);
            for (const FObstacle& Car : Cars)
                if (FVector::DistSquared2D(Car.Center,W.At)<FMath::Square(Car.Radius+24.))
                {
                    Visible=false;
                    break;
                }
        }
        if (Visible)
        {
            if (!W.Body.IsValid()) Spawn(W,I);
            Pose(W,I);
        }
        if (Visible!=W.bVisible && W.Body.IsValid()) W.Body->SetVisibility(Visible,true);
        W.bVisible=Visible;
    }
    Cars.Reset();
}
