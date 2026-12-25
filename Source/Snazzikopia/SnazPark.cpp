#include "SnazPark.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "SnazMotion.h"
#include "SnazBooth.h"

namespace SnazPier
{
    const FColor Red(194,36,58), Dark(37,21,39), Wood(171,85,48), Cream(255,234,171);
    const FColor Brass(232,168,65), Jade(43,226,212), Pink(255,86,142);
    // Each of the three linked cars has four rows of two, with the two
    // undercarriage sections following the rail independently on tight crests.
    TArray<FSnazPart> Coach(int32 Section)
    {
        TArray<FSnazPart> Parts;
        const FColor Trim=(Section/2)%2 ? Wood : Red;
        Parts.Emplace(FVector(0,0,17),FVector(214,157,26),Dark);
        Parts.Emplace(FVector(0,0,32),FVector(214,153,9),Wood);
        for (int32 Side : {-1,1})
        {
            Parts.Emplace(FVector(0,Side*75,63),FVector(218,11,65),Trim);
            Parts.Emplace(FVector(0,Side*75,99),FVector(219,13,8),Cream);
            Parts.Emplace(FVector(0,Side*81,57),FVector(211,2,6),Brass);
            for (int32 X : {-72,72})
                Parts.Emplace(FVector(X,Side*65,9),FVector(22,15,20),Dark);
        }
        for (int32 X : {-53,53})
        {
            Parts.Emplace(FVector(X-17,0,56),FVector(56,136,23),Dark);
            Parts.Emplace(FVector(X-42,0,95),FVector(13,135,62),Dark);
            Parts.Emplace(FVector(X+17,0,95),FVector(6,146,7),Brass);
            Parts.Emplace(FVector(X-42,0,128),FVector(14,138,6),Trim);
        }
        if (Section%2==0)
        {
            Parts.Emplace(FVector(103,0,69),FVector(12,148,81),Trim);
            Parts.Emplace(FVector(110,0,68),FVector(4,59,33),Cream);
            Parts.Emplace(FVector(113,0,68),FVector(4,23,23),Red,true);
        }
        return Parts;
    }

    double FieldAt(const ASnazCity& City, const TArray<double>& Values, double S)
    {
        const double Total=City.Arc.Last();
        S=FMath::Fmod(S,Total);
        if (S<0.) S+=Total;
        const int32 I=SnazRail::SegmentAt(City.Arc,S);
        const double T=(S-City.Arc[I])/FMath::Max(.001,City.Arc[I+1]-City.Arc[I]);
        return FMath::Lerp(Values[I],Values[(I+1)%Values.Num()],T);
    }

    FRotator Heading(const ASnazCity& City,double S)
    {
        FRotator R=(City.PointOnTrack(S+115.)-City.PointOnTrack(S-115.)).Rotation();
        R.Roll=FieldAt(City,City.Banks,S);
        return R;
    }

    const TCHAR* BoothHint(SnazBooth::Pattern Style)
    {
        using SnazBooth::Pattern;
        switch (Style)
        {
        case Pattern::Twin: return TEXT("Catch either mint slot with the white bar.");
        case Pattern::Pop: return TEXT("Strike when mint pops up under the center bar.");
        case Pattern::Water: return TEXT("Match the white bar to the moving mint wave.");
        case Pattern::Hoops: return TEXT("Shoot when the white bar reaches the mint hoop.");
        default: return TEXT("Swing when the white bar crosses the mint stack.");
        }
    }
}

USceneComponent* FSnazPark::Add(const TArray<FSnazPart>& Parts, FVector Center)
{
    USceneComponent* Mesh=Host->City->Prop(Parts,Center);
    Props.Add(Mesh);
    return Mesh;
}

void FSnazPark::Camera(FVector Eye,FVector Target,float Field,float Roll)
{
    auto* Cam=Host->Builder->Camera.Get();
    FRotator Direction=(Target-Eye).Rotation();
    Direction.Roll=Roll;
    Cam->SetFieldOfView(Field);
    Cam->SetWorldLocationAndRotation(Eye,Direction);
}

