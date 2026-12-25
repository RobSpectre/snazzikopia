#include "SnazMesh.h"
#include "SnazCity.h"
#include "SnazPerformance.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

namespace SnazMesh
{
    namespace
    {
        constexpr float Cell=200.f;

        struct FSculpt
        {
            struct FLod { uint32 Vertices, Indices, VertexAt, IndexAt; };
            TArray<FLod> Lods;
            TStrongObjectPtr<UStaticMesh> Mesh;
        };
        // Matches the 28 byte record written by tools/bake.mjs.
        struct FPacked
        {
            float Pos[3];
            int8 Normal[4];
            uint8 Color[4];
            uint8 Surface[4]; // emission / 4, roughness, fuzz, detail id
            int8 Flow[4];
        };
        static_assert(sizeof(FPacked)==28,"Cast.bin vertex layout");

        struct FStore
        {
            TArray<uint8> Bytes;
            int64 Blob=0;
            TMap<FName,FSculpt> Sculpts;
            TStrongObjectPtr<UMaterialInterface> Paint;
        };
        TUniquePtr<FStore> Store;

        FVector3f Across(const FVector3f& Normal)
        {
            const FVector3f Axis=FMath::Abs(Normal.Z)<.9f ? FVector3f::UpVector : FVector3f::ForwardVector;
            return FVector3f::CrossProduct(Axis,Normal).GetSafeNormal();
        }

        void Unpack(const FSculpt::FLod& Lod,FGeometry& Out)
        {
            const uint8* Source=Store->Bytes.GetData()+Store->Blob;
            Out.Vertices.SetNumUninitialized(Lod.Vertices);
            for (uint32 I=0; I<Lod.Vertices; ++I)
            {
                FPacked P;
                FMemory::Memcpy(&P,Source+Lod.VertexAt+I*sizeof(FPacked),sizeof(FPacked));
                FVertex& V=Out.Vertices[I];
                V.Pos=FVector3f(P.Pos[0],P.Pos[1],P.Pos[2]);
                V.Normal=FVector3f(P.Normal[0],P.Normal[1],P.Normal[2]).GetSafeNormal();
                V.Tangent=FVector3f(P.Flow[0],P.Flow[1],P.Flow[2]).GetSafeNormal();
                if (V.Tangent.IsNearlyZero()) V.Tangent=Across(V.Normal);
                V.UV[0]=FVector2f(P.Surface[0]*(4.f/255.f),P.Surface[1]/255.f);
                V.UV[1]=FVector2f(P.Surface[2]/255.f,P.Surface[3]);
                V.UV[2]=V.UV[3]=FVector2f::ZeroVector;
                V.Color=FColor(P.Color[0],P.Color[1],P.Color[2],P.Color[3]);
            }
            Out.Indices.SetNumUninitialized(Lod.Indices);
            FMemory::Memcpy(Out.Indices.GetData(),Source+Lod.IndexAt,Lod.Indices*sizeof(uint32));
        }
    }

    void FGeometry::Append(const FGeometry& Other,FVector3f Offset)
    {
        const uint32 Base=Vertices.Num();
        Vertices.Append(Other.Vertices);
        for (int32 I=Base; I<Vertices.Num(); ++I) Vertices[I].Pos+=Offset;
        Indices.Reserve(Indices.Num()+Other.Indices.Num());
        for (uint32 I : Other.Indices) Indices.Add(Base+I);
    }

