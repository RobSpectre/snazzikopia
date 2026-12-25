#include "SnazBattle.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

namespace SnazShowdown
{
    struct FChallenger
    {
        const TCHAR* Stop;
        const TCHAR* Rig;
        const TCHAR* Name;
        const TCHAR* Move;
        const TCHAR* Challenge;
        const TCHAR* Line;
        const TCHAR* Quip;
        FColor Tint;
    };

    static const FChallenger CastList[]={
        {TEXT("bowery"),TEXT("rave"),TEXT("Raveesonic"),TEXT("Feedback Blast"),
            TEXT("Nobody gets backstage without a sound check."),
            TEXT("I packed earplugs for two."),
            TEXT("Fleur caught the laser dot. The crowd goes wild."),FColor(255,56,139)},
        {TEXT("magic"),TEXT("abra"),TEXT("Abracodex"),TEXT("Card Trick"),
            TEXT("For my next trick, I will not be caught."),
            TEXT("Pick a card. You two keep pulling the same one."),
            TEXT("Was this your card? Fleur is sitting on it."),FColor(124,245,218)},
        {TEXT("jim"),TEXT("beetel"),TEXT("Beeteljim"),TEXT("Pumpkin Panic"),
            TEXT("House rule. You may keep any ghoul you can catch."),
            TEXT("I’m keeping the pumpkin. It’s seasonal somewhere."),
            TEXT("Ada says that is not a pumpkin. That is a ball."),FColor(255,135,30)},
        {TEXT("shed"),TEXT("basq"),TEXT("Basquiatrix"),TEXT("Wet Paint"),
            TEXT("I only paint people who can duck."),
            TEXT("Hold still. I’m painting the two of you from memory."),
            TEXT("Molly ran through the wet paint. It’s a masterpiece."),FColor(246,215,45)},
        {TEXT("picnic"),TEXT("boaty"),TEXT("Boaty McBoatface"),TEXT("Harbor Splash"),
            TEXT("I only sail with people who can catch me. Ready, Captain?"),
            TEXT("Permission to come aboard, Captain Jess?"),
            TEXT("Molly made a whirlpool. Boaty is a little seasick."),FColor(82,193,255)},
        {TEXT("firehouse"),TEXT("doc"),TEXT("Doctor Stankman"),TEXT("Ecto Sneeze"),
            TEXT("The boss will see you now."),
            TEXT("Diagnosis confirmed. You’re both incurable."),
            TEXT("The doctor is getting very, very sleepy."),FColor(172,252,77)}
    };

    struct FHelper { const TCHAR* Rig; const TCHAR* Name; const TCHAR* Assist; const TCHAR* Effect; };
    static const FHelper Helpers[SnazDuel::PetCount]={
        {TEXT("fleur"),TEXT("Fleur"),TEXT("Pounce"),TEXT("Guard down, and a wider stripe to hit.")},
        {TEXT("molly"),TEXT("Molly"),TEXT("Zoomies"),TEXT("Everything else is in slow motion.")},
        {TEXT("ada"),TEXT("Ada"),TEXT("Fetch"),TEXT("She’ll catch one attack and one loose throw.")},
        {TEXT("spook"),TEXT("Spookerton"),TEXT("Hypno-coil"),TEXT("Look into his eyes. The throw gets easier.")}
    };

    static int32 Lookup(FName Stop)
    {
        for (int32 I=0; I<6; ++I) if (Stop==CastList[I].Stop) return I;
        return INDEX_NONE;
    }

    // Moments within a phase, in seconds, shared by pose, props and sound.
    static constexpr float StrikeLands=.326f, PounceLands=.74f, SpitLeaves=.66f, SpitLands=.96f, Click=1.5f;
    static constexpr float Shakes[]={.68f,.95f,1.22f};
    static constexpr float HitStop=.075f;
    // After the click, in seconds. She leaps, the rival pops back out as a
    // friend, and everybody has their own way of celebrating.
    static constexpr float Leap=.16f, Landing=.66f, Hello=.44f;

    static double Ease(double U)
    {
        U=FMath::Clamp(U,0.,1.);
        return U*U*(3.-2.*U);
    }

    static double Ease(double T,double From,double To) { return Ease((T-From)/(To-From)); }

