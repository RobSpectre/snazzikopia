#include "SnazCrowd.h"

#include "SnazController.h"
#include "SnazLifeRules.h"
#include "SnazMeshBatch.h"
#include "SnazPawn.h"
#include "SnazStreetLife.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

void FSnazCrowd::Load(ASnazCity& City, ASnazPawn* Player, const TSharedPtr<FJsonObject>& Data)
{
    Hero=Player;
    Groups.Reset();
    const SnazData::FRow* Rows=nullptr;
    if (!Data->TryGetArrayField(TEXT("crowd"),Rows)) return;
    for (const auto& V : *Rows)
    {
        const auto& Row=V->AsObject();
        const SnazData::FRow* Spot=nullptr;
        FString Mesh, Stop;
        if (!Row->TryGetStringField(TEXT("mesh"),Mesh) || !Row->TryGetStringField(TEXT("stop"),Stop) ||
            !Row->TryGetArrayField(TEXT("pos"),Spot)) continue;
        FFan Fan;
        Fan.Mesh=FName(*Mesh);
        Fan.At=SnazData::Point(*Spot);
        Row->TryGetNumberField(TEXT("yaw"),Fan.Yaw);
        Fan.Yaw=-FMath::RadiansToDegrees(Fan.Yaw);
        Row->TryGetNumberField(TEXT("tempoPhase"),Fan.Phase);
        Row->TryGetBoolField(TEXT("tall"),Fan.bTall);
        Row->TryGetBoolField(TEXT("sway"),Fan.bLooks);
        Fan.bPoncho=Mesh.EndsWith(TEXT("poncho"));
        // The marathon is long. Its spectators stand in several places.
        FGroup* Group=Groups.FindByPredicate([&](const FGroup& G)
        {
            return G.Stop==FName(*Stop) && FVector::DistSquared2D(G.Fans[0].At,Fan.At)<FMath::Square(1400.);
        });
        if (!Group)
        {
            Group=&Groups.AddDefaulted_GetRef();
            Group->Stop=FName(*Stop);
            // The bands' own tempos, from SnazActing.cpp. Nobody can hop
            // three times a second, so a fast song is taken in halves.
            static const struct { const TCHAR* Stop; double Beats; } Songs[]={{TEXT("irving"),84.},{TEXT("townhall"),66.},
                {TEXT("bowery"),114.},{TEXT("lpr"),73.},{TEXT("terminal5"),88.},{TEXT("marathon"),104.}};
            for (const auto& Known : Songs) if (Group->Stop==Known.Stop) Group->Tempo=Known.Beats;
        }
        Group->Fans.Add(Fan);
    }
    for (FGroup& G : Groups)
    {
        for (const FFan& Fan : G.Fans) G.Middle+=Fan.At/G.Fans.Num();
        for (const FFan& Fan : G.Fans) G.Reach=FMath::Max(G.Reach,FVector::Dist2D(Fan.At,G.Middle));
    }
}

void FSnazCrowd::Show(ASnazCity& City, FFan& Fan, bool bShow)
{
    if (Fan.bShown==bShow) return;
    Fan.bShown=bShow;
    if (bShow && !Fan.Body.IsValid())
    {
        auto* Body=City.Sculpt(Fan.Mesh,Fan.At);
        if (!Body) return;
        Body->SetRelativeRotation(FRotator(0,Fan.Yaw,0));
        // The same soft light as the rest of the cast.
        Body->SetCustomPrimitiveDataFloat(8,1.f);
        if (SnazQuality::Handheld() || Fan.At.Z>40.) Body->SetCastShadow(false);
        Fan.Body=Body;
    }
    if (Fan.Body.IsValid()) Fan.Body->SetVisibility(bShow);
}