    FContact::FContact(const TArray<FSnazPart>& Parts)
    {
        FBox2f Area(ForceInit);
        TArray<FBox2f> Prints;
        for (const auto& P : Parts)
        {
            // Bulbs and trim cast no contact shade worth a grid entry.
            if (P.Size.GetMax()<14. || P.Size.GetMin()<=0.) continue;
            const double Round=P.Shape ? .42 : .5;
            const FQuat4f Q(P.Rotation);
            const FVector3f H(P.Size*Round), C(P.Center);
            const FVector3f Reach=Q.GetAxisX().GetAbs()*H.X+Q.GetAxisY().GetAbs()*H.Y+Q.GetAxisZ().GetAbs()*H.Z;
            Solids.Add({C,H,Q.Inverse(),!P.Rotation.IsIdentity()});
            Prints.Emplace(FVector2f(C-Reach),FVector2f(C+Reach));
            Area+=Prints.Last();
        }
        if (Solids.IsEmpty()) return;
        Low=Area.Min;
        const FVector2f Span=Area.GetSize()/Cell;
        Cells=FIntPoint(FMath::FloorToInt32(Span.X)+1,FMath::FloorToInt32(Span.Y)+1);
        const auto Visit=[&](const FBox2f& Print,auto&& Do)
        {
            const FVector2f A=(Print.Min-Low)/Cell, B=(Print.Max-Low)/Cell;
            for (int32 Y=FMath::FloorToInt32(A.Y); Y<=FMath::FloorToInt32(B.Y); ++Y)
                for (int32 X=FMath::FloorToInt32(A.X); X<=FMath::FloorToInt32(B.X); ++X) Do(Y*Cells.X+X);
        };
        First.SetNumZeroed(Cells.X*Cells.Y+1);
        for (const auto& P : Prints) Visit(P,[&](int32 I){++First[I+1];});
        for (int32 I=1; I<First.Num(); ++I) First[I]+=First[I-1];
        TArray<int32> Next=First;
        Entries.SetNumUninitialized(First.Last());
        for (int32 S=0; S<Prints.Num(); ++S) Visit(Prints[S],[&](int32 I){Entries[Next[I]++]=S;});
    }

    bool FContact::Filled(FVector3f Point) const
    {
        const int32 X=FMath::FloorToInt32((Point.X-Low.X)/Cell), Y=FMath::FloorToInt32((Point.Y-Low.Y)/Cell);
        if (X<0 || Y<0 || X>=Cells.X || Y>=Cells.Y) return false;
        const int32 At=Y*Cells.X+X;
        for (int32 I=First[At]; I<First[At+1]; ++I)
        {
            const FSolid& S=Solids[Entries[I]];
            FVector3f D=Point-S.Center;
            if (S.bTurned) D=S.Rotation.RotateVector(D);
            if (FMath::Abs(D.X)<S.Half.X && FMath::Abs(D.Y)<S.Half.Y && FMath::Abs(D.Z)<S.Half.Z) return true;
        }
        return false;
    }

    void FContact::Shade(FGeometry& Geometry,FVector Origin) const
    {
        if (Solids.IsEmpty()) return;
        const FVector3f Base(Origin);
        static constexpr float Reach[]={9.f,34.f,88.f}, Weight[]={.4f,.35f,.25f};
        for (FVertex& V : Geometry.Vertices)
        {
            if (V.UV[0].X>1.f) continue; // lit glass and bulbs stay clean
            const FVector2f& Half=V.UV[3];
            const bool bFlat=Half.X>0.f;
            // On a flat face look out past the corner as well, which is where
            // a wall meets the pavement. Curved skins have vertices to spare.
            const FVector3f U=bFlat ? V.Tangent*FMath::Sign(V.UV[2].X) : -FVector3f::UpVector;
            const FVector3f W=bFlat ? FVector3f::CrossProduct(V.Normal,V.Tangent)*FMath::Sign(V.UV[2].Y) : FVector3f::ZeroVector;
            const FVector3f Ways[]={V.Normal,(V.Normal+U).GetSafeNormal(),(V.Normal+W).GetSafeNormal(),(V.Normal+U+W).GetSafeNormal()};
            const int32 Count=bFlat ? 4 : 2;
            float Taken=0.f;
            for (int32 R=0; R<3; ++R)
                for (int32 I=0; I<Count; ++I)
                    if (Filled(Base+V.Pos+Ways[I]*Reach[R])) Taken+=Weight[R]/Count;
            // Four corners cannot describe a long wall, so keep it gentle there.
            const float Spread=bFlat ? FMath::GetMappedRangeValueClamped(FVector2f(120.f,700.f),FVector2f(1.f,.4f),Half.GetMax()) : 1.f;
            V.Color.A=uint8(255.f*(1.f-.86f*Taken*Spread));
        }
    }

