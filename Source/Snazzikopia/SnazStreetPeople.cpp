#include "SnazStreetPeople.h"

#include "SnazCity.h"
#include "SnazPets.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazStreetMap.h"
#include "SnazStreetPeopleRoutes.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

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

    // How each neighbour gets about. Degrees and centimetres.
    struct FManner
    {
        double Size;            // Zuzu is nine, Dot has shrunk
        double Stride;          // leg swing, which also sets the ground covered
        double Bounce, Sway;    // lift on each step, roll from hip to hip
        double Swing, Carry;    // free arm, and the arm holding things
        double Lean;            // forward tilt of the whole body
        double Girth;           // wider or slimmer than the sculpt
        double Rest;            // forward tilt when standing about
        double Splay;           // how far the arms hang off the coat
        double Length() const { return 205.*Size*FMath::Sin(FMath::DegreesToRadians(Stride)); }
    };
    static const FManner Manners[] =
    {
        /* Slice   */ { .93, 27, 2.6, 1.6, 25,  2,  5.0, 1.00,  3.0,  6},   // late
        /* Carmen  */ { .96, 21, 1.1, 3.8, 15,  5,  0.0, 1.04, -1.5,  9},   // hips
        /* Amina   */ { .95, 23, 1.5, 1.2, 14, 13,  5.5,  .96,  4.0,  3},   // that case is heavy
        /* Dev     */ {1.04, 23, 2.2, 1.8, 22, 22, -1.5,  .97, -3.0,  7},   // three passengers
        /* Zuzu    */ { .80, 28, 4.6, 2.4, 34, 34,  0.0, 1.05, -2.0, 14},   // skips
        /* Murray  */ {1.02, 20, 1.4, 5.2, 18,  2, -3.0, 1.09, -3.0, 11},   // belly first
        /* Dot     */ { .86, 17, 1.0, 3.0,  9,  2,  5.0, 1.00,  5.0,  4},   // tiny steps
        /* Ellis   */ {1.08, 26, 1.0, 0.8, 16,  4, -1.0,  .92, -2.0,  3},   // glides
        /* Stavros */ { .98, 22, 1.7, 4.4, 24, 20,  0.0, 1.09,  1.0, 12},   // stomps
        /* Bea     */ { .96, 19, 1.0, 2.0, 11,  2,  2.0,  .98,  2.0,  5},   // level, for the pigeons
        /* Nico    */ {1.02, 22, 1.8, 3.4, 20,  0, -2.5,  .98, -3.0,  8},   // tree on one side
        /* Kofi    */ {1.06, 32, 3.2, 1.0, 30,  3,  6.0,  .93,  2.0,  8},   // mile nineteen
    };
    static_assert(std::size(Manners)==Looks);

    // The city that is being spoken in, and what is said there.
    static TWeakObjectPtr<const ASnazCity> Stage;
    static FSnazStreetPeople::FSpeech Speech;
}

const FSnazStreetPeople::FSpeech* FSnazStreetPeople::Speaking(const ASnazCity& City)
{
    using namespace SnazStreetPeople;
    return Stage.Get()==&City && (Speech.Alpha>.01f || Speech.Hearts>0.f) ? &Speech : nullptr;
}

bool FSnazStreetPeople::InSight(const ASnazCity& City, const ASnazPawn& Player, FVector Feet, double Tall)
{
    if (!Player.Camera) return false;
    const FVector Way=-Player.Camera->GetForwardVector()*7000., Side=Player.Camera->GetRightVector()*13.;
    // Face, and either elbow. A lamp post may cover one of them.
    const FVector Marks[]={Feet+FVector(0,0,.84*Tall),Feet+Side+FVector(0,0,.55*Tall),Feet-Side+FVector(0,0,.55*Tall)};
    int32 Lost[3]={};
    for (const auto& Wall : City.Blockers)
    {
        if (Wall.Slice!=INDEX_NONE && City.Slices[Wall.Slice].bCut) continue;
        const FBox Box(Wall.Box);
        const FVector Size=Box.GetSize();
        // Wires, bulbs and railings are thinner than a face.
        if (Size.GetMin()<15. && Size.X+Size.Y+Size.Z-Size.GetMax()-Size.GetMin()<15.) continue;
        for (int32 I=0; I<3; ++I)
            if (!Lost[I] && !Box.IsInside(Marks[I]) && FMath::LineBoxIntersection(Box,Marks[I],Marks[I]+Way,Way)) Lost[I]=1;
        if (Lost[0] || (Lost[1] && Lost[2])) return false;
    }
    // And whatever she has built herself.
    if (Player.Count)
        for (double Along=90.; Along<900.; Along+=60.)
        {
            const FVector At=Marks[0]+Way.GetSafeNormal()*Along;
            if (Player.StreetBlocked(FVector(At.X,At.Y,At.Z-10.),6.f,20.f)) return false;
        }
    return true;
}

