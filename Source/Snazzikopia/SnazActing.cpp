// Every performer's pose: Snazzica, the Snazzimon, the bands and the mermaid.
// The curves are in SnazActingRules.h. This file decides who does what, eases
// between the poses and hangs the result on the joints.
#include "SnazCity.h"
#include "SnazActingRules.h"
#include "SnazController.h"
#include "SnazIntro.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazPerformance.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "SnazLetter.inl"

namespace SnazTroupe
{
    using namespace SnazActing;

    enum class ERole : uint8 { Hero, Pet, Snake, Street, Drums, Guitar, Diva };
    enum EJoint : uint8
    {
        JCore, JHead, JArmL, JArmR, JLeft, JRight, JTail, JTrim, JGuitar, JTongue,
        JEarL, JEarR, JLids, JBrow, JJaw, JHair, JScarf, JMouth, JGrin, JOh, JHappy, JointCount
    };

    // What a performer remembers between frames, next to its joints so that
    // posing needs no name lookups.
    struct FActor
    {
        TWeakObjectPtr<USceneComponent> Base;
        int32 Joints=0;
        USceneComponent* Node[JointCount]={};
        FVector Pivot[JointCount]={};
        bool bOnHead[JointCount]={};
        ERole Role=ERole::Street;
        ECast Who=CastCount;
        EBand Band=Carnegie;
        double Tempo=102., Hop=0., Wing=0., RestYaw=0., HipZ=0.;
        uint32 Seed=0;
        bool bFleur=false;

        FBlink Blink;
        FFace Mask;
        FHabit Habit;
        FLag Lag;
        FSpring Bob;
        FTurn WasHead;
        double WasHeight=0., Owed=0.;
        bool bFresh=true;

        // The street cast's attention.
        FSpring Gaze;
        double Spin=0., Noticed=0., Energy=.14, Steps=0., Shuffle=0.;
        bool bTurning=false;

        // Snazzica's body, and the diva's arms between two poses.
        FSpring Haste, Bank, Look, Squash, Dip;
        FTurn ArmL, ArmR;
        FVector WasFeet=FVector::ZeroVector;
        double WasYaw=0., Phase=0., Distance=0., Move=0., Run=0., Pace=0., Air=0., AirTime=0.;
        double Rising=0., Fall=0., Fly=0., Dance=0., Hip=1., HipGoal=1., HipWait=5., Stair=0., Wind=0.;
        double Up=0., Plunge=0., Drop=0., Hush=0., Heed=0.;
        int32 Foot=0;
        bool bWasAir=false, bWasGrounded=false;
    };
    static TArray<FActor> Troupe;

    static const FName& Label(int32 Joint)
    {
        static const FName Names[JointCount]={
            TEXT("core"),TEXT("head"),TEXT("armL"),TEXT("armR"),TEXT("left"),TEXT("right"),TEXT("tail"),
            TEXT("tailTrim"),TEXT("guitar"),TEXT("tongue"),TEXT("earL"),TEXT("earR"),TEXT("lids"),TEXT("brow"),
            TEXT("jaw"),TEXT("hair"),TEXT("scarf"),TEXT("mouth"),TEXT("moodGrin"),TEXT("moodOh"),TEXT("moodHappy")};
        return Names[Joint];
    }

    static double Tempo(FName Stop,EBand& Band)
    {
        static const struct { FName Stop; EBand Band; double Tempo; } Stages[]={
            {TEXT("irving"),Irving,168.},{TEXT("townhall"),TownHall,132.},{TEXT("bowery"),Bowery,114.},
            {TEXT("lpr"),Poisson,146.},{TEXT("terminal5"),Terminal,88.}};
        for (const auto& Stage : Stages) if (Stop==Stage.Stop) { Band=Stage.Band; return Stage.Tempo; }
        Band=Carnegie;
        return 102.;
    }

    static void Enrol(FActor& A,const FSnazRig& Rig,int32 Index)
    {
        const bool bSame=A.Base.Get()==Rig.Base;
        if (!bSame)
        {
            A=FActor{};
            A.Base=Rig.Base;
            A.RestYaw=Rig.Base->GetComponentRotation().Yaw;
            A.Seed=uint32(Index)*7919u+17u;
            A.Blink.Start(A.Seed);
            // The two guitars face inwards, so their original yaw tells the
            // lead from the rhythm.
            A.Wing=Rig.Base->GetRelativeRotation().Yaw<0. ? -1. : 1.;
        }
        A.Joints=Rig.Joints.Num();
        A.Role=ERole::Street;
        if (Rig.Kind==TEXT("hero")) A.Role=ERole::Hero;
        else if (Rig.Kind==TEXT("spook")) A.Role=ERole::Snake;
        else if (FSnazPets::Index(Rig.Kind)!=INDEX_NONE) A.Role=ERole::Pet;
        else if (Rig.Kind==TEXT("drums")) A.Role=ERole::Drums;
        else if (Rig.Kind==TEXT("guitar")) A.Role=ERole::Guitar;
        else if (Rig.Kind==TEXT("obsidian")) A.Role=ERole::Diva;
        A.bFleur=Rig.Kind==TEXT("fleur");
        static const FName Known[CastCount]={TEXT("rave"),TEXT("abra"),TEXT("beetel"),TEXT("basq"),TEXT("boaty"),TEXT("doc"),TEXT("spook")};
        A.Who=CastCount;
        for (int32 I=0; I<CastCount; ++I) if (Rig.Kind==Known[I]) A.Who=ECast(I);
        A.Tempo=Tempo(Rig.Stop,A.Band);
        USceneComponent* Head=Rig.Joints.FindRef(Label(JHead));
        for (int32 J=0; J<JointCount; ++J)
        {
            A.Node[J]=Rig.Joints.FindRef(Label(J));
            A.Pivot[J]=Rig.Pivots.FindRef(Label(J));
            A.bOnHead[J]=A.Node[J] && Head && A.Node[J]->GetAttachParent()==Head;
            // Her spare expressions are sculpted well in front of her, where
            // they shade nothing. All of them are worn at the head's own pivot.
            if (A.bOnHead[J] && FMath::Abs(A.Pivot[J].X)>100.) A.Pivot[J].X=0.;
        }
        A.HipZ=A.Node[JLeft] ? A.Pivot[JLeft].Z : 0.;
        if (!bSame)
            A.Habit.Start(A.Seed,A.Role==ERole::Hero ? 7. : 5.,A.Role==ERole::Hero ? 15. : 14.);
    }

    static FQuat Quat(const FTurn& T) { return FRotator(T.Pitch,T.Yaw,T.Roll).Quaternion(); }
    static double Degrees(double Radians) { return Radians*180./Pi; }

    static void Show(FActor& A,EJoint J,bool bShown)
    {
        if (auto* Part=A.Node[J]; Part && Part->bHiddenInGame==bShown) Part->SetHiddenInGame(!bShown);
    }

    // What Snazzica's face is asked to do. Everybody else has P.Smile alone.
    struct FMood
    {
        int32 Mouth=Resting;
        double Lift=0.; // one brow higher than the other
        bool bTalking=false, bSlow=false;
    };