    static double Arch(double U) { return FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(U,0.,1.)); }

    // Everyone in the cast looks down local -X.
    static double Facing(FVector Way) { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X))+180.; }

    static FSnazPart& Blob(TArray<FSnazPart>& Parts,FVector Center,FVector Size,FColor Tint,
        bool bGlow=false,double Roll=0.,uint8 Shape=1)
    {
        auto& P=Parts.Emplace_GetRef(Center,Size,Tint,bGlow);
        P.Shape=Shape;
        P.Rotation=FQuat(FVector::ForwardVector,Roll);
        return P;
    }

    // Two plump lobes leaning together. Reads as a heart from any angle.
    static void Heart(TArray<FSnazPart>& Parts,FVector At,double Size,FColor Tint,bool bGlow)
    {
        for (const double Side : {-1.,1.})
            Blob(Parts,At+FVector(0,Side*.17*Size,0),FVector(.42,.56,.98)*Size,Tint,bGlow,Side*.62);
    }

    // Eyes with a catchlight, blush and a small open smile.
    static void Smile(TArray<FSnazPart>& Parts,FVector At,double Size,FColor Cheek)
    {
        const FColor Ink(39,12,63),Cream(255,250,235);
        for (const double Side : {-1.,1.})
        {
            Blob(Parts,At+FVector(0,Side*.27,.05)*Size,FVector(.13,.19,.26)*Size,Ink);
            Blob(Parts,At+FVector(-.06,Side*.27-.035,.11)*Size,FVector(.06,.08,.09)*Size,Cream,true);
            Blob(Parts,At+FVector(.02,Side*.42,-.12)*Size,FVector(.08,.17,.10)*Size,Cheek);
        }
        Blob(Parts,At+FVector(0,0,-.12)*Size,FVector(.10,.20,.15)*Size,Ink);
        Blob(Parts,At+FVector(-.03,0,-.16)*Size,FVector(.08,.12,.07)*Size,FColor(255,96,138));
    }

    // Five fat points around a bright middle.
    static TArray<FSnazPart> Star(FColor Tint,bool bFace)
    {
        TArray<FSnazPart> Parts;
        for (int32 I=0; I<5; ++I)
        {
            const double A=I*UE_DOUBLE_PI*.4;
            const FVector Way(0,-FMath::Sin(A),FMath::Cos(A));
            // The cone runs along +Y, so a quarter turn stands it upright.
            Blob(Parts,Way*8.5,FVector(8,17,13),Tint,true,A+UE_DOUBLE_PI*.5,4);
            Blob(Parts,Way*13.,FVector(4.5,4.5,4.5),Tint,true);
        }
        Blob(Parts,FVector::ZeroVector,FVector(11,17,17),Tint,true);
        if (bFace) Smile(Parts,FVector(-5.4,0,0),13.,FColor(255,120,140));
        return Parts;
    }

    // An impact ring standing up to face the street camera.
    static TArray<FSnazPart> Ring(FColor Tint)
    {
        TArray<FSnazPart> Parts;
        constexpr int32 Count=28;
        for (int32 I=0; I<Count; ++I)
        {
            const double A=I*2.*UE_DOUBLE_PI/Count;
            Blob(Parts,FVector(0,FMath::Cos(A),FMath::Sin(A))*24.,
                FVector(3.6,6.6,3.6),Tint,true,A+UE_DOUBLE_PI*.5,2);
        }
        return Parts;
    }

    static TArray<FSnazPart> Puff()
    {
        TArray<FSnazPart> Parts;
        const FColor Snow(248,244,255);
        Blob(Parts,FVector(0,0,0),FVector(15,17,14),Snow);
        Blob(Parts,FVector(1,8,2),FVector(10,11,10),Snow);
        Blob(Parts,FVector(-1,-8,1),FVector(11,10,9),Snow);
        Blob(Parts,FVector(0,1,7),FVector(9,10,9),Snow);
        return Parts;
    }

    // A glossy Snazziball with cat ears and a luminous heart clasp, like the
    // one on her shirt. The clasp is on local -X, towards the street camera.
    static TArray<FSnazPart> Bauble()
    {
        TArray<FSnazPart> Parts;
        const FColor Ink(39,12,63),Pink(255,56,141),Blush(255,142,190),Gold(255,188,78),Mint(90,248,212),Cream(255,246,232);
        Blob(Parts,FVector(0,0,1),FVector(45,45,44),Pink);
        Blob(Parts,FVector(0,0,-3.4),FVector(45.6,45.6,38),FColor(112,43,151));
        for (const double Side : {-1.,1.})
        {
            Blob(Parts,FVector(0,Side*13.6,20.5),FVector(11,17,18),Pink,false,Side*-.42+UE_DOUBLE_PI*.5,4);
            Blob(Parts,FVector(-3.4,Side*13.4,19.6),FVector(7,10,10),Blush,false,Side*-.42+UE_DOUBLE_PI*.5,4);
        }
        // A rolled seam rather than a flat stripe.
        for (int32 I=0; I<24; ++I)
        {
            const double A=I*UE_DOUBLE_PI/12.;
            auto& Bead=Blob(Parts,FVector(FMath::Cos(A),FMath::Sin(A),0)*22.6-FVector(0,0,1),
                FVector(4.4,6.9,4.4),Gold,true,0.,2);
            Bead.Rotation=FQuat(FVector::UpVector,A);
        }
        Blob(Parts,FVector(-20.6,0,-1),FVector(9,24,24),Ink);
        Blob(Parts,FVector(-22.4,0,-1),FVector(8,20.5,20.5),Cream);
        Heart(Parts,FVector(-25.4,0,-1.6),14.5,Mint,true);
        // Two soft window reflections sell the lacquer.
        Blob(Parts,FVector(-13.6,8.6,14.4),FVector(4,8.6,5.4),Cream,true,-.5);
        Blob(Parts,FVector(-17.2,13.2,8.2),FVector(3,3.2,3.2),Cream,true);
        return Parts;
    }

    static TArray<FSnazPart> Token(int32 Index)
    {
        TArray<FSnazPart> Parts;
        const FColor Tint=CastList[Index].Tint;
        const FColor Cream(255,246,214),Ink(39,12,63),Cheek(255,128,142);
        switch(Index)
        {
        case 0: // A very loud pair of eighth notes.
            for (const double Side : {-1.,1.})
            {
                Blob(Parts,FVector(0,Side*10.-3.,-10.),FVector(13,19,15),Tint,true,.3);
                Blob(Parts,FVector(0,Side*10.+4.,3.),FVector(5,28,5),Tint,true,UE_DOUBLE_PI*.5,2);
            }
            Blob(Parts,FVector(0,4,17),FVector(7,27,9),Tint,true,.12,3);
            Blob(Parts,FVector(0,4,8.6),FVector(5,22,4),Cream,true,.12,3);
            for (const double Side : {-1.,1.}) Smile(Parts,FVector(-6.6,Side*10.-3.,-9.6),12.,Cheek);
            break;
        case 1: // The two of hearts, naturally.
            Blob(Parts,FVector::ZeroVector,FVector(5,28,38),FColor(83,47,148),false,.2,3);
            Blob(Parts,FVector(-1.6,0,0),FVector(4.4,24.5,34.5),Cream,false,.2,3);
            Heart(Parts,FVector(-4.4,-1.6,7.4),11.5,FColor(255,56,128),true);
            Heart(Parts,FVector(-4.4,1.6,-7.4),11.5,FColor(255,56,128),true);
            for (const double Side : {-1.,1.}) Blob(Parts,FVector(-3,Side*17.,Side*13.),FVector(5,5,5),Tint,true);
            break;
        case 2: // A pumpkin with a proper jack-o’-lantern grin.
            for (const double Side : {-1.,1.}) Blob(Parts,FVector(2,Side*9.6,0),FVector(25,17,26),FColor(240,106,20));
            for (const double Side : {-1.,1.}) Blob(Parts,FVector(0,Side*4.8,0),FVector(29,16,28),Tint);
            Blob(Parts,FVector(1,0,0),FVector(30,14,27),FColor(255,150,42));
            Blob(Parts,FVector(0,1.5,16),FVector(6,11,6),FColor(76,132,58),false,1.9,3);
            Blob(Parts,FVector(0,8,14.6),FVector(3,11,6),FColor(98,168,74),false,-.3);
            for (const double Side : {-1.,1.})
                Blob(Parts,FVector(-13.6,Side*5.8,3.4),FVector(4.6,6.8,6.8),FColor(255,232,120),true,UE_DOUBLE_PI*.5,4);
            Blob(Parts,FVector(-13.6,0,-5.2),FVector(4.6,14,6),FColor(255,232,120),true);
            Blob(Parts,FVector(-15.2,0,-3.4),FVector(4,3.6,3.6),Tint);
            break;
        case 3: // A paint splat caught mid-splash.
            Blob(Parts,FVector::ZeroVector,FVector(19,27,25),Tint);
            for (int32 I=0; I<6; ++I)
            {
                static const FColor Tube[]={FColor(255,62,122),FColor(46,190,255),FColor(246,215,45)};
                const double A=I*1.047+.3, R=I%2 ? 17.5 : 14.;
                const FVector Way(0,FMath::Cos(A),FMath::Sin(A));
                Blob(Parts,Way*(R*.72),FVector(9,14,8),Tint,false,A);
                Blob(Parts,Way*(R+3.),FVector(1,1,1)*(I%2 ? 8.4 : 6.6),Tube[I%3],true);
            }
            Smile(Parts,FVector(-9.4,0,1),19.,Cheek);
            break;
        case 4: // A round wave that is delighted to be here.
            Blob(Parts,FVector(0,0,-2),FVector(25,29,27),Tint);
            Blob(Parts,FVector(0,2.5,13.6),FVector(13,17,14),Tint,false,UE_DOUBLE_PI*.5-.34,4);
            Blob(Parts,FVector(-1,-9,8),FVector(12,13,10),Cream);
            Blob(Parts,FVector(-1,-1,11),FVector(12,12,10),Cream);
            Blob(Parts,FVector(-1,8,9),FVector(11,12,9),Cream);
            Smile(Parts,FVector(-12.4,0,-3),19.,Cheek);
            Blob(Parts,FVector(0,-19,-7),FVector(1,1,1)*6.4,FColor(190,238,255),true);
            Blob(Parts,FVector(0,18,-10),FVector(1,1,1)*4.8,FColor(190,238,255),true);
            break;
        default: // One sneeze, fully formed and slightly embarrassed.
            Blob(Parts,FVector(0,0,1),FVector(24,28,29),Tint);
            for (int32 I=-1; I<=1; ++I)
                Blob(Parts,FVector(0,I*9.,-12.-(I ? 0. : 3.)),FVector(12,10,13),Tint);
            for (const double Side : {-1.,1.}) Blob(Parts,FVector(0,Side*15.,3),FVector(9,10,8),Tint,false,Side*.5);
            Smile(Parts,FVector(-12.2,0,3),20.,FColor(255,150,120));
            Blob(Parts,FVector(-6,6,12),FVector(4,6,4),Cream,true,-.5);
            break;
        }
        return Parts;
    }

    static TArray<FSnazPart> Love(FColor Tint)
    {
        TArray<FSnazPart> Parts;
        Heart(Parts,FVector::ZeroVector,17.,Tint,true);
        Blob(Parts,FVector(-4.,-4.,4.6),FVector(2,3.6,2.4),FColor(255,246,228),true,.6);
        return Parts;
    }

    // A plump heart with a comet tail of smaller ones.
    static TArray<FSnazPart> LoveLetter()
    {
        const FColor Pink(255,40,105),Mint(93,255,207),Cream(255,246,228);
        TArray<FSnazPart> Parts;
        Heart(Parts,FVector::ZeroVector,27.,Pink,true);
        Blob(Parts,FVector(-5.6,-6.4,7.4),FVector(3,5.6,3.6),Cream,true,.6);
        Heart(Parts,FVector(1,-22,-1.5),13.,Mint,true);
        Heart(Parts,FVector(1,-34,2),8.,Cream,true);
        Blob(Parts,FVector(1,-43,0),FVector(4,4,4),Pink,true);
        return Parts;
    }
}

bool FSnazBattle::IsFriend(FName Stop) { return SnazShowdown::Lookup(Stop)!=INDEX_NONE; }
const TCHAR* FSnazBattle::PetName(int32 Who) { return SnazShowdown::Helpers[Who].Name; }
const TCHAR* FSnazBattle::Assist(int32 Who) { return SnazShowdown::Helpers[Who].Assist; }
const TCHAR* FSnazBattle::Effect(int32 Who) { return SnazShowdown::Helpers[Who].Effect; }
const TCHAR* FSnazBattle::Name() const { return SnazShowdown::CastList[State.Rival].Name; }
const TCHAR* FSnazBattle::Special() const { return SnazShowdown::CastList[State.Rival].Move; }
const TCHAR* FSnazBattle::Challenge() const { return SnazShowdown::CastList[State.Rival].Challenge; }
const TCHAR* FSnazBattle::Victory() const { return SnazShowdown::CastList[State.Rival].Line; }
const TCHAR* FSnazBattle::Quip() const { return SnazShowdown::CastList[State.Rival].Quip; }

bool FSnazBattle::Caught() const
{
    return State.Phase==SnazDuel::EPhase::Catch && State.Elapsed>=SnazShowdown::Click;
}

bool FSnazBattle::Dizzy() const
{
    using SnazDuel::EPhase;
    if (State.Phase==EPhase::Catch || State.Phase==EPhase::Retry || State.Phase==EPhase::Done) return false;
    if (State.Phase==EPhase::Assist) return State.Helper!=SnazDuel::Ada && State.Elapsed>.8f;
    return State.Guard==0 || State.Slow || State.Trance;
}

// Seconds since the click, once there has been one.
double FSnazBattle::Joy() const { return Caught() ? State.Elapsed-SnazShowdown::Click : 0.; }

// One line along the front, so no face hides behind another, a panel or the
// ticket. Spookerton coils up across the way, where nobody else's stripes can
// hide his. Fleur and Ada trade places while Ada is on guard.
FVector FSnazBattle::Mark(int32 Who) const
{
    static const FVector Offsets[SnazDuel::PetCount]={
        FVector(-78,62,0),FVector(-58,-82,0),FVector(-74,-168,0),FVector(122,82,0)};
    const FVector Aside=Who==SnazDuel::Fleur ? FVector(4,-230,0)*SnazShowdown::Ease(OnGuard) : FVector::ZeroVector;
    return HeroMark+Offsets[Who]+Aside;
}

