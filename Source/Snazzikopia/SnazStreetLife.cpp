#include "SnazStreetLife.h"

#include "SnazController.h"
#include "SnazMeshBatch.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazStaff.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"

namespace SnazLife
{
#if !UE_BUILD_SHIPPING
    static TAutoConsoleVariable<int32> Life(TEXT("snaz.Life"),1,TEXT("Staff, crowds, birds and the raccoon. 0 sends them home."));
    bool Awake() { return Life.GetValueOnGameThread()!=0; }
#else
    bool Awake() { return true; }
#endif

    bool InView(const ASnazPawn& Hero, const FVector& At, double Margin)
    {
        const UCameraComponent* Lens=Hero.Camera;
        if (!Lens || Lens->ProjectionMode!=ECameraProjectionMode::Orthographic) return true;
        const FVector Offset=At-Lens->GetComponentLocation();
        const double Half=Lens->OrthoWidth*.5;
        return FMath::Abs(FVector::DotProduct(Offset,Lens->GetRightVector()))<Half+Margin &&
            FMath::Abs(FVector::DotProduct(Offset,Lens->GetUpVector()))<Half*.625+Margin;
    }

    static const TCHAR* const Pets[]={TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")};

    // The five things worth having that were in there. Between his paws, and
    // facing whoever is being offered them.
    static TArray<FSnazPart> Loot(int32 Which)
    {
        TArray<FSnazPart> Parts;
        const auto Add=[&](FVector At,FVector Size,uint32 Color,uint8 Shape,FRotator Turn=FRotator::ZeroRotator,bool bGlow=false)
        {
            FSnazPart P(At,Size,FColor(Color|0xff000000u),bGlow);
            P.Shape=Shape;
            P.Rotation=Turn.Quaternion();
            Parts.Add(P);
        };
        constexpr uint8 Oval=1, Soft=3, Cone=4;
        switch (Which)
        {
        case 0: // a bagel, nearly whole
            for (int32 I=0; I<11; ++I)
            {
                const double A=I*2.*UE_DOUBLE_PI/11.;
                Add(FVector(0,8.*FMath::Cos(A),8.*FMath::Sin(A)),FVector(6.4,7.,7.),0xd9924a,Oval);
                if (I%2) Add(FVector(-3.2,8.*FMath::Cos(A+.2),8.*FMath::Sin(A+.2)),FVector(1.,1.6,1.1),0xfff0cf,Oval);
            }
            break;
        case 1: // a tiny crown
            for (int32 I=0; I<8; ++I)
            {
                const double A=I*2.*UE_DOUBLE_PI/8.;
                const FVector Round(7.5*FMath::Cos(A),7.5*FMath::Sin(A),0);
                Add(Round,FVector(2.4,6.6,6.),0xffc23d,Soft,FRotator(0,FMath::RadiansToDegrees(A),0));
                Add(Round+FVector(0,0,6.2),FVector(5.,8.,5.),0xffd65e,Cone,FRotator(0,0,90));
                Add(Round+FVector(0,0,10.8),FVector(3.),I%2?0xe03a52:0x36b7a6,Oval);
            }
            break;
        case 2: // a parking ticket, his
            Add(FVector(0,0,3),FVector(1.,13.,20.),0xfff6df,Soft,FRotator(0,0,7));
            Add(FVector(-.7,-.9,10.2),FVector(.6,11.6,4.),0xe8553f,Soft,FRotator(0,0,7));
            for (int32 I=0; I<4; ++I) Add(FVector(-.7,.2*I-.2,5.6-3.2*I),FVector(.5,I==3?5.:9.4,1.),0x3a3350,Soft,FRotator(0,0,7));
            break;
        case 3: // one red skate
            Add(FVector(0,-1.,1.),FVector(8.,20.,7.5),0xe0304a,Soft);
            Add(FVector(0,5.4,8.),FVector(8.4,9.,13.),0xe0304a,Soft);
            Add(FVector(0,5.4,14.4),FVector(9.4,10.,3.6),0xfff4e6,Soft);
            for (int32 I=0; I<3; ++I) Add(FVector(-4.2,.6-2.6*I,5.4-1.4*I),FVector(1.,5.,1.3),0xfff4e6,Soft,FRotator(0,0,-24));
            Add(FVector(0,-.6,-5.6),FVector(1.3,24.,1.7),0xcfe0ea,Soft);
            for (int32 I : {-1,1}) Add(FVector(0,-.6+6.4*I,-3.9),FVector(1.2,2.2,3.),0xcfe0ea,Soft);
            break;
        default: // first place, for something
            Add(FVector(0,0,-6.),FVector(9.5,11.5,4.6),0x4a3340,Soft);
            Add(FVector(0,0,-2.),FVector(3.,3.,6.),0xffc23d,Soft);
            Add(FVector(0,0,6.6),FVector(12.,13.5,13.5),0xffc23d,Oval);
            Add(FVector(0,0,12.),FVector(12.4,14.2,3.2),0xffd65e,Soft);
            for (int32 I : {-1,1}) Add(FVector(0,8.2*I,7.4),FVector(2.6,3.4,8.4),0xffd65e,Oval);
            Add(FVector(-6.2,0,6.8),FVector(1.,1.9,6.6),0xfff6df,Soft);
            Add(FVector(-6.1,-1.3,9.1),FVector(1.,2.6,1.6),0xfff6df,Soft,FRotator(0,0,-35));
            break;
        }
        return Parts;
    }
}

void FSnazStreetLife::Load(ASnazCity& City, ASnazPawn* Player, const TSharedPtr<FJsonObject>& Data)
{
    using namespace SnazLife;
    Hero=Player;
    const SnazData::FRow* Rows=nullptr;
    if (Data->TryGetArrayField(TEXT("flocks"),Rows)) for (const auto& V : *Rows)
    {
        const auto& Row=V->AsObject();
        const SnazData::FRow *Spots=nullptr, *Spot=nullptr, *Poses=nullptr, *Turns=nullptr, *Scales=nullptr;
        FString Kind;
        if (!Row->TryGetStringField(TEXT("kind"),Kind) || !Row->TryGetArrayField(TEXT("points"),Spots) || Spots->IsEmpty()) continue;
        Row->TryGetArrayField(TEXT("poses"),Poses);
        Row->TryGetArrayField(TEXT("turns"),Turns);
        Row->TryGetArrayField(TEXT("scales"),Scales);
        FFlock F;
        F.bPigeon=Kind==TEXT("pigeon");
        F.Rules.Kind=F.bPigeon ? Pigeon : Gull;
        F.Rules.Luck.State+=uint32(Flocks.Num())*7919u;
        if (Row->TryGetArrayField(TEXT("home"),Spot)) F.Home=SnazData::Point(*Spot);
        if (Row->TryGetArrayField(TEXT("target"),Spot))
        {
            const FVector To=SnazData::Point(*Spot);
            F.Rules.Target={To.X,To.Y};
            F.Rules.bTarget=true;
        }
        const FString Stem=F.bPigeon ? TEXT("prop/pigeon-") : TEXT("prop/gull-");
        F.Wings=SnazMesh::Find(FName(*(Stem+TEXT("fly"))));
        for (int32 I=0; I<Spots->Num() && I<16; ++I)
        {
            const FVector At=SnazData::Point((*Spots)[I]->AsArray());
            double Yaw=FMath::RadiansToDegrees(FMath::Atan2(F.Rules.Target.Y-At.Y,F.Rules.Target.X-At.X))+I%3*17.-17.;
            if (Turns && Turns->IsValidIndex(I)) Yaw=180.-FMath::RadiansToDegrees((*Turns)[I]->AsNumber());
            F.Rules.Add(At.X,At.Y,FRotator::NormalizeAxis(Yaw));
            auto& Skin=F.Skins.AddDefaulted_GetRef();
            FString Pose=F.bPigeon ? TEXT("strut") : TEXT("stand");
            if (Poses && Poses->IsValidIndex(I) && (*Poses)[I]->AsString()==TEXT("loaf")) Pose=TEXT("loaf");
            Skin.Still=SnazMesh::Find(FName(*(Stem+Pose)));
            Skin.Peck=SnazMesh::Find(FName(*(Stem+TEXT("peck"))));
            if (!Skin.Peck) Skin.Peck=Skin.Still;
            if (Scales && Scales->IsValidIndex(I)) Skin.Scale=(*Scales)[I]->AsNumber();
        }
        F.Rules.Home={F.Home.X,F.Home.Y};
        // A ring to wheel round that misses the buildings.
        double Best=-1.;
        for (double Radius : F.bPigeon ? std::initializer_list<double>{330.,260.} : std::initializer_list<double>{250.,200.})
            for (double Height : F.bPigeon ? std::initializer_list<double>{360.,460.,600.} : std::initializer_list<double>{250.})
                for (const FVector2D Off : {FVector2D(0,0),FVector2D(-250,0),FVector2D(0,250),FVector2D(0,-250),FVector2D(250,0),FVector2D(-450,0)})
                {
                    int32 Clear=0;
                    for (int32 I=0; I<16; ++I)
                    {
                        const double A=I*UE_DOUBLE_PI/8.;
                        const FVector At(F.Home.X+Off.X+Radius*FMath::Cos(A),F.Home.Y+Off.Y+Radius*FMath::Sin(A),Height-80.);
                        Clear+=!City.IsBlocked(At,110.f,190.f);
                    }
                    const double Score=Clear*1000.+Radius-.3*Height-.4*Off.Size();
                    if (Score<=Best) continue;
                    Best=Score;
                    F.Rules.RingX=F.Home.X+Off.X; F.Rules.RingY=F.Home.Y+Off.Y;
                    F.Rules.Radius=Radius; F.Rules.Height=Height;
                }
        if (F.Skins[0].Still && F.Wings.IsValid()) Flocks.Add(MoveTemp(F));
    }
    for (const auto& Pair : City.Fixtures)
    {
        auto* Body=Pair.Value.Get();
        if (!Body) continue;
        const FString Id=Pair.Key.ToString();
        if (Id==TEXT("prop/trash")) Cans.Add(Body);
        else if (Id.StartsWith(TEXT("prop/snowman")))
        {
            auto& Man=Snowmen.AddDefaulted_GetRef();
            Man.Body=Body;
            Man.Rules.Yaw=Body->GetRelativeRotation().Yaw;
        }
        else
        {
            auto& Tree=Trees.AddDefaulted_GetRef();
            Tree.Body=Body;
            Tree.Rest=Body->GetRelativeRotation().Quaternion();
        }
    }
    if (!SnazMesh::Find(TEXT("prop/raccoon-can"))) Cans.Reset();
}

void FSnazStreetLife::Remark(FName Once, const TCHAR* Text, double Wait)
{
    if (Said.Contains(Once)) return;
    Said.Add(Once);
    Words.Add({Once,Text,Wait});
}

void FSnazStreetLife::Tick(ASnazCity& City, float DeltaSeconds)
{
    const auto* PC=Hero.IsValid() ? Cast<ASnazController>(Hero->GetController()) : nullptr;
    if (!PC || !Hero->Camera) return;
    const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.1);
    Time+=Dt;
    // Nobody is startled during a scene, a fight, a ride or a page of the map.
    const bool bCalm=City.bOpening || City.bOnRide || City.ShowTime>=0.f || !City.Talking.IsNone() ||
        PC->Home.Active() || PC->Screen!=TEXT("Play");
    Birds(City,*PC,Dt,bCalm);
    Rummage(City,Dt,bCalm);
    Watch(City,Dt,bCalm);
    Brush(City,Dt,bCalm);
    if (Words.IsEmpty() || bCalm || PC->bActivity) return;
    FWord& Word=Words[0];
    if ((Word.Wait-=Dt)>0.) return;
    // One voice at a time: the pets finish first. An answer that comes seconds
    // late answers nothing, so it is kept for the next time instead.
    if (!PC->Toast.IsEmpty() || !PC->Evening.Quiet())
    {
        if (Word.Wait<-3.) { Said.Remove(Word.Once); Words.RemoveAt(0); }
        return;
    }
    City.Notify(Word.Text);
    Words.RemoveAt(0);
}

