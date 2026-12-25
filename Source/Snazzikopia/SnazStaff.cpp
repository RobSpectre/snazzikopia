#include "SnazStaff.h"

#include "SnazActingRules.h"
#include "SnazCompanions.h"
#include "SnazController.h"
#include "SnazMeshBatch.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazStreetLife.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

namespace SnazStaff
{
    // Marks and posts are generous. This is for what people build in the way.
    constexpr double Girth=34., Height=165.;
    // Inside the picture, with room for a hat.
    static bool Seen(const ASnazPawn& Hero,const FVector& At) { return SnazLife::InView(Hero,At+FVector(0,0,80),140.); }
}

void FSnazStaff::Load(ASnazCity& City, ASnazPawn* Player, const TSharedPtr<FJsonObject>& Data)
{
    Hero=Player;
    People.Reset();
    const SnazData::FRow* Rows=nullptr;
    if (!Data->TryGetArrayField(TEXT("staff"),Rows)) return;
    for (const auto& V : *Rows)
    {
        const auto& Row=V->AsObject();
        const SnazData::FRow* Posts=nullptr;
        if (!Row->TryGetArrayField(TEXT("posts"),Posts) || !Row->HasField(TEXT("joints"))) continue;
        FPerson P;
        P.Figure=SnazData::Figure(Row);
        P.Who=SnazStaff::Who(TCHAR_TO_ANSI(*P.Figure.Id.ToString().ToLower()));
        P.Phase=People.Num()*1.713;
        for (const auto& Entry : *Posts)
        {
            const auto& From=Entry->AsObject();
            const SnazData::FRow* Spot=nullptr;
            FString Text;
            if (!From->TryGetStringField(TEXT("stop"),Text) || !From->TryGetArrayField(TEXT("post"),Spot)) continue;
            FPost& Post=P.Posts.AddDefaulted_GetRef();
            Post.Stop=FName(*Text);
            Post.At=Post.Mark=SnazData::Point(*Spot);
            if (From->TryGetArrayField(TEXT("mark"),Spot)) Post.Mark=SnazData::Point(*Spot);
            double Yaw=0.;
            From->TryGetNumberField(TEXT("yaw"),Yaw);
            Post.Yaw=Post.MarkYaw=-FMath::RadiansToDegrees(Yaw);
            if (From->TryGetNumberField(TEXT("markYaw"),Yaw)) Post.MarkYaw=-FMath::RadiansToDegrees(Yaw);
            From->TryGetNumberField(TEXT("from"),Post.From);
            From->TryGetNumberField(TEXT("until"),Post.Until);
            if (From->TryGetStringField(TEXT("move"),Text)) Post.Move=SnazStaff::Move(TCHAR_TO_ANSI(*Text));
        }
        if (!P.Posts.IsEmpty()) People.Add(MoveTemp(P));
    }
}

const FVector* FSnazStaff::At(FName Stop) const
{
    for (const FPerson& P : People) if (P.bVisible && P.Posts[P.Post].Stop==Stop) return &P.At;
    return nullptr;
}

// Coney Island belongs to the ticket taker until Ada turns up, and the golf
// course to the starter until his opponent does.
bool FSnazStaff::Speaks(const ASnazCity& City, const FPerson& P, FName Stop)
{
    FName Id=Stop;
    if (Stop==TEXT("coney") && City.Progress<5) Id=TEXT("coneyEarly");
    if (Stop==TEXT("golf") && City.Progress<8) Id=TEXT("golfEarly");
    const auto* Lines=City.Script.Find(Id);
    return Lines && Lines->ContainsByPredicate([&](const FString& Line){return Line.StartsWith(P.Figure.Name+TEXT("|"));});
}