FVector FSnazBattle::Post() const { return HeroMark+FVector(-34,84,0); }

// At rest they watch the rival over one shoulder, so we get to see their
// faces. Intent turns them all the way.
double FSnazBattle::Aim(int32 Who,double Intent) const
{
    const FVector Way=RivalMark-Mark(Who);
    const double Rest=SnazShowdown::Facing(Way-FVector(Who==SnazDuel::Ada ? 330. : 250.,0,0));
    return Rest+Intent*FMath::FindDeltaAngleDegrees(Rest,SnazShowdown::Facing(Way));
}

bool FSnazBattle::Begin(ASnazController* Controller,FName Stop)
{
    const int32 Who=SnazShowdown::Lookup(Stop);
    if (!Controller || !Controller->City || !Controller->Builder || Who==INDEX_NONE || Game) return false;
    const auto* Spot=Controller->City->FindPlace(Stop);
    if (!Spot) return false;
    State=SnazDuel::FRound();
    State.Rival=Who;
    Game=Controller;
    Target=Stop;
    Game->Builder->CancelMove();
    Game->City->Talking=Target;
    // The whole duel plays on the street, with two marks on either side of
    // the dialogue camera's focus. No teleporting or moving saved blocks.
    // She may have flown in, so take the height of the street, not hers.
    FVector Middle=(Spot->Position+Game->Builder->GetActorLocation())*.5;
    Middle.Z=Spot->Position.Z;
    HeroMark=Middle+FVector(0.,-73.,0.);
    RivalMark=Middle+FVector(27.,176.,0.);
    Ball=Game->City->Prop(SnazShowdown::Bauble(),HeroMark);
    Volley=Game->City->Prop(SnazShowdown::Token(Who),RivalMark);
    Spark=Game->City->Prop(SnazShowdown::LoveLetter(),HeroMark);
    Clock=OnGuard=Jolt=0.f;
    CalledAt=StruckAt=-99.f;
    Calls=0;
    static const FColor Gold(255,204,84),Pink(255,92,150),Mint(110,250,214);
    auto Stock=[&](FBits& Bits,int32 Count,TFunctionRef<TArray<FSnazPart>(int32)> Model)
    {
        Bits=FBits{};
        for (int32 I=0; I<Count; ++I)
        {
            auto& Bit=Bits.Pool.AddDefaulted_GetRef();
            Bit.Mesh=Game->City->Prop(Model(I),RivalMark);
            Bit.Mesh->SetVisibility(false,true);
        }
    };
    Stock(Stars,12,[&](int32 I) { return SnazShowdown::Star(I%3==0 ? Gold : I%3==1 ? Pink : Mint,false); });
    Stock(Rings,3,[&](int32 I) { return SnazShowdown::Ring(I%2 ? Pink : FColor(255,240,200)); });
    Stock(Puffs,8,[](int32) { return SnazShowdown::Puff(); });
    Stock(Hearts,10,[&](int32 I) { return SnazShowdown::Love(I%3==0 ? Mint : I%3==1 ? Pink : FColor(255,226,190)); });
    for (auto& Star : Orbit)
    {
        Star=Game->City->Prop(SnazShowdown::Star(Gold,true),RivalMark);
        Star->SetVisibility(false,true);
    }
    // Sit a pouncing cat on whatever this one is wearing.
    Crown=150.;
    for (const auto& Rig : Game->City->Rigs)
        if (Rig.Kind==SnazShowdown::CastList[Who].Rig)
            if (const auto* Head=Rig.Joints.FindRef(TEXT("head")))
                Crown=FMath::Clamp(Head->Bounds.Origin.Z+Head->Bounds.BoxExtent.Z-Rig.Base->GetComponentLocation().Z-12.,90.,186.);
    Muster();
    Projectiles();
    Game->Screen=TEXT("Battle");
    Game->City->Sound(TEXT("gate"));
    bHail=true;
    Game->City->Say(Name(),Challenge());
    return true;
}

// She has read the challenge and taken it up. The first stripe starts now.
void FSnazBattle::StartPlaying()
{
    if (!bHail) return;
    bHail=false;
    Game->City->Say(FString(),FString());
    Game->City->Sound(TEXT("select"));
}

// Both cats come running for a duel, wherever they were. Ada and Spookerton join
// in once the story has introduced them, even if they are still trotting up.
void FSnazBattle::Muster()
{
    Game->City->Pets->Summon();
    for (int32 I=0; I<SnazDuel::PetCount; ++I)
    {
        const FName Rig=SnazShowdown::Helpers[I].Rig;
        if (I<=SnazDuel::Molly || Game->City->Pets->Following(Rig)) State.Party|=1<<I;
        // The pets want the way they look. The rigs are built facing backwards.
        if (State.Joined(I)) Game->City->Pets->Stage(Rig,Mark(I),Aim(I)-180.);
    }
}

void FSnazBattle::Finish(bool bCaught)
{
    if (!Game) return;
    ASnazController* Host=Game;
    if (bHail) Host->City->Say(FString(),FString());
    bHail=false;
    Game=nullptr;
    if (Ball.IsValid()) Host->City->RemoveBlock(Ball.Get());
    if (Volley.IsValid()) Host->City->RemoveBlock(Volley.Get());
    if (Spark.IsValid()) Host->City->RemoveBlock(Spark.Get());
    Ball.Reset();
    Volley.Reset();
    Spark.Reset();
    for (auto* Bits : {&Stars,&Rings,&Puffs,&Hearts})
    {
        for (auto& Bit : Bits->Pool) if (Bit.Mesh.IsValid()) Host->City->RemoveBlock(Bit.Mesh.Get());
        *Bits=FBits{};
    }
    for (auto& Star : Orbit)
    {
        if (Star.IsValid()) Host->City->RemoveBlock(Star.Get());
        Star.Reset();
    }
    Host->City->Pets->Release();
    for (auto& Rig : Host->City->Rigs)
    {
        if (Rig.Kind==SnazShowdown::CastList[State.Rival].Rig)
        {
            Rig.Base->SetWorldLocationAndRotation(Rig.Anchor,FRotator(0.,Rig.Base->GetComponentRotation().Yaw,0.));
            Rig.Base->SetRelativeScale3D(FVector::OneVector);
        }
        if (Rig.Kind==TEXT("hero"))
        {
            Rig.Base->SetWorldLocation(Host->Builder->GetActorLocation());
            Rig.Base->SetRelativeScale3D(FVector::OneVector);
        }
    }
    Host->City->Talking=NAME_None;
    Host->Screen=TEXT("Play");
    if (bCaught)
    {
        const bool bKnown=Host->Visited.Contains(Target);
        // A date played again needs this win too, or it would stop right here.
        if (!bKnown || Host->DueNow(Target)) Host->FinishEncounter(Target);
        Host->Notify(bKnown ? FString(TEXT("Rematch won!   /   "))+Name() : FString(Name())+TEXT(" joined your Snazzidex!"));
        Host->Aftermath(Target);
    }
    // The date stands still until this one is won, so say who is waiting.
    else Host->Notify(Host->DueNow(Target) ? FString(Name())+TEXT(" will wait. The date goes on from there.") : FString(TEXT("Come back for a free rematch.")));
    Target=NAME_None;
}

void FSnazBattle::Action(FName Id,int32 Value)
{
    if (!Game) return;
    const auto Previous=State.Phase;
    if (Id==TEXT("Close"))
    {
        Finish(Previous==SnazDuel::EPhase::Catch);
        return;
    }
    if (bHail)
    {
        if (Id==TEXT("BattleHit")) StartPlaying();
        return;
    }
    // Nobody has to sit through the party twice.
    if (Id==TEXT("BattleHit") && Joy()>1.2)
    {
        Finish(true);
        return;
    }
    const float Before=State.Elapsed;
    if (Id==TEXT("BattleHit")) State.Hit();
    else if (Id==TEXT("BattleDodge")) State.Dodge();
    else if (Id==TEXT("BattlePet") || Id==TEXT("BattleSwap"))
    {
        const int32 Chosen=State.Pet;
        if (Id==TEXT("BattlePet")) State.Pick(Value);
        else State.Swap(Value);
        if (State.Pet!=Chosen) Game->City->Sound(TEXT("select"));
    }
    else if (Id==TEXT("BattleAssist"))
    {
        // A portrait is one-based so a plain call can keep the active pet.
        if (Value>0) State.Pick(Value-1);
        if (State.Call() && State.Queued!=SnazDuel::Nobody) Game->City->Sound(TEXT("select"));
    }
    Transition(Previous,Before);
}

