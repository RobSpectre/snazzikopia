// What steps aside so the camera can see her.
#include "SnazCity.h"
#include "SnazCutawayRules.h"
#include "SnazHome.h"
#include "SnazPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"

// What the cutaway knows about the street, worked out once.
struct FSnazAside
{
    int32 Blockers=0, Slices=0;
    // Positions in Blockers, slice by slice. First has one entry more.
    TArray<int32> First, Parts;
    // X goes when Y goes, because it hangs on it.
    TArray<FIntPoint> Leans;
    FVector Feet=FVector::ZeroVector;
    FQuat View=FQuat::Identity;
    bool bActive=false, bStale=true;
};

void ASnazCity::Survey()
{
    if (!Aside.IsValid()) Aside=MakeShared<FSnazAside>();
    auto& A=*Aside;
    if (A.Blockers==Blockers.Num() && A.Slices==Slices.Num()) return;
    A.Blockers=Blockers.Num();
    A.Slices=Slices.Num();
    A.bStale=true;
    A.First.Init(0,Slices.Num()+1);
    for (const auto& B : Blockers) if (B.Slice!=INDEX_NONE) ++A.First[B.Slice+1];
    for (int32 I=1; I<A.First.Num(); ++I) A.First[I]+=A.First[I-1];
    TArray<int32> Next=A.First;
    A.Parts.SetNum(A.First.Last());
    for (int32 I=0; I<Blockers.Num(); ++I) if (Blockers[I].Slice!=INDEX_NONE) A.Parts[Next[Blockers[I].Slice]++]=I;

    const auto Whole=[&](int32 I) { return A.First[I]==A.First[I+1] && Slices[I].Host==INDEX_NONE && Slices[I].Block==INDEX_NONE; };

    std::vector<SnazCutaway::Part> Parts;
    Parts.reserve(Blockers.Num());
    for (const auto& B : Blockers)
        Parts.push_back({{B.Box.Min.X,B.Box.Min.Y,B.Box.Min.Z},{B.Box.Max.X,B.Box.Max.Y,B.Box.Max.Z},B.Slice});
    A.Leans.Reset();
    // Nothing below the shins is in the list, so whatever ends there stands.
    for (const auto& Lean : SnazCutaway::Hang(Parts,Shin+10.)) A.Leans.Add({Lean.Slice,Lean.Host});
    // The Wonder Wheel turns, so it has no parts here, only the room it takes.
    // Its frame and its name stand in the same room and go when it goes.
    for (int32 I=0; I<Slices.Num(); ++I) if (Whole(I))
        for (int32 J=0; J<Slices.Num(); ++J)
            if (I!=J && Slices[J].Bounds.Equals(Slices[I].Bounds)) { A.Leans.Add({J,I}); A.Leans.Add({I,J}); }
    // A stall and its striped roof are two props on one spot. Neither stands
    // there without the other.
    for (int32 I=0; I<Slices.Num(); ++I)
    {
        const FVector At=Slices[I].Mesh->GetRelativeLocation();
        if (Slices[I].Block!=INDEX_NONE || A.First[I+1]!=A.First[I]+1 || At.IsNearlyZero()) continue;
        for (int32 J=I+1; J<Slices.Num(); ++J)
            if (Slices[J].Block==INDEX_NONE && A.First[J+1]==A.First[J]+1 && Slices[J].Mesh->GetRelativeLocation().Equals(At,1.))
                { A.Leans.Add({J,I}); A.Leans.Add({I,J}); }
    }
    // The knee-high front of a shop does not stay behind without the shop.
    // Rooms do: a floor with its furniture looks right under an open sky.
    for (int32 I=0; I<Slices.Num(); ++I)
    {
        const FBox& Low=Slices[I].Bounds;
        const FVector Size=Low.GetSize();
        const double Deep=FMath::Min(Size.X,Size.Y);
        if (Slices[I].Block==INDEX_NONE || Low.Max.Z>175. || Deep<60. || Deep>260.) continue;
        for (int32 J=0; J<Slices.Num(); ++J)
        {
            const FBox Wall=Slices[J].Bounds.ExpandBy(60.);
            if (Slices[J].Block==INDEX_NONE || Wall.Max.Z<360.) continue;
            const double Wide=FMath::Min(Low.Max.X,Wall.Max.X)-FMath::Max(Low.Min.X,Wall.Min.X);
            const double Long=FMath::Min(Low.Max.Y,Wall.Max.Y)-FMath::Max(Low.Min.Y,Wall.Min.Y);
            if (Wide>0. && Long>0. && Wide*Long>.6*Size.X*Size.Y) A.Leans.Add({I,J});
        }
    }
}