// The mark, unless she or one of the pets has it. The pets sit down on her
// left, so then it is her right, where everybody else stands to talk.
FVector FSnazStaff::Clear(const ASnazCity& City, const FPost& Post) const
{
    const FVector Feet=Hero->GetActorLocation(), Ground(Feet.X,Feet.Y,Post.Mark.Z);
    const auto Free=[&](const FVector& Spot)
    {
        if (FVector::DistSquared2D(Spot,Feet)<FMath::Square(98.) || Spot.X<Feet.X-62.) return false;
        static const TCHAR* const Kinds[]={TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")};
        for (const TCHAR* Kind : Kinds)
        {
            const int32 Who=FSnazPets::Index(Kind);
            if (!City.Pets || Who==INDEX_NONE || !City.Pets->Following(Kind)) continue;
            const auto& Seat=SnazCompanions::Pack::Seats[Who];
            if (FVector::DistSquared2D(Spot,Feet+FVector(Seat[0],Seat[1],0))<FMath::Square(82.)) return false;
        }
        return !City.IsBlocked(Spot,SnazStaff::Girth,SnazStaff::Height) && !Hero->StreetBlocked(Spot,SnazStaff::Girth,SnazStaff::Height);
    };
    if (Free(Post.Mark) && FVector::Dist2D(Post.Mark,Feet)<330.) return Post.Mark;
    if (const FSnazPlace* Place=City.FindPlace(Post.Stop))
        if (const FVector Host=Place->Position+FVector(27,116,0); Free(Host) && FVector::Dist2D(Host,Feet)<260.) return Host;
    for (double Range : {122.,150.})
        for (double Angle : {76.,58.,92.,40.,20.,0.,-20.,-40.,-60.,-80.})
            if (const FVector Spot=Ground+FRotator(0,Angle,0).Vector()*Range; Free(Spot)) return Spot;
    return Post.At;
}

FVector FSnazStaff::Round(const ASnazCity& City, const FVector& From, const FVector& To) const
{
    const FVector Way=(To-From)*FVector(1,1,0), Side=FVector(-Way.Y,Way.X,0).GetSafeNormal();
    if (Way.Size()<150.) return FVector::ZeroVector;
    const FVector Feet=Hero->GetActorLocation();
    double Widest=-1.;
    FVector Best=FVector::ZeroVector;
    for (double Out : {0.,70.,-70.,130.,-130.,190.,-190.,250.,-250.})
    {
        // The narrowest gap on the way. The last steps lead up to her anyway.
        double Gap=1.e9;
        for (double T=.1; T<.86; T+=.05)
        {
            const FVector At=FMath::Lerp(From,To,T)+Side*(Out*FMath::Sin(T*UE_DOUBLE_PI));
            Gap=FMath::Min(Gap,FVector::Dist2D(At,Feet)-30.);
            if (City.IsBlocked(At,SnazStaff::Girth,SnazStaff::Height)) Gap=-1.;
            for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")})
            {
                const int32 Who=FSnazPets::Index(Kind);
                if (!City.Pets || Who==INDEX_NONE || !City.Pets->Following(Kind)) continue;
                const auto& Seat=SnazCompanions::Pack::Seats[Who];
                Gap=FMath::Min(Gap,FVector::Dist2D(At,Feet+FVector(Seat[0],Seat[1],0)));
            }
        }
        if (Gap>=70.) return Side*Out;
        if (Gap>Widest) { Widest=Gap; Best=Side*Out; }
    }
    return Best;
}

void FSnazStaff::Build(ASnazCity& City, FPerson& P)
{
    USceneComponent* Root=City.Prop({},P.At);
    TMap<FName,USceneComponent*> Joints;
    TMap<FName,FVector> Pivots;
    City.Assemble(P.Figure,Root,Joints,Pivots);
    P.Body=Root;
    P.Head=Joints.FindRef(TEXT("head"));
    P.Lids=Joints.FindRef(TEXT("lids"));
    P.Jaw=Joints.FindRef(TEXT("jaw"));
    P.Arms[0]=Joints.FindRef(TEXT("armL"));
    P.Arms[1]=Joints.FindRef(TEXT("armR"));
    P.Legs[0]=Joints.FindRef(TEXT("legL"));
    P.Legs[1]=Joints.FindRef(TEXT("legR"));
    P.Neck=Pivots.FindRef(TEXT("head"));
}

void FSnazStaff::Show(FPerson& P, bool bShow)
{
    if (P.bVisible==bShow) return;
    P.bVisible=bShow;
    if (P.Body.IsValid()) P.Body->SetVisibility(bShow,true);
}

void FSnazStaff::Tick(ASnazCity& City, float DeltaSeconds)
{
    if (People.IsEmpty() || !Hero.IsValid() || !Hero->Camera) return;
    const auto* PC=Cast<ASnazController>(Hero->GetController());
    const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.1);
    Time+=Dt;
    const FVector Feet=Hero->GetActorLocation();
    // Which way she is going, and how fast. A jump across town does not count.
    const FVector Went=(Feet-Trod)*FVector(1,1,0);
    Trod=Feet;
    Run=Dt>0. && Went.SizeSquared()<FMath::Square(160.) ? FMath::Lerp(Run,Went/Dt,.35) : FVector::ZeroVector;
    const bool bGone=!SnazLife::Awake() || City.bOpening || City.bOnRide || City.ShowTime>=0.f ||
        (PC && (PC->Home.Active() || PC->Screen==TEXT("Battle")));
    const double Reach=Hero->Camera->OrthoWidth*.5+1750.;
    // At most two are up. The nearest come first.
    int32 Up[2]={INDEX_NONE,INDEX_NONE};
    double Range[2]={Reach,Reach};
    if (!bGone) for (int32 I=0; I<People.Num(); ++I)
    {
        FPerson& P=People[I];
        int32 Best=INDEX_NONE;
        double Near=Reach;
        for (int32 J=0; J<P.Posts.Num(); ++J)
        {
            const FPost& Post=P.Posts[J];
            if (City.Progress<Post.From || City.Progress>=Post.Until) continue;
            if (!City.Talking.IsNone() && (Post.Stop!=City.Talking || !Speaks(City,P,Post.Stop))) continue;
            const double Gap=FMath::Min(FVector::Dist2D(Feet,Post.At),FVector::Dist2D(Feet,Post.Mark));
            if (Gap<Near) { Near=Gap; Best=J; }
        }
        // One usher has three jobs. Nobody may see him change places.
        if (Best!=P.Post && Best!=INDEX_NONE && P.bVisible && City.Talking.IsNone() && SnazStaff::Seen(*Hero,P.At))
        {
            Best=P.Post;
            Near=FVector::Dist2D(Feet,P.At);
        }
        if (Best==INDEX_NONE) continue;
        if (Best!=P.Post)
        {
            P.Post=Best;
            P.At=P.Posts[Best].At;
            P.Yaw=P.Posts[Best].Yaw;
            P.Go=0.; P.bOut=P.bPlaced=false; P.Aside=FVector::ZeroVector;
        }
        const int32 Slot=Near<Range[0] ? 0 : Near<Range[1] ? 1 : INDEX_NONE;
        if (Slot==INDEX_NONE) continue;
        if (Slot==0) { Up[1]=Up[0]; Range[1]=Range[0]; }
        Up[Slot]=I;
        Range[Slot]=Near;
    }
    for (int32 I=0; I<People.Num(); ++I)
    {
        FPerson& P=People[I];
        const bool bUp=I==Up[0] || I==Up[1];
        if (!bUp)
        {
            // Whoever is not needed is back at work by the time she looks.
            if (P.bVisible) { Show(P,false); P.Post=INDEX_NONE; }
            continue;
        }
        const bool bTalk=P.Posts[P.Post].Stop==City.Talking;
        // Chosen once a conversation, as he sets out: somebody still on the way
        // back finishes that first, or he would jump to the new place.
        if (!bTalk) P.bPlaced=false;
        else if (!P.bPlaced && P.Go<=0.) 
        {
            P.Stand=Clear(City,P.Posts[P.Post]);
            P.Bend=Round(City,P.Posts[P.Post].At,P.Stand);
            P.bPlaced=true;
        }
        const bool bFirst=!P.Body.IsValid();
        if (bFirst) Build(City,P);
        const bool bSeen=SnazStaff::Seen(*Hero,P.At) || bTalk || P.Go>0.;
        const bool bFresh=bFirst || !P.bVisible;
        Show(P,true);
        P.Owed=FMath::Min(P.Owed+Dt,.1);
        // A small screen does not need the bartender at sixty a second.
        if (!bFresh && (!bSeen || (SnazQuality::Handheld() && !bTalk && P.Go<=0. && P.Owed<1./32.))) continue;
        Pose(City,P,PC,P.Owed,bTalk);
        P.Owed=0.;
    }
}