void FSnazBattle::Tick(float Dt)
{
    if (!Game) return;
    Clock+=Dt;
    if (!Caught()) Muster();
    if (bHail) return;
    const auto Previous=State.Phase;
    const float Before=State.Elapsed;
    State.Tick(Dt);
    // Ada trots up to stand guard, and home again once she has delivered.
    const bool bGuarding=State.Phase!=SnazDuel::EPhase::Catch && (State.Ward || State.bFetch || State.bBlocked || State.bFetched ||
        (State.Phase==SnazDuel::EPhase::Assist && State.Helper==SnazDuel::Ada));
    OnGuard=FMath::Clamp(OnGuard+(bGuarding ? 3.1f : -2.4f)*Dt,0.f,1.f);
    for (auto* Bits : {&Stars,&Rings,&Puffs,&Hearts}) Drift(*Bits,Dt);
    // The lens leans in while they celebrate. The follow camera keeps pulling
    // the other way, so it settles a little closer and eases out afterwards.
    if (Caught()) Game->Builder->Camera->OrthoWidth*=FMath::Exp(-.55f*FMath::Min(Dt,.1f));
    Transition(Previous,Before);
}

void FSnazBattle::Throw(FBits& Bits,FVector At,FVector Speed,float Life,float Size,float Spin)
{
    if (Bits.Pool.IsEmpty()) return;
    auto& Bit=Bits.Pool[Bits.Next];
    Bits.Next=(Bits.Next+1)%Bits.Pool.Num();
    Bit.At=At;
    Bit.Speed=Speed;
    Bit.Age=0.f;
    Bit.Life=Life;
    Bit.Size=Size;
    Bit.Spin=Spin;
}

void FSnazBattle::Drift(FBits& Bits,float Dt)
{
    const bool bRing=&Bits==&Rings, bStar=&Bits==&Stars, bHeart=&Bits==&Hearts;
    for (auto& Bit : Bits.Pool)
    {
        if (!Bit.Mesh.IsValid()) continue;
        const bool bShowing=Bit.Age<Bit.Life;
        if (Bit.Mesh->GetVisibleFlag()!=bShowing) Bit.Mesh->SetVisibility(bShowing,true);
        if (!bShowing) continue;
        Bit.Age+=Dt;
        const double U=FMath::Clamp(double(Bit.Age/Bit.Life),0.,1.);
        // Thrown hard, then hanging in the air before a quick shrink.
        Bit.At+=Bit.Speed*Dt;
        Bit.Speed*=FMath::Exp((bHeart ? -1.9f : -5.2f)*Dt);
        // Hearts take the scenic route.
        if (bHeart) Bit.At.Y+=26.f*Dt*FMath::Cos(6.f*Bit.Age+Bit.Spin);
        if (bStar) Bit.Speed.Z-=130.f*Dt;
        const double Out=1.-FMath::Square(1.-U);
        FVector Scale(Bit.Size*(bRing ? .25+1.35*Out*(1.-.25*U*U) : FMath::Sin(UE_DOUBLE_PI*FMath::Pow(U,.45))));
        if (bRing) Scale.X=Bit.Size*FMath::Max(.02,1.-U);
        Bit.Mesh->SetWorldLocationAndRotation(Bit.At,FRotator(0.,-9.,bHeart ? 13.*FMath::Sin(6.f*Bit.Age+Bit.Spin) : Bit.Spin*Bit.Age));
        Bit.Mesh->SetWorldScale3D(Scale.ComponentMax(FVector(.02)));
    }
}

void FSnazBattle::Burst(FVector At,int32 Count,float Power)
{
    for (int32 I=0; I<Count; ++I)
    {
        // The golden angle never lines two bursts up the same way.
        const double A=(Stars.Next+I)*2.39996+Clock;
        const double Speed=(270.+70.*(I%3))*Power;
        Throw(Stars,At,FVector(-60.,FMath::Cos(A)*Speed,FMath::Sin(A)*Speed+70.),
            .5f+.07f*(I%3),(.62f+.2f*(I%2))*Power,(I%2 ? 1.f : -1.f)*260.f);
    }
}

void FSnazBattle::Impact(FVector At,float Power)
{
    StruckAt=Clock;
    Jolt=Power;
    Throw(Rings,At+FVector(-24,0,0),FVector::ZeroVector,.27f,Power);
    Burst(At+FVector(-20,0,0),Power>1.f ? 7 : 5,Power);
    // One hard squeeze of the lens. The follow camera eases itself back out.
    Game->Builder->Camera->OrthoWidth*=1.f-.05f*Power;
}

// Sounds and sparks that land partway through a phase.
void FSnazBattle::Beats(float Before)
{
    using SnazDuel::EPhase;
    using namespace SnazShowdown;
    const float Now=State.Elapsed;
    auto At=[&](float When) { return Before<When && Now>=When; };
    const FVector Chest=RivalMark+FVector(-49.,-24.,99.);
    auto& City=*Game->City;
    if (State.Phase==EPhase::Clash && State.bHit && At(StrikeLands))
    {
        Impact(Chest,State.bPerfect ? 1.25f : .9f);
        City.Sound(State.bPerfect ? TEXT("place") : TEXT("putt"));
    }
    if (State.Phase==EPhase::Return && State.bBlocked)
    {
        if (At(.05f)) City.Sound(TEXT("dog"));
        if (At(SpitLeaves)) City.Sound(TEXT("jump"));
        if (At(SpitLands))
        {
            Impact(Chest,SnazDuel::Weakness(State.Rival)==SnazDuel::Ada ? 1.35f : .9f);
            City.Sound(TEXT("putt"));
        }
    }
    if (State.Phase==EPhase::Assist)
    {
        const FVector Top=RivalMark+FVector(-34,-8,Crown-24.);
        if (State.Helper==SnazDuel::Fleur)
        {
            if (At(.36f)) City.Sound(TEXT("jump"));
            if (At(PounceLands)) { Impact(Top,State.bWeak ? 1.4f : 1.1f); City.Sound(TEXT("putt")); }
            if (At(.93f) || At(1.06f)) { Burst(Top,2,.7f); City.Sound(TEXT("step")); }
        }
        else if (State.Helper==SnazDuel::Molly)
        {
            if (At(.24f)) City.Sound(TEXT("skid"));
            for (int32 I=0; I<13; ++I)
                if (At(.3f+I*.105f))
                    Throw(Puffs,Act(SnazDuel::Molly).At+FVector(0,0,9),FVector(0,0,46),.42f,.8f+.1f*(I%3));
            if (At(1.56f)) { Burst(Top,State.bWeak ? 6 : 3,.8f); City.Sound(TEXT("cat")); }
        }
        else if (State.Helper==SnazDuel::Spook)
            for (int32 I=0; I<4; ++I) if (At(.42f+I*.27f))
            {
                const FVector Eyes=Mark(SnazDuel::Spook)+FVector(-34,18,88);
                Throw(Rings,Eyes,(RivalMark+FVector(-34,-8,Crown-34.)-Eyes)*4.6,.72f,.62f);
            }
    }
    if (State.Phase==EPhase::Catch)
    {
        for (const float Shake : Shakes) if (At(Shake)) City.Sound(TEXT("place"));
        if (At(.5f)) Throw(Puffs,RivalMark+FVector(-58,-24,8),FVector(0,0,30),.4f,1.1f);
        if (At(Click))
        {
            // Confetti waits for the click. Nobody celebrates a maybe.
            Impact(RivalMark+FVector(-49,-24,34),1.3f);
            City.Celebrate((HeroMark+RivalMark)*.5+FVector(-20,0,20));
            City.Sound(TEXT("cheer"));
        }
        for (const float When : {0.f,1.05f}) if (At(Click+When))
            for (int32 I=0; I<SnazDuel::PetCount; ++I) if (State.Joined(I)) City.Pets->Cheer(Helpers[I].Rig);
        if (At(Click+Leap)) City.Sound(TEXT("jump"));
        if (At(Click+Hello))
        {
            // Out comes a friend.
            for (const double Side : {-1.,1.}) Throw(Puffs,RivalMark+FVector(-40,Side*34.,16),FVector(-40,Side*190.,60),.5f,1.5f);
            Throw(Rings,RivalMark+FVector(-60,-10,84),FVector::ZeroVector,.42f,1.5f);
            Burst(RivalMark+FVector(-56,0,110),5,1.f);
            City.Sound(TEXT("place"));
        }
        if (At(Click+Landing))
        {
            for (const double Side : {-1.,1.}) Throw(Puffs,HeroMark+FVector(-24,Side*20.,8),FVector(-20,Side*130.,34),.4f,.9f);
            if (State.Joined(SnazDuel::Ada)) City.Sound(TEXT("dog"));
        }
        if (At(Click+.95f)) City.Sound(TEXT("cat"));
        // Love floats up from one friend after another.
        for (int32 I=0; I<11; ++I) if (At(Click+.1f+.16f*I))
        {
            const int32 Who=I%6;
            if (Who<SnazDuel::PetCount && !State.Joined(Who)) continue;
            const FVector From=Who<SnazDuel::PetCount ? Act(Who).At+FVector(-30,0,78) :
                (Who==4 ? HeroMark : RivalMark)+FVector(-40,Who==4 ? -34. : 40.,140);
            Throw(Hearts,From,FVector(-14,18.*FMath::Sin(2.4*I),165),1.15f,.95f+.2f*(I%3),2.1f*I);
        }
    }
}