void ASnazCity::Cutaway(FVector Feet, FVector CameraPos)
{
    Survey();
    auto& A=*Aside;
    const bool bActive=!bOnRide && ShowTime<0.f;
    const UCameraComponent* Lens=Hero->Camera;
    const bool bFlat=Lens->ProjectionMode==ECameraProjectionMode::Orthographic;
    const FQuat View=Lens->GetComponentQuat();
    // Nothing to work out again until she or the view has moved.
    if (!A.bStale && bFlat && bActive==A.bActive && FVector::DistSquared(Feet,A.Feet)<FMath::Square(5.) && View.Equals(A.View,1.e-4)) return;
    A.bStale=false;
    A.bActive=bActive;
    A.Feet=Feet;
    A.View=View;

    // Cut away only what comes between the lens and her. Rays of a flat lens
    // are parallel, so it does not matter where in the picture she is.
    const FVector Way=bFlat ? -View.GetForwardVector()*7000. : CameraPos-Feet-FVector(0,0,98);
    const bool bCar=Hero->bDriving;
    TArray<FVector,TInlineAllocator<28>> Eyes={Feet+FVector(0,0,98),Feet+FVector(0,0,bCar ? 40 : 158),Feet+FVector(0,0,52)};
    // The whole lot is there to build on, for one or for two, so no corner of
    // its floor may lie behind a roof or the 7 train.
    const bool bHome=Feet.X>FSnazHome::MinX*100.-60. && Feet.X<FSnazHome::MaxX*100.+60. &&
        Feet.Y>FSnazHome::MinY*100.-60. && Feet.Y<FSnazHome::MaxY*100.+60.;
    if (Hero->OnLotView() || (bHome && !bCar))
        for (int32 I=0; I<=4; ++I) for (int32 J=0; J<=4; ++J)
            Eyes.Add(FVector(FMath::Lerp(FSnazHome::MinX,FSnazHome::MaxX,I*.25)*100.,FMath::Lerp(FSnazHome::MinY,FSnazHome::MaxY,J*.25)*100.,30.));
    const auto Hides=[&](const FBox& Box,const FVector& Room)
    {
        const FBox Wide=Box.ExpandBy(Room);
        for (const FVector& From : Eyes)
        {
            if (Box.IsInside(From)) continue;
            // Right beside a wall it only matters on which side she stands.
            if (Wide.IsInside(From) ? ((Box.GetClosestPointTo(From)-From)|Way)>0. : FMath::LineBoxIntersection(Wide,From,From+Way,Way)) return true;
        }
        return false;
    };
    for (auto& B : CityBlocks) B.bSplit=false;
    for (int32 I=0; I<Slices.Num(); ++I)
    {
        auto& S=Slices[I];
        const bool bWas=S.bCut;
        S.bCut=S.bStaged;
        if (S.bCut || !bActive || S.bLow || S.Host!=INDEX_NONE) continue;
        // What has just stepped aside waits a moment longer, so a wall does
        // not flicker while she walks along its corner.
        const double Room=(bWas ? 34. : 14.)+(bCar ? 75. : 0.);
        const FBox Around=S.Bounds.ExpandBy(Room);
        bool bNear=false;
        for (const FVector& From : Eyes) bNear|=Around.IsInside(From) || FMath::LineBoxIntersection(Around,From,From+Way,Way);
        if (!bNear) continue;
        // The wheel is one round thing that never stops turning.
        if (A.First[I]==A.First[I+1]) S.bCut=Hides(S.Bounds,FVector(Room,Room,0.));
        for (int32 P=A.First[I]; P<A.First[I+1] && !S.bCut; ++P)
        {
            const auto& Part=Blockers[A.Parts[P]];
            const FBox Box(Part.Box);
            const FVector Size=Box.GetSize();
            // Wires, bulbs and railings are thinner than she is.
            if (Size.GetMin()<15. && Size.X+Size.Y+Size.Z-Size.GetMax()-Size.GetMin()<15.) continue;
            // A tree is round. Its box reaches past her long before it does,
            // so ask on which side of the trunk she is.
            if (!Part.bStreet && Box.IsInside(Eyes[0]))
                S.bCut=((Box.GetCenter()-Eyes[0])|Way.GetSafeNormal2D())>-.2*FMath::Min(Size.X,Size.Y);
            else S.bCut=Hides(Box,FVector(Room,Room,bWas ? 12. : 0.));
        }
    }
    // Signs, awnings, snow and shop goods go with whatever carries them, and a
    // wreath with its wall, also when that wall goes only because of another.
    for (bool bMore=true; bMore;)
    {
        bMore=false;
        for (auto& S : Slices)
            if (S.Host!=INDEX_NONE && Slices[S.Host].bCut && !S.bCut) S.bCut=bMore=true;
        for (const FIntPoint& Lean : A.Leans)
            if (Slices[Lean.Y].bCut && !Slices[Lean.X].bCut) Slices[Lean.X].bCut=bMore=true;
    }
    for (const auto& S : Slices) if (S.bCut && S.Block!=INDEX_NONE) CityBlocks[S.Block].bSplit=true;
    // Both sides of a swap change in the same frame, so nothing blinks.
    for (auto& B : CityBlocks) if (B.Mesh->IsVisible()==B.bSplit) B.Mesh->SetVisibility(!B.bSplit);
    for (auto& S : Slices)
    {
        const bool bShow=!S.bCut && (S.Block==INDEX_NONE || CityBlocks[S.Block].bSplit);
        if (S.Mesh->IsVisible()!=bShow) S.Mesh->SetVisibility(bShow,true);
    }
}