void FSnazStreetLife::Settle(ASnazCity& City, FFlock& Flock)
{
    Flock.Rules.Settle();
    Flock.bSettled=true;
}

void FSnazStreetLife::Birds(ASnazCity& City, const ASnazController& PC, double Dt, bool bCalm)
{
    using namespace SnazLife;
    if (Flocks.IsEmpty()) return;
    const FVector Feet=Hero->GetActorLocation();
    const double Reach=Hero->Camera->OrthoWidth*.5+1200.;
    const bool bNobody=City.bOpening || City.ShowTime>=0.f || PC.Screen==TEXT("Battle") || !Awake();
    FFlock* Near=nullptr;
    double Least=Reach;
    for (FFlock& F : Flocks)
    {
        const double Range=FVector::Dist2D(Feet,F.Home);
        if (!bNobody && Range<Least) { Least=Range; Near=&F; }
        // Anybody else who can be seen stands still.
        const bool bShow=!bNobody && Range<Reach+500. && InView(*Hero,F.Home,F.bPigeon ? 260. : 780.);
        if (bShow!=F.bShown)
        {
            F.bShown=bShow;
            if (!bShow) Settle(City,F);
            for (int32 I=0; I<F.Skins.Num(); ++I)
            {
                auto& Skin=F.Skins[I];
                if (bShow && !Skin.Body.IsValid())
                {
                    Skin.Body=City.Place(Skin.Still,FVector::ZeroVector);
                    // The soft light of the cast. Grey birds vanish on a blue night.
                    Skin.Body->SetCustomPrimitiveDataFloat(8,1.f);
                    // Their feet are on the ground. That is shadow enough.
                    if (SnazQuality::Handheld()) Skin.Body->SetCastShadow(false);
                }
                if (Skin.Body.IsValid()) Skin.Body->SetVisibility(bShow);
            }
        }
        if (bShow && &F!=Near && F.Rules.Aloft()) Settle(City,F);
    }
    if (!Near || !Near->bShown)
    {
        for (FFlock& F : Flocks) if (F.bShown && F.bSettled) Near=&F;
        if (!Near || !Near->bShown) return;
    }
    Threat Threats[6];
    int32 Count=0;
    if (Feet.Z<230.)
        Threats[Count++]={Feet.X,Feet.Y,Hero->bDriving ? 400. : !Near->bPigeon ? 180. : Hero->StreetSpeed()>420. ? 320. : 220.};
    if (City.Pets) for (const TCHAR* Kind : Pets)
        if (City.Pets->Beside(Kind))
        {
            const FVector At=City.Pets->Position(Kind);
            Threats[Count++]={At.X,At.Y,Near->bPigeon ? 120. : 150.};
        }
    // One of the gulls has seen through the ticket taker's coat, and stays by.
    const FVector* Coat=City.Staff && !Near->bPigeon ? City.Staff->At(TEXT("coney")) : nullptr;
    if (Coat && Near->Rules.Admirer<0)
    {
        Near->Rules.Admirer=Near->Rules.Size-1;
        Near->Rules.Idol={Coat->X,Coat->Y};
        Bird& Fan=Near->Rules.Birds[Near->Rules.Admirer];
        if (Fan.Down() && !InView(*Hero,FVector(Fan.X,Fan.Y,0),0.)) Near->Rules.TakeOff(Fan,0.);
    }
    const auto Free=[&](double X,double Y)
    {
        const FVector At(X,Y,2.);
        return !(Coat && FVector::DistSquared2D(At,*Coat)<FMath::Square(58.)) && City.IsLand(At) &&
            !City.IsBlocked(At,16.f,45.f) && !Hero->StreetBlocked(At,16.f,45.f);
    };
    if (Near->Rules.Tick(Dt,Threats,Count,bCalm,Free) && Near->bPigeon && !Said.Contains(TEXT("pigeons")))
    {
        Said.Add(TEXT("pigeons"));
        if (auto* Game=Cast<ASnazController>(Hero->GetController())) Game->Evening.Tell(TEXT("pigeons"),Near->Home);
    }
    for (FFlock& F : Flocks)
    {
        if (!F.bShown || (&F!=Near && !F.bSettled)) continue;
        for (int32 I=0; I<F.Skins.Num(); ++I)
        {
            auto& Skin=F.Skins[I];
            const Bird& B=F.Rules.Birds[I];
            if (!Skin.Body.IsValid()) continue;
            const bool bFly=B.Pose==Flying;
            UStaticMesh* Mesh=bFly ? F.Wings.Get() : B.Pose==Pecking ? Skin.Peck : Skin.Still;
            if (Mesh && Skin.Body->GetStaticMesh()!=Mesh) Skin.Body->SetStaticMesh(Mesh);
            const double Flap=bFly ? 1.3+(F.bPigeon ? .95 : .85)*B.Wing : 1.;
            // The flying one is made round the middle of its body. Up there a
            // bird is a good deal bigger, or nobody would see it go.
            const double Size=Skin.Scale*(1.+(F.bPigeon ? .42 : .2)*Smooth(B.Air*1.6));
            const FVector At(B.X,B.Y,B.Z+(bFly ? 17.*Size : 0.));
            // Facing -X, so nose up is a negative pitch.
            const FTransform To(FRotator(bFly ? -B.Climb : 0.,B.Yaw+180.,bFly ? -B.Bank : 0.),At,FVector(1,1,Flap)*Size);
            if (bFly || !To.Equals(Skin.Body->GetRelativeTransform(),.05)) Skin.Body->SetRelativeTransform(To);
        }
        F.bSettled=false;
    }
}