void FSnazPark::Start(ASnazController* PC,FName Kind,int32 Index)
{
    using namespace SnazPier;
    if (!PC || !PC->City || !PC->Builder || PC->bActivity || Active()) return;
    ASnazCity* City=PC->City;
    if (Kind==TEXT("cyclone") && (City->Track.Num()<100 || City->Arc.Last()<1000.)) return;
    Slot=Index;
    const bool bMidway=City->Attractions.IsValidIndex(Slot);
    const auto* Spot=City->FindPlace(Kind);
    if (bMidway && City->Attractions[Slot].Kind!=Kind) return;
    if (!bMidway && (!Spot || (Kind!=TEXT("cyclone") && Kind!=TEXT("sideshow")))) return;
    Host=PC;
    Mode=Kind;
    Stamp=bMidway?City->Attractions[Slot].Id:Kind;
    Landing=bMidway?City->Attractions[Slot].Position:Spot->Position;
    Time=0.f;
    LastClick=-1.f;
    Attempts=Hits=Angle=0;
    Distance=Speed=0.;
    Timeout=17.f;
    PC->Screen=TEXT("Play");
    PC->bActivity=true;
    PC->bGoal=false;
    PC->bCanChangeView=Mode==TEXT("ride") || Mode==TEXT("cyclone") || Mode==TEXT("sideshow");
    PC->Toast.Reset();
    PC->Prompt.Reset();
    City->Performing=NAME_None;
    City->Song(TEXT("music_coney"));
    City->bOnRide=Mode==TEXT("ride") || Mode==TEXT("cyclone");
    City->bSeated=City->bOnRide;
    auto* Hero=PC->Builder;
    Hero->SetBuilding(false);
    Hero->bInputEnabled=false;
    Hero->SetRacing(true);
    Hero->TeleportToSpot(Landing);
    Hero->SetRideView(true);
    Hero->SetActorRotation(FRotator::ZeroRotator);
    if (Mode==TEXT("cyclone"))
    {
        for (int32 I=0; I<6; ++I) Add(Coach(I),City->Track[0]);
        City->Sound(TEXT("gate"));
        Cyclone();
    }
    else if (Mode==TEXT("sideshow"))
    {
        City->Sound(TEXT("curtain"));
        for (int32 I=0; I<24; ++I)
        {
            const FColor Pearl=I%3==0?Jade:I%3==1?Pink:Cream;
            const int32 W=I<3?14:6;
            Add({FSnazPart(FVector::ZeroVector,FVector(W,W,W),Pearl,true)},Landing);
        }
        Sideshow();
    }
    else
    {
        const auto& Entry=City->Attractions[Slot];
        if (!Entry.Arc.IsEmpty()) Timeout=FMath::Max(18.f,float(Entry.Arc.Last()/160.));
        if (Mode==TEXT("game"))
        {
            City->bHidePassenger=true;
            TArray<FSnazPart> Rail;
            Rail.Emplace(FVector(0,0,0),FVector(12,320,48),Dark);
            for (int32 I=-6; I<=6; ++I)
                Rail.Emplace(FVector(-8,I*22,0),FVector(5,18,23),Pink,true);
            Add(Rail,Landing+FVector(0,0,132));
            Add({FSnazPart(FVector::ZeroVector,FVector(4,10,69),FColor::White,true)},Landing);
            const auto Frame=SnazBooth::Sample(Slot,0,0.);
            for (int32 I=0; I<(Frame.Twin?2:1); ++I)
            {
                TArray<FSnazPart> Prize;
                Prize.Emplace(FVector::ZeroVector,FVector(4,2.*Frame.HalfWidth,36),Jade,true);
                // White end teeth bracket the successful interval independently of color.
                for (int32 S : {-1,1})
                    Prize.Emplace(FVector(0,S*(Frame.HalfWidth+1.),0),FVector(4,2,44),Cream);
                Add(Prize,Landing);
            }
        }
        else if (Mode==TEXT("food") || Mode==TEXT("shop"))
        {
            const TCHAR* Souvenirs[]={TEXT("hotdog"),TEXT("popcorn"),TEXT("cups"),TEXT("candle"),TEXT("mintgift"),
                TEXT("table"),TEXT("gift"),TEXT("popcorn"),TEXT("ferry"),TEXT("roller")};
            const FName Gift(Souvenirs[FMath::Clamp(Slot-51,0,9)]);
            Hero->Select(Gift);
            Hero->SetBuilding(false);
            Props.Add(City->MakeBlock(Gift,Landing+FVector(0,104,65),0));
            Timeout=4.8f;
        }
        Midway();
    }
}