void FSnazStreetPeople::Init(ASnazCity* City, ASnazPawn* Player)
{
    using namespace SnazStreetPeople;
    // A fresh session never inherits an old crowd or last frame's cars.
    if (Town.IsValid())
    {
        for (FWalker& W : Walkers)
        {
            if (!W.Body.IsValid()) continue;
            TArray<USceneComponent*> Limbs;
            W.Body->GetChildrenComponents(true,Limbs);
            for (USceneComponent* Limb : Limbs) Town->RemoveBlock(Limb);
            Town->RemoveBlock(W.Body.Get());
        }
    }
    Walkers.Reset();
    Cars.Reset();
    Time=Rest=0.;
    Speaker=INDEX_NONE;
    Pause=0.;
    Speech=FSpeech();
    Stage=City;
    Town=City;
    Hero=Player;
    // An older bake has nobody in it. Leave the pavement empty.
    if (!City || !Player || City->Walkers.Num()<Looks) return;
    FRandomStream Random(22014);
    for (const FWalk& Walk : Walks)
    {
        auto& W=Walkers.AddDefaulted_GetRef();
        W.Scale=Manners[Walk.Look].Size*Random.FRandRange(.985f,1.02f);
        W.Direction=Random.RandRange(0,1) ? 1 : -1;
        W.Phase=Random.FRand()*2.*UE_DOUBLE_PI;
        W.Step=W.Phase;
        W.Blink=1.+Random.FRand()*4.;
        const FVector Stop=SnazStreetPeople::Point(Walk,1);
        const FVector Begin=SnazStreetPeople::Point(Walk,W.Direction>0 ? 0 : 2);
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
    const FSnazFigure& Figure=Town->Walkers[Walks[Index].Look];
    USceneComponent* Root=Town->Prop({},W.At);
    const double Girth=SnazStreetPeople::Manners[Walks[Index].Look].Girth;
    Root->SetRelativeScale3D(FVector(W.Scale*Girth,W.Scale*Girth,W.Scale));
    TMap<FName,USceneComponent*> Joints;
    TMap<FName,FVector> Pivots;
    Town->Assemble(Figure,Root,Joints,Pivots);
    W.Body=Root;
    W.Head=Joints.FindRef(TEXT("head"));
    W.Lids=Joints.FindRef(TEXT("lids"));
    // Rig axes face -X. armL is the hand they wave with, armR the one that
    // carries the pizza, the pigeons or the cocoa.
    W.Arms[0]=Joints.FindRef(TEXT("armL"));
    W.Arms[1]=Joints.FindRef(TEXT("armR"));
    W.Legs[0]=Joints.FindRef(TEXT("legL"));
    W.Legs[1]=Joints.FindRef(TEXT("legR"));
    // Bea's hat has a pigeon on it, and the card belongs above the pigeon.
    W.Crown=176.*W.Scale;
    for (const TCHAR* Id : {TEXT("head"),TEXT("body")})
        if (const auto* Mesh=Cast<UPrimitiveComponent>(Joints.FindRef(Id)))
        {
            const FBoxSphereBounds Bounds=Mesh->CalcBounds(Mesh->GetComponentTransform());
            W.Crown=FMath::Clamp(Bounds.Origin.Z+Bounds.BoxExtent.Z-W.At.Z,W.Crown,250.);
        }
}

// Stop next to a neighbour and they will stop too, say hello, and get on
// with their evening. One at a time, and never the same line twice running.
// SnazEvening.cpp knows what they have said before and what they are owed.
void FSnazStreetPeople::Converse(FWalker& W, int32 Index, double Dt, FVector ToPlayer)
{
    constexpr double Length=4.8, Stay=40.;
    auto* PC=Cast<ASnazController>(Hero->GetController());
    const FSnazFigure& Figure=Town->Walkers[SnazStreetPeople::Walks[Index].Look];
    const FName Who=Figure.Id;
    W.Shy=FMath::Max(0.,W.Shy-Dt);
    const double Range=ToPlayer.Size2D();
    // Stopping to look at a sign is not stopping for a chat.
    const bool Company=Rest>.8 && !Hero->bDriving && !Hero->bBuilding && !Hero->bFlying &&
        Range<215. && FMath::Abs(ToPlayer.Z)<120. && W.Alarm<=0.;
    if (Speaker==Index)
    {
        W.Chat+=Dt;
        // Walk off and they finish the thought a little sooner.
        if (!Company && Range>300. && W.Chat<Length-.35) W.Chat=Length-.35;
        if (!bHeard && W.Chat>1.7)
        {
            bHeard=true;
            if (PC) PC->Evening.Greeted(*PC,Who,Card);
        }
        if (W.Chat>=Length || W.Alarm>0.)
        {
            W.Chat=0.;
            // Standing next to somebody all evening is not a conversation.
            // Tick() forgives her as soon as she has been for a walk.
            const bool bMore=PC && PC->Evening.Unfinished(*PC,Who);
            W.Shy=bMore ? .7 : Stay;
            Pause=bMore ? .7 : 14.;
            Speaker=INDEX_NONE;
        }
    }
    else if (Company && Speaker==INDEX_NONE && W.bVisible)
    {
        const bool bSitting=PC && PC->Evening.Sitting(Who);
        // He will wait all night for somebody who can hold still.
        if (bSitting)
        {
            W.Pause=FMath::Max(W.Pause,.4);
            W.WatchYaw=ToPlayer.Rotation().Yaw;
            if (PC->Evening.HoldStill(*PC,Who,Dt)) W.Shy=Pause=0.;
        }
        else if (W.Shy<=0. && Pause<=0. && W.bSeen && !(PC && (PC->Evening.Hushed() || PC->Evening.Speaking())))
        {
            Speaker=Index;
            W.Chat=Dt;
            Said=PC ? PC->Evening.Greeting(*PC,Who,Figure.Line,Card) : Figure.Line;
            bHeard=false;
            UE_LOG(LogTemp,Verbose,TEXT("Said, %s: %s"),*Figure.Name,*Said);
        }
    }
    if (Speaker!=Index) return;
    W.Pause=FMath::Max(W.Pause,.4);
    W.WatchYaw=ToPlayer.Rotation().Yaw;
}

void FSnazStreetPeople::Advance(FWalker& W, int32 Index, double Dt, FVector Feet)
{
    using namespace SnazStreetPeople;
    const FWalk& Walk=Walks[Index];
    const FManner& Manner=Manners[Walk.Look];
    const FVector Delta=SnazStreetPeople::Point(Walk,W.Goal)-W.At;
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
    Converse(W,Index,Dt,ToPlayer);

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
    // One good wave. Then it is hands back in pockets.
    const bool Hello=Nearby && !Driver && FMath::Abs(Glance)<70. && W.Motion<.35 &&
        (W.Chat>0. ? W.Chat<2.3 : W.Shy<=0.);
    W.Greet+=((Hello ? 1. : 0.)-W.Greet)*(1.-FMath::Exp(-Dt*6.));

    double Moved=0.;
    if (W.Pause<=0. && FMath::Abs(FMath::FindDeltaAngleDegrees(W.Yaw,TargetYaw))<35.)
    {
        // Short legs do not spin to keep up with a long route.
        const double Speed=FMath::Min(double(Walk.Pace),1.55*Manner.Length())*(W.Alarm>0. ? 1.58 : 1.);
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
    W.Step=FMath::Fmod(W.Step+Moved*(2.*UE_DOUBLE_PI)/Manner.Length(),2.*UE_DOUBLE_PI);
    W.Motion+=((Moved>.01 ? 1. : 0.)-W.Motion)*(1.-FMath::Exp(-Dt*16.));
    // Something to do while standing about. It gives way to a wave.
    const bool Busy=W.Motion<.1 && W.Pause>.45 && W.Greet<.25 && W.Alarm<=0.;
    // Ada says hello to everybody, and everybody loves her for it.
    W.Love=FMath::Max(0.,W.Love-Dt);
    const FVector Nose=Town->AdaHead();
    if (W.Love<=0. && Nose.Z>10. && FVector::DistSquared2D(Nose,W.At)<FMath::Square(125.)) W.Love=9.;
    if (W.Love<=0. && Town->Pets)
        for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("spook")})
            if (Town->Pets->Beside(Kind) && FVector::DistSquared2D(Town->Pets->Position(Kind),W.At)<FMath::Square(125.)) W.Love=9.;
    W.Idle+=((Busy ? 1. : 0.)-W.Idle)*(1.-FMath::Exp(-Dt*4.));
}