    // Everything on the face, and whatever swings from it. HeadAt and HeadTurn
    // are relative to the rig.
    static void Face(FActor& A,const FPose& P,const FTurn& Tilt,const FVector& HeadAt,const FQuat& HeadTurn,double Time,double Dt,bool bNear,const FMood& Mood={})
    {
        const double Yaw=A.Base->GetComponentRotation().Yaw+Tilt.Yaw;
        const double Height=A.Base->GetComponentLocation().Z+HeadAt.Z;
        const bool bHangs=A.Node[JEarL] || A.Node[JEarR] || A.Node[JHair] || A.Node[JScarf] || A.Node[JTail];
        if (A.bFresh) { A.Lag=FLag{}; A.Bob=FSpring{}; }
        else if (bHangs)
        {
            A.Lag.Step(Tilt.Pitch-A.WasHead.Pitch,Wrap(Yaw-A.WasHead.Yaw),Tilt.Roll-A.WasHead.Roll,2.7,.3,Dt);
            A.Bob.X-=Clamp(Height-A.WasHeight,-9.,9.);
            A.Bob.Limit(7.);
            A.Bob.Step(0.,3.2,.3,Dt);
        }
        A.WasHead={Tilt.Pitch,Yaw,Tilt.Roll};
        A.WasHeight=Height;

        const auto Wear=[&](EJoint J,const FVector& Offset,const FTurn& Turn)
        {
            auto* Node=A.Node[J];
            if (!Node) return;
            if (A.bOnHead[J]) Node->SetRelativeLocationAndRotation(A.Pivot[J]+Offset,Quat(Turn));
            else Node->SetRelativeLocationAndRotation(
                HeadAt+HeadTurn.RotateVector(A.Pivot[J]-A.Pivot[JHead]+Offset),HeadTurn*Quat(Turn));
        };
        const FTurn Late{A.Lag.Pitch.X,A.Lag.Yaw.X,A.Lag.Roll.X};
        if (A.Node[JEarL] || A.Node[JEarR]) for (const double Side : {-1.,1.})
        {
            const EJoint J=Side<0. ? JEarL : JEarR;
            if (A.Role==ERole::Hero)
            {
                // Coffin earrings hang by their own weight from the lobe.
                Wear(J,FVector::ZeroVector,{Clamp(.9*Late.Pitch-.75*Tilt.Pitch+1.5*A.Bob.X,-34.,34.),
                    .3*Late.Yaw,Clamp(.9*Late.Roll-.75*Tilt.Roll+.5*Late.Yaw,-16.,16.)});
                continue;
            }
            // Live ears twitch. Hat bells swing the widest and deck guns the least.
            const bool bAlive=A.Who==Raveesonic || A.Who==Abracodex || A.Who==Stankman;
            const double Loose=A.Who==Boaty ? .25 : A.Who==Basquiatrix ? 1. : .75;
            const double Twitch=bNear && bAlive ? Flick(Time,Side<0. ? 3.7 : 5.3,.19,A.Seed+(Side<0. ? 31 : 57)) : 0.;
            Wear(J,FVector::ZeroVector,{Loose*(Late.Pitch-1.6*A.Bob.X)+P.Ears,.6*Loose*Late.Yaw-Side*11.*Twitch,
                Loose*(.8*Late.Roll+Side*1.1*A.Bob.X)+Side*9.*Twitch});
        }
        // Buns and long waves follow the skull closely enough to stay on it.
        Wear(JHair,FVector(0.,0.,Clamp(.3*A.Bob.X,-1.2,1.2)),
            {Clamp(.32*Late.Pitch,-2.6,2.6),Clamp(.2*Late.Yaw,-2.6,2.6),Clamp(.32*Late.Roll,-2.6,2.6)});
        if (A.Role==ERole::Hero)
        {
            // Turned about the middle of the brows, not about the neck.
            const FTurn Cock{0.,0.,-6.*Clamp(Mood.Lift,-1.,1.)}; // her own left goes up
            const FVector Middle(-27.,0.,42.);
            Wear(JBrow,Middle-Quat(Cock).RotateVector(Middle)+FVector(0.,0.,1.8*Clamp(P.Brow,-1.,1.)),Cock);
        }
        else Wear(JBrow,FVector(0.,0.,Clamp(P.Brow,-1.,1.)),{});
        Wear(JJaw,FVector::ZeroVector,{19.*Clamp(P.Jaw,0.,1.),0.,0.});
        for (const EJoint J : {JLids,JMouth,JGrin,JOh,JHappy}) Wear(J,FVector::ZeroVector,{});
        if (A.Node[JScarf] && A.bOnHead[JScarf])
            Wear(JScarf,FVector::ZeroVector,{22.*A.Wind+.5*Late.Pitch,.5*Late.Yaw,.6*Late.Roll});
        if (A.Node[JHappy])
        {
            // One mouth and one pair of eyes. A gasp keeps the eyes wide open.
            A.Mask.Step(Dt,Mood.Mouth,P.Smile>.6 && Mood.Mouth!=Gasping,
                A.Blink.Step(Mood.bSlow && A.Blink.Shut>0. ? .45*Dt : Dt,A.Mask.bHappy ? 1. : 0.),Mood.bTalking);
            Show(A,JLids,A.Mask.bLids && bNear);
            Show(A,JHappy,A.Mask.bHappy);
            Show(A,JMouth,A.Mask.Mouth==Resting);
            Show(A,JGrin,A.Mask.Mouth==Grinning);
            Show(A,JOh,A.Mask.Mouth==Gasping);
        }
        else Show(A,JLids,A.Blink.Step(Dt,P.Smile) && bNear);
        A.bFresh=false;
    }

    static void Strike(FActor& A,FPose P,double Time,double Dt,bool bNear,double Reach=Most,const FMood& Mood={})
    {
        const FQuat Turn=Quat(P.Body);
        const FVector Hip(0.,0.,A.HipZ), Middle=Hip+FVector(P.X,P.Y,P.Z+P.Hips);
        const auto Place=[&](EJoint J){return Middle+Turn.RotateVector(A.Pivot[J]-Hip);};
        const auto Ride=[&](EJoint J,const FTurn& Local)
        {
            if (auto* Node=A.Node[J]) Node->SetRelativeLocationAndRotation(Place(J),Turn*Quat(Local));
        };
        const FTurn Tilt=P.Head+P.Body*Neck;
        const FVector HeadAt=Place(JHead);
        const FQuat HeadTurn=Quat(Tilt);
        const double Stretch=Clamp(P.Stretch,-Reach,Reach);
        A.Base->SetRelativeScale3D(FVector(1.-.5*Stretch,1.-.5*Stretch,1.+Stretch));
        Ride(JCore,{});
        if (auto* Head=A.Node[JHead]) Head->SetRelativeLocationAndRotation(HeadAt,HeadTurn);
        if (A.Who==Boaty)
        {
            // All four limb pivots are legs, and they paddle in diagonal pairs.
            for (const EJoint J : {JLeft,JArmR,JRight,JArmL}) if (auto* Leg=A.Node[J])
            {
                const double Step=J==JLeft || J==JArmR ? P.LiftL : P.LiftR;
                Leg->SetRelativeLocationAndRotation(A.Pivot[J]+FVector(0.,0.,3.*Step),FRotator(-6.*Step,0.,0.));
            }
        }
        else
        {
            Ride(JArmL,P.Left);
            Ride(JArmR,P.Right);
            // A shifted hip slants the leg, so that the boot stays where it is.
            const double L=FMath::Max(10.,A.HipZ);
            const FTurn Plant{-Degrees(FMath::Atan2(P.X,L)),0.,Degrees(FMath::Atan2(P.Y,L))};
            const FQuat Hips=Quat({0.,P.HipTurn,0.});
            for (const double Side : {-1.,1.}) if (auto* Leg=A.Node[Side<0. ? JLeft : JRight])
                Leg->SetRelativeLocationAndRotation(
                    Hips.RotateVector(A.Pivot[Side<0. ? JLeft : JRight])+FVector(P.X,P.Y,P.Hips+(Side<0. ? P.LiftL : P.LiftR)),
                    Quat({Plant.Pitch+(Side<0. ? P.LegL : P.LegR),0.,Plant.Roll-Side*P.Splay}));
        }
        const bool bFresh=A.bFresh;
        Face(A,P,Tilt,HeadAt,HeadTurn,Time,Dt,bNear,Mood);
        if (A.Node[JTail] || A.Node[JTrim])
        {
            const FTurn Late=bFresh ? FTurn{} : FTurn{.35*A.Lag.Pitch.X,.8*A.Lag.Yaw.X,.3*A.Lag.Roll.X};
            Ride(JTail,P.Tail+Late);
            Ride(JTrim,P.Tail+Late);
        }
        if (!A.bOnHead[JScarf])
            Ride(JScarf,{22.*A.Wind+4.*A.Wind*FMath::Sin(9.*Time)+.4*A.Lag.Pitch.X,.4*A.Lag.Yaw.X,.5*A.Lag.Roll.X});
    }