void FSnazStreetLife::Rummage(ASnazCity& City, double Dt, bool bCalm)
{
    if (Cans.IsEmpty()) return;
    const FVector Feet=Hero->GetActorLocation();
    if (Raccoon.Rise<=0. && !Raccoon.bUp)
    {
        double Least=520.;
        Can=INDEX_NONE;
        for (int32 I=0; I<Cans.Num(); ++I)
            if (Cans[I].IsValid())
                if (const double Range=FVector::Dist2D(Feet,Cans[I]->GetRelativeLocation()); Range<Least) { Least=Range; Can=I; }
    }
    if (!Cans.IsValidIndex(Can) || !Cans[Can].IsValid()) return;
    const FVector Home=Cans[Can]->GetRelativeLocation();
    // Not while the can itself has stepped out of the picture.
    const bool bGone=!Cans[Can]->IsVisible() || City.bOpening;
    const double Range=bGone || Feet.Z>230. ? 9999. : FVector::Dist2D(Feet,Home);
    const double Was=Raccoon.Rise;
    const bool bWasUp=Raccoon.bUp;
    if (Raccoon.Tick(Dt,Range,bCalm && !bGone))
    {
        City.Sound(TEXT("place"),1.35f,.45f);
        if (!Said.Contains(TEXT("occupied"))) Remark(TEXT("occupied"),TEXT("Raccoon    /    Occupied."),.7);
        else if (Raccoon.Offers>=5) Remark(TEXT("system"),TEXT("Raccoon    /    I have a system."),.7);
    }
    if (bWasUp && !Raccoon.bUp && Range<9000.) City.Sound(TEXT("place"),.8f,.6f);
    if (Raccoon.Rise<=0.)
    {
        if (Was>0. && Bandit.IsValid()) Bandit->SetVisibility(false,true);
        return;
    }
    if (!Bandit.IsValid())
    {
        Bandit=City.Sculpt(TEXT("prop/raccoon-can"),Home);
        if (!Bandit.IsValid()) { Cans.Reset(); return; }
        Bandit->SetCustomPrimitiveDataFloat(8,1.f);
        Bandit->SetCastShadow(false);
        for (int32 I=0; I<5; ++I)
        {
            USceneComponent* Thing=City.Prop(SnazLife::Loot(I),FVector::ZeroVector);
            if (auto* Skin=Cast<UPrimitiveComponent>(Thing)) { Skin->SetCustomPrimitiveDataFloat(8,1.f); Skin->SetCastShadow(false); }
            Thing->AttachToComponent(Bandit.Get(),FAttachmentTransformRules::KeepRelativeTransform);
            Thing->SetRelativeLocation(FVector(-29.,0,98.));
            Thing->SetRelativeRotation(FRotator(-10.,0,0));
            Treasure.Add(Thing);
        }
        Facing=0.;
    }
    const bool bSurfaced=Was<=0.;
    const double Hers=FRotator::NormalizeAxis((Feet-Home).Rotation().Yaw-180.);
    const double Want=-6.+FMath::Clamp(FMath::FindDeltaAngleDegrees(-6.,Hers),-62.,62.);
    Facing=bSurfaced ? Want : Facing+FMath::FindDeltaAngleDegrees(Facing,Want)*(1.-FMath::Exp(-6.*Dt));
    if (bSurfaced)
    {
        Bandit->SetVisibility(true);
        for (int32 I=0; I<Treasure.Num(); ++I)
            if (Treasure[I].IsValid()) Treasure[I]->SetVisibility(I==(Raccoon.Offers-1)%Treasure.Num());
    }
    // A slow look from side to side, to see whether anybody else is coming.
    const double Idle=FMath::Clamp(Raccoon.Rise,0.,1.);
    Bandit->SetRelativeLocationAndRotation(Home+FVector(0,0,45.*(Raccoon.Rise-1.)+.7*FMath::Sin(Time*2.4)),
        FRotator(2.*Idle*FMath::Sin(Time*1.7),Facing+7.*Idle*FMath::Sin(Time*.9),2.5*Idle*FMath::Sin(Time*1.3)));
}