void FSnazStreetPeople::Pose(FWalker& W, int32 Index, double Dt)
{
    using namespace SnazStreetPeople;
    const int32 Who=Walks[Index].Look;
    const FManner& M=Manners[Who];
    const double Gait=FMath::Sin(W.Step)*W.Motion;
    const double Breathe=FMath::Sin(Time*2.7+W.Phase);
    const double Hurry=FMath::Min(1.,W.Alarm*2.);
    // A slow swell from 0 to 1 and back, with a rest in between.
    const auto Beat=[&](double Every,double Hold)
    {
        const double T=FMath::Fmod(Time+W.Phase*2.,Every)/Hold;
        return T<1. ? FMath::Square(FMath::Sin(T*UE_DOUBLE_PI))*W.Idle : 0.;
    };
    const auto Hum=[&](double Rate){return FMath::Sin(Time*Rate+W.Phase)*W.Idle;};

    // Forward is positive here, whichever way the rig's axes run. Out lifts
    // an arm away from the coat.
    double Bob=.64*Breathe+M.Bounce*FMath::Abs(Gait), Lean=FMath::Lerp(M.Rest,M.Lean,W.Motion), Roll=M.Sway*Gait;
    double Nod=0., Turn=0., Tip=0.;
    double Free=0., FreeOut=0., Held=0., HeldOut=0.;
    switch (Who)
    {
    case Slice:     // checks that the pie is still all there
        Nod=16.*Beat(5.2,3.4); Turn=9.*Beat(5.2,3.4); Held=7.*Beat(5.2,3.4);
        break;
    case Carmen:    // scratches the manager under the chin
        Nod=13.*W.Idle; Turn=22.*W.Idle; Free=(34.+7.*FMath::Sin(Time*5.))*Beat(6.,4.2); FreeOut=-12.*Beat(6.,4.2);
        break;
    case Amina:     // hums the slow movement, conducting with one hand
        Roll+=2.4*Hum(1.7); Tip=7.*Hum(1.7); Free=(30.+15.*FMath::Sin(Time*3.4))*W.Idle; FreeOut=(8.+9.*FMath::Cos(Time*1.7))*W.Idle;
        break;
    case Dev:       // rocks the passengers back to sleep
        Roll+=3.2*Hum(2.2); Nod=15.*W.Idle; Free=Held=26.*W.Idle; FreeOut=HeldOut=-9.*W.Idle;
        break;
    case Zuzu:      // cannot stand still
        Bob+=5.5*FMath::Abs(FMath::Sin(Time*5.2))*Beat(3.6,2.4); Free=Held=30.*Beat(3.6,2.4); FreeOut=HeldOut=28.*Beat(3.6,2.4); Turn=12.*Hum(1.3);
        break;
    case Murray:    // laughs at something he said earlier
        Bob+=1.5*FMath::Abs(FMath::Sin(Time*9.))*Beat(5.,2.6); Nod=-12.*Beat(5.,2.6); Lean-=4.*Beat(5.,2.6); Free=22.*Beat(5.,2.6);
        break;
    case Dot:       // one more row
        Nod=17.*W.Idle; Free=(48.+6.*FMath::Sin(Time*11.))*W.Idle; FreeOut=-15.*W.Idle; Held=4.*Hum(11.);
        break;
    case Ellis:     // tips the hat
        Free=150.*Beat(6.4,1.9); FreeOut=-14.*Beat(6.4,1.9); Nod=9.*Beat(6.4,1.9); Turn=6.*Hum(.8);
        break;
    case Stavros:   // salts the bit in front of him
        Free=(26.+26.*FMath::Sin(Time*4.6))*Beat(5.4,3.6); FreeOut=(11.+11.*FMath::Cos(Time*4.6))*Beat(5.4,3.6); Nod=11.*Beat(5.4,3.6);
        break;
    case Bea:       // a handful for the regulars
        Free=62.*Beat(4.,1.7); FreeOut=10.*Beat(4.,1.7); Nod=9.*Beat(4.,2.4); Tip=2.*Hum(1.1);
        break;
    case Nico:      // looks up at the tree, reconsiders the ceiling
        Nod=-15.*Beat(5.6,3.2); Turn=17.*Beat(5.6,3.2); Roll+=1.8*Hum(1.2);
        break;
    case Kofi:      // cocoa counts as hydration
        Held=38.*Beat(4.8,2.6); HeldOut=-7.*Beat(4.8,2.6); Nod=-9.*Beat(4.8,2.6); Bob+=1.1*FMath::Abs(Hum(6.));
        break;
    default: break;
    }
    // Talking is mostly nodding.
    const double Talk=W.Chat>0. ? FMath::Clamp(W.Chat*3.,0.,1.) : 0.;
    Nod+=Talk*3.2*FMath::Sin(Time*7.3);
    Tip+=Talk*4.*FMath::Sin(Time*2.1+W.Phase);

    // The figure faces -X, so it is turned about. Pitching it up tips it
    // forward; swinging a limb forward is the other way round.
    W.Body->SetWorldLocationAndRotation(W.At+FVector(0,0,Bob*W.Scale),FRotator(Lean,W.Yaw+180.,Roll));
    if (W.Head.IsValid())
        W.Head->SetRelativeRotation(FRotator(Nod-2.*Breathe*(1.-W.Idle)+4.*Hurry-.6*Lean,W.Look+Turn,Tip-Roll*.7));
    for (int32 I=0;I<2;++I)
    {
        const int32 S=I==0 ? -1 : 1;
        if (W.Arms[I].IsValid())
        {
            const bool Carry=I==1;
            const double Swing=-S*Gait*(Carry ? M.Carry : M.Swing);
            double Raise=(Carry ? Held : Free)+Swing, Out=(Carry ? HeldOut : FreeOut)+M.Splay*(Carry && M.Carry<9. ? .3 : 1.);
            // Startled hands go up unless they are holding dinner.
            if (!Carry || M.Carry>9.) { Raise+=Hurry*46.; Out+=Hurry*12.; }
            if (!Carry)
            {
                Raise=FMath::Lerp(Raise,-14.,W.Greet);
                Out=FMath::Lerp(Out,146.+15.*FMath::Sin(Time*9.),W.Greet);
            }
            W.Arms[I]->SetRelativeRotation(FRotator(-Raise,0,-S*Out));
        }
        if (!W.Legs[I].IsValid()) continue;
        // Keep the leading heel and trailing toe tangent to the snow, however
        // far the rest of them is leaning.
        const double Pitch=S*Gait*(M.Stride+4.*Hurry);
        const double Rad=FMath::DegreesToRadians(Pitch);
        const double Rise=FMath::Max(0.,S*FMath::Cos(W.Step))*W.Motion;
        const double Sole=50.*FMath::Cos(Rad)+(Pitch>0. ? 10. : -18.)*FMath::Sin(Rad);
        W.Legs[I]->SetRelativeLocationAndRotation(FVector(0,S*10.5,Sole+7.*Rise-Bob),FRotator(-Pitch-Lean,0,0));
    }
    if (W.Lids.IsValid())
    {
        W.Blink-=Dt;
        if (W.Blink<-.13) W.Blink=2.2+3.4*FMath::Frac(W.Phase+Time*.61803);
        W.Lids->SetHiddenInGame(W.Blink>0.);
    }
}