    static void Play(FActor& A,double Clock,double Dt,bool bLive,double Range,bool bNear)
    {
        // The three imps share a stage clock.
        const bool bDrums=A.Role==ERole::Drums;
        const double Wing=bDrums ? 0. : A.Wing;
        const double Beat=Clock*(2.*Pi/60.)*A.Tempo;
        const double Pulse=FMath::Cos(Beat);
        A.Energy+=((bLive ? 1. : .16)-A.Energy)*Decay(6.,Dt);
        const double Energy=A.Energy;
        double Nod,Glance,Tilt,NeckLift,Pick,Hop=0.,Leap=UE_DOUBLE_PI,Stroke=Pulse;
        FTurn Body;
        if (A.Band==Irving) // Both wings leap on the same downbeat.
        {
            Leap=Beat*.25;
            Hop=27.*Accent(Leap);
            Nod=6.+17.*Pulse;
            Glance=Wing*9.*FMath::Sin(Beat*.25);
            Tilt=5.*FMath::Sin(Beat*.5);
            NeckLift=-Hop*.28+3.*Pulse;
            Pick=7.*FMath::Sin(Beat);
            Body={3.+3.*FMath::Cos(Beat-.6),0.,2.*FMath::Sin(Beat*.5-.4)};
        }
        else if (A.Band==TownHall) // A three-count skip and a shared tip of the hats.
        {
            const double Tip=Accent(Beat/6.);
            Leap=Beat/3.+Wing*UE_DOUBLE_PI/3.;
            Hop=10.*Accent(Leap);
            Nod=20.*Tip+5.*Pulse;
            Glance=Wing*13.*Tip;
            Tilt=11.*FMath::Sin(Beat/3.);
            NeckLift=4.*FMath::Sin(Beat/3.);
            Pick=5.*FMath::Sin(Beat+.35*Wing);
            Stroke=FMath::Cos(Beat*.5);
            Body={4.*Tip,4.*FMath::Sin(Beat/3.+.4),3.*FMath::Sin(Beat/3.+.4)};
        }
        else if (A.Band==Bowery) // A slow mirrored sway and answering fret lifts.
        {
            const double Sway=FMath::Sin(Beat*.25);
            Nod=7.*Pulse;
            Glance=Wing*14.*Sway;
            Tilt=Wing*13.*Sway;
            NeckLift=-3.+5.*Wing*Sway;
            Pick=(4.5+2.*Wing*Sway)*FMath::Sin(Beat);
            Body={-2.,Wing*5.*FMath::Sin(Beat*.25+.5),Wing*4.*FMath::Sin(Beat*.25+.5)};
        }
        else if (A.Band==Poisson) // Staggered accents pass across the stage in five.
        {
            Leap=(Beat-Wing*2.*UE_DOUBLE_PI)/5.;
            const double Cue=Accent(Leap);
            Hop=16.*Cue;
            Nod=5.*Pulse+12.*Cue;
            Glance=17.*FMath::Sin(Beat/5.);
            Tilt=9.*Wing*Cue;
            NeckLift=3.*Pulse-5.*Cue;
            Pick=6.*FMath::Sin(Beat+.6*FMath::Sin(Beat/5.));
            Stroke=FMath::Cos(Beat+.4*FMath::Sin(Beat/5.));
            Body={4.*Cue,6.*FMath::Sin(Beat/5.+.4),0.};
        }
        else if (A.Band==Terminal) // Clockwork stops, then a double stroke.
        {
            const double Lock=FMath::Clamp(2.6*FMath::Sin(Beat*.5),-1.,1.);
            Nod=8.+9.*Lock;
            Glance=16.*Lock;
            Tilt=Wing*8.*Lock;
            NeckLift=-4.*Lock;
            Pick=5.*Pulse+2.*FMath::Sin(2.*Beat);
            Stroke=FMath::Cos(2.*Beat);
            Body={0.,5.*FMath::Clamp(2.6*FMath::Sin(Beat*.5+.35),-1.,1.),0.};
        }
        else // Carnegie Hall finishes each phrase with a collective bow.
        {
            const double Bow=Accent(Beat/8.);
            Nod=23.*Bow+5.*Pulse;
            Glance=Wing*10.*(1.-Bow);
            Tilt=6.*FMath::Sin(Beat*.5);
            NeckLift=5.*Bow-2.*Pulse;
            Pick=5.*FMath::Sin(Beat)*(1.-Bow);
            Stroke=FMath::Cos(Beat*.5);
            Body={(bDrums ? 4. : 9.)*Accent(Beat/8.-.12),0.,1.6*FMath::Sin(Beat*.5-.4)};
        }
        if (bDrums)
        {
            // The kit stays planted, so the drummer mostly keeps to the stool.
            Body=Body*.4;
            Leap=UE_DOUBLE_PI;
            Hop=0.;
        }

        // Between songs every band passes the time in its own way.
        const EPlayer Seat=bDrums ? Drummer : A.Wing<0. ? Lead : Rhythm;
        A.Habit.Step(Dt,!bLive && Range<1700.,1,&IdleTimes[Seat],5.,13.);
        const double Off=A.Habit.Weight, Calm=(1.-Off)*FMath::Clamp((1.-Energy)/.84,0.,1.);
        const FPose Idle=Off>0. ? Warmup(Seat,A.Habit.Along(&IdleTimes[Seat]))*Off : FPose{};
        const double Time=Clock+A.Seed*.013, Play=Energy*(1.-.8*Off);

        FPose P;
        P.Body=Body*Play+Idle.Body;
        P.Head=FTurn{Nod,Glance,Tilt}*Play+Quirk(A.Band,Time+1.7*double(Seat))*Calm+Idle.Head;
        P.Z=.5*Calm*FMath::Sin(1.5*Time);
        const double Fret=NeckLift*Play+Idle.Tail.Roll;
        if (bDrums)
        {
            // Each stick reaches its own cymbal.
            for (const double Side : {-1.,1.})
            {
                const double Hit=.5*(1.+Side*Stroke)*Play;
                (Side<0. ? P.Left : P.Right)=FTurn{-7.*(1.-Hit)*(1.-Off),-Side*(5.+8.*Hit)*(1.-Off),Side*(3.+23.*Hit)*(1.-Off)};
            }
        }
        else
        {
            P.Left.Pitch=Pick*Play-.54*Fret;
            P.Right={.8*Fret,-.42*Fret,0.};
        }
        P.Left=P.Left+Idle.Left;
        P.Right=P.Right+Idle.Right;
        P.Stretch=Idle.Stretch+Spring(Leap)*Play;
        P.Brow=Idle.Brow+.4*Energy; P.Smile=Idle.Smile;
        Strike(A,P,Time,Dt,bNear);
        if (auto* Axe=A.Node[JGuitar])
        {
            const FQuat Turn=Quat(P.Body);
            Axe->SetRelativeLocationAndRotation(FVector(0.,0.,P.Z)+Turn.RotateVector(A.Pivot[JGuitar]),Turn*Quat({0.,0.,Fret}));
        }
        A.Hop=Hop*Play;
    }

