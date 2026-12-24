#include "SnazPets.h"
#include "SnazCity.h"
#include "SnazIntro.h"
#include "SnazPawn.h"
#include "SnazPerformance.h"
#include "Components/SceneComponent.h"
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
}

void FSnazPets::SetTail(FName Kind,const TArray<FSnazPart>& Samples,USceneComponent* Limb)
{
    if (Samples.Num()<2 || (Kind!=TEXT("fleur") && Kind!=TEXT("molly"))) return;
    FBrush& Brush=Brushes[Kind==TEXT("molly")?1:0];
    Brush.Rest.Reset(Samples.Num());
    for (const auto& Sample : Samples) Brush.Rest.Add(Sample.Center);
    Brush.Pose=Brush.Rest;
    Brush.Mesh.Init(Limb,Samples);
    Brush.LastUpdate=-1.;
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
    Mesh.Update(Limb,Pose);
}

bool ASnazCity::CanPetAda() const
{
    return Pets.IsValid() && Pets->Waiting() && !bOpening && !bOnRide && Talking.IsNone()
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
    Celebrate(Pets->Head);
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
        if (Hero.PetCanStand(At+Delta)) At+=Delta;
        else
        {
            // Slide alongside the player's walls. Never put a paw through a
            // newly built wall in order to complete a greeting.
            for (double Turn : {45.,-45.,90.,-90.})
            {
                const FVector Trial=At+FRotator(0,Turn,0).RotateVector(Delta);
                if (Hero.PetCanStand(Trial)) { At=Trial; break; }
            }
        }
    }
    const double Moved=FVector::Dist2D(At,Last);
    const double Left=FVector::Dist2D(At,Target);
    Blocked=Step>.01 && Left>D-Step*.25 ? Blocked+Dt : 0.;
    bArrived=Left<(bDog?10.:13.);
    const double Intensity=FMath::Min(1.,Moved/FMath::Max(.001,Dt*(bDog?240.:34.)));
    Motion=FMath::Lerp(Motion,Intensity,1.-FMath::Exp(-Dt*11.));
    Phase+=Moved*(bDog?.087:.123);
    if (Moved>.025)
    {
        const double Goal=(Last-At).Rotation().Yaw;
        Facing+=FMath::FindDeltaAngleDegrees(Facing,Goal)*(1.-FMath::Exp(-Dt*(bDog?18.:5.5)));
    }
}