    TUniquePtr<FStaticMeshRenderData> Cook(TConstArrayView<const FGeometry*> Lods)
    {
        auto Data=MakeUnique<FStaticMeshRenderData>();
        Data->AllocateLODResources(Lods.Num());
        for (int32 L=0; L<Lods.Num(); ++L)
        {
            const FGeometry& G=*Lods[L];
            FStaticMeshLODResources& Lod=Data->LODResources[L];
            const int32 Count=G.Vertices.Num();
            TArray<FVector3f> Positions;
            Positions.Reserve(Count);
            for (const auto& V : G.Vertices) Positions.Add(V.Pos);
            auto& Buffers=Lod.VertexBuffers;
            Buffers.PositionVertexBuffer.Init(Positions,false);
            Buffers.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(false);
            Buffers.StaticMeshVertexBuffer.Init(Count,4,false);
            Buffers.ColorVertexBuffer.Init(Count,false);
            for (int32 I=0; I<Count; ++I)
            {
                const FVertex& V=G.Vertices[I];
                Buffers.StaticMeshVertexBuffer.SetVertexTangents(I,V.Tangent,FVector3f::CrossProduct(V.Normal,V.Tangent),V.Normal);
                for (int32 U=0; U<4; ++U) Buffers.StaticMeshVertexBuffer.SetVertexUV(I,U,V.UV[U]);
                Buffers.ColorVertexBuffer.VertexColor(I)=V.Color;
            }
            Lod.bHasColorVertexData=true;
            Lod.IndexBuffer.TrySetAllowCPUAccess(false);
            Lod.IndexBuffer.SetIndices(G.Indices,Count>MAX_uint16 ? EIndexBufferStride::Force32Bit : EIndexBufferStride::Force16Bit);
            auto& Section=Lod.Sections.AddDefaulted_GetRef();
            Section.MaterialIndex=0;
            Section.FirstIndex=0;
            Section.NumTriangles=G.Indices.Num()/3;
            Section.MinVertexIndex=0;
            Section.MaxVertexIndex=Count-1;
            Section.bEnableCollision=false;
            Section.bCastShadow=true;
            if (L==0)
            {
                const FBox3f Box(Positions);
                float Radius=0.f;
                for (const auto& P : Positions) Radius=FMath::Max(Radius,FVector3f::DistSquared(P,Box.GetCenter()));
                Data->Bounds=FBoxSphereBounds(FVector(Box.GetCenter()),FVector(Box.GetExtent()),FMath::Sqrt(Radius));
            }
        }
        // Screen size is the bounding sphere over the view height. Measured
        // against one height for every mesh, a whole character changes level
        // together, and an orthographic camera decides it by zoom alone. The
        // street view is 13.5 m tall. Portraits and battles are under 9 m.
        const bool Low=SnazQuality::Handheld();
        const float Heights[]={Low ? 700.f : 1900.f,Low ? 3000.f : 5000.f};
        const float Span=2.f*float(Data->Bounds.SphereRadius);
        Data->ScreenSize[0].Default=FMath::Max(2.f,Span);
        for (int32 L=1; L<Lods.Num(); ++L) Data->ScreenSize[L].Default=Span/Heights[FMath::Min(L,2)-1];
        return Data;
    }

    UStaticMesh* Finish(TUniquePtr<FStaticMeshRenderData> Data,UMaterialInterface* Paint)
    {
        auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
        Mesh->NeverStream=true;
        Mesh->bAllowCPUAccess=false;
        Mesh->bSupportRayTracing=false;
        Mesh->bGenerateMeshDistanceField=false;
        Mesh->bDoFastBuild=true;
        FStaticMaterial Slot(Paint,TEXT("Paint"));
        // Vertex colours only, so there are no texture densities to measure.
        Slot.UVChannelData=FMeshUVChannelInfo(1.f);
        Mesh->SetStaticMaterials({Slot});
        // The editor swaps in screen sizes of its own while it sets up the
        // buffers, and those put a portrait on the coarsest skin.
        TArray<FPerPlatformFloat,TInlineAllocator<MAX_STATIC_MESH_LODS>> Sizes;
        Sizes.Append(Data->ScreenSize,MAX_STATIC_MESH_LODS);
        Mesh->SetRenderData(MoveTemp(Data));
        Mesh->InitResources();
        for (int32 L=0; L<Sizes.Num(); ++L) Mesh->GetRenderData()->ScreenSize[L]=Sizes[L];
        Mesh->CalculateExtendedBounds();
        return Mesh;
    }

    void Section(UProceduralMeshComponent& Mesh,int32 Index,const FGeometry& Geometry)
    {
        const int32 Count=Geometry.Vertices.Num();
        TArray<FVector> Pos,Normals;
        TArray<FVector2D> UV[4];
        TArray<FColor> Colors;
        TArray<FProcMeshTangent> Tangents;
        Pos.Reserve(Count); Normals.Reserve(Count); Colors.Reserve(Count); Tangents.Reserve(Count);
        for (const auto& V : Geometry.Vertices)
        {
            Pos.Emplace(V.Pos);
            Normals.Emplace(V.Normal);
            Colors.Add(V.Color);
            Tangents.Emplace(FVector(V.Tangent),false);
            for (int32 U=0; U<4; ++U) UV[U].Emplace(V.UV[U]);
        }
        Mesh.CreateMeshSection(Index,Pos,TArray<int32>(Geometry.Indices),Normals,UV[0],UV[1],UV[2],UV[3],Colors,Tangents,false);
    }