    // Heads turn first. The body follows with small steps when the head alone
    // is no longer enough. Returns how far the head is turned.
    static double Attend(FActor& A,const FSnazRig& Rig,const FVector& Feet,double Dt,double Range,bool bTalk,bool bOpening)
    {
        if (bOpening) { A.Gaze=FSpring{}; A.Spin=A.Shuffle=0.; return 0.; }
        const bool bSnake=A.Role==ERole::Snake;
        double Yaw=Rig.Base->GetComponentRotation().Yaw;
        const bool bSees=bTalk || (Range<950. && Range>12.), bClose=bTalk || (Range<560. && Range>12.);
        const double Look=bTalk ? 30. : (Rig.Anchor-Feet).Rotation().Yaw;
        A.Noticed=bClose ? A.Noticed+Dt : 0.;
        const double Goal=bClose ? Look : Range>1150. ? A.RestYaw : Yaw;
        const double Gap=Wrap(Yaw-Goal);
        if (bTalk || (FMath::Abs(Gap)>(bClose ? 19. : 4.) && (!bClose || A.Noticed>.22))) A.bTurning=true;
        if (A.bTurning)
        {
            FSpring Turn{Gap,FMath::Clamp(A.Spin,-420.,420.)};
            Turn.Step(0.,bSnake ? .55 : .95,.95,Dt);
            const double Next=Goal+Turn.X;
            A.Steps+=FMath::Abs(Wrap(Next-Yaw))/34.;
            A.Shuffle+=(FMath::Min(1.,FMath::Abs(Turn.V)/70.)-A.Shuffle)*Decay(12.,Dt);
            A.Spin=Turn.V;
            Yaw=Next;
            Rig.Base->SetWorldRotation(FRotator(0.,Yaw,0.));
            if (FMath::Abs(Turn.X)<1. && FMath::Abs(Turn.V)<4.) A.bTurning=false;
        }
        else
        {
            A.Spin=0.;
            A.Shuffle-=A.Shuffle*Decay(12.,Dt);
        }
        const double Limit=bSnake ? 24. : 38., Side=Wrap(Look-Yaw);
        // Nobody can look straight behind. Let the body get there first.
        const double Seen=bSees ? FMath::Clamp(Side,-Limit,Limit)*(1.-Smooth(FMath::Abs(Side),130.,175.)) : 0.;
        return A.Gaze.Step(Seen,bSnake ? 1.1 : 1.8,.78,Dt);
    }

    static void Perform(FActor& A,const FSnazRig& Rig,const FVector& Feet,double Clock,double Dt,bool bTalk,bool bOpening,bool bNear)
    {
        const bool bSnake=A.Role==ERole::Snake;
        const double T=Clock+Rig.Phase, Range=FVector::Dist2D(Feet,Rig.Anchor);
        const double Nearness=bOpening ? 0. : FMath::Clamp((515.-Range)/305.,0.,1.);
        const double Gaze=Attend(A,Rig,Feet,Dt,Range,bTalk,bOpening);
        A.Energy+=((bTalk ? 1. : .14+.56*Nearness)-A.Energy)*Decay(6.,Dt);
        const double Energy=A.Energy;
        const double* Length=&EmoteTimes[A.Who==CastCount ? 0 : A.Who];
        A.Habit.Step(Dt,A.Who!=CastCount && !bTalk && !bOpening && Range<1700.,1,Length,6.,14.);
        const double Off=A.Habit.Weight*(.75+.25*Nearness);
        FPose P;
        if (A.Who!=CastCount && !bSnake) P=SnazActing::Perform(A.Who,T)*(Energy*(1.-.85*A.Habit.Weight));
        P.Tail.Yaw=(9.+11.*Energy)*FMath::Sin(2.3*T);
        if (Off>0.) P.Add(Emote(A.Who,A.Habit.Along(Length)),Off);
        P.Head.Yaw+=Gaze*(1.-.6*A.Habit.Weight);
        // Look up at her when she flies over.
        if (!bTalk && !bOpening && Range<950.)
            P.Head.Pitch-=.75*FMath::Clamp(Degrees(FMath::Atan2(Feet.Z-Rig.Anchor.Z-40.,Range+60.)),0.,38.);
        if (bTalk) P.Smile=FMath::Max(P.Smile,Flick(T,4.7,.75,A.Seed+91));
        if (bSnake)
        {
            const double Sway=FMath::Sin(1.57*T), Nod=FMath::Max(0.,FMath::Sin(3.14*T)), Calm=1.-.8*A.Habit.Weight;
            const FTurn Tilt=P.Head+FTurn{Energy*(-9.+11.*Nod),(5.+7.*Energy)*Sway,Energy*(bTalk ? 9. : 5.)*FMath::Cos(1.57*T)}*Calm;
            const FQuat Turn=Quat(Tilt);
            const FVector NeckAt=A.Pivot[JHead];
            if (auto* Head=A.Node[JHead]) Head->SetRelativeLocationAndRotation(NeckAt,Turn);
            if (auto* Tongue=A.Node[JTongue])
            {
                // Rotate the mouth around the neck as well as rotating the
                // fork, whichever of the two the tongue hangs from.
                const double Lick=FMath::Max(0.,FMath::Cos(2.65*T));
                const double Reach=Lick*Lick*(.68-.32*FMath::Cos(19.*T));
                if (Tongue->IsVisible()!=(Reach>.05)) Tongue->SetVisibility(Reach>.05);
                Tongue->SetRelativeScale3D(FVector(FMath::Max(.05,Reach),.2+.8*Reach,1.));
                if (A.bOnHead[JTongue]) Tongue->SetRelativeLocationAndRotation(A.Pivot[JTongue],FQuat::Identity);
                else Tongue->SetRelativeLocationAndRotation(NeckAt+Turn.RotateVector(A.Pivot[JTongue]-NeckAt),Turn);
            }
            Face(A,P,Tilt,NeckAt,Turn,T,Dt,bNear);
            return;
        }
        const double Breath=FMath::Sin((1.45+.07*A.Who)*T);
        P.Z+=.7*Breath;
        P.Left.Roll+=1.2*Breath; P.Right.Roll-=1.2*Breath;
        // Little steps on the spot while the body comes round.
        const double Step=FMath::Sin(UE_DOUBLE_PI*A.Steps), Lift=A.Who==Boaty ? 1.2 : 4.;
        P.LiftL+=Lift*A.Shuffle*FMath::Max(0.,Step);
        P.LiftR+=Lift*A.Shuffle*FMath::Max(0.,-Step);
        P.Body.Roll+=2.5*A.Shuffle*Step;
        Strike(A,P,T,Dt,bNear);
    }