void FSnazStaff::Pose(ASnazCity& City, FPerson& P, const ASnazController* PC, double Dt, bool bTalk)
{
    using namespace SnazStaff;
    const FPost& Post=P.Posts[P.Post];
    const FVector Feet=Hero->GetActorLocation();
    const auto Ease=[Dt](double Rate){return 1.-FMath::Exp(-Rate*Dt);};

    // Step up, and when it is over go back the same way. Whoever has set out
    // arrives before turning round.
    const FVector Stand=P.Stand;
    const double Metres=FVector::Dist2D(Post.At,Stand)*.01;
    if (P.Go<=0.) P.bOut=bTalk && Metres>.05;
    else if (P.Go>=1.) P.bOut=bTalk;
    if (P.bOut || P.Go>0.) P.Go=FMath::Clamp(P.Go+(P.bOut ? Dt : -Dt)/Length(Post.Move,Metres),0.,1.);
    const bool bGoing=P.Go>0. && P.Go<1.;
    FTravel Way=Travel(Post.Move,P.bOut ? P.Go : 1.-P.Go);
    const double Along=P.bOut ? Way.Along : 1.-Way.Along;
    const FVector Ground=P.Go<=0. ? Post.At : FMath::Lerp(Post.At,Stand,Along)+P.Bend*FMath::Sin(Along*UE_DOUBLE_PI);

    // Make room for her, and for whoever is trotting along behind her.
    FVector Push=FVector::ZeroVector;
    if (!bTalk && !bGoing)
    {
        const auto Shove=[&](const FVector& From,double Room)
        {
            const FVector Away=(Ground-From)*FVector(1,1,0);
            const double Gap=Away.Size();
            if (Gap<Room) Push+=(Gap>1. ? Away/Gap : FVector(1,0,0))*(Room-Gap);
        };
        Shove(Feet,88.);
        // Whoever comes at a run is let through before she arrives. The marshal
        // stands on the finish line.
        const double Fast=Run.Size();
        if (Fast>600.) Shove(Feet+Run*FMath::Clamp(FVector::DotProduct(Ground-Feet,Run)/(Fast*Fast),0.,.9),104.);
        if (City.Pets) for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")})
            if (City.Pets->Beside(Kind)) Shove(City.Pets->Position(Kind),58.);
        Push=Push.GetClampedToMaxSize(Fast>600. ? 96. : 72.);
        if (!Push.IsNearlyZero(1.) && City.IsBlocked(Ground+Push,Girth,Height)) Push=P.Aside;
    }
    const FVector Before=P.At;
    P.Aside+=(Push-P.Aside)*Ease(5.5);
    P.At=Ground+P.Aside;

    // The figure faces -X. Turning it by Yaw turns its front from the camera.
    const FVector ToHer=Feet-P.At;
    const double Range=ToHer.Size2D();
    const double Hers=FRotator::NormalizeAxis(ToHer.Rotation().Yaw-180.);
    double Want=Post.Yaw;
    if (bGoing) Want=FRotator::NormalizeAxis((P.bOut ? Stand-Post.At : Post.At-Stand).Rotation().Yaw-180.);
    // Turned towards her, but never with the back to the picture.
    else if (bTalk) Want=-6.+FMath::Clamp(FMath::FindDeltaAngleDegrees(-6.,Hers),-30.,30.);
    const double Rate=bGoing ? 1100. : 420.;
    P.Yaw=FRotator::NormalizeAxis(P.Yaw+FMath::Clamp(FMath::FindDeltaAngleDegrees(P.Yaw,Want)*Ease(12.),-Rate*Dt,Rate*Dt));
    // In a scene the camera is a guest too, so they show it most of a face.
    const double Most=bTalk ? 20. : 45.;
    const double Glance=!bGoing && (bTalk || Range<600.) ? FMath::Clamp(FMath::FindDeltaAngleDegrees(P.Yaw,Hers),-Most,Most) : 0.;
    // Straight behind is nobody's business.
    const bool bBehind=!bTalk && FMath::Abs(FMath::FindDeltaAngleDegrees(P.Yaw,Hers))>110.;
    P.Look+=((bBehind ? 0. : Glance)-P.Look)*Ease(5.);

    // At work, listening, or speaking.
    const double Said=City.GetWorld()->GetTimeSeconds()-City.SpokeAt;
    const double Line=PC ? SnazActing::Speech(PC->Line.Len()) : 0.;
    const bool bMine=bTalk && !bGoing && City.Speaking==P.Figure.Name;
    const bool bSpeaks=bMine && Said<Line+.35;
    P.Work+=((bTalk || bGoing ? 0. : 1.)-P.Work)*Ease(5.);
    P.Heed+=((bTalk && !bGoing ? 1. : 0.)-P.Heed)*Ease(5.);
    P.Talk+=((bSpeaks ? 1. : 0.)-P.Talk)*Ease(5.);
    FPose At=SnazStaff::Pose(P.Who,Time+P.Phase,P.Work,P.Heed,P.Talk);
    // At work and with company, less of the head's own business.
    const double Company=FMath::Clamp(FMath::Abs(P.Look)/30.,0.,1.)*.6;
    At.Look*=1.-Company;

    const double Step=FVector::Dist2D(P.At,Before);
    if (!bGoing && Dt>0.) Way.Stride=FMath::Min(1.,Step/(Dt*60.))*16.*FMath::Sin(Time*11.);
    const double Stride=FMath::DegreesToRadians(FMath::Abs(Way.Stride));
    const double Lift=At.Lift+Way.Lift-48.*(1.-FMath::Cos(Stride));
    const double Lean=At.Lean+Way.Lean;
    P.Body->SetRelativeLocationAndRotation(P.At+FVector(0,0,Lift),FRotator(Lean,P.Yaw,At.Roll+Way.Roll));
    if (P.Head.IsValid())
        P.Head->SetRelativeLocationAndRotation(P.Neck+FVector(-.4*At.Neck,0,At.Neck),
            FRotator(At.Nod-.62*Way.Lean,P.Look+At.Look,At.Tip));
    const double Flat=Post.Move==Slide ? Way.Lean/80. : 0.;
    for (int32 I=0; I<2; ++I)
    {
        const int32 S=I==0 ? -1 : 1;
        if (P.Arms[I].IsValid())
            P.Arms[I]->SetRelativeRotation(FRotator(-At.Raise[I]+S*Way.Stride*.8,0,-S*(At.Out[I]+42.*Flat)));
        if (P.Legs[I].IsValid() && P.Who!=Balcony) P.Legs[I]->SetRelativeRotation(FRotator(S*Way.Stride,0,0));
    }
    if (P.Jaw.IsValid())
        P.Jaw->SetRelativeRotation(FRotator(bMine && SnazActing::Syllable(Said,Line,uint32(P.Who)*77u+uint32(PC->Line.Len())) ? 17. : 0.,0,0));
    if (P.Lids.IsValid())
    {
        P.Blink-=Dt;
        if (P.Blink<-.13) P.Blink=2.1+3.1*FMath::Frac(P.Phase+Time*.61803);
        P.Lids->SetHiddenInGame(P.Blink>0.);
    }
}

bool FSnazStaff::Smoke(ASnazCity& City)
{
    if (People.Num()!=10 || !Hero.IsValid() || !City.Talking.IsNone()) return false;
    const FVector Was=Hero->GetActorLocation(), Away(90000,90000,0);
    const auto Up=[&](const FVector& From)
    {
        Hero->SetActorLocation(From);
        Tick(City,.05f);
        int32 Count=0;
        for (const FPerson& P : People) Count+=P.bVisible;
        return Count;
    };
    bool bOK=true;
    for (const FPerson& P : People)
        for (const FPost& Post : P.Posts)
        {
            if (City.Progress<Post.From || City.Progress>=Post.Until) continue;
            bOK&=Up(Away)==0;
            const int32 Count=Up(Post.At+FVector(-160,0,0));
            bOK&=Count>0 && Count<3 && At(Post.Stop) && FVector::Dist2D(Clear(City,Post),Hero->GetActorLocation())>55.;
        }
    bOK&=Up(Away)==0;
    Hero->SetActorLocation(Was);
    return bOK;
}
