#include "SnazBattle.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "Components/SceneComponent.h"

namespace SnazShowdown
{
    struct FChallenger
    {
        const TCHAR* Stop;
        const TCHAR* Rig;
        const TCHAR* Name;
        const TCHAR* Move;
        const TCHAR* Line;
        FColor Tint;
    };

    static const FChallenger CastList[]={
        {TEXT("bowery"),TEXT("rave"),TEXT("Raveesonic"),TEXT("Feedback Blast"),
            TEXT("I packed earplugs for two."),FColor(255,56,139)},
        {TEXT("magic"),TEXT("abra"),TEXT("Abracodex"),TEXT("Card Trick"),
            TEXT("Pick a card. You two keep pulling the same one."),FColor(124,245,218)},
        {TEXT("jim"),TEXT("beetel"),TEXT("Beeteljim"),TEXT("Pumpkin Panic"),
            TEXT("I’m keeping the pumpkin. It’s seasonal somewhere."),FColor(255,135,30)},
        {TEXT("shed"),TEXT("basq"),TEXT("Basquiatrix"),TEXT("Wet Paint"),
            TEXT("Hold still. I’m painting the two of you from memory."),FColor(246,215,45)},
        {TEXT("picnic"),TEXT("boaty"),TEXT("Boaty McBoatface"),TEXT("Harbor Splash"),
            TEXT("Permission to come aboard, Captain Jess?"),FColor(82,193,255)},
        {TEXT("firehouse"),TEXT("doc"),TEXT("Doctor Stankman"),TEXT("Ecto Sneeze"),
            TEXT("Diagnosis confirmed. You’re both incurable."),FColor(172,252,77)}
    };
    static int32 Lookup(FName Stop)
    {
        for (int32 I=0; I<6; ++I) if (Stop==CastList[I].Stop) return I;
        return INDEX_NONE;
    }

    // A violet bauble with a luminous heart clasp, like the one on her shirt.
    // Face local -X so its clasp remains visible in the street camera.
    static TArray<FSnazPart> Bauble()
    {
        TArray<FSnazPart> Parts;
        const FColor Ink(39,12,63),Pink(255,56,141),Gold(255,188,78),Mint(90,248,212),Cream(255,237,218);
        auto Marble=[&](FVector Center,FVector Size,FColor Tint,bool bGlow=false)
        {
            Parts.Emplace(Center,Size,Tint,bGlow);
            Parts.Last().Shape=1;
        };
        Marble(FVector::ZeroVector,FVector(44,44,44),Ink);
        Marble(FVector(0,0,5),FVector(42,42,34),Pink);
        Marble(FVector(0,0,-5),FVector(42,42,34),FColor(112,43,151));
        Marble(FVector::ZeroVector,FVector(46,46,5),Gold,true);
        Marble(FVector(-21,0,0),FVector(6,23,23),Ink);
        Marble(FVector(-23,-3.4,2),FVector(5,7.9,8),Mint,true);
        Marble(FVector(-23,3.4,2),FVector(5,7.9,8),Mint,true);
        auto& Jewel=Parts.Emplace_GetRef(FVector(-23,0,-1.6),FVector(4,9.7,9.7),Mint,true);
        Jewel.Rotation=FQuat(FVector::ForwardVector,UE_DOUBLE_PI*.25);
        Marble(FVector(-13,7,17),FVector(3,5,3),Cream,true);
        Marble(FVector(-15,10,12),FVector(2,2,2),Cream,true);
        return Parts;
    }