    static void Headline(FActor& A,const FSnazRig& Rig,double Clock,double Dt,double ShowTime,bool bTalk,double Range,bool bNear)
    {
        const bool bShow=ShowTime>=0.;
        const double T=Clock+Rig.Phase, S=FMath::Max(0.,ShowTime);
        const double Glide=bShow ? FMath::Sin(S*1.3)*26. : 0.;
        const double Spin=S>7. && S<15. ? 90.*(S-7.) : 0.;
        const double Bow=S>19. ? -33.*FMath::Sin((S-19.)*UE_DOUBLE_PI/3.) : 0.;
        Rig.Base->SetWorldLocationAndRotation(Rig.Anchor+FVector(0,Glide,bShow ? 3.*FMath::Abs(FMath::Sin(S*3.1)) : 0.),
            FRotator(-Bow,Spin+Glide*.55,0.));
        const double Swing=FMath::Sin(2.1*T);
        FPose P;
        P.Head={Swing*(bTalk ? 12. : 3.),FMath::Sin(T*1.4)*6.,bTalk ? 8. : 0.};
        // A dancer keeps her eyes on the house until the last moment.
        if (Spin>0.) P.Head.Yaw=FMath::Clamp(Wrap(-Spin),-58.,58.)*Window(S,7.,7.3,14.6,15.);
        for (const double Side : {-1.,1.})
        {
            FTurn& Arm=Side<0. ? P.Left : P.Right;
            Arm.Pitch=Side*Swing*(bTalk ? 14. : 5.);
            if (!bShow) continue;
            const double Wave=FMath::Sin(S*5.72);
            Arm.Pitch=S<7. ? -93.+Side*Wave*41. : -25.;
            Arm.Roll=-Side*(S<7. ? 19. : S<15. ? 93.+Wave*44. : S<19. ? 147. : 62.);
        }
        const double Shift=FMath::Sin(bShow ? 1.3*S+.6 : .83*T);
        P.Y=2.6*Shift;
        P.Body={0.,2.*Shift,-2.4*Shift};
        P.Head.Roll+=2.*Shift;
        P.Z=.8*FMath::Sin(1.5*T);
        if (bShow) P.Stretch=.024*Window(S,14.9,15.3,18.6,19.1)-.03*Window(S,14.6,14.9,14.95,15.1);
        A.Habit.Step(Dt,!bShow && !bTalk && Range<1800.,3,DivaTimes,5.,12.);
        if (A.Habit.Weight>0.)
        {
            P=P*(1.-.8*A.Habit.Weight);
            P.Add(DivaAct(A.Habit.Act,A.Habit.Along(DivaTimes)),A.Habit.Weight);
        }
        if (bTalk) P.Smile=FMath::Max(P.Smile,Flick(T,5.2,.8,A.Seed+91));
        // One number runs into the next instead of cutting between them.
        const double Ease=A.bFresh ? 1. : Decay(15.,Dt);
        A.ArmL=A.ArmL+(P.Left+A.ArmL*-1.)*Ease;
        A.ArmR=A.ArmR+(P.Right+A.ArmR*-1.)*Ease;
        P.Left=A.ArmL; P.Right=A.ArmR;
        Strike(A,P,T,Dt,bNear);
    }

    // The delivery at the tree. The envelope and the page are matched to her
    // palms, so these arms follow the intro clock and nothing else.
    static void ReadLetter(FActor& A,const FSnazRig& Rig,const FVector& Feet,double Now,double T,double Dt)
    {
        const auto Cue=[Now](double From,double To){return FMath::SmoothStep(From,To,Now);};
        const double Reach=Cue(SnazIntro::ArriveAt-.1,SnazIntro::TakeAt), Lift=Cue(SnazIntro::TakeAt,SnazIntro::ReadAt);
        // Follow Fleur, reach down to her muzzle and lift the letter
        // to read. The shoulder joint is 44 cm from the fingertips.
        const double Read=Cue(SnazIntro::ReadAt,SnazIntro::ReadAt+.7), Swing=FMath::Sin(2.1*T);
        Rig.Base->SetWorldLocation(Feet+FVector(0.,0.,1.6*(1.+Swing)));
        Rig.Base->SetWorldRotation(FMath::RInterpTo(Rig.Base->GetComponentRotation(),FRotator(0.,15.-15.*Reach-6.*Lift,0.),Dt,15.f));
        FPose P;
        P.Head={13.+15.*Cue(SnazIntro::WalkAt,SnazIntro::ArriveAt)-13.*Lift+2.*Swing,21.-8.*Reach-9.*Read,5.*FMath::Sin(2.*Now)};
        P.Left={FMath::Lerp(-5.*Swing,-50.-30.*Lift-17.*Read,Reach),-16.*Read,0.};
        P.Right={FMath::Lerp(5.*Swing,-89.,Read),16.*Read,0.};
        P.Brow=Read;
        P.Smile=Window(Now,SnazIntro::ReadAt+2.6,SnazIntro::ReadAt+2.8,SnazIntro::ReadAt+3.3,SnazIntro::ReadAt+3.5);
        A.Haste=A.Bank=A.Look=A.Squash=A.Dip=FSpring{};
        A.Move=A.Air=A.Fly=A.Dance=A.Stair=A.Wind=0.;
        A.WasFeet=Feet;
        A.WasYaw=Rig.Base->GetComponentRotation().Yaw;
        Strike(A,P,T,Dt,true);
    }

    struct FMoment
    {
        FName Talking, Performing;
        double Clock=0., Stroking=0.;
        bool bOpening=false, bOnRide=false, bSeated=false;
        // On a couch or a chair of her own, and how far round Ada is.
        bool bChair=false;
        double Beside=0.;
        // A conversation is on the card: who has the line, for how long, and how
        // it goes. Talking stays empty for the one at her own lot.
        bool bCard=false;
        FString Speaking, Line;
        double Said=0.;
        // Rob is standing beside her while they talk.
        bool bRob=false;
        FVector Rob=FVector::ZeroVector;
        // Confetti in the air, a friend just caught, a blow just taken.
        bool bCheer=false, bWon=false, bStruck=false, bLanded=false;
        double Won=0.;
        // Somebody's face on the screen, a duel, or a putter in her hand: no
        // business of her own.
        bool bElsewhere=false;
        // The nearest pet at her feet, if anybody is.
        bool bPet=false;
        FVector Pet=FVector::ZeroVector;
    };

    // What the evening does to her face, once the pose is known. Brows and
    // smiles go into P.
    static FMood Feel(FActor& A,const FMoment& Scene,FPose& P,double T,double Dt)
    {
        FMood Mood;
        const bool bCard=Scene.bCard, bHers=bCard && Scene.Speaking==TEXT("Snazzica");
        // While Rob speaks, on the card or in a recording, she listens. No
        // mouth moves, nothing is added, and no party starts right after it.
        const bool bRob=bCard && (Scene.Speaking.IsEmpty() || Scene.Speaking.StartsWith(TEXT("Rob")));
        A.Hush=bRob ? 2. : FMath::Max(0.,A.Hush-Dt);
        if (bRob || (A.Hush>0. && !bCard && !Scene.bWon))
        {
            P.Smile=0.;
            Mood.bSlow=bRob;
            return Mood;
        }
        if (bHers)
        {
            const double Length=Speech(Scene.Line.Len()), Since=Scene.Said;
            const uint32 Seed=A.Seed+uint32(Scene.Line.Len())*31u;
            Mood.bTalking=Since<Length;
            if (Syllable(Since,Length,Seed)) Mood.Mouth=Gasping;
            P.Smile=0.;
            if (Scene.Line.EndsWith(TEXT("?")))
            {
                const double Ask=Window(Since,.45*Length,.75*Length,Length+.6,Length+1.);
                P.Brow=FMath::Max(P.Brow,Ask);
                Mood.Lift=Ask;
            }
            else if (Scene.Line.EndsWith(TEXT("!")) && Since>=Length && Since<Length+1.3) Mood.Mouth=Grinning;
        }
        else if (bCard)
        {
            // Listening to a friend, with a grin of her own now and then.
            P.Smile=0.;
            if (Flick(T,5.6,1.7,A.Seed+8)>.6) { Mood.Mouth=Grinning; P.Brow=.5; }
        }
        else if (Scene.bWon)
        {
            // Eyes shut for the leap, then wide open again. She wants to see it.
            Mood.Mouth=Grinning;
            P.Brow=.7;
            P.Smile=Scene.Won<1.5 ? .95 : Flick(T,2.6,1.1,A.Seed+93);
        }
        else if (Scene.bStruck || A.Plunge>.35 || (A.Drop>0. && A.Drop<.45))
        {
            Mood.Mouth=Gasping;
            P.Brow=1.; P.Smile=0.;
        }
        else if (A.Drop>0.) { Mood.Mouth=Grinning; P.Smile=.9; P.Brow=.6; }
        else if (Scene.bLanded) Mood.Mouth=Grinning;
        else if (Scene.bCheer) { Mood.Mouth=Grinning; P.Smile=.95; P.Brow=.5; }
        else if (Scene.Stroking>.4) Mood.Mouth=Grinning;
        else if (A.Dance>.6 && P.Smile>.3) Mood.Mouth=Grinning;
        return Mood;
    }