void FSnazBattle::Transition(SnazDuel::EPhase Previous,float Before)
{
    using SnazDuel::EPhase;
    if (State.Phase!=Previous)
    {
        Before=-1.f;
        switch(State.Phase)
        {
        case EPhase::Done: Finish(true); return;
        case EPhase::Clash: Game->City->Sound(State.bHit ? TEXT("jump") : TEXT("erase")); break;
        case EPhase::Incoming: Game->City->Sound(TEXT("select")); break;
        case EPhase::Return:
            if (!State.bBlocked) Game->City->Sound(State.bDodged ? TEXT("jump") : TEXT("erase"));
            if (State.bDodged && State.bPerfect) Burst(HeroMark+FVector(-40,20,120),4,.75f);
            break;
        case EPhase::Aim: Game->City->Sound(TEXT("gate")); break;
        case EPhase::Flight: Game->City->Sound(TEXT("flight")); break;
        case EPhase::Catch:
            // Closing the window during the party must not lose a friend.
            if (!Game->Visited.Contains(Target)) Game->SaveDate(Target);
            Burst(RivalMark+FVector(-60,-24,99),4,.8f); Game->City->Sound(TEXT("putt")); break;
        case EPhase::Miss: Game->City->Sound(State.bFetched ? TEXT("dog") : TEXT("erase")); break;
        default: break;
        }
    }
    if (State.Calls!=Calls)
    {
        Calls=State.Calls;
        CalledAt=Clock;
        Game->City->Sound(State.Helper==SnazDuel::Spook ? TEXT("snake") :
                          State.Helper==SnazDuel::Ada ? TEXT("dog") : TEXT("cat"));
        Throw(Rings,Mark(State.Helper)+FVector(-30,0,42),FVector::ZeroVector,.36f,1.f);
        Burst(Mark(State.Helper)+FVector(-20,0,64),4,.7f);
    }
    Beats(Before);
    Projectiles();
}

FVector FSnazBattle::Mouth(const FAct& Ada) const
{
    // Follows her chin through a shake or a tuck, always ahead of her chest.
    const FVector Way=FRotator(0.,Ada.Turn.Yaw+180.+Ada.Shake,0.).Vector();
    return Ada.At+Way*47.+FVector(0,0,52.*Ada.Scale.Z-.55*Ada.Nod);
}

// Pure functions of the phase clock, so the ball in Ada's mouth, the stars and
// the bodies always agree about where a paw is.
FSnazBattle::FAct FSnazBattle::Act(int32 Who) const
{
    using SnazDuel::EPhase;
    using namespace SnazShowdown;
    const FVector Home=Mark(Who);
    const double T=State.Elapsed, U=State.Progress();
    const double Face=Aim(Who,1.);
    const bool bHelping=State.Phase==EPhase::Assist && State.Helper==Who;
    FAct Pose;
    Pose.At=Home;
    Pose.Turn=FRotator(0.,Aim(Who),0.);

    if (Caught())
    {
        // Everybody turns to look at us, then does what they do best.
        const double V=Joy(), Front=Who==SnazDuel::Molly ? -20. : Who==SnazDuel::Spook ? 2. : -26.;
        Pose.bLive=true;
        if (Who==SnazDuel::Ada) Pose.At=FMath::Lerp(Home,Post(),Ease(OnGuard));
        Pose.Turn.Yaw+=Ease(V,0.,.3)*FMath::FindDeltaAngleDegrees(Pose.Turn.Yaw,Front);
        // How high above the snow, and how hard the landing.
        auto Hops=[&](double From,double Beat,double Height,double Fade)
        {
            if (V<From) return -.7*Arch((V-From+.12)/.12);
            const double N=(V-From)/Beat;
            const double Up=FMath::Abs(FMath::Sin(UE_DOUBLE_PI*N))*FMath::Exp(-Fade*(V-From));
            Pose.At.Z+=Height*Up;
            return Up-.45*FMath::Exp(-Fade*(V-From))*FMath::Square(FMath::Cos(UE_DOUBLE_PI*N));
        };
        auto Squash=[&](double Up)
        {
            Pose.Scale=FVector(1.-.07*Up,1.-.07*Up,1.+.13*Up);
        };
        switch (Who)
        {
        case SnazDuel::Fleur:
        {
            // One flawless backflip. Then she acts as if nothing happened.
            const double F=(V-.2)/.52;
            if (F<1.)
            {
                Pose.At.Z+=F>0. ? 118.*4.*F*(1.-F) : 0.;
                Pose.Turn.Pitch=F>0. ? 360.*Ease(F) : 0.;
                Squash(F>0. ? .8*Arch(F) : -1.3*Arch(V/.2));
                Pose.Reach=F>0. ? Arch(F) : 0.;
            }
            else
            {
                Squash(Hops(.86,.44,17.,.8)-1.3*Arch((V-.72)/.14));
                Pose.Nod=-13.*Ease(V,.8,1.);
                Pose.Shake=9.*FMath::Sin(4.4*(V-.8));
            }
            break;
        }
        case SnazDuel::Molly:
            // Twice round on the spot, all four feet off the ground.
            Squash(Hops(.12,.36,46.,.5));
            Pose.Turn.Yaw+=720.*Ease(V,.12,.86);
            Pose.Turn.Roll=9.*FMath::Sin(8.7*V)*Ease(V,.86,1.1);
            Pose.Reach=.55*Ease(V,.1,.2)*FMath::Abs(FMath::Sin(8.7*(V-.12)));
            Pose.Nod=-9.;
            break;
        case SnazDuel::Ada:
            // Best day ever. Again.
            Squash(Hops(.06,.31,40.,.25));
            Pose.Turn.Pitch=13.*FMath::Sin(10.1*(V-.06));
            Pose.Turn.Yaw+=15.*FMath::Sin(15.*V);
            Pose.Reach=.6*FMath::Abs(FMath::Sin(10.1*(V-.06)));
            Pose.Nod=-12.-6.*FMath::Sin(20.*V);
            break;
        default:
        {
            const double Power=Ease(V,0.,.3);
            Squash(1.2*Power*(.55+.45*FMath::Sin(9.4*V)));
            Pose.Turn.Roll=10.*Power*FMath::Sin(4.7*V);
            Pose.Shake=17.*Power*FMath::Sin(4.7*V);
            Pose.Nod=-7.*Power+6.*Power*FMath::Sin(9.4*V);
            break;
        }
        }
        return Pose;
    }

    if (Who==SnazDuel::Fleur && bHelping)
    {
        // Crouch, wiggle, commit. A pounce is mostly the wiggle.
        Pose.bLive=true;
        // Square on the forehead, low enough to keep her ears in the picture.
        const FVector Top=RivalMark+FVector(-30,-12,Crown-46.);
        const double Tuck=Ease(T,0.,.16)*(1.-Ease(T,.34,.4));
        Pose.Turn.Yaw=Aim(Who,Ease(T,0.,.2)*(1.-Ease(T,1.3,1.5)));
        Pose.Scale=FVector(1.+.13*Tuck,1.+.10*Tuck,1.-.33*Tuck);
        Pose.Turn.Yaw+=Tuck*8.*FMath::Sin(46.*T);
        Pose.Nod=-12.*Tuck;
        if (T>=.36 && T<PounceLands)
        {
            const double V=(T-.36)/(PounceLands-.36);
            Pose.At=FMath::Lerp(Home,Top,V);
            Pose.At.Z+=V*(1.-V)*215.;
            Pose.Turn.Pitch=-52.*(1.-V)+34.*V;
            Pose.Scale=FVector(1.24,.88,.92);
            Pose.Reach=1.;
        }
        else if (T>=PounceLands && T<1.16)
        {
            const double S=T-PounceLands-HitStop;
            const double Settle=S<0. ? 1. : FMath::Exp(-7.*S)*FMath::Cos(27.*S);
            Pose.At=Top+FVector(0,0,-10.*FMath::Max(0.,Settle));
            Pose.Scale=FVector(1.+.17*Settle,1.+.17*Settle,1.-.3*Settle);
            // Two smart taps on the forehead.
            Pose.Nod=16.+9.*FMath::Sin(48.*FMath::Max(0.,S));
            Pose.Reach=.35+.35*FMath::Sin(48.*FMath::Max(0.,S));
            // And a look at us, to be sure we saw.
            Pose.Turn.Yaw+=.7*Ease(S,.02,.14)*FMath::FindDeltaAngleDegrees(Pose.Turn.Yaw,-14.);
        }
        else if (T>=1.16)
        {
            const double V=FMath::Min(1.,(T-1.16)/.3);
            Pose.At=FMath::Lerp(Top,Home,V);
            Pose.At.Z+=V*(1.-V)*190.;
            Pose.Turn.Pitch=-360.*Ease(V);
            Pose.Turn.Yaw+=.7*(1.-Ease(V))*FMath::FindDeltaAngleDegrees(Pose.Turn.Yaw,-14.);
            const double Land=Ease(T,1.44,1.48)*(1.-Ease(T,1.48,1.6));
            Pose.Scale=FVector(1.+.16*Land,1.+.16*Land,1.-.27*Land);
            Pose.Reach=.5*(1.-V);
        }
    }
    else if (Who==SnazDuel::Molly && bHelping)
    {
        // Paws first, then the rest of her. Three laps and a long skid.
        Pose.bLive=true;
        auto Path=[&](double Now)
        {
            const FVector Start=RivalMark+FVector(0,-92,0);
            if (Now<.26) return Home-(Start-Home).GetSafeNormal()*13.*Ease(Now,0.,.2);
            if (Now<.5) return FMath::Lerp(Home-(Start-Home).GetSafeNormal()*13.,Start,FMath::Square((Now-.26)/.24));
            if (Now<1.56)
            {
                const double A=-UE_DOUBLE_PI*(.5+6.*(Now-.5)/1.06);
                return RivalMark+FVector(80.*FMath::Cos(A),92.*FMath::Sin(A),0);
            }
            return FMath::Lerp(Start,Home,1.-FMath::Square(1.-FMath::Min(1.,(Now-1.56)/.27)));
        };
        Pose.At=Path(T);
        const double Tuck=Ease(T,0.,.14)*(1.-Ease(T,.24,.3));
        const double Lap=Ease(T,.46,.56)*(1.-Ease(T,1.5,1.58));
        const double Skid=Ease(T,1.6,1.7)*(1.-Ease(T,1.74,1.88));
        const FVector Way=Path(T+.012)-Path(T-.012);
        Pose.Turn.Yaw=Aim(Who,Ease(T,0.,.2));
        if (T>.27 && T<1.74 && Way.SizeSquared2D()>.01) Pose.Turn.Yaw=Facing(Way);
        // Turn back towards the rival out of the skid, never in one frame.
        if (T>=1.74) Pose.Turn.Yaw=Facing(Home-RivalMark)+
            Ease(T,1.74,1.88)*FMath::FindDeltaAngleDegrees(Facing(Home-RivalMark),Aim(Who));
        Pose.Turn.Roll=24.*Lap;
        Pose.Turn.Pitch=-13.*Skid;
        Pose.At.Z+=7.*Lap*FMath::Abs(FMath::Sin(31.*T));
        Pose.Scale=FVector(1.+.11*Tuck+.16*Lap-.12*Skid,1.+.08*Tuck-.06*Lap+.08*Skid,1.-.24*Tuck-.08*Lap+.05*Skid);
        Pose.Stride=T<1.8 ? 1. : 0.;
        Pose.Beat=T*(T<.3 ? 52. : 31.);
        Pose.Nod=-6.*Lap;
    }
    else if (Who==SnazDuel::Ada && OnGuard>0.f)
    {
        Pose.bLive=true;
        const FVector Post=this->Post();
        const double Trot=Ease(OnGuard), Face=Aim(Who,.7*Trot);
        Pose.Turn.Yaw=Face;
        Pose.At=FMath::Lerp(Home,Post,Trot);
        Pose.At.Z+=29.*FMath::Sin(UE_DOUBLE_PI*OnGuard);
        Pose.Turn.Pitch=-15.*FMath::Sin(2.*UE_DOUBLE_PI*OnGuard);
        Pose.Reach=FMath::Sin(UE_DOUBLE_PI*OnGuard);
        // Play bow, bark, bounce. The whole back end is wagging.
        const double Bow=.5+.5*FMath::Sin(Clock*7.4);
        const double Wait=Ease(OnGuard,.85,1.);
        Pose.Turn.Pitch+=9.*Wait*Bow;
        Pose.Turn.Yaw+=5.*Wait*FMath::Sin(Clock*17.);
        Pose.At.Z+=5.*Wait*FMath::Abs(FMath::Sin(Clock*7.4));
        Pose.Scale=FVector(1.+.03*Wait*Bow,1.,1.-.05*Wait*Bow);
        if (State.Phase==EPhase::Incoming && State.Ward && U>.7)
        {
            const double V=(U-.7)/.3;
            Pose.At=FMath::Lerp(Pose.At,Post+FVector(0,0,36),Ease(V));
            Pose.Turn=FRotator(-31.*Ease(V),Face,0.);
            Pose.Scale=FVector(1.12,.94,1.02);
            Pose.Reach=.8*V;
            Pose.Nod=-13.*V;
        }
        else if (State.Phase==EPhase::Return && State.bBlocked)
        {
            const double Fall=Ease(T,HitStop,.24), Shake=Ease(T,.2,.27)*(1.-Ease(T,.46,.52));
            const double Wind=Ease(T,.46,.6)*(1.-Ease(T,.62,.68)), Spit=Ease(T,.62,.68)*(1.-Ease(T,.72,.95));
            Pose.At=Post+FVector(0,0,36.*(1.-Fall));
            Pose.Turn=FRotator(-31.*(1.-Fall)-15.*Wind+17.*Spit,Face,0.);
            Pose.Shake=29.*Shake*FMath::Sin(39.*T);
            Pose.Nod=-13.*(1.-Fall)-23.*Wind+19.*Spit;
            const double Land=Ease(T,.18,.24)*(1.-Ease(T,.24,.38));
            Pose.Scale=FVector(1.+.12*Land-.08*Wind+.14*Spit,1.+.1*Land,1.-.2*Land+.07*Wind-.07*Spit);
            Pose.Reach=.8*(1.-Fall);
        }
        else if (State.Phase==EPhase::Miss && State.bFetched)
        {
            const FVector Far=RivalMark+FVector(-62,-88,0);
            const double Out=Ease(U,0.,.42), Back=Ease(U,.46,.96);
            Pose.At=FMath::Lerp(Post,Far,Out-Back)+FVector(0,0,13.*FMath::Abs(FMath::Sin(17.*U)));
            Pose.Turn=FRotator(0.,U<.44 ? Face : Facing(HeroMark-Far),0.);
            Pose.Scale=FVector(1.13,.95,.96);
            Pose.Stride=1.;
            Pose.Beat=33.*T;
        }
    }
    else if (Who==SnazDuel::Spook && (bHelping || (State.Trance && State.Phase!=EPhase::Catch)))
    {
        // He never hurries. Rise, sway, hold their gaze.
        Pose.bLive=true;
        const double Power=bHelping ? Ease(T,0.,.42)*(1.-.65*Ease(T,1.6,1.95)) : .35;
        const double Sway=FMath::Sin((bHelping ? T : Clock)*4.6);
        const double Coil=bHelping ? Ease(T,0.,.16)*(1.-Ease(T,.16,.42)) : 0.;
        Pose.Scale=FVector(1.-.05*Power+.1*Coil,1.-.05*Power+.1*Coil,1.+.17*Power-.2*Coil);
        Pose.Turn.Yaw=Aim(Who,.6*Power);
        Pose.Turn.Roll=11.*Power*Sway;
        Pose.Nod=8.*Power*FMath::Cos(9.2*(bHelping ? T : Clock));
        Pose.Shake=15.*Power*Sway;
    }
    return Pose;
}