    static TArray<FSnazPart> Token(int32 Index)
    {
        TArray<FSnazPart> Parts;
        const FColor Tint=CastList[Index].Tint;
        const FColor Cream(255,244,194),Ink(39,12,63);
        auto Dot=[&](double Y,double Z,double Size,FColor Color)
        {
            Parts.Emplace(FVector(-1,Y,Z),FVector(Size),Color,true);
            Parts.Last().Shape=1;
        };
        auto Bar=[&](double Y,double Z,double W,double H,double Roll,FColor Color)
        {
            auto& B=Parts.Emplace_GetRef(FVector(-5,Y,Z),FVector(6,W,H),Color,Color!=Ink);
            B.Rotation=FQuat(FVector::ForwardVector,Roll);
        };
        switch(Index)
        {
        case 0: // A traveling speaker pulse.
            for (int32 I=-2; I<=2; ++I)
                Bar(I*6.,0,4.,26.-FMath::Abs(I)*10.,0,I==0 ? Cream : Tint);
            break;
        case 1:
            Bar(0,0,18,25,.22,Cream);
            Bar(0,0,10,10,1.,Ink);
            break;
        case 2:
            Dot(0,0,22,Tint);
            for (int32 Side : {-1,1}) Bar(Side*4.,1,4,4,.78,Ink);
            Bar(0,11,3,7,.3,Ink);
            break;
        case 3:
            Dot(0,0,16,Tint);
            for (int32 I=0; I<5; ++I)
                Dot(FMath::Cos(I*2.5)*15.,FMath::Sin(I*2.5)*15.,6.,I%2 ? Tint : Cream);
            break;
        case 4:
            Dot(0,0,18,Tint);
            Dot(-10,9,7,Cream);
            Dot(10,12,8,Tint);
            break;
        default:
            Bar(0,0,9,28,-.12,Tint);
            Bar(0,0,28,9,-.12,Tint);
            break;
        }
        return Parts;
    }

    // A heart cut out of the wrapping paper, with two little comet tails.
    static TArray<FSnazPart> LoveLetter()
    {
        const FColor Pink(255,40,105),Mint(93,255,207),Cream(255,241,189);
        TArray<FSnazPart> Parts;
        for (int32 I=-1; I<=1; I+=2)
        {
            Parts.Emplace(FVector(0,I*6.,5.),FVector(9.,13.,13.),Pink,true);
            Parts.Last().Shape=1;
            Parts.Emplace(FVector(0.,-19.,I*3.),FVector(3.,12.,2.),Mint,true);
        }
        auto& Tip=Parts.Emplace_GetRef(FVector(0.,0.,-2.),FVector(7.,18.,18.),Pink,true);
        Tip.Rotation=FQuat(FVector::ForwardVector,UE_DOUBLE_PI*.25);
        Parts.Emplace(FVector(-5.,-6.,7.),FVector(2.,4.,3.),Cream,true);
        Parts.Emplace(FVector(0.,-32.,0.),FVector(3.,7.,3.),Cream,true);
        return Parts;
    }
}

bool FSnazBattle::IsFriend(FName Stop) { return SnazShowdown::Lookup(Stop)!=INDEX_NONE; }
const TCHAR* FSnazBattle::Name() const { return SnazShowdown::CastList[State.Rival].Name; }
const TCHAR* FSnazBattle::Special() const { return SnazShowdown::CastList[State.Rival].Move; }
const TCHAR* FSnazBattle::Victory() const { return SnazShowdown::CastList[State.Rival].Line; }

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
    const FVector Mark=(Spot->Position+Game->Builder->GetActorLocation())*.5;
    HeroMark=Mark+FVector(0.,-73.,0.);
    RivalMark=Mark+FVector(27.,176.,0.);
    Ball=Game->City->Prop(SnazShowdown::Bauble(),HeroMark);
    Volley=Game->City->Prop(SnazShowdown::Token(Who),RivalMark);
    Spark=Game->City->Prop(SnazShowdown::LoveLetter(),HeroMark);
    Projectiles();
    Game->Screen=TEXT("Battle");
    Game->City->Sound(TEXT("gate"));
    return true;
}