    static void Star(FActor& A,const FSnazRig& Rig,const ASnazPawn& Hero,const FMoment& Scene,double RawDt)
    {
        const FVector Feet=Hero.GetActorLocation();
        const double T=Scene.Clock+Rig.Phase, Now=Hero.IntroTime, Dt=FMath::Clamp(RawDt,.0001,.1);
        if (Scene.bOpening && Now>=SnazIntro::WalkAt && Now<SnazIntro::CraneAt)
        {
            ReadLetter(A,Rig,Feet,Now,T,Dt);
            return;
        }
        const bool bTalk=!Scene.Talking.IsNone();
        const bool bSit=Scene.bSeated || Hero.bDriving, bRide=Scene.bOnRide || Hero.bDriving;
        const bool bWalk=Hero.bMoving && !bRide && !Hero.bFlying;
        const bool bDance=!Hero.bDriving && !Scene.Performing.IsNone() && !bTalk && !Hero.bMoving && !Hero.bBuilding;
        const bool bAir=!bRide && !Hero.bFlying && !Hero.bGrounded && !Scene.bOpening;

        // Measure her from outside. Trips across town are not a stride.
        FVector Travel=A.bFresh ? FVector::ZeroVector : Feet-A.WasFeet;
        if (Travel.SizeSquared()>FMath::Square(260.)) { Travel=FVector::ZeroVector; A.Stair=0.; }
        A.WasFeet=Feet;
        const double Gone=Travel.Size2D(), Speed=Gone/FMath::Max(RawDt,.0001), Climb=Travel.Z/FMath::Max(RawDt,.0001);

        // Kerbs and steps move the pawn at once. Let the body catch up.
        if (!bAir && !A.bWasAir && A.bWasGrounded && Hero.bGrounded && !bRide && FMath::Abs(Travel.Z)>1.5)
            A.Stair=FMath::Clamp(A.Stair-Travel.Z,-52.,52.);
        A.Stair-=A.Stair*Decay(17.,Dt);
        A.bWasGrounded=Hero.bGrounded;

        // The same tape measure as the pawn's footsteps, so that a boot lands
        // when it is heard. The stride leans gently towards it.
        if (bWalk && Hero.bGrounded)
        {
            A.Distance+=Gone;
            if (A.Distance>StepLength) { A.Distance=0.; A.Foot^=1; }
            A.Phase+=.5*Gone/StepLength;
            A.Phase+=Wrap(360.*(.5*(A.Foot+A.Distance/StepLength)-A.Phase))/360.*Decay(6.,Dt);
        }
        else if (bAir) A.Phase+=.35*Dt;
        A.Phase-=FMath::FloorToDouble(A.Phase);

        const auto Ease=[Dt](double& V,double Goal,double Rate){V+=(Goal-V)*Decay(Rate,Dt);};
        Ease(A.Move,bWalk ? 1. : 0.,bWalk ? 18. : 13.);
        if (bWalk) { Ease(A.Pace,Smooth(Speed,15.,330.),12.); Ease(A.Run,FMath::Clamp((Speed-440.)/330.,0.,1.),7.); }
        Ease(A.Dance,bDance && !bSit ? 1. : 0.,bDance ? 7. : 14.);
        Ease(A.Fly,Hero.bFlying && !bRide ? 1. : 0.,9.);
        Ease(A.Wind,bRide ? .5 : FMath::Clamp(Speed/900.,0.,1.),6.);

        // Leaving the ground stretches her, landing folds her up for a moment.
        if (bAir)
        {
            if (!A.bWasAir)
            {
                A.AirTime=0.;
                A.Rising=Climb>250. ? 1. : 0.;
                if (Climb>250.) { A.Squash.V-=1.5; A.Dip.V-=70.; }
            }
            A.AirTime+=Dt;
            A.Fall=FMath::Max(0.,-Climb);
            Ease(A.Rising,FMath::Clamp(Climb/560.,-1.,1.),16.);
        }
        else if (A.bWasAir && !Hero.bFlying && A.AirTime>.1)
        {
            const double Impact=FMath::Clamp(A.Fall/1000.,.15,1.);
            A.Squash.V-=2.1*Impact;
            A.Dip.V-=165.*Impact;
        }
        A.bWasAir=bAir;
        // Stepping off a kerb is not a jump.
        Ease(A.Air,bAir && (A.Rising>.2 || A.AirTime>.09) ? 1. : 0.,bAir ? 20. : 17.);
        A.Squash.Step(A.Air*.034*FMath::Abs(A.Rising),4.4,.4,Dt);
        A.Squash.Limit(.06);
        A.Dip.Step(0.,3.7,.42,Dt);
        A.Dip.Limit(7.5);

        // The top half is late for every start and late for every stop.
        const double Quick=bWalk ? FMath::Min(1.2,Speed/810.) : 0.;
        const double Lurch=A.Haste.Step(Quick,2.3,.4,Dt)-Quick;

        // She and the band share a tempo, but nobody can bounce at 168.
        if (bDance)
        {
            EBand Band;
            A.Tempo=Tempo(Scene.Performing,Band);
            if (A.Tempo>120.) A.Tempo*=.5;
        }
        const double Beat=Scene.Clock*(2.*Pi/60.)*A.Tempo;
        if (bRide)
        {
            // Keep the hips in the seat when the car pitches and banks.
            const FVector Seat=Hero.bDriving ? FVector(0,0,-16.) : Scene.bSeated ? Hero.GetActorQuat().RotateVector(FVector(0,0,-31.)) : FVector::ZeroVector;
            Rig.Base->SetWorldLocationAndRotation(Feet+Seat,Hero.GetActorQuat()*FQuat(FVector::UpVector,UE_DOUBLE_PI));
            A.Bank=FSpring{};
        }
        else
        {
            // The model looks down -X. Keep her expression in view on each close-up.
            const double Heading=bTalk ? (Scene.Talking==TEXT("home") ? -22. : -47.)
                : Hero.GetActorRotation().Yaw+180.+13.*A.Dance*FMath::Sin(.5*Beat);
            const double Was=Rig.Base->GetComponentRotation().Yaw;
            const double Yaw=A.bFresh ? Heading : Was+Wrap(Heading-Was)*Decay(15.,Dt);
            const double Rate=A.bFresh || bDance ? 0. : FMath::Clamp(Wrap(Yaw-A.WasYaw)/Dt,-500.,500.);
            const double Bank=A.Bank.Step(-Rate*.034*A.Move*(.55+.45*A.Run),2.1,.5,Dt);
            const FVector Seat=Scene.bChair ? FVector(0,0,-51.) : Scene.bSeated ? Hero.GetActorQuat().RotateVector(FVector(0,0,-31.)) : FVector(0.,0.,A.Stair);
            Rig.Base->SetWorldLocationAndRotation(Feet+Seat,FRotator(0.,Yaw,Bank));
        }
        // Eyes reach the corner first.
        const double YawNow=Rig.Base->GetComponentRotation().Yaw;
        const double Turning=A.bFresh || bDance ? 0. : FMath::Clamp(Wrap(YawNow-A.WasYaw)/Dt,-400.,400.);
        A.WasYaw=YawNow;
        const double Lead=A.Look.Step(Turning*(bSit ? .1 : .055),2.6,.7,Dt);

        FPose P;
        if (bSit)
        {
            P.LegL=P.LegR=Hero.bDriving ? -62. : -67.;
            P.Left.Pitch=P.Right.Pitch=-42.;
            if (Hero.bDriving)
            {
                // Hands in to the yoke, one pushing and one pulling on a
                // bend. The rig faces back, so armL is on the right.
                const double Steer=FMath::Clamp(.07*Turning,-6.,6.);
                P.Left={-42.+Steer,0.,-10.};
                P.Right={-42.-Steer,0.,10.};
            }
            P.Head={1.5*FMath::Sin(2.1*T)-FMath::Clamp(Climb*.012,-8.,8.),FMath::Clamp(Lead,-26.,26.)+4.*Glance(T,2.6,A.Seed),0.};
            if (Scene.bChair)
            {
                // Hands in her lap, and feet that don't reach the floor.
                P.LegL=-76.+7.*FMath::Sin(2.3*T);
                P.LegR=-76.-7.*FMath::Sin(2.3*T);
                P.Left={-36.+FMath::Sin(1.9*T),0.,8.};
                P.Right={-36.+FMath::Sin(1.9*T),0.,-8.};
                P.Head.Yaw+=15.*Glance(T,3.4,A.Seed+3);
                P.Head.Roll=4.*Glance(T,5.1,A.Seed+6);
                P.Smile=.8*Flick(T,4.7,2.1,A.Seed+9);
                if (Scene.Stroking>0.)
                {
                    const double K=Scene.Stroking, Side=Scene.Beside<0. ? -1. : 1.;
                    const FTurn Reach={-58.+7.*FMath::Sin(Scene.Clock*12.),0.,Side*-34.};
                    FTurn& Arm=Side>0. ? P.Left : P.Right;
                    Arm=Arm*(1.-K)+Reach*K;
                    P.Head.Yaw=FMath::Lerp(P.Head.Yaw,Side*38.,K);
                    P.Head.Pitch+=9.*K;
                    P.Smile=FMath::Max(P.Smile,K*Flick(T,3.1,1.9,A.Seed+10));
                }
            }
            // Over the top with a gasp, then she holds on and loves it.
            if (Scene.bSeated && Climb<-420.) A.Drop+=Dt;
            else if (Climb>-120. || !Scene.bSeated) A.Drop=0.;
            A.Plunge=0.; A.Up=0.;
            A.Habit.Step(Dt,false,HeroActs,HeroTimes,7.,15.);
            const FMood Mood=Feel(A,Scene,P,T,Dt);
            Strike(A,P,T,Dt,true,Most,Mood);
            return;
        }

        // Shift her weight from one hip to the other every few seconds.
        A.HipWait-=Dt;
        if (A.HipWait<=0.) { A.HipGoal=-A.HipGoal; A.HipWait=4.5+5.*Random(A.Seed,uint32(Scene.Clock*10.)); }
        Ease(A.Hip,A.HipGoal,2.6);
        P=Stand(T,A.Hip);
        const double Still=(1.-A.Move)*(1.-A.Dance);
        // The camera is high up. When she stops she looks up at it, unless it
        // is behind her or she has something to do.
        A.Drop=0.;
        A.Plunge=bAir && Climb<-150. ? A.Plunge+Dt : 0.;
        const FVector View=Hero.Camera->GetComponentLocation()-Feet;
        const double Aside=Wrap(View.Rotation().Yaw-(YawNow+180.));
        const bool bIdle=!bWalk && !bTalk && !bDance && !bAir && !Hero.bFlying && !Hero.bBuilding && Scene.Stroking<=0. && !Scene.bOpening;
        Ease(A.Up,bIdle && !Scene.bRob ? 1.-Smooth(FMath::Abs(Aside),48.,66.) : 0.,bIdle ? 3. : 9.);
        P.Head.Pitch-=13.*A.Up;
        P.Head.Yaw+=A.Up*Clamp(.4*Aside,-18.,18.);
        P.Head.Yaw+=Still*(bTalk ? 4. : 13.)*Glance(T,2.9,A.Seed+3);
        P.Head.Pitch+=Still*3.*Glance(T,3.7,A.Seed+4);
        // At the gate she looks at him. He is a head taller, so she looks up.
        Ease(A.Heed,Scene.bRob ? 1. : 0.,4.);
        if (A.Heed>.001 && Scene.bRob)
        {
            const double Way=Wrap((Scene.Rob-Feet).Rotation().Yaw-(YawNow+180.));
            P.Head.Yaw+=A.Heed*(Clamp(Way,-32.,32.)-.7*P.Head.Yaw);
            P.Head.Pitch-=6.*A.Heed;
        }
        if (bTalk)
        {
            // She is a good listener, with the odd nod and an open hand.
            P.Head.Pitch+=5.*FMath::Sin(9.*T)*Flick(T,3.9,.9,A.Seed+5);
            P.Head.Roll+=5.*Glance(T,4.3,A.Seed+6);
            const double Hand=Flick(T,6.3,1.9,A.Seed+7);
            P.Left=P.Left+FTurn{-34.,0.,9.}*Hand;
        }

        const bool bFree=!bWalk && !bDance && !bTalk && !bAir && !Hero.bFlying && !Hero.bBuilding && Scene.Stroking<=0. &&
            !Scene.bElsewhere && (!Scene.bOpening || Now>=SnazIntro::Duration) && (A.Habit.Act!=PeekPet || Scene.bPet);
        A.Habit.Step(Dt,bFree,Scene.bPet ? HeroActs : PeekPet,HeroTimes,7.,15.);
        if (A.Habit.Weight>0.)
        {
            // The hands of an act are aimed from hanging arms.
            const FTurn Left=P.Left*(1.-A.Habit.Weight), Right=P.Right*(1.-A.Habit.Weight);
            P=P*(1.-.6*A.Habit.Weight);
            P.Left=Left; P.Right=Right;
            FPose Act=HeroAct(A.Habit.Act,A.Habit.Along(HeroTimes));
            if (A.Habit.Act==PeekPet && Scene.bPet)
            {
                // Lean over towards the pet, and look the rest of the way. The
                // model faces back, so its front is at 180 degrees.
                const double Way=Clamp(Wrap((Scene.Pet-Feet).Rotation().Yaw-YawNow-180.),-75.,75.)*UE_DOUBLE_PI/180.;
                const double Lean=Act.Body.Pitch;
                Act.Body={Lean*FMath::Cos(Way),14.*FMath::Sin(Way)*Lean/16.,-.8*Lean*FMath::Sin(Way)};
                Act.Head.Yaw+=38.*FMath::Sin(Way)*Lean/16.;
            }
            P.Add(Act,A.Habit.Weight);
        }
        if (A.Move>.001) P.Blend(Stride(A.Phase,A.Run),A.Move*FMath::Max(.3,A.Pace));
        if (A.Dance>.001) P.Blend(Groove(Beat),A.Dance);
        if (A.Fly>.001) P.Blend(Glide(T,FMath::Clamp(Speed/900.,0.,1.)),A.Fly*(1.-A.Dance));
        if (A.Air>.001) P.Blend(Leap(A.Rising),A.Air);

        P.Body.Pitch+=15.*Lurch;
        P.Head.Pitch-=4.*Lurch;
        P.Left.Pitch+=26.*Lurch; P.Right.Pitch+=26.*Lurch;
        P.Head.Yaw+=FMath::Clamp(Lead,-20.,20.)*A.Move;
        P.Z+=A.Dip.X;
        P.Head.Pitch-=1.1*A.Dip.X;
        P.Left.Roll-=1.6*A.Dip.X; P.Right.Roll+=1.6*A.Dip.X;
        P.Stretch+=A.Squash.X;

        if (Scene.Stroking>0. && !Hero.bMoving && !Scene.bOpening && !bTalk)
        {
            // Her palm belongs on Ada's fringe, so the body stays put.
            const double Blend=Scene.Stroking;
            const FTurn Head=P.Head+FTurn{9.,-19.,0.}*Blend;
            P.Right=P.Right*(1.-Blend)+FTurn{-70.+6.*FMath::Sin(Scene.Clock*12.),0.,0.}*Blend;
            P.Body=P.Body*(1.-Blend);
            P.X*=1.-Blend; P.Y*=1.-Blend; P.Z*=1.-Blend;
            P.Head=Head;
            P.Smile=FMath::Max(P.Smile,Blend*Flick(T,3.1,1.9,A.Seed+9));
        }
        FMood Mood=Feel(A,Scene,P,T,Dt);
        if (A.Habit.Weight>.5 && Mood.Mouth==Resting && A.Hush<=0. && !Scene.bCard) Mood.Mouth=HeroMouth(A.Habit.Act,A.Habit.Along(HeroTimes));
        Strike(A,P,T,Dt,true,.06,Mood);
    }
}