void FSnazPark::Stop()
{
    if (!Host) return;
    auto* City=Host->City;
    auto* Hero=Host->Builder;
    if (IsValid(City))
    {
        City->bHidePassenger=City->bOnRide=City->bSeated=false;
        City->ShowTime=-1.f;
        City->RailSound(-1.f);
        for (const auto& M : Props) if (M.IsValid()) City->RemoveBlock(M.Get());
    }
    Props.Reset();
    if (IsValid(Hero))
    {
        Hero->SetActorRotation(FRotator(0,135,0));
        Hero->TeleportToSpot(Landing);
        Hero->SetRacing(false);
        Hero->SetRideView(false);
    }
    Host->bActivity=Host->bCanChangeView=false;
    Host->Activity.Reset();
    Host=nullptr;
    Mode=NAME_None;
}

void FSnazPark::Finish(const FString& Line)
{
    ASnazController* PC=Host;
    const FName Id=Stamp;
    Stop();
    PC->City->Celebrate(PC->Builder->GetActorLocation());
    PC->City->Sound(TEXT("cheer"));
    PC->CompleteActivity(Id,Line);
}

void FSnazPark::View()
{
    if (Host && Host->bCanChangeView) Angle=(Angle+1)%(Mode==TEXT("cyclone")?3:2);
}

void FSnazPark::Click()
{
    if (!Host) return;
    if (Mode==TEXT("cyclone"))
    {
        Attempts=Attempts?0:1;
        Host->City->Sound(TEXT("select"));
    }
    else if (Mode==TEXT("game") && Time-LastClick>.31f)
    {
        LastClick=Time;
        const bool bHit=SnazBooth::Sample(Slot,Attempts,Time).Hit();
        if (bHit) ++Hits;
        Host->City->Sound(bHit?TEXT("gate"):TEXT("putt"));
        if (++Attempts==3)
        {
            if (Hits>0)
            {
                Host->Builder->Select(TEXT("mintgift"));
                Host->Builder->SetBuilding(false);
                Finish(FString::Printf(TEXT("%d / 3   ·   Prize in the handpurse!"),Hits));
            }
            else
            {
                Attempts=0;
                Host->Notify(TEXT("Three more tries! One hit wins the prize."));
            }
        }
    }
    else if (Mode==TEXT("shop") || Mode==TEXT("food")) Time=Timeout;
    else View();
}

void FSnazPark::Tick(float Dt)
{
    if (!Host) return;
    const float Delta=FMath::Clamp(Dt,0.f,.2f);
    Time+=Delta;
    if (Mode==TEXT("cyclone"))
    {
        // The track stores design speeds in cm/s. Bounded midpoint integration
        // keeps progress and banking independent of render frame rate.
        const auto& City=*Host->City;
        const int32 N=FMath::Max(1,FMath::CeilToInt(Delta*120.f));
        const double Step=Delta/N;
        for (int32 I=0; I<N; ++I)
        {
            const double Half=Distance+.5*Step*SnazPier::FieldAt(City,City.Speeds,Distance);
            Speed=SnazPier::FieldAt(City,City.Speeds,Half);
            Distance+=Speed*Step;
        }
        if (Distance>=City.Arc.Last())
        {
            if (!Attempts) { Finish(TEXT("Back at the Cyclone. Two tickets, one good hair day.")); return; }
            Distance-=City.Arc.Last();
            ++Hits;
            Host->City->Sound(TEXT("gate"));
        }
        Cyclone();
    }
    else if (Mode==TEXT("sideshow")) Sideshow();
    else Midway();
}