void FSnazBattle::Finish(bool bCaught)
{
    if (!Game) return;
    ASnazController* Host=Game;
    Game=nullptr;
    if (Ball.IsValid()) Host->City->RemoveBlock(Ball.Get());
    if (Volley.IsValid()) Host->City->RemoveBlock(Volley.Get());
    if (Spark.IsValid()) Host->City->RemoveBlock(Spark.Get());
    Ball.Reset();
    Volley.Reset();
    Spark.Reset();
    for (auto& Rig : Host->City->Rigs)
    {
        if (Rig.Kind==SnazShowdown::CastList[State.Rival].Rig)
        {
            Rig.Base->SetWorldLocation(Rig.Anchor);
            Rig.Base->SetRelativeScale3D(FVector::OneVector);
        }
        if (Rig.Kind==TEXT("hero")) Rig.Base->SetWorldLocation(Host->Builder->GetActorLocation());
    }
    Host->City->Talking=NAME_None;
    Host->Screen=TEXT("Play");
    if (bCaught)
    {
        if (Host->Visited.Contains(Target))
            Host->Notify(FString::Printf(TEXT("Rematch won!   /   %s"),Name()));
        else
        {
            Host->FinishEncounter(Target);
            Host->Notify(FString::Printf(TEXT("%s joined your Snazzidex!"),Name()));
        }
    }
    else Host->Notify(TEXT("Come back for a free rematch."));
    Target=NAME_None;
}

void FSnazBattle::Action(FName Id)
{
    if (!Game) return;
    const auto Previous=State.Phase;
    if (Id==TEXT("Close"))
    {
        Finish(Previous==SnazDuel::EPhase::Catch);
        return;
    }
    if (Id==TEXT("BattleHit")) State.Hit();
    else if (Id==TEXT("BattleDodge")) State.Dodge();
    Transition(Previous);
}

void FSnazBattle::Tick(float Dt)
{
    if (!Game) return;
    const auto Previous=State.Phase;
    State.Tick(Dt);
    Transition(Previous);
}

void FSnazBattle::Transition(SnazDuel::EPhase Previous)
{
    using SnazDuel::EPhase;
    if (State.Phase!=Previous)
    {
        switch(State.Phase)
        {
        case EPhase::Done: Finish(true); return;
        case EPhase::Clash: Game->City->Sound(State.bHit ? TEXT("putt") : TEXT("erase")); break;
        case EPhase::Incoming: Game->City->Sound(TEXT("select")); break;
        case EPhase::Return: Game->City->Sound(State.bDodged ? TEXT("jump") : TEXT("erase")); break;
        case EPhase::Aim: Game->City->Sound(TEXT("gate")); break;
        case EPhase::Flight: Game->City->Sound(TEXT("flight")); break;
        case EPhase::Catch:
            Game->City->Celebrate(RivalMark);
            Game->City->Sound(TEXT("cheer"));
            break;
        case EPhase::Miss: Game->City->Sound(TEXT("erase")); break;
        default: break;
        }
    }
    Projectiles();
}

void FSnazBattle::Pose(FSnazRig& Rig) const
{
    using SnazDuel::EPhase;
    if (!Game) return;
    const bool bHero=Rig.Kind==TEXT("hero");
    if (!bHero && Rig.Kind!=SnazShowdown::CastList[State.Rival].Rig) return;
    const float T=State.Progress(), Arc=FMath::Sin(T*PI);
    FVector P=bHero ? HeroMark : RivalMark;
    const float Step=FMath::Min(1.f,State.Elapsed*5.f);
    if (State.Turn==0 && State.Phase==EPhase::Strike)
        P=FMath::Lerp(bHero ? Game->Builder->GetActorLocation() : Rig.Anchor,P,Step*(2.f-Step));
    const bool bPunch=State.Phase==EPhase::Clash;
    const bool bFly=State.Phase==EPhase::Flight;
    const bool bReply=State.Phase==EPhase::Return;
    if (bHero)
    {
        if (bPunch || bFly)
        {
            P.Y+=Arc*37.;
            P.Z+=Arc*15.;
        }
        if (bReply)
        {
            P.Y-=Arc*(State.bDodged ? 56. : 16.);
            P.Z+=Arc*(State.bDodged ? 41. : 7.);
        }
        Rig.Base->SetWorldLocation(P);
        if (auto* Arm=Rig.Joints.FindRef(TEXT("armR")))
        {
            const float Wave=bPunch || bFly ? Arc : 0.f;
            Arm->SetRelativeRotation(FRotator(-82.*Wave,0.,-20.-38.*Wave));
        }
        return;
    }

    double Shrink=1.;
    if (bPunch)
    {
        const double Impact=FMath::Sin(UE_DOUBLE_PI*FMath::Max(0.,double(T)-.5));
        P.Y+=State.bHit ? 27.*Impact : 18.*Arc;
        P.Z+=Arc*(State.bHit ? 11. : 4.);
    }
    if (State.Phase==EPhase::Incoming) P.Y-=Arc*34.;
    if (bFly && !State.bHit) P.Y+=Arc*48.;
    if (State.Phase==EPhase::Catch)
    {
        Shrink=FMath::Max(.003,1.-State.Elapsed*3.25);
        P+=FVector(-49.,-24.,99.)*(1.-Shrink);
    }
    Rig.Base->SetWorldLocation(P);
    Rig.Base->SetRelativeScale3D(FVector(Shrink));
}