void FSnazStreetPeople::Tick(float DeltaSeconds)
{
    using namespace SnazStreetPeople;
    Speech.Alpha=Speech.Hearts=0.f;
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
    Pause-=Dt;
    Rest=FVector::DistSquared2D(Feet,LastFeet)<FMath::Square(30.*Dt+.01) ? Rest+Dt : 0.;
    LastFeet=Feet;
    for (int32 I=0;I<Walkers.Num();++I)
    {
        FWalker& W=Walkers[I];
        if (FVector::DistSquared2D(Feet,W.At)>FMath::Square(600.)) W.Shy=0.;
        bool Visible=!Quiet && FVector::DistSquared2D(Feet,W.At)<FMath::Square(HalfWidth+1750.);
        if (Visible)
        {
            Advance(W,I,Dt,Feet);
            const FVector ToHead=W.At-Feet;
            const double Across=FMath::Abs(FVector::DotProduct(ToHead,Side));
            const double Above=FMath::Abs(FVector::DotProduct(ToHead,Up));
            // Whoever is saying hello stays put however close she comes, and
            // has a moment to stroll off afterwards. So does whoever is about
            // to, or they would vanish just as she stops in front of them.
            const bool About=Rest>.3 && W.Shy<=0. && Speaker==INDEX_NONE && !Hero->bBuilding && !Hero->bFlying && ToHead.SizeSquared2D()<FMath::Square(215.);
            const bool Met=!Hero->bDriving && (Speaker==I || W.Shy>34. || About);
            const bool Foreground=!Met && FVector::DotProduct(ToHead,Forward)<0. && Across<86. && Above<150.;
            const bool AtCursor=Hero->bBuilding && Hero->bCanPlace &&
                FVector::DistSquared2D(Hero->Target,W.At)<FMath::Square(154.);
            Visible=!Foreground && !AtCursor && Across<HalfWidth+145. && Above<HalfWidth+205. &&
                (Hero->bDriving ? ToHead.SizeSquared2D()>FMath::Square(162.) :
                    Met || ToHead.SizeSquared2D()>FMath::Square(62.)) &&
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
            Pose(W,I,Dt);
        }
        // Close enough to say something. Look again four times a second.
        if (!Visible) W.bSeen=false;
        else if (Speaker==I || FVector::DistSquared2D(Feet,W.At)<FMath::Square(300.))
        {
            if ((W.Peek-=Dt)<=0.)
            {
                W.Peek=.25;
                FVector2D Hat;
                int32 Wide=0, High=0;
                if (PC) PC->GetViewportSize(Wide,High);
                W.bSeen=InSight(*Town,*Hero,W.At,W.Crown) && (!PC ||
                    (PC->ProjectWorldLocationToScreen(W.At+FVector(0,0,W.Crown),Hat) &&
                    Hat.X>Wide*.03 && Hat.X<Wide*.97 && Hat.Y>High*.07 && Hat.Y<High*.93));
            }
        }
        else W.bSeen=false;
        if (Visible!=W.bVisible && W.Body.IsValid()) W.Body->SetVisibility(Visible,true);
        W.bVisible=Visible;
        // Hearts float up for the first two of those nine seconds.
        if (Visible && W.Love>7. && Speaker!=I && (Speaker==INDEX_NONE || !Walkers[Speaker].bVisible))
        {
            Speech.Head=W.At+FVector(0,0,W.Crown);
            Speech.Hearts=float((9.-W.Love)*.5);
        }
        if (Speaker!=I) continue;
        // Nobody talks from behind a wall, or through a conversation.
        if (!Visible || (!W.bSeen && W.Chat>.5))
        {
            Speaker=INDEX_NONE;
            W.Chat=0.;
            W.Shy=6.;
            continue;
        }
        const auto& Figure=Town->Walkers[Walks[I].Look];
        Speech.Hearts=W.Love>7. ? float((9.-W.Love)*.5) : 0.f;
        Speech.Name=Figure.Name;
        Speech.Line=Said;
        Speech.Head=W.At+FVector(0,0,W.Crown);
        Speech.Tall=W.Crown;
        Speech.Alpha=float(FMath::Clamp(FMath::Min(W.Chat*5.,(4.8-W.Chat)*4.),0.,1.));
    }
    Cars.Reset();
}