void FSnazPark::Cyclone()
{
    ASnazCity& City=*Host->City;
    for (int32 I=0; I<Props.Num(); ++I)
    {
        const double S=Distance-225.*I-34.*(I/2);
        Props[I]->SetWorldLocationAndRotation(City.PointOnTrack(S),SnazPier::Heading(City,S));
    }
    const FRotator Rot=SnazPier::Heading(City,Distance);
    const FVector Nose=City.PointOnTrack(Distance);
    const FVector Feet=Nose+Rot.RotateVector(FVector(35,-33,36));
    Host->Builder->SetActorLocationAndRotation(Feet,Rot);
    City.bHidePassenger=Angle==0;
    if (Angle==0)
    {
        const FVector Eye=Nose+Rot.RotateVector(FVector(68,-33,151));
        const FVector Ahead=City.PointOnTrack(Distance+420.)+
            SnazPier::Heading(City,Distance+420.).RotateVector(FVector(0,-33,151));
        Camera(Eye,Ahead,84.f,Rot.Roll*.83f);
    }
    else if (Angle==1)
    {
        const FVector Eye=City.PointOnTrack(Distance-415.)+
            SnazPier::Heading(City,Distance-415.).RotateVector(FVector(0,0,278));
        Camera(Eye,Nose+Rot.RotateVector(FVector(140,0,92)),74.f,Rot.Roll*.46f);
    }
    else
    {
        // Fixed horizon, distant camera for riders sensitive to rapid rolls.
        Camera(Nose+FVector(-1550,-2650,3000),Nose,61.f);
    }
    City.RailSound(float(Speed*.01));
    Host->Activity=FString::Printf(TEXT("Cyclone   /   Lap %d   /   %d%%   /   %d mph   /   %s  %s"),
        Hits+1,int32(100.*Distance/City.Arc.Last()),int32(Speed*.0223694+.5),
        Host->bGamepad?TEXT("A"):TEXT("Space"),Attempts?TEXT("Stop repeating"):TEXT("Ride again"));
}

void FSnazPark::Midway()
{
    auto* City=Host->City;
    const auto& Entry=City->Attractions[Slot];
    if (Mode==TEXT("ride"))
    {
        if (Time>=Timeout) { Finish(Entry.Name+TEXT("   /   Wristband stamped")); return; }
        const FVector Seat=City->SeatAt(Slot);
        const FVector Center=Landing+FVector(400,0,145);
        const FVector Radial=Seat-Center;
        const double Yaw=Radial.SizeSquared2D()>100. ? Radial.Rotation().Yaw : 180.;
        Host->Builder->SetActorLocationAndRotation(Seat,FRotator(0,Yaw,0));
        const FVector Face=Seat+FVector(0,0,95);
        if (Angle==0)
        {
            // From the boards in front, low enough to look in under a canopy.
            const FVector Eye=Center+FVector(-560,120.*FMath::Sin(.49*Time),FMath::Clamp(Seat.Z-Center.Z+150.,95.,330.));
            Camera(Eye,Center*.25+Face*.75,72.f);
        }
        else
        {
            // Travels with her on the side she faces, so nothing of the ride
            // is between the lens and her smile.
            const FVector Out=FRotator(0,Yaw,0).Vector(), Side(-Out.Y,Out.X,0);
            Camera(Face+Out*395.+Side*(120.+40.*FMath::Sin(.31*Time))+FVector(0,0,58),Face+FVector(0,0,6),57.f);
        }
        Host->Activity=FString::Printf(TEXT("%s   /   %d s   /   All rides on the house"),*Entry.Name,FMath::CeilToInt(Timeout-Time));
    }
    else if (Mode==TEXT("game"))
    {
        const auto Frame=SnazBooth::Sample(Slot,Attempts,Time);
        Props[1]->SetWorldLocation(Landing+FVector(-18,Frame.Pointer,132));
        Props[2]->SetWorldLocation(Landing+FVector(-13,Frame.Target,132));
        if (Frame.Twin) Props[3]->SetWorldLocation(Landing+FVector(-13,-Frame.Target,132));
        Camera(Landing+FVector(-396,0,186),Landing+FVector(0,0,144),54.f);
        Host->Activity=FString::Printf(TEXT("%s   /   Try %d of 3   /   %d %s\n%s   /   %s"),
            *Entry.Name,Attempts+1,Hits,Hits==1?TEXT("hit"):TEXT("hits"),
            Host->bGamepad?TEXT("Press A"):TEXT("Click or Space"),SnazPier::BoothHint(SnazBooth::Theme(Slot)));
    }
    else
    {
        const auto* Reward=City->FindBlock(Host->Builder->Selected);
        if (Time>=Timeout)
        {
            Finish(Reward?Reward->Name+(Host->bGamepad?TEXT("   /   Press X to build with it."):TEXT("   /   Press B to build with it.")):Entry.Name);
            return;
        }
        Host->Builder->SetActorRotation(FRotator(0,151,0));
        if (Props[0].IsValid())
        {
            Props[0]->SetWorldLocationAndRotation(Landing+FVector(0,122,65+FMath::Sin(Time*3.)*9.),
                FRotator(0,Time*62.,0));
        }
        Camera(Landing+FVector(-419,76,213),Landing+FVector(0,54,110),64.f);
        Host->Activity=FString::Printf(TEXT("%s   /   %s   /   %s to collect"),*Entry.Name,
            Reward?*Reward->Name:TEXT("Souvenir"),Host->bGamepad?TEXT("Press A"):TEXT("Click"));
    }
}