void FSnazBattle::Projectiles() const
{
    using SnazDuel::EPhase;
    const auto Phase=State.Phase;
    const double T=State.Progress();
    const FVector Hand=HeroMark+FVector(-26.,46.,93.);
    const FVector Chest=RivalMark+FVector(-49.,-24.,99.);
    if (Spark.IsValid())
    {
        const bool bShowing=Phase==EPhase::Clash && (T<.68 || !State.bHit);
        Spark->SetVisibility(bShowing);
        if (bShowing)
        {
            const double U=T/.68;
            FVector P=FMath::Lerp(Hand,Chest,U);
            P.Z+=U*(1.-U)*103.-(State.bHit ? 0. : U*76.);
            Spark->SetWorldLocationAndRotation(P,FRotator(0.,-9.,12.-19.*U));
        }
    }
    if (Ball.IsValid())
    {
        const bool bShowing=Phase==EPhase::Aim || Phase==EPhase::Flight ||
                            Phase==EPhase::Catch || Phase==EPhase::Miss;
        Ball->SetVisibility(bShowing);
        if (bShowing)
        {
            FVector P=Hand;
            double Roll=0.;
            if (Phase==EPhase::Aim) P.Z+=4.*FMath::Sin(State.Elapsed*5.);
            if (Phase==EPhase::Flight)
            {
                P=FMath::Lerp(Hand,Chest,T);
                P.Z+=T*(1.-T)*315.;
                Roll=360.*T;
            }
            if (Phase==EPhase::Catch)
            {
                const double RollTime=FMath::Max(0.,State.Elapsed-.29);
                const double Drop=FMath::Min(1.,RollTime/.4);
                P=Chest-FVector(0,0,77.*Drop*Drop);
                const double Bounce=FMath::Clamp((RollTime-.4)/.32,0.,1.);
                P.Z+=62.*Bounce*(1.-Bounce);
                Roll=FMath::Sin(22.*RollTime)*FMath::Max(0.,26.-17.*RollTime);
            }
            if (Phase==EPhase::Miss)
            {
                P=FMath::Lerp(Chest,Hand,T);
                P.Z+=T*(1.-T)*118.;
                Roll=-360.*T;
            }
            Ball->SetWorldLocationAndRotation(P,FRotator(0.,-9.,Roll));
        }
    }
    if (Volley.IsValid())
    {
        const bool bShowing=Phase==EPhase::Incoming ||
            (Phase==EPhase::Return && State.bDodged && T<.86);
        Volley->SetVisibility(bShowing);
        if (bShowing)
        {
            const double Progress=Phase==EPhase::Incoming ? T*T :
                FMath::Lerp(double(State.Deflection),1.74,T/.86);
            FVector P=FMath::Lerp(Chest,Hand,Progress);
            const double Pulse=Progress*UE_DOUBLE_PI;
            if (State.Rival==0 || State.Rival==2) P.Z+=FMath::Sin(Pulse*2.)*20.;
            else if (State.Rival==4) P.Z+=Progress*(1.-Progress)*192.;
            else P.Z+=FMath::Sin(Pulse)*32.;
            Volley->SetWorldLocationAndRotation(P,FRotator(0,-9,State.Rival==1 ? 360.*Progress : 18.*FMath::Sin(Pulse)));
        }
    }
}

void FSnazBattle::AutoInput()
{
    using SnazDuel::EPhase;
    if (!Game) return;
    if (State.Phase==EPhase::Incoming && State.Progress()>=.63f) Action(TEXT("BattleDodge"));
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