void ASnazCity::Animate(FSnazRig& Rig, float Dt, bool bRefreshAll)
{
    using namespace SnazTroupe;
    if (Troupe.Num()!=Rigs.Num()) Troupe.SetNum(Rigs.Num());
    const int32 Index=int32(&Rig-Rigs.GetData());
    FActor& A=Troupe[Index];
    if (A.Base.Get()!=Rig.Base || A.Joints!=Rig.Joints.Num()) Enrol(A,Rig,Index);

    const bool bPlayer=A.Role==ERole::Hero;
    const bool bBand=A.Role==ERole::Drums || A.Role==ERole::Guitar;
    const FVector Feet=Hero->GetActorLocation();
    const bool bPet=A.Role==ERole::Pet || A.Role==ERole::Snake;
    const bool Visible=bPet ? Pets->Shown(*this,*Hero,Rig,Dt) : Progress>=Rig.Unlock && (bPlayer ? !bHidePassenger && !Hero->bEnclosed && !FramingAda() : FVector::DistSquared2D(Feet,Rig.Anchor)<FMath::Square(4900.));
    const bool bChanged=Rig.Base->IsVisible()!=Visible;
    if (bChanged) Rig.Base->SetVisibility(Visible,true);
    if (bPet)
    {
        // Spookerton shares the street cast's manners while he is at home.
        const bool bPosed=Pets->Animate(*this,*Hero,Rig,Dt,Visible);
        if (A.bFleur) SnazLetter::Pose(Rig,Rigs,Hero->IntroTime,bOpening && Visible);
        if (bPosed) { A.bFresh=true; return; }
    }
    if (!Visible) return;
    if (bChanged) { A.bFresh=true; A.Owed=0.; }
    if (bPlayer)
    {
        FMoment Scene;
        Scene.Talking=Talking; Scene.Performing=Performing;
        Scene.Clock=Clock; Scene.Stroking=Pets->Stroking();
        Scene.bOpening=bOpening; Scene.bOnRide=bOnRide;
        Scene.bChair=!bSeated && Hero->OnSeat();
        Scene.bSeated=bSeated || Scene.bChair;
        if (Scene.bChair && Scene.Stroking>0.)
        {
            // The rig faces back, so her left arm is the one named armR.
            const double Way=(AdaHead()-Feet).Rotation().Yaw;
            Scene.Beside=FMath::FindDeltaAngleDegrees(Hero->GetActorRotation().Yaw,Way);
        }
        Scene.bCheer=Burst>0.f;
        if (const auto* PC=Cast<ASnazController>(Hero->GetController()))
        {
            Scene.bCard=PC->Screen==TEXT("Talk");
            Scene.bElsewhere=PC->bActivity || PC->Screen==TEXT("Talk") || PC->Screen==TEXT("Battle");
            if (Scene.bCard)
            {
                Scene.Speaking=Speaking; Scene.Line=PC->Line;
                Scene.Said=GetWorld()->GetTimeSeconds()-SpokeAt;
                Scene.bRob=Hero->RobAt(Scene.Rob,true);
            }
            if (PC->Screen==TEXT("Battle"))
            {
                using SnazDuel::EPhase;
                const auto& Round=PC->Battle.State;
                Scene.bWon=PC->Battle.Caught();
                Scene.Won=FMath::Max(0.,Round.Elapsed-1.5); // the ball clicks shut at 1.5
                Scene.bStruck=Round.Phase==EPhase::Return && !Round.bBlocked && !Round.bDodged;
                Scene.bLanded=(Round.Phase==EPhase::Clash && Round.bHit && Round.Progress()>.5) || (Round.Phase==EPhase::Flight && Round.bHit);
                Scene.bCheer=false;
            }
        }
        Scene.bPet=Pets->Nearby(Feet,160.,Scene.Pet);
        Star(A,Rig,*Hero,Scene,Dt);
        return;
    }

    // Everyone poses from the shared clock, so a performer across the street
    // or behind the camera can miss frames without falling out of step. Keep
    // concerts, shows, conversations and the first visible frame at full rate.
    A.Owed+=Dt;
    const bool bTalk=Talking==Rig.Stop, bLive=Performing==Rig.Stop;
    const bool bShow=A.Role==ERole::Diva && ShowTime>=0.f;
    const double Range=FVector::Dist2D(Feet,Rig.Anchor);
    if (!bRefreshAll && !bChanged && !bTalk && !bLive && !bShow)
    {
        const auto* Seen=Cast<UPrimitiveComponent>(A.Node[JCore]);
        if (Range>2200. || (Seen && !Seen->WasRecentlyRendered(.25f))) return;
    }
    const double Step=FMath::Clamp(A.Owed,.0001,.2);
    A.Owed=0.;
    const bool bNear=Range<2000. || bTalk;
    if (bBand)
    {
        Play(A,Clock,Step,bLive,Range,bNear);
        Rig.Base->SetRelativeLocation(Rig.Anchor+FVector(0.,0.,A.Hop));
    }
    else if (A.Role==ERole::Diva) Headline(A,Rig,Clock,Step,ShowTime,bTalk,Range,bNear);
    else SnazTroupe::Perform(A,Rig,Feet,Clock,Step,bTalk,bOpening,bNear);
    if (A.Role==ERole::Snake) Pets->Speak(Rig); // his mouth, while he has the line
}