void FSnazBattle::Pose(FSnazRig& Rig) const
{
    using SnazDuel::EPhase;
    using namespace SnazShowdown;
    if (!Game) return;
    for (int32 Who=0; Who<SnazDuel::PetCount; ++Who)
    {
        if (Rig.Kind!=Helpers[Who].Rig || !State.Joined(Who)) continue;
        const FAct Pose=Act(Who);
        if (!Pose.bLive) return;
        // Flip about the ribs. Feet stay put for everything gentler.
        const FVector Ribs(0,0,Who==SnazDuel::Spook ? 0. : 38.);
        const FVector Lift=FMath::Abs(Pose.Turn.Pitch)>40. ? Ribs-Pose.Turn.RotateVector(Ribs) : FVector::ZeroVector;
        Rig.Base->SetWorldLocationAndRotation(Pose.At+Lift,Pose.Turn);
        // Spookerton keeps the smaller size he travels at.
        Rig.Base->SetRelativeScale3D(Pose.Scale*(Who==SnazDuel::Spook ? .8 : 1.));
        for (const auto& Joint : Rig.Joints)
        {
            const FName K=Joint.Key;
            if (K==TEXT("head"))
            {
                Joint.Value->SetRelativeRotation(FRotator(Pose.Nod,Pose.Shake,.4*Pose.Shake));
                continue;
            }
            const bool bFront=K==TEXT("frontL") || K==TEXT("frontR");
            if (Who==SnazDuel::Spook || (!bFront && K!=TEXT("left") && K!=TEXT("right"))) continue;
            const bool bLeft=K==TEXT("frontL") || K==TEXT("left");
            // Bounding gait: the front pair and the back pair trade places.
            const double Swing=44.*Pose.Stride*FMath::Sin(Pose.Beat+(bFront ? 0. : UE_DOUBLE_PI)+(bLeft ? .5 : 0.));
            Joint.Value->SetRelativeLocationAndRotation(Rig.Pivots.FindRef(K),
                FRotator(Swing+(bFront ? -62. : 46.)*Pose.Reach,0.,0.));
        }
        return;
    }
    const bool bHero=Rig.Kind==TEXT("hero");
    if (!bHero && Rig.Kind!=CastList[State.Rival].Rig) return;
    // Hold the frame a strike lands on, then catch up before the phase ends.
    double T=State.Progress();
    if (State.Phase==EPhase::Clash && State.bHit)
    {
        const double Hit=StrikeLands/State.Duration(), Hold=Hit+HitStop/State.Duration();
        if (T>Hit) T=T<Hold ? Hit : Hit+(T-Hold)*(1.-Hit)/(1.-Hold);
    }
    const double Arc=FMath::Sin(T*UE_DOUBLE_PI), V=Joy();
    FVector P=bHero ? HeroMark : RivalMark;
    // Walk in once. The prompt's own clock wraps on every sweep.
    const float Step=FMath::Min(1.f,Clock*5.f);
    if (Step<1.f)
        P=FMath::Lerp(bHero ? Game->Builder->GetActorLocation() : Rig.Anchor,P,Step*(2.f-Step));
    const bool bPunch=State.Phase==EPhase::Clash;
    const bool bFly=State.Phase==EPhase::Flight;
    const bool bReply=State.Phase==EPhase::Return;
    if (bHero)
    {
        double Stretch=0., Swing=0., Back=0.;
        if (bPunch || bFly)
        {
            // Wind up, commit, follow through.
            Back=Ease(T,0.,.13)*(1.-Ease(T,.13,.27));
            Swing=Ease(T,.13,.36)*(1.-Ease(T,.62,1.));
            P+=FVector(0,41.*Swing-13.*Back,17.*Arch((T-.13)/.6));
            Stretch=.07*Swing-.1*Back;
        }
        if (bReply && !State.bBlocked)
        {
            P.Y-=Arc*(State.bDodged ? 56. : 16.);
            P.Z+=Arc*(State.bDodged ? 41. : 7.);
            Stretch=State.bDodged ? .07*Arc : -.09*Arc;
        }
        const double Air=Arch((V-Leap)/(Landing-Leap));
        if (Caught())
        {
            // Crouch, leap, twirl to face us, and two more hops because one
            // was never going to be enough.
            const double Encore=V>.8 ? FMath::Abs(FMath::Sin(UE_DOUBLE_PI*(V-.8)/.4))*FMath::Exp(-.7*(V-.8)) : 0.;
            P.Z+=54.*Air+22.*Encore;
            Stretch=.08*Air+.04*Encore-.12*Arch(V/Leap)-.1*Arch((V-Landing)/.14);
            Rig.Base->SetWorldRotation(FRotator(0.,FMath::Lerp(-47.,346.,Ease(V,Leap-.04,Landing+.03)),
                4.*FMath::Sin(7.85*(V-.8))*Ease(V,.8,1.)));
        }
        Rig.Base->SetWorldLocation(P);
        Rig.Base->SetRelativeScale3D(FVector(1.-.5*Stretch,1.-.5*Stretch,1.+Stretch));
        const double Up=Ease(V,.03,Leap+.06);
        auto* Arm=Rig.Joints.FindRef(TEXT("armR"));
        if (Caught())
        {
            const double Cheer=5.*FMath::Sin(15.7*V)*Ease(V,Landing,.9);
            if (Arm) Arm->SetRelativeRotation(FRotator(-162.*Up,0.,-20.-17.*Up+Cheer));
            if (auto* Other=Rig.Joints.FindRef(TEXT("armL")))
                Other->SetRelativeRotation(FRotator(-156.*Up,0.,20.+20.*Up+Cheer));
            // Heels up.
            if (Air>0.) for (const TCHAR* Leg : {TEXT("left"),TEXT("right")})
                if (auto* Limb=Rig.Joints.FindRef(Leg)) Limb->SetRelativeRotation(FRotator((Leg[0]=='l' ? 58. : 27.)*Air,0.,0.));
            if (Arm) Trophy(*Arm);
        }
        else if (Arm) Arm->SetRelativeRotation(FRotator(-96.*Swing+44.*Back,0.,-20.-34.*Swing));
        return;
    }

    FVector Scale=FVector::OneVector;
    double Yaw=0., Pitch=0., Roll=0.;
    if (bPunch)
    {
        const double Hurt=FMath::Sin(UE_DOUBLE_PI*FMath::Max(0.,T-.5));
        P.Y+=State.bHit ? 27.*Hurt : 18.*Arc;
        P.Z+=Arc*(State.bHit ? 11. : 4.);
    }
    if (State.Phase==EPhase::Incoming)
    {
        // Rear back, then throw the whole body behind it.
        const double Wind=Ease(T,0.,.13)*(1.-Ease(T,.13,.24)), Throw=Ease(T,.15,.24)*(1.-Ease(T,.24,.55));
        P.Y+=13.*Wind-34.*Arc;
        Scale=FVector(1.+.07*Wind-.04*Throw,1.+.07*Wind+.07*Throw,1.-.11*Wind+.07*Throw);
        Roll=-7.*Wind+9.*Throw;
    }
    if (bFly && !State.bHit) P.Y+=Arc*48.;
    if (Dizzy() && !(bFly && !State.bHit))
    {
        Roll+=6.5*FMath::Sin(Clock*3.7);
        Pitch+=3.5*FMath::Cos(Clock*2.9);
    }
    if (State.Phase==EPhase::Assist)
    {
        const double A=State.Elapsed;
        if (State.Helper==SnazDuel::Molly)
        {
            // Trying to keep an eye on her, one lap behind.
            const double Watch=Ease(A,.6,1.72);
            Yaw=-1080.*Watch;
            Roll+=8.*FMath::Sin(18.*A)*Ease(A,.6,.9)*(1.-Ease(A,1.6,1.9));
        }
        else if (State.Helper==SnazDuel::Spook)
        {
            const double Under=Ease(A,.7,1.2);
            Roll+=11.*Under*FMath::Sin(4.6*(A-.12));
            Scale.Z-=.05*Under;
        }
        else if (State.Helper==SnazDuel::Fleur && A>=PounceLands && A<1.16)
        {
            Scale=FVector(1.05,1.05,.9);
            Pitch+=4.*FMath::Sin(48.*(A-PounceLands));
        }
    }
    // Squash holds for the hit-stop, then rings out like a struck jelly.
    if (const double Since=Clock-StruckAt; Since<1.1 && State.Phase!=EPhase::Catch)
    {
        const double S=FMath::Max(0.,Since-HitStop), Ring=Jolt*FMath::Exp(-5.4*S);
        const double Wobble=Ring*FMath::Cos(25.*S);
        Scale*=FVector(1.+.13*Wobble,1.+.13*Wobble,1.-.2*Wobble);
        Roll+=13.*Ring*FMath::Sin(21.*S);
    }
    if (Caught())
    {
        // Back in the snow at full size, with a new crew to show off for.
        const double S=V-Hello;
        const double Hop=S>.1 ? FMath::Abs(FMath::Sin(UE_DOUBLE_PI*(S-.1)/.39))*FMath::Exp(-.6*S) : 0.;
        const double Grown=S>0. ? 1.-FMath::Exp(-11.*S)*FMath::Cos(15.*S) : 0.;
        const double Give=S>.1 ? .09*(Hop-.4) : 0.;
        P.Z+=31.*Hop;
        Scale=FVector(1.-.5*Give,1.-.5*Give,1.+Give)*FMath::Max(.003,Grown);
        Rig.Base->SetWorldLocationAndRotation(P,FRotator(0.,14.+8.*FMath::Sin(8.*S),6.*FMath::Sin(8.05*S)));
        Rig.Base->SetRelativeScale3D(Scale);
        // Boaty needs all four paws for standing on.
        if (State.Rival!=4) for (const double Side : {-1.,1.})
            if (auto* Limb=Rig.Joints.FindRef(Side<0. ? TEXT("armL") : TEXT("armR")))
                Limb->SetRelativeRotation(FRotator(-128.*Ease(S,.06,.24),0.,-Side*(24.+7.*FMath::Sin(16.*S))));
        return;
    }
    if (State.Phase==EPhase::Catch)
    {
        // Stretch thin, spin once and vanish into the open clasp.
        const double In=FMath::Min(1.,State.Elapsed*3.7);
        const double Left=FMath::Max(.003,1.-In*In);
        Scale=FVector(Left*(1.-.3*In),Left*(1.-.3*In),Left*(1.+.35*In));
        P+=FVector(-49.,-24.,99.)*(1.-Left);
        Roll=0.;
        Pitch=0.;
        Yaw=-300.*In*In;
    }
    Rig.Base->SetWorldLocation(P);
    const double Home=Yaw!=0. ? 30. : Rig.Base->GetComponentRotation().Yaw;
    Rig.Base->SetWorldRotation(FRotator(Pitch,Home+Yaw,Roll));
    Rig.Base->SetRelativeScale3D(Scale);
}