void FSnazStreetLife::Watch(ASnazCity& City, double Dt, bool bCalm)
{
    if (bCalm || Hero->bFlying) return;
    const FVector Feet=Hero->GetActorLocation();
    for (FMan& Man : Snowmen)
    {
        if (!Man.Body.IsValid()) continue;
        const FVector At=Man.Body->GetRelativeLocation();
        const double Range=FVector::Dist2D(Feet,At);
        if (Range>2600.) continue;
        const double Before=Man.Rules.Yaw;
        const bool bMet=Man.Rules.bMet;
        const double Toward=FRotator::NormalizeAxis((Feet-At).Rotation().Yaw-180.);
        const bool bCaught=Man.Rules.Tick(Dt,SnazLife::InView(*Hero,At+FVector(0,0,70),120.),Range,Toward);
        if (Man.Rules.Yaw!=Before) Man.Body->SetRelativeRotation(FRotator(0,Man.Rules.Yaw,0));
        Met+=!bMet && Man.Rules.bMet;
        if (bCaught || (Met>=3 && Range<430.)) Remark(TEXT("snowman"),TEXT("Snazzica    /    He was not facing that way."),bCaught ? .5 : 1.2);
    }
}

void FSnazStreetLife::Brush(ASnazCity& City, double Dt, bool bCalm)
{
    const FVector Feet=Hero->GetActorLocation();
    for (FTree& Tree : Trees)
    {
        if (!Tree.Body.IsValid()) continue;
        Tree.Age+=Dt;
        const bool bWaving=Tree.Age<1.8+Dt;
        if (!bWaving && (bCalm || Tree.Age<6. || Feet.Z>120. || Hero->bFlying)) continue;
        const FVector At=Tree.Body->GetRelativeLocation();
        if (!bWaving)
        {
            const double Range=FVector::DistSquared2D(Feet,At);
            if (Range>FMath::Square(400.) || !Hero->bMoving || !Tree.Body->IsVisible()) continue;
            // As far out as its own branches, and an elbow more.
            const FBoxSphereBounds Bounds=Tree.Body->Bounds;
            const double Tall=Bounds.Origin.Z+Bounds.BoxExtent.Z, Wide=FMath::Min(Bounds.BoxExtent.X,Bounds.BoxExtent.Y);
            if (Range>FMath::Square(Wide+(Hero->bDriving ? 115. : 48.))) continue;
            Tree.Age=0.;
            Tree.Away=(At-Feet).Rotation().Yaw;
            // Everything that was on that side comes down on her.
            for (int32 I=0; I<12; ++I)
            {
                if (Clumps.Num()<36)
                {
                    FSnazPart Snow(FVector::ZeroVector,FVector(15.+I%4*4.,17.+I%3*4.,12.+I%5*2.),FColor(250,253,255));
                    Snow.Shape=1;
                    auto* Bit=Cast<UStaticMeshComponent>(City.Prop({Snow},FVector::ZeroVector));
                    if (!Bit) return;
                    Bit->SetCastShadow(false);
                    Bit->SetCustomPrimitiveDataFloat(8,1.f);
                    Clumps.AddDefaulted_GetRef().Body=Bit;
                }
                FClump& C=Clumps[Next++%Clumps.Num()];
                const double H=.35+.5*SnazData::Chance(At,Next*3), A=Tree.Away+180.+140.*(SnazData::Chance(At,Next*5)-.5);
                const FVector Out=FRotator(0,A,0).Vector();
                C.At=At+Out*Wide*(1.06-H)*.92+FVector(0,0,Tall*H);
                C.Speed=Out*(45.+70.*SnazData::Chance(At,Next*7))+FVector(0,0,70.*SnazData::Chance(At,Next*11)-20.);
                // One, then a few, then the rest.
                C.Age=0.f;
                C.Wait=.07f*I;
                if (C.Body.IsValid()) { C.Body->SetRelativeLocation(C.At); C.Body->SetRelativeScale3D(FVector(1)); C.Body->SetVisibility(false); }
            }
        }
        const double Angle=Tree.Age<1.8 ? SnazLife::Shake(Tree.Age) : 0.;
        const FVector Axis=FVector::CrossProduct(FVector::UpVector,FRotator(0,Tree.Away,0).Vector());
        Tree.Body->SetRelativeRotation(FQuat(Axis,FMath::DegreesToRadians(Angle))*Tree.Rest);
    }
    for (FClump& C : Clumps)
    {
        if (C.Age<0.f || !C.Body.IsValid()) continue;
        if (C.Wait>0.f)
        {
            if ((C.Wait-=float(Dt))<=0.f) C.Body->SetVisibility(true);
            continue;
        }
        C.Age+=float(Dt);
        if (C.At.Z>3.)
        {
            C.Speed.Z-=520.*Dt;
            C.At+=C.Speed*Dt;
            C.At.Z=FMath::Max(3.,C.At.Z);
            if (C.At.Z<=3.) C.Age=10.f;
            C.Body->SetRelativeLocation(C.At);
        }
        else
        {
            // Lands with a puff, lies there a moment and is snow again.
            const float Gone=C.Age-10.f;
            C.Body->SetRelativeScale3D(FVector(1.35,1.35,.55)*FMath::Clamp(1.f-(Gone-1.8f)/.8f,.01f,1.f));
            if (Gone>2.6f) { C.Age=-1.f; C.Body->SetVisibility(false); }
        }
    }
}

