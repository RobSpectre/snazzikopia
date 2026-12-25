#include "SnazRink.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazMeshBatch.h"
#include "SnazPawn.h"
#include "SnazPerformance.h"
#include "SnazPets.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"

// City.json names the ice in metres, east then south like everything in
// src/world.js, and only the centre has been through the bake's coord().
void FSnazRink::Load(ASnazCity& City,ASnazPawn* Player,const TSharedPtr<FJsonObject>& Data)
{
    Hero=Player;
    const TSharedPtr<FJsonObject>* Row=nullptr;
    const TArray<TSharedPtr<FJsonValue>> *Center=nullptr, *Half=nullptr, *Skaters=nullptr;
    if (!Data->TryGetObjectField(TEXT("rink"),Row)) return;
    if (!(*Row)->TryGetArrayField(TEXT("center"),Center) || Center->Num()!=3 ||
        !(*Row)->TryGetArrayField(TEXT("half"),Half) || Half->Num()!=2) return;
    const FVector Middle=SnazData::Point(*Center);
    Ice={Middle.X,Middle.Y,(*Half)[1]->AsNumber()*100.,(*Half)[0]->AsNumber()*100.};
    bRink=true;
    if (!(*Row)->TryGetArrayField(TEXT("skaters"),Skaters)) return;
    const auto Hang=[&](FName Id)
    {
        auto* Body=City.Sculpt(Id,Middle);
        if (!Body) return Body;
        // Float 8 is Star in M_Snaz: soft light on the cast.
        Body->SetCustomPrimitiveDataFloat(8,1.f);
        if (SnazQuality::Handheld()) Body->SetCastShadow(false);
        Body->SetVisibility(false);
        return Body;
    };
    for (const auto& V : *Skaters)
    {
        const auto& S=V->AsObject();
        FString Mesh;
        double Ring=.5, Speed=1.;
        if (!S.IsValid() || !S->TryGetStringField(TEXT("mesh"),Mesh)) continue;
        S->TryGetNumberField(TEXT("ring"),Ring);
        S->TryGetNumberField(TEXT("speed"),Speed);
        auto* Body=Hang(FName(*Mesh));
        if (!Body) continue;
        auto& M=Members.AddDefaulted_GetRef();
        M.Kind=FName(*Mesh.RightChop(5)); // without prop/
        M.Body=Body;
        M.Phase=Members.Num()*1.7;
        M.Rules.Ring=Ring;
        M.Rules.Speed=Speed*100.;
        M.Rules.Turn=Members.Num()*2.2;
        if (M.Kind==TEXT("ice-machine")) { M.Rules.Reach=95.; M.Rules.Ahead=210.; }
        if (M.Kind==TEXT("skater-mole")) Chair=Hang(TEXT("prop/rink-chair"));
    }
}

bool FSnazRink::OnIce(FVector Feet) const
{
    return bRink && Feet.Z<30. && SnazRink::Inside(Ice,Feet.X,Feet.Y);
}

bool FSnazRink::InSight(const ASnazCity& City) const
{
    if (!Hero.IsValid() || City.bOpening) return false;
    // The same reach as the passers-by on the pavement.
    const double Reach=Hero->ViewWidth()*.5+1750.;
    return FVector::DistSquared2D(Hero->GetActorLocation(),FVector(Ice.North,Ice.East,0.))<Reach*Reach;
}

void FSnazRink::Wake(bool bShow)
{
    if (bShow==bAwake) return;
    bAwake=bShow;
    for (const auto& M : Members) if (M.Body.IsValid()) M.Body->SetVisibility(bShow);
    if (Chair.IsValid()) Chair->SetVisibility(bShow);
}