// Up it goes, into her hand, with three smiling stars for company.
void FSnazBattle::Trophy(const USceneComponent& Arm) const
{
    using namespace SnazShowdown;
    if (!Ball.IsValid()) return;
    const double V=Joy(), Up=Ease(V,.05,.46);
    const FVector Floor=RivalMark+FVector(-49.,-24.,22.);
    const FVector Palm=Arm.GetComponentTransform().TransformPosition(FVector(-3,4,-50))+FVector(-4,0,25);
    const FVector P=FMath::Lerp(Floor,Palm,Up)+FVector(0,0,74.*Arch(Up));
    const double Pulse=1.+.34*FMath::Exp(-9.*V)*FMath::Cos(24.*V)+.05*FMath::Sin(15.7*V)*Ease(V,Landing,.9);
    Ball->SetWorldLocationAndRotation(P,FRotator(0.,-9.,-360.*Up+8.*FMath::Sin(7.85*V)*Up));
    Ball->SetWorldScale3D(FVector(Pulse));
    for (int32 I=0; I<3; ++I) if (auto* Star=Orbit[I].Get())
    {
        const double A=4.2*V+I*2.*UE_DOUBLE_PI/3.;
        Star->SetWorldLocationAndRotation(P+FVector(30.*FMath::Cos(A),43.*FMath::Sin(A),7.*FMath::Sin(2.*A)+2.),
            FRotator(0,-9,14.*FMath::Sin(9.*V+I)));
        Star->SetWorldScale3D(FVector(FMath::Max(.02,.5*Ease(V,.3,.5))));
    }
}