void FSnazCrowd::Tick(ASnazCity& City, float DeltaSeconds)
{
    if (Groups.IsEmpty() || !Hero.IsValid() || !Hero->Camera) return;
    const auto* PC=Cast<ASnazController>(Hero->GetController());
    const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.1);
    Time+=Dt;
    const FVector Feet=Hero->GetActorLocation();
    const bool bShow=City.ShowTime>=0.f;
    const bool bNobody=!SnazLife::Awake() || City.bOpening || City.bOnRide || (PC && (PC->Home.Active() || PC->Screen==TEXT("Battle")));
    const double Reach=Hero->Camera->OrthoWidth*.5+1750.;
    int32 Nearest=INDEX_NONE;
    double Least=Reach;
    if (!bNobody) for (int32 I=0; I<Groups.Num(); ++I)
    {
        const FGroup& G=Groups[I];
        if (bShow!=(G.Stop==TEXT("sideshow")) && bShow) continue;
        const double Range=FMath::Max(0.,FVector::Dist2D(Feet,G.Middle)-G.Reach);
        if (Range<Least) { Least=Range; Nearest=I; }
    }
    // A new side of the record, or the end of the set, is worth a jump.
    const bool bTurned=!Song.IsNone() && City.NowPlaying!=Song && !City.Performing.IsNone();
    Song=City.Performing.IsNone() ? FName() : City.NowPlaying;
    Owed=FMath::Min(Owed+Dt,.1);
    const bool bPose=!SnazQuality::Handheld() || Owed>=1./40.;
    const double Step=Owed;
    if (bPose) Owed=0.;
    for (int32 I=0; I<Groups.Num(); ++I)
    {
        FGroup& G=Groups[I];
        const bool bNear=I==Nearest;
        // The next crowd along may be in the picture too. It stands still.
        const bool bThere=bNear || (!bNobody && !bShow && FVector::Dist2D(Feet,G.Middle)-G.Reach<Reach && SnazLife::InView(*Hero,G.Middle,G.Reach+90.));
        for (FFan& Fan : G.Fans)
            // From behind the hall its walls give way. Nobody hops in the air.
            Show(City,Fan,bThere && (bShow || Fan.At.Z<40. || Feet.X<Fan.At.X-30.));
        if (!bNear) { G.Live=G.Cheer=0.; continue; }
        const bool bPlays=City.Performing==G.Stop;
        if (bPlays!=G.bPlayed || (bPlays && bTurned)) G.Party=bPlays && !G.bPlayed ? 1.6 : 2.1;
        G.bPlayed=bPlays;
        G.Party=FMath::Max(0.,G.Party-Dt);
        double Live=bPlays ? 1. : 0., Cheer=G.Party>0. ? 1. : 0.;
        if (G.Stop==TEXT("marathon"))
        {
            // For whoever comes by at a run. Everybody else gets a nod.
            const bool bRun=PC && PC->bActivity;
            Cheer=bRun && Least<1300. ? 1. : 0.;
            Live=bRun || (Least<420. && Hero->bMoving) ? .8 : 0.;
        }
        if (!City.Talking.IsNone()) Live=Cheer=0.;
        if (!bPose) continue;
        const double Ease=1.-FMath::Exp(-4.5*Step);
        G.Live+=(Live-G.Live)*Ease;
        G.Cheer+=(Cheer-G.Cheer)*Ease;
        if (!bShow && !SnazLife::InView(*Hero,G.Middle,G.Reach+90.)) continue;
        const double Beats=City.Clock*G.Tempo/60.;
        for (const FFan& Fan : G.Fans)
        {
            if (!Fan.bShown || !Fan.Body.IsValid()) continue;
            const auto H=SnazLife::Dance(Time,Beats,Fan.Phase,G.Live,G.Cheer,Fan.bTall,Fan.bLooks);
            const FRotator Facing(0,Fan.Yaw,0);
            Fan.Body->SetRelativeTransform(FTransform(FRotator(H.Nod,Fan.Yaw+H.Turn,H.Roll),
                Fan.At+Facing.RotateVector(FVector(0,H.Side,0))+FVector(0,0,H.Lift),
                FVector(1,1,H.Tall*(Fan.bPoncho ? SnazLife::Duck(City.ShowTime) : 1.))));
        }
    }
}

bool FSnazCrowd::Smoke(ASnazCity& City)
{
    if (Groups.IsEmpty() || !Hero.IsValid() || City.ShowTime>=0.f) return false;
    const FVector Was=Hero->GetActorLocation(), Away(90000,90000,0);
    const auto Shown=[](const FGroup& G)
    {
        int32 Count=0;
        for (const FFan& Fan : G.Fans) Count+=Fan.bShown;
        return Count;
    };
    bool bOK=true;
    for (int32 I=0; I<Groups.Num(); ++I)
    {
        Hero->SetActorLocation(Away);
        Tick(City,.05f);
        for (const FGroup& G : Groups) bOK&=Shown(G)==0;
        // From in front of the hall.
        Hero->SetActorLocation(Groups[I].Middle*FVector(1,1,0)-FVector(300,0,0));
        Tick(City,.05f);
        bOK&=Shown(Groups[I])>0;
    }
    Hero->SetActorLocation(Away);
    Tick(City,.05f);
    Hero->SetActorLocation(Was);
    return bOK;
}