double ASnazCity::FCloseUp::Footing() const
{
    const double Tilt=FMath::DegreesToRadians(-Angle.Pitch);
    if (Tilt<.02) return 0.;
    // A little extra, so the snow does not end on the last row of pixels.
    return (.5*Height*FMath::Cos(Tilt)-Focus.Z+FMath::Min(Left.Z,Right.Z))/FMath::Sin(Tilt)+8.;
}

void ASnazCity::EndCloseUp()
{
    if (Aside.IsValid()) Aside->bStale=true;
    for (auto& S : Slices)
    {
        if (!S.bStaged) continue;
        S.bStaged=false;
        if (auto* Mesh=Cast<UPrimitiveComponent>(S.Mesh)) Mesh->SetCastHiddenShadow(false);
    }
}

double ASnazCity::StandBack(const FCloseUp& View,double Near,TConstArrayView<FBox> Built)
{
    EndCloseUp();
    Survey();
    const double Far=View.Footing();
    if (Far<=Near) return Near;
    const FRotationMatrix Axes(View.Angle);
    const FVector Across=Axes.GetUnitAxis(EAxis::Y), Up=Axes.GetUnitAxis(EAxis::Z);
    FVector Back=-Axes.GetUnitAxis(EAxis::X);
    for (int32 K=0; K<3; ++K) if (FMath::Abs(Back[K])<1.e-6) Back[K]=1.e-6;
    const FVector2D Half(.5*View.Width,.5*View.Height);

    struct FThing { FBox Box; FVector2D Side, Rise; int32 Slice; bool bStreet; FVector2D Depth; };
    // Props just past the ideal distance matter too: the lens may have to
    // clear the far side of one.
    constexpr double Spill=260.;
    TArray<FThing> Things, Beyond;
    TSet<int32> Backdrop;
    const auto Consider=[&](const FBox& Box,int32 Slice,bool bStreet)
    {
        const auto Span=[&](const FVector& Axis)
        {
            const double Middle=(Box.GetCenter()-View.Focus)|Axis, Reach=Box.GetExtent()|Axis.GetAbs();
            return FVector2D(Middle-Reach,Middle+Reach);
        };
        const FVector2D Side=Span(Across), Rise=Span(Up);
        if (Side.X>Half.X || Side.Y<-Half.X || Rise.X>Half.Y || Rise.Y<-Half.Y) return;
        const FVector2D Depth=Span(Back);
        // A slice that also dresses the picture behind the actors must stay.
        if (Slice!=INDEX_NONE && Depth.Y<-60. && Depth.Y>-6000.) Backdrop.Add(Slice);
        if (Depth.Y>Near && Depth.X<Far) Things.Add({Box,Side,Rise,Slice,bStreet,Depth});
        if (Depth.Y>Far && Depth.X<Far+Spill) Beyond.Add({Box,Side,Rise,Slice,bStreet,Depth});
    };
    for (const auto& B : Blockers) Consider(FBox(B.Box),B.Slice,B.bStreet);
    for (const auto& Box : Built) Consider(Box,INDEX_NONE,false);

    // Look through a coarse grid of the picture for the first thing each
    // point would meet as the lens draws back.
    constexpr int32 Columns=64, Rows=36;
    const FVector2D Step(View.Width/Columns,View.Height/Rows);
    const auto Rise=[&](int32 J) { return (J+.5)*Step.Y-Half.Y; };
    const auto Side=[&](int32 I) { return (I+.5)*Step.X-Half.X; };
    const auto Between=[&](const FThing& Thing,double Start,double End,TFunctionRef<void(int32,int32,double)> Hit)
    {
        const int32 I0=FMath::Max(0,FMath::FloorToInt32((Thing.Side.X+Half.X)/Step.X)),
            I1=FMath::Min(Columns-1,FMath::FloorToInt32((Thing.Side.Y+Half.X)/Step.X)),
            J0=FMath::Max(0,FMath::FloorToInt32((Thing.Rise.X+Half.Y)/Step.Y)),
            J1=FMath::Min(Rows-1,FMath::FloorToInt32((Thing.Rise.Y+Half.Y)/Step.Y));
        for (int32 J=J0; J<=J1; ++J) for (int32 I=I0; I<=I1; ++I)
        {
            const FVector From=View.Focus+Across*Side(I)+Up*Rise(J);
            double In=Start, Out=End;
            for (int32 K=0; K<3; ++K)
            {
                const double A=(Thing.Box.Min[K]-From[K])/Back[K], B=(Thing.Box.Max[K]-From[K])/Back[K];
                In=FMath::Max(In,FMath::Min(A,B));
                Out=FMath::Min(Out,FMath::Max(A,B));
            }
            if (In<Out) Hit(I,J,In);
        }
    };
    const auto Each=[&](const FThing& Thing,TFunctionRef<void(int32,int32,double)> Hit) { Between(Thing,Near,Far,Hit); };
    const FVector Left=View.Left-View.Focus, Right=View.Right-View.Focus;
    const double Feet=FMath::Min(Left|Up,Right|Up)-10.;
    const auto Actors=[&](int32 I,int32 J)
    {
        return Rise(J)>Feet+40. && Side(I)>FMath::Min(Left|Across,Right|Across)-45. &&
            Side(I)<FMath::Max(Left|Across,Right|Across)+60.;
    };
    // Railings and counters only go when they cross the actors, and then
    // together with whatever is fixed to them.
    TArray<int32> Lifted;
    const auto Movable=[&](int32 Slice)
    {
        return Slice!=INDEX_NONE && !Backdrop.Contains(Slice) && (!Slices[Slice].bLow || Lifted.Contains(Slice));
    };
    for (const auto& Thing : Things)
        if (Thing.Slice!=INDEX_NONE && Slices[Thing.Slice].bLow && !Backdrop.Contains(Thing.Slice))
            Each(Thing,[&](int32 I,int32 J,double) { if (Actors(I,J)) Lifted.AddUnique(Thing.Slice); });
    for (int32 I=0, Held=Lifted.Num(); I<Held; ++I)
        for (int32 Slice=0; Slice<Slices.Num(); ++Slice)
            if (Slices[Slice].bLow && !Backdrop.Contains(Slice) &&
                Slices[Lifted[I]].Bounds.ExpandBy(5.).Intersect(Slices[Slice].Bounds)) Lifted.AddUnique(Slice);
    TMap<int32,double> Cut;
    TArray<double> First;
    First.Init(Far,Columns*Rows);
    for (const auto& Thing : Things)
    {
        const bool bCut=Movable(Thing.Slice);
        const bool bCharm=!Thing.bStreet || (Thing.Slice!=INDEX_NONE && !Slices[Thing.Slice].bLow);
        Each(Thing,[&](int32 I,int32 J,double Depth)
        {
            if (bCut)
            {
                double& Nearest=Cut.FindOrAdd(Thing.Slice,Far);
                Nearest=FMath::Min(Nearest,Depth);
                return;
            }
            // A bench or a present below everybody's feet only adds charm.
            if (bCharm && Rise(J)<Feet) return;
            double& Nearest=First[J*Columns+I];
            Nearest=FMath::Min(Nearest,Depth);
        });
    }
    // Nothing may cross the actors above the ankle. The rest of the picture
    // can spare a sixth for the odd railing or counter.
    double Limit=Far;
    TArray<double> Edges;
    for (int32 J=0; J<Rows; ++J) for (int32 I=0; I<Columns; ++I)
    {
        const double Depth=First[J*Columns+I];
        if (Depth>=Far) continue;
        if (Actors(I,J)) Limit=FMath::Min(Limit,Depth-3.);
        else Edges.Add(Depth);
    }
    constexpr int32 Spare=Columns*Rows/6;
    if (Edges.Num()>Spare)
    {
        Edges.Sort();
        Limit=FMath::Min(Limit,Edges[Spare]-3.);
    }
    const auto Lift=[&](int32 First)
    {
        TArray<int32> Go={First};
        // Whatever hangs on it comes along.
        for (int32 I=0; I<Go.Num(); ++I)
            for (const FIntPoint& Lean : Aside->Leans) if (Lean.Y==Go[I]) Go.AddUnique(Lean.X);
        for (int32 Slice : Go)
        {
            Slices[Slice].bStaged=true;
            // Its shadow stays, so the light on the actors does not change.
            if (auto* Mesh=Cast<UPrimitiveComponent>(Slices[Slice].Mesh)) Mesh->SetCastHiddenShadow(true);
        }
    };
    for (const auto& Pair : Cut) if (Pair.Value<Limit) Lift(Pair.Key);
    // Never leave half a bench. A step back past it changes nothing else in
    // the picture, as long as the way is clear. If it is not, the bench goes.
    const auto Small=[&](const FThing& Thing)
    {
        return !Thing.bStreet && !Movable(Thing.Slice) && (Thing.Slice==INDEX_NONE || Slices[Thing.Slice].bLow);
    };
    const auto Halved=[&](const TArray<FThing>& From,double At)
    {
        for (const auto& Thing : From)
            if (Small(Thing) && Thing.Slice!=INDEX_NONE && !Backdrop.Contains(Thing.Slice) &&
                Thing.Depth.X<At && Thing.Depth.Y>At) Lift(Thing.Slice);
        return At;
    };
    if (Limit<Far) return Halved(Things,FMath::Max(Near,Limit));
    double Past=Far;
    for (int32 Pass=0; Pass<4; ++Pass)
        for (const auto& Thing : Beyond)
            if (Small(Thing) && Thing.Depth.X<Past && Thing.Depth.Y>Past) Past=Thing.Depth.Y+4.;
    bool bClear=Past<Far+Spill;
    TArray<int32> Also;
    for (const auto& Thing : Beyond)
        if (bClear) Between(Thing,Far,Past,[&](int32 I,int32 J,double)
        {
            if (Movable(Thing.Slice)) Also.AddUnique(Thing.Slice);
            else bClear&=Small(Thing) && !Actors(I,J);
        });
    if (!bClear) return Halved(Beyond,Far);
    for (int32 Slice : Also) Lift(Slice);
    return Past;
}