void FSnazBattle::Projectiles() const
{
    using SnazDuel::EPhase;
    using namespace SnazShowdown;
    const auto Phase=State.Phase;
    const double T=State.Progress();
    const FVector Hand=HeroMark+FVector(-26.,46.,93.);
    const FVector Chest=RivalMark+FVector(-49.,-24.,99.);
    if (Spark.IsValid())
    {
        // Leaves her hand as the wind-up ends.
        const double U=(T-.13)/.55;
        const bool bShowing=Phase==EPhase::Clash && U>0. && (U<1. || !State.bHit);
        Spark->SetVisibility(bShowing,true);
        if (bShowing)
        {
            FVector P=FMath::Lerp(Hand,Chest,U);
            P.Z+=U*(1.-U)*103.-(State.bHit ? 0. : U*76.);
            Spark->SetWorldLocationAndRotation(P,FRotator(0.,-9.,12.-19.*U));
            // Pops out of her hand, stretches in flight and fizzles on a miss.
            const double Size=Ease(U,0.,.22)*(State.bHit ? 1. : 1.-Ease(U,.8,1.4))*(State.bPerfect ? 1.25 : 1.);
            Spark->SetWorldScale3D((FVector(1.,1.+.18*Arch(U),1.-.08*Arch(U))*Size).ComponentMax(FVector(.02)));
        }
    }
    if (Ball.IsValid())
    {
        const bool bShowing=Phase==EPhase::Aim || Phase==EPhase::Flight ||
                            Phase==EPhase::Catch || Phase==EPhase::Miss;
        Ball->SetVisibility(bShowing,true);
        if (bShowing)
        {
            FVector P=Hand, Scale=FVector::OneVector;
            double Roll=0.;
            if (Phase==EPhase::Aim)
            {
                // Bouncing in her palm, just as keen as she is.
                const double Hop=FMath::Abs(FMath::Sin(State.Elapsed*4.3));
                P.Z+=7.*Hop;
                Roll=5.*FMath::Sin(State.Elapsed*4.3);
                Scale=FVector(1.05-.06*Hop,1.05-.06*Hop,.93+.1*Hop);
                if (State.bFetched) Scale*=1.+.12*FMath::Exp(-6.f*State.Elapsed)*FMath::Cos(22.f*State.Elapsed);
            }
            if (Phase==EPhase::Flight)
            {
                // Back over her shoulder first, then the big arc.
                const double U=FMath::Max(0.,(T-.15)/.85), Back=Arch(T/.24);
                P=FMath::Lerp(Hand+FVector(0,-30.*Back,9.*Back),Chest,U);
                P.Z+=U*(1.-U)*315.;
                Roll=540.*U-24.*Back;
                Scale=FVector(1.,1.+.13*Arch(U),1.-.07*Arch(U));
            }
            // Once it clicks, her pose carries it.
            if (Caught()) return Decorate();
            if (Phase==EPhase::Catch)
            {
                // Swallow, drop, one bounce, three held breaths and a click.
                const double Now=State.Elapsed;
                const FVector Floor=Chest-FVector(0,0,77.);
                const double Gulp=Ease(Now,.1,.22)*(1.-Ease(Now,.22,.3));
                const double Drop=FMath::Clamp((Now-.27)/.23,0.,1.);
                P=FMath::Lerp(Chest,Floor,Drop*Drop);
                const double Bounce=FMath::Clamp((Now-.5)/.16,0.,1.);
                P.Z+=60.*Bounce*(1.-Bounce);
                const double Land=Ease(Now,.48,.51)*(1.-Ease(Now,.51,.6));
                Scale=FVector(1.+.22*Gulp+.14*Land,1.+.22*Gulp+.14*Land,1.+.22*Gulp-.2*Land);
                for (int32 I=0; I<3; ++I)
                {
                    const double U=(Now-Shakes[I])/.17;
                    if (U<=0. || U>=1.) continue;
                    const double Rock=FMath::Sin(2.*UE_DOUBLE_PI*U)*(1.-.35*U);
                    Roll=(I%2 ? -1. : 1.)*24.*Rock;
                    // It rolls on its own curve, so the middle shifts too.
                    P.Y+=.38*Roll;
                    P.Z+=4.*FMath::Abs(Rock);
                }
            }
            if (Phase==EPhase::Miss)
            {
                if (State.bFetched)
                {
                    const FVector Jaws=Mouth(Act(SnazDuel::Ada));
                    P=T<.42 ? FMath::Lerp(Chest,Jaws,Ease(T/.42)) : FMath::Lerp(Jaws,Hand,Ease(T,.82,1.));
                    if (T<.42) P.Z+=T*(.42-T)*420.;
                    Scale=FVector(1.-.16*Ease(T,.3,.42)*(1.-Ease(T,.82,1.)));
                    Roll=T<.42 ? -240.*T : 0.;
                }
                else
                {
                    P=FMath::Lerp(Chest,Hand,T);
                    P.Z+=T*(1.-T)*118.;
                    Roll=-360.*T;
                }
            }
            Ball->SetWorldLocationAndRotation(P,FRotator(0.,-9.,Roll));
            Ball->SetWorldScale3D(Scale);
        }
    }
    if (Volley.IsValid())
    {
        const bool bCaught=Phase==EPhase::Return && State.bBlocked;
        const bool bShowing=Phase==EPhase::Incoming || (bCaught && State.Elapsed<SpitLands) ||
            (Phase==EPhase::Return && State.bDodged && !bCaught && T<.86);
        Volley->SetVisibility(bShowing,true);
        if (bShowing)
        {
            const double Progress=Phase==EPhase::Incoming ? T*T :
                FMath::Lerp(double(State.Deflection),1.74,T/.86);
            // With Ada on guard it is heading straight for her leap.
            FAct Leap;
            Leap.At=Post()+FVector(0,0,36);
            Leap.Turn.Yaw=Aim(SnazDuel::Ada,.7);
            Leap.Nod=-13.;
            FVector P=FMath::Lerp(Chest,State.Ward ? Mouth(Leap) : Hand,Progress);
            const double Pulse=Progress*UE_DOUBLE_PI;
            double Size=1., Roll=State.Rival==1 ? 360.*Progress : 18.*FMath::Sin(Pulse);
            if (bCaught)
            {
                const FVector Jaws=Mouth(Act(SnazDuel::Ada));
                const double Spit=FMath::Clamp((State.Elapsed-SpitLeaves)/(SpitLands-SpitLeaves),0.,1.);
                P=FMath::Lerp(Jaws,Chest,Spit);
                P.Z+=Spit*(1.-Spit)*150.;
                Size=FMath::Lerp(.8,1.15,Spit);
                Roll=-540.*Spit;
            }
            else if (State.Rival==0 || State.Rival==2) P.Z+=FMath::Sin(Pulse*2.)*20.;
            else if (State.Rival==4) P.Z+=Progress*(1.-Progress)*192.;
            else P.Z+=FMath::Sin(Pulse)*32.;
            if (Phase==EPhase::Incoming) Size=Ease(T,0.,.2)*(1.+.06*FMath::Sin(State.Elapsed*21.));
            Volley->SetWorldLocationAndRotation(P,FRotator(0,-9,Roll));
            Volley->SetWorldScale3D(FVector(FMath::Max(.02,Size)));
        }
    }
    Decorate();
}

void FSnazBattle::Decorate() const
{
    const bool bStars=Dizzy() || Caught();
    for (int32 I=0; I<3; ++I)
    {
        auto* Star=Orbit[I].Get();
        if (!Star) continue;
        if (Star->GetVisibleFlag()!=bStars) Star->SetVisibility(bStars,true);
        if (!bStars || Caught()) continue;
        const double A=Clock*3.4+I*2.*UE_DOUBLE_PI/3.;
        Star->SetWorldLocationAndRotation(RivalMark+FVector(34.*FMath::Cos(A)-8.,42.*FMath::Sin(A),
            FMath::Min(Crown+19.,190.)+4.*FMath::Sin(2.*A)),FRotator(0,-9,14.*FMath::Sin(Clock*5.+I)));
        Star->SetWorldScale3D(FVector(.46));
    }
}

void FSnazBattle::AutoInput()
{
    using SnazDuel::EPhase;
    if (!Game) return;
    // The films and the benchmark are timed to the first stripe, not to reading.
    StartPlaying();
    // Ada catches this one if she is on guard, so leave it to her.
    if (State.Phase==EPhase::Incoming && !State.Ward && State.Progress()>=.63f) Action(TEXT("BattleDodge"));
    if ((State.Phase==EPhase::Strike || State.Phase==EPhase::Aim) &&
        State.Inside() && State.Cursor()>=State.Center()) Action(TEXT("BattleHit"));
}

void FSnazBattle::AutoFinish()
{
    for (int32 I=0; I<1800 && Game; ++I)
    {
        AutoInput();
        Tick(1.f/30.f);
    }
}