void FSnazPark::Sideshow()
{
    if (Time>22.f) { Finish(TEXT("Obsidian Absurd   /   Jessica always gets a front row seat.")); return; }
    auto* City=Host->City;
    const FVector Stage(-5248,1100,70);
    City->ShowTime=Time;
    if (Time>=17.f && Attempts==0)
    {
        ++Attempts;
        City->Celebrate(Stage);
        City->Sound(TEXT("cheer"));
    }
    for (int32 I=0; I<Props.Num(); ++I)
    {
        auto* Spark=Props[I].Get();
        const double A=Time*2.4+I*(2.0*PI)/3.;
        FVector Spot;
        if (Time<7.f)
        {
            Spark->SetVisibility(I<3);
            // Three pearls on overlapping arcs from palm to palm.
            const double T=FMath::Fmod(Time*.91+I/3.,1.);
            Spot=FVector(-46,119*(T-.5),145+600*T*(1.-T));
        }
        else if (Time<15.f)
        {
            Spark->SetVisibility(true);
            const double Phase=I*(2.0*PI)/24.+Time*1.46;
            const double R=145.+32.*FMath::Sin(Phase*5.+Time);
            Spot=FVector(-29+57.*FMath::Cos(Phase),R*FMath::Sin(Phase),187+.82*R*FMath::Cos(Phase));
        }
        else
        {
            Spark->SetVisibility(true);
            const double T=I*(2.0*PI)/24.;
            const double Scale=FMath::Min(1.,(Time-15.)*.8)*(9.8+FMath::Sin(Time*4.)*.65);
            const double S=FMath::Sin(T);
            Spot=FVector(51,16.*S*S*S*Scale,219+Scale*(13.*FMath::Cos(T)-5.*FMath::Cos(2.*T)-2.*FMath::Cos(3.*T)-FMath::Cos(4.*T)));
        }
        Spark->SetWorldLocationAndRotation(Stage+Spot,FRotator(0,A*27.,A*52.));
    }
    const bool Wide=Angle==0 && (Time<3.8f || Time>14.7f);
    const FVector Eye=Stage+FVector(Wide?-1160.:-566.,94.*FMath::Sin(Time*.4),Wide?365.:206.);
    Camera(Eye,Stage+FVector(0,0,Wide?260.:169.),Wide?61.f:63.f);
    const TCHAR* Act=Time<7.f?TEXT("I    /    Three pearls"):Time<15.f?TEXT("II    /    High tide"):TEXT("III    /    A heart for Jess");
    Host->Activity=FString::Printf(TEXT("Obsidian Absurd    /    %s"),Act);
}