    bool Load(UMaterialInterface* Paint)
    {
        // Let go of the meshes while the object system is still alive.
        static const FDelegateHandle Exit=FCoreDelegates::OnEnginePreExit.AddStatic(&Unload);
        Unload();
        Store=MakeUnique<FStore>();
        Store->Paint.Reset(Paint);
        const FString Path=FPaths::ProjectContentDir()/TEXT("Data/Cast.bin");
        auto& Bytes=Store->Bytes;
        uint32 Head[3]={};
        const auto Reject=[&](const TCHAR* Why)
        {
            UE_LOG(LogTemp,Error,TEXT("Snazzikopia cannot use Cast.bin: %s"),Why);
            Store->Sculpts.Reset();
            Bytes.Empty();
            return false;
        };
        if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<int32(sizeof(Head))) return Reject(TEXT("missing or unreadable"));
        FMemory::Memcpy(Head,Bytes.GetData(),sizeof(Head));
        if (FMemory::Memcmp(Bytes.GetData(),"SNZC",4) || Head[1]!=1) return Reject(TEXT("unknown version"));
        Store->Blob=int64(sizeof(Head))+Head[2];
        if (Store->Blob>Bytes.Num()) return Reject(TEXT("truncated header"));
        const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()+sizeof(Head)),Head[2]);
        TSharedPtr<FJsonObject> Header;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(Text.Length(),Text.Get())),Header) || !Header.IsValid())
            return Reject(TEXT("unreadable header"));
        const uint64 Size=Bytes.Num()-Store->Blob;
        for (const auto& Value : Header->GetArrayField(TEXT("meshes")))
        {
            const auto& Row=Value->AsObject();
            FSculpt Sculpt;
            for (const auto& Entry : Row->GetArrayField(TEXT("lods")))
            {
                const auto& L=Entry->AsObject();
                const FSculpt::FLod Lod{uint32(L->GetNumberField(TEXT("v"))),uint32(L->GetNumberField(TEXT("i"))),
                    uint32(L->GetNumberField(TEXT("vo"))),uint32(L->GetNumberField(TEXT("io")))};
                if (uint64(Lod.VertexAt)+uint64(Lod.Vertices)*sizeof(FPacked)>Size ||
                    uint64(Lod.IndexAt)+uint64(Lod.Indices)*sizeof(uint32)>Size || Lod.Indices%3)
                    return Reject(TEXT("mesh data out of range"));
                // An empty coarse level would leave a hole where the limb was.
                if (Lod.Vertices && Lod.Indices) Sculpt.Lods.Add(Lod);
            }
            if (!Sculpt.Lods.IsEmpty()) Store->Sculpts.Add(FName(*Row->GetStringField(TEXT("id"))),MoveTemp(Sculpt));
        }
        return true;
    }

    void Unload()
    {
        Store.Reset();
    }

    UStaticMesh* Find(FName Id)
    {
        FSculpt* Sculpt=Store.IsValid() ? Store->Sculpts.Find(Id) : nullptr;
        if (!Sculpt) return nullptr;
        if (!Sculpt->Mesh.IsValid())
        {
            TArray<FGeometry> Levels;
            Levels.SetNum(Sculpt->Lods.Num());
            TArray<const FGeometry*> Views;
            for (int32 I=0; I<Levels.Num(); ++I)
            {
                Unpack(Sculpt->Lods[I],Levels[I]);
                for (uint32 Index : Levels[I].Indices)
                    if (Index>=uint32(Levels[I].Vertices.Num()))
                    {
                        UE_LOG(LogTemp,Error,TEXT("Snazzikopia cannot use the sculpt %s: bad index"),*Id.ToString());
                        Store->Sculpts.Remove(Id);
                        return nullptr;
                    }
                Views.Add(&Levels[I]);
            }
            Sculpt->Mesh.Reset(Finish(Cook(Views),Store->Paint.Get()));
        }
        return Sculpt->Mesh.Get();
    }
}