bool FSnazStreetLife::Smoke(const ASnazCity& City) const
{
    using namespace SnazLife;
    if (Flocks.IsEmpty() || Cans.IsEmpty() || Snowmen.IsEmpty() || Trees.IsEmpty()) return false;
    // Twenty seconds of every flock in the real streets, with her in the way.
    for (const FFlock& F : Flocks)
    {
        auto Birds=F.Rules;
        const double Close=F.bPigeon ? 220. : 180.;
        const Threat Her[1]={{F.Home.X,F.Home.Y,Close}};
        const auto Free=[&City](double X,double Y){return City.IsLand(FVector(X,Y,2.)) && !City.IsBlocked(FVector(X,Y,2.),16.f,45.f);};
        for (int32 I=0; I<1200; ++I)
        {
            Birds.Tick(1./60.,Her,1,false,Free);
            if (I<180) continue;
            for (int32 A=0; A<Birds.Size; ++A)
            {
                const Bird& One=Birds.Birds[A];
                if (!One.Down()) continue;
                if (FMath::Square(One.X-F.Home.X)+FMath::Square(One.Y-F.Home.Y)<FMath::Square(Close-12.)) return false;
                for (int32 B=0; B<A; ++B)
                    if (const Bird& Two=Birds.Birds[B]; Two.Down() && FMath::Square(One.X-Two.X)+FMath::Square(One.Y-Two.Y)<100.) return false;
            }
        }
    }
    return true;
}