void FSnazPets::Animate(ASnazCity& City,ASnazPawn& Hero,FSnazRig& Rig,float Delta,bool bVisible)
{
    const bool bDog=Rig.Kind==TEXT("ada"), bMolly=Rig.Kind==TEXT("molly");
    const int32 Index=bDog?2:bMolly?1:0;
    auto& Gait=Walk[Index];
    if (!bVisible)
    {
        if (bDog)
        {
            bInvite=bPet=false;
            if (Toy.IsValid()) Toy->SetVisibility(false,true);
            Dog=SnazDog::State{};
        }
        else Cats[Index]=SnazCat::State{};
        Gait.bLive=false;
        return;
    }
    if (!Gait.bLive)
    {
        Gait=FStride{};
        Gait.At=Rig.Anchor;
        Gait.Facing=bDog?26.:bMolly?-16.:-33.;
        Gait.bLive=true;
    }
    const double Dt=FMath::Clamp(double(Delta),.00001,.10);
    const double T=City.GetWorld()->GetTimeSeconds()+Rig.Phase;
    FVector Feet=Hero.GetActorLocation();
    const bool bGrounded=!Hero.bFlying && !Hero.bBuilding && Feet.Z<12. && !City.bOnRide && City.ShowTime<0.f;
    const bool bStill=!Hero.bMoving && bGrounded && !City.bOpening && City.Talking.IsNone();
    Feet.Z=0.;
    const bool bPortrait=City.bOpening || !City.Talking.IsNone();
    const bool bDelivery=City.bOpening && Rig.Kind==TEXT("fleur");
    const bool bClose=FVector::DistSquared2D(Feet,Rig.Anchor)<FMath::Square(bDog?450.:220.);
    const FRotator PlayerFrame(0,Hero.GetActorRotation().Yaw+180.,0);
    double Lift=0.,Pitch=0.,Roll=0.,Tail=0.,Lean=0.,Look=0.,Glance=0.,Low=0.,Hug=0.,Sit=0.;
    if (bDog)
    {
        if (Gait.Blocked>.6 && !Dog.ToHero) Dog=SnazDog::State{};
        const bool bFree=bStill && bClose && Gait.Blocked<1.;
        Dog.Step(Dt,bClose,bFree,Gait.bArrived,bPet);
        bPet=false;
        bInvite=bFree;
        Hug=Dog.Hug;
        Sit=Dog.Sit;
        const double Scratch=Dog.Scratch;
        const FVector Foot=Feet+PlayerFrame.RotateVector(FVector(-46.-15.*Sit+8.*Hug,17.+15.*Sit,0));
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
        Lift=11.*Hug+Gait.Motion*Bound*7.+.6*(1.+FMath::Sin(5.*T));
        Pitch=-24.*Hug-6.*Sit+Gait.Motion*FMath::Cos(2.*Gait.Phase)*5.;
        Roll=3.*Gait.Motion*FMath::Sin(Gait.Phase);
        Low=Sit*.093;
        Lean=(Dog.Waiting?14.:4.)*FMath::Sin(2.8*T)+Scratch*9.;
        Look=Hug*17.-Sit*9.+Scratch*(19.+5.*FMath::Sin(12.*T))+Gait.Motion*4.;
        Glance=Sit*8.*FMath::Sin(3.2*T);
        Tail=(Sit>0.?52.:39.)*FMath::Sin((Scratch>0.?19.:14.)*T);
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
        const double Walk=Ease(WalkAt,ArriveAt);
        const double Back=Ease(CraneAt,CraneAt+1.35);
        const double Turn=Ease(WalkAt-1.,WalkAt);
        const double Offer=Ease(ArriveAt-.15,OfferAt);
        const double Release=Ease(TakeAt,ReadAt);
        const double Nod=FMath::Sin(UE_DOUBLE_PI*Release);

        // Cubic path in centimetres. The first and last tangents turn the
        // face from the lens toward her hand. Take one step back as the
        // camera cranes out, ending on the original title mark, even on skip.
        const FVector A(-560,-220,0), B(-586,-173,0), C(-628,-139,0), D(-640,-84,0);
        const double V=1.-Walk;
        const FVector Path=A*(V*V*V)+B*(3.*V*V*Walk)+C*(3.*V*Walk*Walk)+D*(Walk*Walk*Walk);
        const FVector Heading=(A-B)*(V*V)+(B-C)*(2.*V*Walk)+(C-D)*(Walk*Walk);
        Gait.At=FMath::Lerp(Path,Rig.Anchor,Back);
        Gait.Facing=FMath::Lerp(-33.,FMath::Lerp(Heading.Rotation().Yaw,-78.,Offer),Turn*(1.-Back));
        Gait.bArrived=Back>=1.;
        Gait.Blocked=0.;
        Gait.Phase=2.*UE_DOUBLE_PI*(3.*Walk-Back);
        Gait.Motion=Ease(WalkAt,WalkAt+.32)*(1.-Ease(ArriveAt-.32,ArriveAt))+
                    Ease(CraneAt,CraneAt+.25)*(1.-Ease(CraneAt+1.1,CraneAt+1.35));

        // Keep the bite point steady for the handoff. A small nod on
        // release gives way to a curious, breathing pose under the tree.
        const double Breathe=1.-Offer+Release;
        const double Wave=FMath::Sin(Gait.Phase);
        Lift=.37+.37*Breathe*FMath::Sin(2.4*T)+.85*Gait.Motion*FMath::Abs(Wave);
        Roll=Gait.Motion*2.6*Wave;
        Lean=Breathe*(5.*FMath::Sin(T)+2.*FMath::Sin(2.7*T));
        Look=-2.-23.*Offer*(1.-Back)+2.*Back+7.*Nod+Breathe*1.7*FMath::Sin(1.8*T);
        Glance=Breathe*(5.*FMath::Sin(T*1.11)-4.*Gait.Motion);
        Tail=17.*FMath::Sin(1.8*T)+9.*FMath::Sin(3.3*T)-8.*Gait.Motion*Wave;
    }
    else
    {
        SnazCat::State& Cat=Cats[Index];
        Cat.Step(Dt,bMolly,bClose,bStill,Gait.bArrived);
        const FVector Target=(Cat.ToHero?Feet:Rig.Anchor)+FVector(Cat.X,Cat.Y,0);
        Gait.Move(Hero,bPortrait?Rig.Anchor:Target,bPortrait?82.:Cat.Speed,Dt,false);
        const double S=bMolly?1.:-1.;
        if (bPortrait || Cat.Cuddle>.1)
        {
            const double Goal=bPortrait?(bMolly?18.:-33.):S*12.;
            Gait.Facing+=FMath::FindDeltaAngleDegrees(Gait.Facing,Goal)*(1.-FMath::Exp(-Dt*5.));
        }
        const double Wave=FMath::Sin(Gait.Phase);
        Lift=.37*(1.+FMath::Sin(2.4*T))+.79*Gait.Motion*FMath::Abs(Wave);
        Pitch=Cat.Crouch*4.;
        Low=.105*Cat.Crouch;
        Roll=Gait.Motion*3.2*Wave-S*Cat.Cuddle*8.;
        Lean=Cat.Tilt*13.;
        Look=Cat.Crouch*13.-Cat.Cuddle*23.+2.4*FMath::Sin(T*1.8);
        Glance=9.*FMath::Sin(T*1.11)+S*Cat.Cuddle*17.;
        Tail=Cat.Wag*26.+S*Cat.Cuddle*14.;
    }
    Rig.Base->SetRelativeScale3D(FVector(1.,1.,1.-Low));
    Rig.Base->SetWorldLocationAndRotation(Gait.At+FVector(0,0,Lift),FRotator(Pitch,Gait.Facing,Roll));
    for (const auto& Joint:Rig.Joints)
    {
        const FName K=Joint.Key;
        USceneComponent* Limb=Joint.Value;
        const FVector Pivot=Rig.Pivots.FindRef(K);
        FRotator R=FRotator::ZeroRotator;
        FVector DeltaJoint=FVector::ZeroVector;
        if (K==TEXT("head"))
        {
            R=FRotator(Look,Glance,Lean);
            if (bDog) DeltaJoint=FVector(0,0,-Dog.Scratch*3.);
        }
        else if (K==TEXT("tail"))
        {
            if (bDog) R=FRotator(9.*FMath::Cos(3.*T),Tail,0);
            else
            {
                R=FRotator(5.*FMath::Cos(2.3*T),Tail*.58,0.);
                // Keep the whole-tail wag at any distance. Re-upload the
                // flexible tip only when it can be seen on a handheld.
                const bool bHandheld=SnazQuality::Handheld();
                const bool bDetail=bClose || City.bOpening || City.Talking==Rig.Stop;
                if (!bHandheld || bDetail || FVector::DistSquared2D(Feet,Gait.At)<FMath::Square(1500.))
                    Brushes[Index].Curl(Limb,T,Gait.Motion,bMolly,bDetail || (!bHandheld && bPortrait));
            }
        }
        else if (K==TEXT("left")||K==TEXT("right")||K==TEXT("frontL")||K==TEXT("frontR"))
        {
            const bool bFront=K==TEXT("frontL")||K==TEXT("frontR");
            const double S=(K==TEXT("left")||K==TEXT("frontL"))?-1.:1.;
            const double Beat=Gait.Phase+(S<0.?UE_DOUBLE_PI:0.)+(bFront?0.:bDog?UE_DOUBLE_PI:1.8);
            if (bDelivery)
            {
                // The legs swing about a hip 29 cm above the pad. Flatten
                // the sine into a near-linear planted stroke on each beat.
                const double Reach=Gait.Motion*(Hero.IntroTime<SnazIntro::CraneAt?10.7:8.)*
                                   (FMath::Sin(Beat)-FMath::Sin(3.*Beat)/9.);
                R.Pitch=FMath::RadiansToDegrees(FMath::Asin(Reach/29.));
            }
            else
            {
                R.Pitch=Gait.Motion*FMath::Sin(Beat)*(bDog?31.:13.);
                DeltaJoint.Z=Gait.Motion*FMath::Max(0.,FMath::Cos(Beat))*(bDog?4.:2.);
            }
            if (bFront)
            {
                R.Pitch-=65.*Hug;
                R.Roll=S*(7.*Hug);
                DeltaJoint.Y-=S*Hug*3.;
            }
            else
            {
                R.Pitch-=58.*Sit;
                DeltaJoint.Z-=Sit*11.;
            }
            // Measure vertically in world space even mid-lean. For the
            // delivery, keep each pad on the snow through its support beat.
            const FTransform& Body=Rig.Base->GetComponentTransform();
            const FTransform Leg=FTransform(R,Pivot+DeltaJoint)*Body;
            const FVector Up=Leg.GetRotation().UnrotateVector(FVector::UpVector)*Leg.GetScale3D();
            const double Lowest=Leg.GetTranslation().Z+PawBottom(bDog,Up);
            if (bDelivery)
            {
                const double Swing=FMath::Max(0.,-FMath::Cos(Beat));
                DeltaJoint+=Body.InverseTransformVector(FVector(0.,0.,4.*Gait.Motion*Swing*Swing-Lowest));
            }
            else if (Lowest<0.) DeltaJoint+=Body.InverseTransformVector(FVector(0.,0.,-Lowest));
        }
        else continue;
        Limb->SetRelativeLocationAndRotation(Pivot+DeltaJoint,R);
        if (bDog && K==TEXT("head"))
            Head=Limb->GetComponentTransform().TransformPosition(FVector(-10,0,33));
    }
}