void FSnazRink::Tick(ASnazCity& City,float Dt)
{
    if (!bRink) return;
    Wake(InSight(City));
    if (!bAwake) return;
    Clock+=Dt;

    // Whoever is near enough to be run over.
    TArray<SnazRink::Spot,TInlineAllocator<6>> People;
    const FVector Feet=Hero->GetActorLocation();
    const auto Add=[&](FVector At)
    {
        if (At.Z<150. && SnazRink::Inside(Ice,At.X,At.Y,120.)) People.Add({At.X,At.Y});
    };
    if (!City.bHidePassenger) Add(Feet);
    if (City.Pets.IsValid())
        for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")})
            if (City.Pets->Beside(Kind)) Add(City.Pets->Position(Kind));

    const auto* PC=Cast<ASnazController>(Hero->GetController());
    const bool bFree=PC && PC->Screen==TEXT("Play") && !PC->bActivity && City.Talking.IsNone() && !Hero->bFlying && !Hero->bDriving;
    // One voice at a time. Not Quiet(): that waits fourteen seconds after every
    // remark, and by then she is off the ice.
    const auto Quiet=[&]{return bFree && PC->Toast.IsEmpty() && !PC->Evening.Speaking();};
    if (!bWelcomed && Quiet() && OnIce(Feet))
    {
        bWelcomed=true;
        City.Notify(TEXT("The ice is open. So, technically, are the exits."));
    }

    for (auto& M : Members)
    {
        auto* Body=M.Body.Get();
        if (!Body) continue;
        M.Rules.Skate(Ice,Dt,People.GetData(),People.Num());
        const double Pace=M.Rules.Pace, Beat=Clock*2.*PI+M.Phase;
        const bool bHen=M.Kind==TEXT("skater-hen"), bMoose=M.Kind==TEXT("skater-moose");
        const bool bMole=M.Kind==TEXT("skater-mole"), bMachine=M.Kind==TEXT("ice-machine");
        if (bHen && M.Rules.bWaiting && !bArrived && bWelcomed && Quiet())
        {
            bArrived=true;
            City.Notify(TEXT("Hen    /    I am not falling. I am arriving."));
        }

        const auto Spot=SnazRink::On(Ice,M.Rules.Ring,M.Rules.Turn);
        const double Heading=SnazRink::Heading(Ice,M.Rules.Turn);
        FVector At(Spot.North,Spot.East,1.5);
        const FVector Forward(FMath::Cos(Heading),FMath::Sin(Heading),0.), Left(Forward.Y,-Forward.X,0.);
        // Lean is towards the middle of the rink, Nod is forwards, Swing is
        // the turn of the body away from where it is going. All in radians.
        double Lean=.14*Pace, Nod=0., Swing=0.;
        if (bMachine) Lean=0.;
        else
        {
            // One long push to each side.
            const double Push=FMath::Sin(Beat*(bHen ? .75 : bMole ? .4 : .45));
            Lean+=.06*Push*Pace;
            Swing=.16*Push*Pace;
            At+=Left*(6.*Push*Pace);
        }
        if (bHen)
        {
            // Two wobbles a second, and more of them the slower she goes.
            Lean+=(.05+.07*(1.-Pace))*FMath::Sin(Beat*2.);
            Nod=(.05+.1*(1.-Pace))*FMath::Sin(Beat*1.55+1.);
        }
        if (bMoose) Swing-=SnazRink::Pirouette(Clock);
        if (bMole)
        {
            // The chair does not stop when he does. He goes and gets it.
            const double Slide=M.Rules.bWaiting && M.Rules.Waited<1.6 ? 40. : 0.;
            M.Slip=FMath::FInterpTo(M.Slip,Slide,Dt,Slide>0. ? 3.5 : 1.6);
            Nod=-.1*M.Slip/40.;
        }
        // The sculpts face south, which is minus X.
        const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,
            (FVector::UpVector+Left*FMath::Tan(Lean)+Forward*FMath::Tan(Nod)).GetSafeNormal());
        const FQuat Facing=Tilt*FQuat(FVector::UpVector,Heading+PI+Swing);
        Body->SetWorldLocationAndRotation(At,Facing);
        if (bMole && Chair.IsValid())
            Chair->SetWorldLocationAndRotation(At+Forward*M.Slip,FQuat(FVector::UpVector,Heading+PI+Swing));
    }
}

bool FSnazRink::Smoke(const ASnazCity& City)
{
    using namespace SnazRink;
    const FSnazRink* Mine=City.Rink.Get();
    if (!Mine || !Mine->bRink || Mine->Members.IsEmpty()) return false;
    const auto& Ice=Mine->Ice;
    if (!City.IsLand(FVector(Ice.North,Ice.East,0.))) return false;
    if (!Mine->OnIce(FVector(Ice.North,Ice.East,0.)) || Mine->OnIce(FVector(Ice.North-Ice.HalfNorth-60.,Ice.East,0.))) return false;
    for (const auto& M : Mine->Members)
    {
        // Nobody skates off the ice, and nobody skates through her.
        Skater S=M.Rules;
        const Spot Her=On(Ice,S.Ring,Along(Ice,S.Ring,S.Turn,400.));
        for (int32 I=0; I<600; ++I)
        {
            S.Skate(Ice,1./60.,&Her,1);
            const Spot At=On(Ice,S.Ring,S.Turn);
            if (!Inside(Ice,At.North,At.East) || FMath::Square(At.North-Her.North)+FMath::Square(At.East-Her.East)<1600.) return false;
        }
        if (S.Pace>0.) return false;
    }
    return true;
}
