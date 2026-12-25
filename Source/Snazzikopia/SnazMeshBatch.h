#pragma once

// Readers for the baked City.json rows and the vertex batch shared by every
// part-built mesh. Included by the city, its lighting and its acting units.
#include "SnazCity.h"
#include "SnazMesh.h"
#include "SnazPerformance.h"
#include "Dom/JsonObject.h"

namespace SnazData
{
    using FObj = TSharedPtr<FJsonObject>;
    using FRow = TArray<TSharedPtr<FJsonValue>>;
    inline FVector Point(const FRow& A, int32 I=0)
    {
        return FVector(A[I]->AsNumber(), A[I+1]->AsNumber(), A[I+2]->AsNumber());
    }

    inline FSnazPart Part(const FRow& A)
    {
        FSnazPart P(Point(A),Point(A,3),FColor::FromHex(A[6]->AsString()),A[7]->AsBool());
        if (A.Num() >= 10)
            P.Rotation = FQuat(FVector::UpVector,-A[8]->AsNumber()) * FQuat(FVector::ForwardVector,A[9]->AsNumber());
        if (A.Num() >= 11) P.Shape=uint8(A[10]->AsNumber());
        // The paint of a part is opaque, so its alpha carries the finish, the
        // detail id from src/world/surfaces.js, counted down from 255.
        if (A.Num() >= 12) P.Color.A=uint8(255-A[11]->AsNumber());
        return P;
    }

    inline uint8 Finish(FColor Color) { return Color.A>191 ? 255-Color.A : 0; }

    // A repeatable random number for a place and a purpose.
    inline double Chance(const FVector& At,int32 Salt=0)
    {
        uint32 H=HashCombine(uint32(FMath::RoundToInt32(At.X)),uint32(FMath::RoundToInt32(At.Y)));
        H=HashCombine(H,HashCombine(uint32(FMath::RoundToInt32(At.Z)),uint32(Salt)));
        H^=H>>15; H*=0x2c1b3c6du; H^=H>>12; H*=0x297a2d39u; H^=H>>15;
        return (H&0xffff)/65536.;
    }

    inline TArray<FSnazPart> Parts(const FObj& Record)
    {
        TArray<FSnazPart> Result;
        for (const auto& V : Record->GetArrayField(TEXT("parts"))) Result.Add(Part(V->AsArray()));
        return Result;
    }

    inline FName Key(const FObj& Record)
    {
        return FName(*Record->GetStringField(TEXT("id")));
    }

    inline FIntPoint Bin(FVector Pos)
    {
        return {FMath::FloorToInt32(Pos.X/500.), FMath::FloorToInt32(Pos.Y/500.)};
    }

    // Parts become one vertex and index list per batch, which keeps each
    // material draw together. SnazMesh.h describes the vertex channels.
    struct FBatch : SnazMesh::FGeometry
    {
        bool bDistantStars=false;
        SnazMesh::FVertex& Emit(const FVector& Pos,const FVector& Normal,const FVector& Tangent,FColor Color,bool bGlow)
        {
            auto& V=Vertices.AddZeroed_GetRef();
            V.Pos=FVector3f(Pos);
            V.Normal=FVector3f(Normal);
            V.Tangent=FVector3f(Tangent);
            // The scalar in UV0 modulates light from lamps, neon and snow.
            V.UV[0].X=bGlow?2.6f:.16f;
            V.UV[1].Y=Finish(Color);
            V.Color=Color;
            V.Color.A=255;
            return V;
        }
        void Vertex(const FSnazPart& P,const FVector& V,const FVector& N)
        {
            const FVector Normal=N.GetSafeNormal();
            // Around the axis, falling back to the axis itself on the caps.
            const FVector Around=FMath::Abs(Normal.Y)<.99 ? FVector(Normal.Z,0,-Normal.X).GetSafeNormal() : FVector::ForwardVector;
            Emit(P.Center+P.Rotation.RotateVector(V),P.Rotation.RotateVector(Normal),
                  P.Rotation.RotateVector(Around),P.Color,P.bGlow);
        }
        void Curved(const FSnazPart& P)
        {
            const FVector H=P.Size*.5;
            const bool bPipe=P.Shape==2, bSoft=P.Shape==3, bCone=P.Shape==4, bLock=P.Shape==5;
            const int32 Around=(bDistantStars && H.GetMax()<75.)?8:SnazQuality::Segments(bPipe,H.GetMax());
            const int32 Rings=(bPipe || bCone)?1:(Around/2);
            const int32 Start=Vertices.Num();
            auto Smooth=[bSoft](double A)
            {
                if (FMath::Abs(A)<1.e-6) return 0.;
                return bSoft ? (A<0.?-1.:1.)*FMath::Sqrt(FMath::Abs(A)) : A;
            };
            for (int32 J=0; J<=Rings; ++J)
            {
                const double V=UE_DOUBLE_PI*(double(J)/Rings-.5);
                const double R=bCone?(J?0.:1.):(bPipe?1.:FMath::Cos(V));
                for (int32 I=0; I<Around; ++I)
                {
                    const double U=I*2.*UE_DOUBLE_PI/Around;
                    // Circumference around +Y, the original model's horizontal X.
                    FVector Unit(Smooth(R*FMath::Sin(U)),Smooth(FMath::Sin(V)),Smooth(R*FMath::Cos(U)));
                    FVector N=bSoft?Unit*Unit*Unit:Unit;
                    if (bLock)
                    {
                        // A swept lock has a rounded root, its widest section
                        // one third of the way along, and a pointed end.
                        // Differentiate both radius and bend for smooth normals.
                        const double T=.5*(1.+Unit.Y);
                        const double Root=FMath::Sqrt(6.75*T);
                        const double Radius=Root*(1.-T);
                        const double C=FMath::Cos(U), S=FMath::Sin(U);
                        Unit=FVector(S*Radius,Unit.Y,C*Radius+1.36*T*(1.-T));
                        N=J==0 ? FVector(0,-1,0) :
                            FVector(S,-.5*(1.36*(1.-2.*T)*C+3.375*(1.-3.*T)/Root),C);
                    }
                    if (bPipe) N.Y=0.;
                    if (bCone)
                    {
                        // Radius falls from one to zero over two half-lengths.
                        // Each tip vertex shades the midpoint of its own sector.
                        const double Angle=J?U-UE_DOUBLE_PI/Around:U;
                        N=FVector(FMath::Sin(Angle),.5,FMath::Cos(Angle));
                    }
                    Vertex(P,H*Unit,N/H);
                    if (!J) continue;
                    const int32 A=Start+(J-1)*Around+I, B=Start+(J-1)*Around+(I+1)%Around;
                    if (J!=1 || bPipe || bCone) for (int32 T : {A,B+Around,B}) Indices.Add(T);
                    if (J!=Rings || bPipe) for (int32 T : {A,A+Around,B+Around}) Indices.Add(T);
                }
            }
            if (bPipe || bCone) for (int32 S : {-1,1})
            {
                if (bCone && S>0) continue;
                const int32 Center=Vertices.Num();
                const FVector N(0,S,0);
                Vertex(P,FVector(0,S*H.Y,0),N);
                for (int32 I=0; I<Around; ++I)
                {
                    const double U=I*2.*UE_DOUBLE_PI/Around;
                    Vertex(P,FVector(H.X*FMath::Sin(U),S*H.Y,H.Z*FMath::Cos(U)),N);
                    const int32 A=Center+1+I, B=Center+1+(I+1)%Around;
                    Indices.Add(Center);
                    Indices.Add(S>0?B:A);
                    Indices.Add(S>0?A:B);
                }
            }
            // A bulb twinkles in its own time, so each one gets its own number.
            if (Finish(P.Color)>13)
                for (int32 I=Start; I<Vertices.Num(); ++I) Vertices[I].UV[1].X=float(Chance(P.Center));
        }
        // A slab of settled snow. The outline has round corners, the top swells
        // and a wavy lip sags over whatever the slab was lying on.
        void Cap(const FSnazPart& P)
        {
            constexpr int32 Rings=5;
            const FVector H=P.Size*.5;
            const double Small=FMath::Min(H.X,H.Y), Large=FMath::Max(H.X,H.Y);
            const bool bRail=Small<11.;
            const double Radius=FMath::Min(Small*.7,24.), Over=FMath::Clamp(Small*.12,.5,7.);
            const double Rise=FMath::Clamp(Small*.3,.8,9.), Sag=FMath::Clamp(Small*.22,.7,19.);
            const auto Pieces=[bRail](double Half) { return FMath::Clamp(FMath::RoundToInt32(Half/(bRail?45.:34.)),1,5); };
            const int32 Side[2]={Pieces(H.Y-Radius),Pieces(H.X-Radius)}, Bend=bRail?1:2;
            // Counterclockwise from the +X side. Each side ends where a corner starts.
            struct FRim { FVector2D Corner, Way; double Along, Drop; };
            TArray<FRim> Rim;
            for (int32 Q=0; Q<4; ++Q)
            {
                const FVector2D Out=Q==0?FVector2D(1,0):Q==1?FVector2D(0,1):Q==2?FVector2D(-1,0):FVector2D(0,-1);
                const FVector2D Next(-Out.Y,Out.X);
                for (int32 I=0; I<Side[Q&1]; ++I) Rim.Add({Out+Next,Out,1.-2.*I/Side[Q&1],0.});
                for (int32 I=0; I<Bend; ++I)
                {
                    const double A=UE_DOUBLE_HALF_PI*I/Bend;
                    Rim.Add({Out+Next,Out*FMath::Cos(A)+Next*FMath::Sin(A),-1.,0.});
                }
            }
            const int32 Around=Rim.Num(), Start=Vertices.Num();
            for (int32 I=0; I<Around; ++I) Rim[I].Drop=Chance(P.Center,I);
            const auto At=[&](int32 J,int32 I)
            {
                const FRim& R=Rim[I];
                const double Wave=.2+1.1*R.Drop, Inset=FMath::Min(Small*.6,55.);
                const double Out=J==0?-Inset:J==1?-FMath::Min(Small*.22,9.):J==2?Over*(.6+.6*R.Drop):J==3?Over*.5:-Small*.2;
                const double Z=J==0?H.Z+Rise*(.8+.25*R.Drop):J==1?H.Z+Rise*.45:J==2?H.Z*.2-Sag*.25*Wave:J==3?-H.Z-Sag*Wave:-H.Z;
                const double Round=FMath::Max(Radius+Out,Radius*.35);
                const FVector2D Core(H.X+Out-Round,H.Y+Out-Round);
                // Along runs down a side between its two corners.
                FVector2D Base=R.Corner*Core;
                if (R.Along>-1.)
                {
                    if (FMath::Abs(R.Way.X)>.5) Base.Y*=-R.Along;
                    else Base.X*=-R.Along;
                }
                return FVector(Base+R.Way*Round,Z);
            };
            for (int32 J=0; J<Rings; ++J) for (int32 I=0; I<Around; ++I)
            {
                const FVector Down=At(FMath::Min(J+1,Rings-1),I)-(J?At(J-1,I):FVector(0,0,H.Z+Rise));
                const FVector Turn=At(J,(I+1)%Around)-At(J,(I+Around-1)%Around);
                Vertex(P,At(J,I),FVector::CrossProduct(Down,Turn));
                if (!J) continue;
                const int32 K=(I+1)%Around, A=Start+(J-1)*Around, B=Start+J*Around;
                for (int32 T : {A+I,B+K,B+I,A+I,A+K,B+K}) Indices.Add(T);
            }
            const int32 Peak=Vertices.Num();
            Vertex(P,FVector(0,0,H.Z+Rise),FVector::UpVector);
            for (int32 I=0; I<Around; ++I) for (int32 T : {Peak,Start+(I+1)%Around,Start+I}) Indices.Add(T);
            // Soft enough to catch a rim of light.
            for (int32 I=Start; I<Vertices.Num(); ++I) Vertices[I].UV[1].X=.3f;
            if (Small<14. || Large<55. || P.Size.Z>40.) return;
            // Icicles hang where the lip sags most.
            for (int32 I=0; I<Around; ++I)
            {
                if (Rim[I].Along<=-1. || Rim[I].Drop<.55) continue;
                const FVector Root=At(3,I)+FVector(0,0,1.5);
                const double Length=FMath::Min(Large*.16,9.+17.*Chance(P.Center,I+53)), Thick=1.5+Length*.06;
                const int32 First=Vertices.Num();
                for (int32 K=0; K<4; ++K)
                {
                    const FVector Way(FMath::Cos(K*UE_DOUBLE_HALF_PI),FMath::Sin(K*UE_DOUBLE_HALF_PI),0);
                    Vertex(P,Root+Way*Thick,Way);
                }
                Vertex(P,Root-FVector(0,0,Length),-FVector::UpVector);
                for (int32 K=0; K<4; ++K) for (int32 T : {First+4,First+K,First+(K+1)%4}) Indices.Add(T);
                for (int32 K=First; K<Vertices.Num(); ++K)
                {
                    Vertices[K].Color=FColor(196,222,250);
                    Vertices[K].UV[1].Y=6.f;
                }
            }
        }
        void Box(const FSnazPart& P)
        {
            if (P.Shape==6) { Cap(P); return; }
            if (P.Shape) { Curved(P); return; }
            const FVector Half = P.Size * .5;
            // Drawn finishes vary from one box to the next.
            const float Seed=Finish(P.Color)>6 ? float(Chance(P.Center)) : 0.f;
            const FVector Axis[3] = {P.Rotation.GetAxisX(),P.Rotation.GetAxisY(),P.Rotation.GetAxisZ()};
            for (int32 I=0; I<3; ++I)
            {
                const int32 U=(I+1)%3, V=(I+2)%3;
                for (int32 Sign : {-1,1})
                {
                    // Marquee lettering sits 1 mm above a solid backing. Its
                    // front is local -X, including on rotated facades.
                    if (P.bPrint && (I!=0 || Sign>0)) continue;
                    const FVector Normal=Axis[I]*Sign, Across=Axis[U]*Sign;
                    const FVector Face=P.Center+Normal*Half[I];
                    const uint32 Base=Vertices.Num();
                    for (const FVector2D Corner : {FVector2D(-1,-1),FVector2D(1,-1),FVector2D(1,1),FVector2D(-1,1)})
                    {
                        const FVector2D At(Corner.X*Half[U],Corner.Y*Half[V]);
                        auto& Vert=Emit(Face+Across*At.X+Axis[V]*At.Y,Normal,Across,P.Color,P.bGlow);
                        Vert.UV[1].X=Seed;
                        Vert.UV[2]=FVector2f(At);
                        Vert.UV[3]=FVector2f(Half[U],Half[V]);
                    }
                    for (uint32 Index : {0,2,1,0,3,2}) Indices.Add(Base+Index);
                }
            }
        }
    };
}
