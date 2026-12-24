#include "SnazCity.h"
#include "SnazIntro.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazSweep.h"
#include "SnazPerformance.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Components/ModelComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundBase.h"

namespace SnazData
{
    using FObj = TSharedPtr<FJsonObject>;
    using FRow = TArray<TSharedPtr<FJsonValue>>;
    FVector Point(const FRow& A, int32 I=0)
    {
        return FVector(A[I]->AsNumber(), A[I+1]->AsNumber(), A[I+2]->AsNumber());
    }

    FSnazPart Part(const FRow& A)
    {
        FSnazPart P(Point(A),Point(A,3),FColor::FromHex(A[6]->AsString()),A[7]->AsBool());
        if (A.Num() >= 10)
            P.Rotation = FQuat(FVector::UpVector,-A[8]->AsNumber()) * FQuat(FVector::ForwardVector,A[9]->AsNumber());
        if (A.Num() >= 11) P.Shape=uint8(A[10]->AsNumber());
        return P;
    }

    TArray<FSnazPart> Parts(const FObj& Record)
    {
        TArray<FSnazPart> Result;
        for (const auto& V : Record->GetArrayField(TEXT("parts"))) Result.Add(Part(V->AsArray()));
        return Result;
    }

    FName Key(const FObj& Record)
    {
        return FName(*Record->GetStringField(TEXT("id")));
    }

    FIntPoint Bin(FVector Pos)
    {
        return {FMath::FloorToInt32(Pos.X/500.), FMath::FloorToInt32(Pos.Y/500.)};
    }

    // Flat normals and one section per chunk keep each material draw batched.
    // The scalar in UV0 modulates light emitted by lamps, neon and snow.
    struct FBatch
    {
        bool bDistantStars=false;
        TArray<FVector> Pos, Normals;
        TArray<int32> Indices;
        TArray<FVector2D> UV;
        TArray<FColor> Colors;
        void Vertex(const FSnazPart& P,const FVector& V,const FVector& N)
        {
            Pos.Add(P.Center+P.Rotation.RotateVector(V));
            Normals.Add(P.Rotation.RotateVector(N.GetSafeNormal()));
            Colors.Add(P.Color);
            UV.Emplace(P.bGlow?2.6:.16,0.);
        }
        void Curved(const FSnazPart& P)
        {
            const FVector H=P.Size*.5;
            const bool bPipe=P.Shape==2, bSoft=P.Shape==3, bCone=P.Shape==4, bLock=P.Shape==5;
            const int32 Around=(bDistantStars && H.GetMax()<75.)?8:SnazQuality::Segments(bPipe,H.GetMax());
            const int32 Rings=(bPipe || bCone)?1:(Around/2);
            const int32 Start=Pos.Num();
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
                const int32 Center=Pos.Num();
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
        }
        void Box(const FSnazPart& P, bool bPrint=false)
        {
            if (P.Shape) { Curved(P); return; }
            const FVector Half = P.Size * .5;
            const FVector Axis[3] = {P.Rotation.GetAxisX(),P.Rotation.GetAxisY(),P.Rotation.GetAxisZ()};
            for (int32 I=0; I<3; ++I)
            {
                const int32 U=(I+1)%3, V=(I+2)%3;
                for (int32 Sign : {-1,1})
                {
                    // Marquee lettering sits 1 mm above a solid backing. Its
                    // front is local -X, including on rotated facades.
                    if (bPrint && (I!=0 || Sign>0)) continue;
                    const FVector Normal=Axis[I]*Sign;
                    const FVector Face=P.Center+Normal*Half[I], A=Axis[U]*(Sign*Half[U]), B=Axis[V]*Half[V];
                    const int32 Base=Pos.Num();
                    Pos.Add(Face-A-B); Pos.Add(Face+A-B); Pos.Add(Face+A+B); Pos.Add(Face-A+B);
                    for (int32 Corner=0; Corner<4; ++Corner)
                    {
                        Normals.Add(Normal);
                        Colors.Add(P.Color);
                        UV.Emplace(P.bGlow ? 2.6 : .16,0.);
                    }
                    for (int32 Index : {0,2,1,0,3,2}) Indices.Add(Base+Index);
                }
            }
        }
    };
}

#include "SnazLetter.inl"

ASnazCity::ASnazCity()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("NewYork")));
}

USceneComponent* ASnazCity::Node(USceneComponent* Parent, FVector Offset)
{
    auto* C=NewObject<USceneComponent>(this);
    C->SetupAttachment(Parent);
    C->SetRelativeLocation(Offset);
    C->RegisterComponent();
    return C;
}

USceneComponent* ASnazCity::Prop(const TArray<FSnazPart>& Parts, FVector Origin, bool bSky, bool bMarquee)
{
    SnazData::FBatch Batch;
    Batch.bDistantStars=bSky && SnazQuality::Handheld();
    const bool bFlat=bMarquee && SnazQuality::Handheld();
    const int32 Verts=bFlat?20+4*Parts.Num():Parts.Num()*24;
    Batch.Pos.Reserve(Verts);
    Batch.Normals.Reserve(Verts);
    Batch.UV.Reserve(Verts);
    Batch.Colors.Reserve(Verts);
    Batch.Indices.Reserve(Verts*3/2);
    for (int32 I=0;I<Parts.Num();++I) Batch.Box(Parts[I],bFlat && I>0);
    auto* Mesh=NewObject<UProceduralMeshComponent>(this);
    Mesh->SetupAttachment(GetRootComponent());
    Mesh->SetRelativeLocation(Origin);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetMaterial(0,Paint);
    if (!Batch.Pos.IsEmpty()) Mesh->CreateMeshSection(0,Batch.Pos,Batch.Indices,Batch.Normals,Batch.UV,Batch.Colors,TArray<FProcMeshTangent>(),false);
    Mesh->RegisterComponent();
    return Mesh;
}

void ASnazCity::RemoveBlock(USceneComponent* Component)
{
    if (IsValid(Component)) Component->DestroyComponent();
}

USceneComponent* ASnazCity::MakeBlock(FName Id, FVector BottomCenter, int32 QuarterTurns, bool bGhost)
{
    const FSnazBlock* Block = FindBlock(Id);
    if (!Block) return nullptr;
    TArray<FSnazPart> Outline;
    if (bGhost && !Block->Members.IsEmpty())
    {
        // Keep the real footprint and gaps visible as the whole kit rotates.
        for (const auto& Member : Block->Members)
        {
            const auto* Unit=FindBlock(Member.Id);
            if (!Unit) return nullptr;
            const auto& O=Member.Offset;
            const FVector Base(O.X*SnazGrid::Width,O.Y*SnazGrid::Width,O.Z*SnazGrid::Rise);
            const FRotator Turn(0,Member.Turn*90,0);
            for (FSnazPart P : Unit->Parts)
            {
                P.Center=Base+Turn.RotateVector(P.Center);
                P.Rotation=Turn.Quaternion()*P.Rotation;
                P.Size*=.96;
                Outline.Add(P);
            }
            Outline.Emplace(Base+FVector(0,0,1),FVector(99,99,2),FColor(65,255,205),true);
        }
    }
    else if (bGhost)
    {
        const FVector Half(49.,49.,Block->Height*.5);
        for (int32 I=0; I<3; ++I)
            for (int32 A : {-1,1}) for (int32 B : {-1,1})
            {
                const int32 U=(I+1)%3, V=(I+2)%3;
                FVector Center(0,0,Half.Z+1.0), Size(3.);
                Center[U]+=Half[U]*A; Center[V]+=Half[V]*B;
                Size[I]=2.*Half[I];
                Outline.Emplace(Center,Size,FColor(65,255,205),true);
            }
        for (FSnazPart P : Block->Parts)
        {
            P.Size*=.72;
            P.Center=P.Center*.72+FVector(0,0,Block->Height*.14);
            Outline.Add(P);
        }
    }
    auto* Mesh=Prop(bGhost?Outline:Block->Parts,BottomCenter);
    Mesh->SetRelativeRotation(FRotator(0,90.*QuarterTurns,0));
    if (bGhost) CastChecked<UProceduralMeshComponent>(Mesh)->SetCastShadow(false);
    return Mesh;
}

const FSnazBlock* ASnazCity::FindBlock(FName Id) const
{
    return Blocks.FindByPredicate([Id](const FSnazBlock& B){return B.Id==Id;});
}

const FSnazPlace* ASnazCity::FindPlace(FName Id) const
{
    return Places.FindByPredicate([Id](const FSnazPlace& P){return P.Id==Id;});
}

bool ASnazCity::IsLand(FVector Feet) const
{
    for (const auto& Area : Land) if (Area.IsInsideOrOn(FVector2D(Feet))) return true;
    return false;
}

bool ASnazCity::IsBlocked(FVector Feet, float Radius, float Height) const
{
    const auto* Nearby=Obstacles.Find(SnazData::Bin(Feet));
    if (!Nearby) return false;
    for (const FBox& B : *Nearby)
    {
        if (Feet.Z>=B.Max.Z || Feet.Z+Height<=B.Min.Z) continue;
        const double DX=Feet.X-FMath::Clamp(Feet.X,B.Min.X,B.Max.X);
        const double DY=Feet.Y-FMath::Clamp(Feet.Y,B.Min.Y,B.Max.Y);
        if (DX*DX+DY*DY < Radius*Radius) return true;
    }
    return false;
}

bool ASnazCity::Generate(ASnazPawn* Player)
{
    // The engine's Entry level includes a 256 cm checkerboard BSP brush
    // at the origin. The town square supplies its own floor and collision.
    if (ULevel* Level=GetLevel(); Level && Level->GetOutermost()->GetName()==TEXT("/Engine/Maps/Entry"))
    {
        for (UModelComponent* Brush : Level->ModelComponents)
            if (Brush)
            {
                Brush->SetHiddenInGame(true);
                Brush->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
    }
    Hero=Player;
    FString Payload;
    SnazData::FObj Data;
    if (!FFileHelper::LoadFileToString(Payload,*(FPaths::ProjectContentDir()/TEXT("Data/City.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Data) || !Data.IsValid() ||
        Data->GetIntegerField(TEXT("schema"))!=1) return false;

    Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Snaz.M_Snaz"));
    if (!Paint) return false;

    for (const auto& V : Data->GetArrayField(TEXT("blocks")))
    {
        const auto& Row=V->AsObject();
        auto& B=Blocks.AddDefaulted_GetRef();
        B.Id=SnazData::Key(Row);
        B.Name=Row->GetStringField(TEXT("name"));
        B.Category=Row->GetStringField(TEXT("category"));
        B.Color=FColor::FromHex(Row->GetStringField(TEXT("color")));
        B.bSolid=Row->GetBoolField(TEXT("solid"));
        B.Height=Row->GetNumberField(TEXT("height"));
        B.Parts=SnazData::Parts(Row);
    }
    for (const auto& V : Data->GetArrayField(TEXT("kits")))
    {
        const auto& Row=V->AsObject();
        FSnazBlock Kit;
        Kit.Id=SnazData::Key(Row);
        Kit.Name=Row->GetStringField(TEXT("name"));
        Kit.Category=TEXT("Kits");
        Kit.Parts=SnazData::Parts(Row);
        Kit.Color=FColor(255,88,145);
        TSet<FIntVector> Cells;
        for (const auto& Entry : Row->GetArrayField(TEXT("members")))
        {
            const auto& A=Entry->AsArray();
            if (A.Num()!=5) return false;
            const FName Code(*A[0]->AsString());
            const auto* Unit=FindBlock(Code);
            if (!Unit || !Unit->Members.IsEmpty()) return false;
            FIntVector Offset(int32(A[1]->AsNumber()),int32(A[2]->AsNumber()),int32(A[3]->AsNumber()));
            const int32 Turn=int32(A[4]->AsNumber());
            if (Offset.Z<0 || Turn<0 || Turn>3) return false;
            for (int32 H=0; H*SnazGrid::Rise<Unit->Height; ++H)
            {
                const FIntVector Key=Offset+FIntVector(0,0,H);
                if (Cells.Contains(Key)) return false;
                Cells.Add(Key);
            }
            Kit.Members.Add({Code,Offset,Turn});
        }
        if (Kit.Members.IsEmpty() || FindBlock(Kit.Id)) return false;
        Blocks.Add(MoveTemp(Kit));
    }
    auto ReadStops=[&](const TCHAR* Field,TArray<FSnazPlace>& List)
    {
        for (const auto& V : Data->GetArrayField(Field))
        {
            const auto& Row=V->AsObject();
            auto& P=List.AddDefaulted_GetRef();
            P.Id=SnazData::Key(Row);
            P.Name=Row->GetStringField(TEXT("name"));
            P.Position=SnazData::Point(Row->GetArrayField(TEXT("pos")));
            Row->TryGetStringField(TEXT("act"),P.Act);
            Row->TryGetStringField(TEXT("description"),P.Description);
        }
    };
    ReadStops(TEXT("places"),Places);
    ReadStops(TEXT("race"),Race);
    Golf=SnazData::Point(Data->GetArrayField(TEXT("golf")));
    for (const auto& V : Data->GetArrayField(TEXT("land")))
    {
        const auto& Rect=V->AsArray();
        Land.Emplace(FVector2D(Rect[0]->AsNumber(),Rect[1]->AsNumber()),FVector2D(Rect[2]->AsNumber(),Rect[3]->AsNumber()));
    }
    for (const auto& V : Data->GetArrayField(TEXT("solids")))
    {
        const auto& A=V->AsArray();
        const FVector Pos=SnazData::Point(A), H=SnazData::Point(A,3)*.5;
        const FBox Box(Pos-H,Pos+H);
        const FIntPoint First=SnazData::Bin(Box.Min-FVector(100)), Last=SnazData::Bin(Box.Max+FVector(100));
        for (int32 I=First.X; I<=Last.X; ++I) for (int32 J=First.Y; J<=Last.Y; ++J)
            Obstacles.FindOrAdd(FIntPoint(I,J)).Add(Box);
    }
    for (const auto& Pair : Data->GetObjectField(TEXT("script"))->Values)
    {
        auto& Lines=Script.Add(FName(*Pair.Key));
        for (const auto& Line : Pair.Value->AsArray()) Lines.Add(Line->AsString());
    }
    for (const auto& Pair : Data->GetObjectField(TEXT("captions"))->Values)
    {
        auto& List=Captions.Add(FName(*Pair.Key));
        for (const auto& Line : Pair.Value->AsArray())
        {
            const auto& A=Line->AsArray();
            List.Add({A[0]->AsNumber(),A[1]->AsString()});
        }
    }
    for (const auto& Pair : Data->GetObjectField(TEXT("tracks"))->Values)
        TrackTitles.Add(FName(*Pair.Key),Pair.Value->AsString());
    for (const auto& V : Data->GetArrayField(TEXT("date")))
    {
        Date.Add(FName(*V->AsArray()[0]->AsString()));
        Tasks.Add(V->AsArray()[1]->AsString());
    }
    for (const auto& V : Data->GetArrayField(TEXT("audio")))
    {
        const FString Name=V->AsString();
        const FString Path=FString::Printf(TEXT("/Game/Generated/%s.%s"),*Name,*Name);
        // Keep short effects and voice lines ready. Load a score only when its cue is entered.
        if (Name.StartsWith(TEXT("music_"))) MusicPaths.Add(FName(*Name),Path);
        else if (USoundBase* Clip=LoadObject<USoundBase>(nullptr,*Path)) Audio.Add(FName(*Name),Clip);
        else UE_LOG(LogTemp,Warning,TEXT("Missing sound asset %s"),*Path);
    }
    if (!FindPlace(TEXT("home")) || !FindPlace(TEXT("cyclone")) ||
        !FindPlace(TEXT("sideshow")) || !FindPlace(TEXT("luna")) || Tasks.Num()!=Date.Num()) return false;
    for (FName Stop : Date)
        if (!FindPlace(Stop) || !Script.Contains(Stop)) return false;
    LoadCity(Data);
    Pets=MakeShared<FSnazPets>();
    LoadActors(Data);
    Illuminate(Data);
    return !Blocks.IsEmpty() && !Date.IsEmpty() && !Rigs.IsEmpty();
}

void ASnazCity::LoadCity(const TSharedPtr<FJsonObject>& Data)
{
    using namespace SnazData;
    for (const auto& V : Data->GetArrayField(TEXT("groups")))
    {
        const auto& G=V->AsObject();
        auto* Parent=Pivots.FindRef(FName(*G->GetStringField(TEXT("parent"))));
        const FVector Pivot=Point(G->GetArrayField(TEXT("pos")));
        USceneComponent* Hub=Node(Parent?Parent:GetRootComponent(),Parent?Pivot-Parent->GetComponentLocation():Pivot);
        Pivots.Add(Key(G),Hub);
        Wheels.Add(FSpin{Hub,float(G->GetNumberField(TEXT("speed"))),FName(*G->GetStringField(TEXT("axis"))),Pivot,INDEX_NONE});
    }
    for (const auto& V : Data->GetArrayField(TEXT("attractions")))
    {
        const auto& Row=V->AsObject();
        auto& Ride=Attractions.AddDefaulted_GetRef();
        Ride.Id=Key(Row);
        Ride.Name=Row->GetStringField(TEXT("name"));
        Ride.Kind=FName(*Row->GetStringField(TEXT("kind")));
        Ride.Group=FName(*Row->GetStringField(TEXT("group")));
        Ride.Position=Point(Row->GetArrayField(TEXT("pos")));
        auto* Hub=Pivots.FindRef(Ride.Group);
        Ride.SeatOffset=Point(Row->GetArrayField(TEXT("seat")))-(Hub?Hub->GetComponentLocation():FVector::ZeroVector);
        for (const auto& P : Row->GetArrayField(TEXT("circuit"))) Ride.Circuit.Add(Point(P->AsArray()));
        if (Hub && Ride.Circuit.Num()>=2)
        {
            Ride.Arc.Add(0.);
            for (int32 I=0; I<Ride.Circuit.Num(); ++I)
            {
                const double D=FVector::Dist(Ride.Circuit[I],Ride.Circuit[(I+1)%Ride.Circuit.Num()]);
                Ride.Arc.Add(Ride.Arc.Last()+D);
            }
            for (auto& W : Wheels) if (W.Node==Hub) W.Route=Attractions.Num()-1;
        }
    }
    for (const auto& P : Data->GetArrayField(TEXT("cyclone")))
    {
        Track.Add(Point(P->AsArray()));
        Speeds.Add(P->AsArray()[3]->AsNumber());
        Banks.Add(P->AsArray().Num()>=5?P->AsArray()[4]->AsNumber():0.);
    }
    Arc.Add(0.);
    for (int32 I=0; I<Track.Num(); ++I)
    {
        const double D=FVector::Dist(Track[I],Track[(I+1)%Track.Num()]);
        Arc.Add(Arc.Last()+D);
    }
    // The Wonder Wheel revolves around a fixed axis. Treat the rim and
    // suspended cabins as one occluder on the north side of Surf Avenue.
    // Hide the parent, so the cabins never float free of the spokes.
    FBox WheelBounds(ForceInit);
    if (auto* Wheel=Pivots.FindRef(TEXT("wheel")))
    {
        const FVector Center=Wheel->GetComponentLocation(), Reach(286.,940.,955.);
        WheelBounds=FBox(Center-Reach,Center+Reach);
        Slices.Add({Wheel,WheelBounds});
    }
    for (const auto& V : Data->GetArrayField(TEXT("regions")))
    {
        const auto& R=V->AsObject();
        auto* Hub=Pivots.FindRef(FName(*R->GetStringField(TEXT("group"))));
        auto Boxes=Parts(R);
        FBox Bounds(ForceInit);
        for (const auto& P : Boxes)
        {
            // Project the oriented half axes before cutting away a street
            // section. Long rails and awnings often run along the other axis.
            const FVector H=P.Size*.5;
            const FVector Extent=P.Rotation.GetAxisX().GetAbs()*H.X
                                +P.Rotation.GetAxisY().GetAbs()*H.Y
                                +P.Rotation.GetAxisZ().GetAbs()*H.Z;
            Bounds+=P.Center-Extent;
            Bounds+=P.Center+Extent;
        }
        const FVector Center=Hub?Hub->GetComponentLocation():Bounds.GetCenter();
        for (auto& P : Boxes) P.Center-=Center;
        auto* Mesh=Prop(Boxes,Center,R->HasField(TEXT("sky")),R->HasField(TEXT("marquee")));
        if (R->HasField(TEXT("sky"))) CastChecked<UProceduralMeshComponent>(Mesh)->SetCastShadow(false);
        else if (Hub) Mesh->AttachToComponent(Hub,FAttachmentTransformRules::KeepWorldTransform);
        else if (WheelBounds.IsValid && R->HasField(TEXT("cutaway")) && R->GetStringField(TEXT("cutaway"))==TEXT("wheel"))
            Slices.Add({Mesh,WheelBounds});
        else if (Bounds.Max.Z>150.) Slices.Add({Mesh,Bounds});
    }
    // Blue-black East River below the quays. Short streaks pick up city lights.
    FRandomStream RNG(2512);
    TArray<FSnazPart> Water;
    Water.Emplace(FVector(0,0,-123),FVector(70000,70000,40),FColor(29,62,104));
    for (int32 I=0; I<(SnazQuality::Handheld()?900:2300); ++I)
    {
        const FVector XY(RNG.FRandRange(-11600,27000),RNG.FRandRange(-16500,16600),-101.);
        if (!IsLand(XY))
            Water.Emplace(XY,FVector(6,RNG.FRandRange(23,144),6),I%8?FColor(63,122,152):FColor(218,157,116));
    }
    auto* River=CastChecked<UProceduralMeshComponent>(Prop(Water,FVector::ZeroVector));
    River->SetCastShadow(false);
}

void ASnazCity::LoadActors(const TSharedPtr<FJsonObject>& Data)
{
    using namespace SnazData;
    for (const auto& V : Data->GetArrayField(TEXT("rigs")))
    {
        const auto& Row=V->AsObject();
        auto& Rig=Rigs.AddDefaulted_GetRef();
        Rig.Kind=Key(Row);
        Rig.Stop=FName(*Row->GetStringField(TEXT("stop")));
        Rig.Unlock=Row->GetIntegerField(TEXT("unlock"));
        Rig.Anchor=Point(Row->GetArrayField(TEXT("pos")));
        Rig.Base=Node(GetRootComponent(),Rig.Anchor);
        Rig.Base->SetRelativeRotation(FRotator(0,-FMath::RadiansToDegrees(Row->GetNumberField(TEXT("yaw"))),0));
        Rig.Phase=Rigs.Num()*1.832f;
        for (const auto& Joint : Row->GetArrayField(TEXT("joints")))
        {
            const auto& J=Joint->AsObject();
            auto Boxes=Parts(J);
            const FVector Pivot=Point(J->GetArrayField(TEXT("pos")));
            for (auto& P : Boxes) P.Center-=Pivot;
            // A sweep joint contains centerline samples. Avoid constructing
            // an intermediate stack of cylinders before building its skin.
            const FName JointName=Key(J);
            const bool bTail=JointName==TEXT("tail");
            const bool bCat=bTail && (Rig.Kind==TEXT("fleur") || Rig.Kind==TEXT("molly"));
            const bool bSweep=(JointName==TEXT("coil") && Rig.Kind==TEXT("spook")) ||
                (bTail && (Rig.Kind==TEXT("rave") || Rig.Kind==TEXT("abra") ||
                           Rig.Kind==TEXT("beetel") || Rig.Kind==TEXT("doc")));
            auto* Limb=bCat || bSweep ? Prop({},Pivot) : Prop(Boxes,Pivot);
            Limb->AttachToComponent(Rig.Base,FAttachmentTransformRules::KeepRelativeTransform);
            if (bCat) Pets->SetTail(Rig.Kind,Boxes,Limb);
            else if (bSweep) FSnazSweep::BuildStatic(Limb,Boxes);
            Rig.Joints.Add(JointName,Limb);
            Rig.Pivots.Add(JointName,Pivot);
        }
        if (Rig.Kind==TEXT("fleur")) SnazLetter::Attach(*this,Rig,Paint.Get());
    }
}

void ASnazCity::Illuminate(const TSharedPtr<FJsonObject>& Data)
{
    auto Moon=[&](FRotator Angle,FLinearColor Color,float Strength,bool bShadows)
    {
        auto* Light=NewObject<UDirectionalLightComponent>(this);
        Light->SetupAttachment(GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeRotation(Angle);
        Light->SetIntensity(Strength);
        Light->SetLightColor(Color);
        Light->SetCastShadows(bShadows);
        Light->RegisterComponent();
    };
    Moon(FRotator(-51,36,0),FLinearColor(.55f,.64f,1.f),2.2f,true);
    Moon(FRotator(-24,-151,0),FLinearColor(.73f,.41f,.86f),.74f,false);
    for (const auto& V : Data->GetArrayField(TEXT("lights")))
    {
        const auto& A=V->AsArray();
        auto* Lamp=NewObject<UPointLightComponent>(this);
        Lamp->SetupAttachment(GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(SnazData::Point(A));
        Lamp->SetLightColor(FLinearColor::FromSRGBColor(FColor::FromHex(A[3]->AsString())));
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(36.f);
        Lamp->SetAttenuationRadius(A[4]->AsNumber());
        Lamp->SetCastShadows(false);
        Lamp->SetVisibility(false);
        Lamp->RegisterComponent();
        Lamps.Add(Lamp);
    }
    FRandomStream RNG(1225);
    for (int32 I=0; I<(SnazQuality::Handheld()?6:10); ++I)
    {
        TArray<FSnazPart> Snow;
        for (int32 J=0; J<56; ++J)
        {
            const float Size=RNG.FRandRange(1,4);
            Snow.Emplace(FVector(RNG.FRandRange(-1700,1700),RNG.FRandRange(-1700,1700),RNG.FRandRange(-40,40)),
                         FVector(Size,Size,Size),FColor(197,209,238),J%7==0);
        }
        auto* Layer=CastChecked<UProceduralMeshComponent>(Prop(Snow,FVector::ZeroVector));
        Layer->SetCastShadow(false);
        Flakes.Add(Layer);
    }
    const FColor ConfettiColors[]={FColor(255,82,136),FColor(255,189,72),FColor(116,252,201)};
    for (int32 I=0; I<36; ++I)
    {
        auto* Bit=Prop({FSnazPart(FVector::ZeroVector,FVector(5,13,7),ConfettiColors[I%3],true)},FVector::ZeroVector);
        Bit->SetVisibility(false);
        Confetti.Add(Bit);
    }
}

void ASnazCity::Animate(FSnazRig& Rig, float Dt, bool bRefreshAll)
{
    const bool bPlayer=Rig.Kind==TEXT("hero");
    const bool bBand=Rig.Kind==TEXT("drums") || Rig.Kind==TEXT("guitar");
    const FVector Feet=Hero->GetActorLocation();
    const bool Visible=Progress>=Rig.Unlock && (bPlayer ? !bHidePassenger && !Hero->bEnclosed && !FramingAda() : FVector::DistSquared2D(Feet,Rig.Anchor)<FMath::Square(4900.));
    const bool bChanged=Rig.Base->IsVisible()!=Visible;
    if (bChanged) Rig.Base->SetVisibility(Visible,true);
    if (Rig.Kind==TEXT("ada") || Rig.Kind==TEXT("fleur") || Rig.Kind==TEXT("molly"))
    {
        Pets->Animate(*this,*Hero,Rig,Dt,Visible);
        if (Rig.Kind==TEXT("fleur")) SnazLetter::Pose(Rig,Rigs,Hero->IntroTime,bOpening && Visible);
        return;
    }
    if (!Visible) return;
    if (bBand)
    {
        // Distant idle performers pose from the shared clock. Keep concerts,
        // conversations and the first visible frame at full rate.
        if (!bRefreshAll && !bChanged && Rig.Stop!=Performing && Rig.Stop!=Talking &&
            FVector::DistSquared2D(Feet,Rig.Anchor)>FMath::Square(2200.)) return;
        // The three imps share a stage clock. The two guitars face inwards,
        // so their original yaw identifies their wing without an actor index.
        const bool bDrums=Rig.Kind==TEXT("drums");
        const double Wing=bDrums?0.:(Rig.Base->GetRelativeRotation().Yaw<0.?-1.:1.);
        const bool bIrving=Rig.Stop==TEXT("irving"), bBowery=Rig.Stop==TEXT("bowery");
        const bool bTown=Rig.Stop==TEXT("townhall"), bLpr=Rig.Stop==TEXT("lpr");
        const bool bTerminal=Rig.Stop==TEXT("terminal5");
        const double Tempo=bIrving?168.:bBowery?114.:bTown?132.:bLpr?146.:bTerminal?88.:102.;
        const double Beat=Clock*(2.*UE_DOUBLE_PI/60.)*Tempo;
        const double Pulse=FMath::Cos(Beat);
        const double Energy=Performing==Rig.Stop?1.:.16;
        auto Accent=[](double Angle)
        {
            const double Peak=FMath::Max(0.,FMath::Cos(Angle));
            return Peak*Peak*Peak*Peak;
        };
        double Nod,Glance,Tilt,Neck,Pick,Hop=0.,Stroke=Pulse;
        if (bIrving) // Both wings leap on the same downbeat.
        {
            Hop=27.*Accent(Beat*.25);
            Nod=6.+17.*Pulse;
            Glance=Wing*9.*FMath::Sin(Beat*.25);
            Tilt=5.*FMath::Sin(Beat*.5);
            Neck=-Hop*.28+3.*Pulse;
            Pick=7.*FMath::Sin(Beat);
        }
        else if (bTown) // A three-count skip and a shared tip of the hats.
        {
            const double Tip=Accent(Beat/6.);
            Hop=10.*Accent(Beat/3.+Wing*UE_DOUBLE_PI/3.);
            Nod=20.*Tip+5.*Pulse;
            Glance=Wing*13.*Tip;
            Tilt=11.*FMath::Sin(Beat/3.);
            Neck=4.*FMath::Sin(Beat/3.);
            Pick=5.*FMath::Sin(Beat+.35*Wing);
            Stroke=FMath::Cos(Beat*.5);
        }
        else if (bBowery) // A slow mirrored sway and answering fret lifts.
        {
            const double Sway=FMath::Sin(Beat*.25);
            Nod=7.*Pulse;
            Glance=Wing*14.*Sway;
            Tilt=Wing*13.*Sway;
            Neck=-3.+5.*Wing*Sway;
            Pick=(4.5+2.*Wing*Sway)*FMath::Sin(Beat);
        }
        else if (bLpr) // Staggered accents pass across the stage in five.
        {
            const double Cue=Accent((Beat-Wing*2.*UE_DOUBLE_PI)/5.);
            Hop=16.*Cue;
            Nod=5.*Pulse+12.*Cue;
            Glance=17.*FMath::Sin(Beat/5.);
            Tilt=9.*Wing*Cue;
            Neck=3.*Pulse-5.*Cue;
            Pick=6.*FMath::Sin(Beat+.6*FMath::Sin(Beat/5.));
            Stroke=FMath::Cos(Beat+.4*FMath::Sin(Beat/5.));
        }
        else if (bTerminal) // Clockwork stops, then a double stroke.
        {
            const double Lock=FMath::Clamp(2.6*FMath::Sin(Beat*.5),-1.,1.);
            Nod=8.+9.*Lock;
            Glance=16.*Lock;
            Tilt=Wing*8.*Lock;
            Neck=-4.*Lock;
            Pick=5.*Pulse+2.*FMath::Sin(2.*Beat);
            Stroke=FMath::Cos(2.*Beat);
        }
        else // Carnegie Hall finishes each phrase with a collective bow.
        {
            const double Bow=Accent(Beat/8.);
            Nod=23.*Bow+5.*Pulse;
            Glance=Wing*10.*(1.-Bow);
            Tilt=6.*FMath::Sin(Beat*.5);
            Neck=5.*Bow-2.*Pulse;
            Pick=5.*FMath::Sin(Beat)*(1.-Bow);
            Stroke=FMath::Cos(Beat*.5);
        }
        Rig.Base->SetRelativeLocation(Rig.Anchor+FVector(0.,0.,bDrums?0.:Hop*Energy));
        for (const auto& Joint:Rig.Joints)
        {
            FRotator Pose=FRotator::ZeroRotator;
            if (Joint.Key==TEXT("head")) Pose=FRotator(Nod*Energy,Glance*Energy,Tilt*Energy);
            else if (Joint.Key==TEXT("guitar")) Pose.Roll=Neck*Energy;
            else if (Joint.Key==TEXT("armL") || Joint.Key==TEXT("armR"))
            {
                const double Side=Joint.Key==TEXT("armL")?-1.:1.;
                if (bDrums)
                {
                    // The kit stays planted. Each stick reaches its own cymbal.
                    const double Hit=.5*(1.+Side*Stroke)*Energy;
                    Pose=FRotator(-7.*(1.-Hit),-Side*(5.+8.*Hit),Side*(3.+23.*Hit));
                }
                else if (Side<0.) Pose.Pitch=(Pick-.54*Neck)*Energy;
                else Pose=FRotator(.8*Neck*Energy,-.42*Neck*Energy,0.);
            }
            else continue;
            Joint.Value->SetRelativeRotation(Pose);
        }
        return;
    }
    const bool bMermaid=Rig.Kind==TEXT("obsidian");
    const bool bShow=bMermaid && ShowTime>=0.f;
    const bool bTalk=!bPlayer && !bBand && Talking==Rig.Stop;
    const bool bMove=bPlayer && Hero->bMoving;
    const bool bDance=bPlayer && !Hero->bDriving && !Performing.IsNone() && Talking.IsNone() && !bMove && !Hero->bBuilding;
    const float T=Clock+Rig.Phase;
    if (!bPlayer && !bMermaid)
    {
        // The street cast faces down local -X. Let the eyes lead a turn,
        // then settle into a three-quarter pose for the dialogue camera.
        const bool bSnake=Rig.Kind==TEXT("spook");
        const double Range=FVector::Dist2D(Feet,Rig.Anchor);
        const double Nearness=bOpening?0.:FMath::Clamp((515.-Range)/305.,0.,1.);
        const double Energy=bTalk?1.:.14+.56*Nearness;
        const double Look=bTalk?30.:(Rig.Anchor-Feet).Rotation().Yaw;
        double Gaze=0.;
        if (!bOpening && (bTalk || (Range<560. && Range>12.)))
        {
            const FRotator Facing=FMath::RInterpTo(Rig.Base->GetComponentRotation(),
                FRotator(0.,Look,0.),Dt,bSnake?2.8f:5.f);
            Rig.Base->SetWorldRotation(Facing);
            Gaze=FMath::Clamp(FMath::FindDeltaAngleDegrees(Facing.Yaw,Look),-13.,13.);
        }
        auto Turn=[&](FName Key,FRotator Goal)
        {
            if (auto* Part=Rig.Joints.FindRef(Key))
            {
                Goal=FMath::RInterpTo(Part->GetRelativeRotation(),Goal,Dt,16.f);
                Part->SetRelativeRotation(Goal);
            }
            return Goal;
        };
        if (bSnake)
        {
            const double Sway=FMath::Sin(1.57*T);
            const double Nod=FMath::Max(0.,FMath::Sin(3.14*T));
            const FRotator Head=Turn(TEXT("head"),FRotator(Energy*(-9.+11.*Nod),
                Gaze+(5.+7.*Energy)*Sway,Energy*(bTalk?9.:5.)*FMath::Cos(1.57*T)));
            if (auto* Tongue=Rig.Joints.FindRef(TEXT("tongue")))
            {
                // These are sibling meshes. Rotate the mouth offset around the
                // neck as well as rotating the fork, independent of joint order.
                const FVector Neck=Rig.Pivots.FindRef(TEXT("head"));
                const FVector Mouth=Neck+Head.RotateVector(Rig.Pivots.FindRef(TEXT("tongue"))-Neck);
                const double Flick=FMath::Max(0.,FMath::Cos(2.65*T));
                const double Reach=Flick*Flick*(.68-.32*FMath::Cos(19.*T));
                Tongue->SetVisibility(Reach>.05);
                Tongue->SetRelativeScale3D(FVector(FMath::Max(.05,Reach),.2+.8*Reach,1.));
                Tongue->SetRelativeLocationAndRotation(Mouth,Head);
            }
            return;
        }
        if (Rig.Kind==TEXT("boaty"))
        {
            // The bridge scans the horizon. All four limb pivots are legs.
            const double Tide=FMath::Sin(T*2.2);
            Turn(TEXT("head"),FRotator(1.8*Energy*Tide,.65*Gaze+12.*Energy*FMath::Sin(T*1.3),
                2.4*Energy*FMath::Cos(T*2.2)));
            for (const auto& Joint:Rig.Joints)
            {
                const FName K=Joint.Key;
                if (K==TEXT("core") || K==TEXT("head")) continue;
                const double Side=K==TEXT("left") || K==TEXT("armR")?1.:-1.;
                const double Step=Energy*FMath::Max(0.,Side*Tide);
                Joint.Value->SetRelativeLocationAndRotation(Rig.Pivots.FindRef(K)+FVector(0,0,3.*Step),
                    FRotator(-6.*Step,0,0));
            }
            return;
        }
        FRotator Head=FRotator::ZeroRotator,Left=Head,Right=Head;
        if (Rig.Kind==TEXT("rave"))
        {
            // Alternate the wrist speakers, keeping their cones facing out.
            const double Beat=FMath::Sin(T*6.);
            Head=FRotator(10.*Beat,4.*Beat,8.*FMath::Sin(T*3.));
            Left=FRotator(-14.-12.*Beat,0.,12.+9.*Beat);
            Right=FRotator(-14.+12.*Beat,0.,-12.+9.*Beat);
        }
        else if (Rig.Kind==TEXT("abra"))
        {
            // Raise the wand in the right glove and present the other palm.
            const double Reveal=.5+.5*FMath::Sin(2.55*T);
            Head=FRotator(8.-14.*Reveal,-11.*Reveal,-6.);
            Left=FRotator(-32.*Reveal,0.,20.*Reveal);
            Right=FRotator(-9.-20.*Reveal,-6.,-9.+10.*FMath::Sin(5.1*T));
        }
        else if (Rig.Kind==TEXT("beetel"))
        {
            const double Boo=FMath::Square(FMath::Max(0.,FMath::Sin(2.25*T)));
            Head=FRotator(7.-22.*Boo,0.,14.*FMath::Cos(2.25*T));
            Left=FRotator(-11.-34.*Boo,0.,19.*Boo);
            Right=FRotator(-7.-38.*Boo,0.,-19.*Boo);
        }
        else if (Rig.Kind==TEXT("basq"))
        {
            // Pass the imaginary tickets from one side to the other.
            const double Toss=FMath::Sin(3.7*T);
            Head=FRotator(5.*FMath::Cos(7.4*T),10.*Toss,-12.*Toss);
            Left=FRotator(-23.-20.*Toss,0.,12.+10.*Toss);
            Right=FRotator(-23.+20.*Toss,0.,-12.+10.*Toss);
        }
        else if (Rig.Kind==TEXT("doc"))
        {
            const double Signal=FMath::Clamp(.65+FMath::Sin(1.85*T),0.,1.);
            Head=FRotator(7.*FMath::Sin(3.7*T),13.*Signal,4.);
            Left=FRotator(-12.,0.,9.);
            Right=FRotator(-56.*Signal,0.,-15.*Signal);
        }
        Head*=Energy;
        Head.Yaw+=Gaze;
        Turn(TEXT("head"),Head);
        Turn(TEXT("armL"),Left*Energy);
        Turn(TEXT("armR"),Right*Energy);
        const FRotator TailRot(5.*Energy*FMath::Sin(2.6*T),(9.+11.*Energy)*FMath::Sin(2.3*T),
            4.*Energy*FMath::Cos(3.1*T));
        Turn(TEXT("tail"),TailRot);
        Turn(TEXT("tailTrim"),TailRot);
        return;
    }
    const float Pace=bMove?11.f:bDance?8.f:2.1f;
    const float Swing=FMath::Sin(Pace*T);
    const float Rise=bMove?FMath::Abs(Swing)*5.f:(bDance?9.f:1.6f)*(1+Swing);
    const double Now=Hero->IntroTime;
    const bool bLetter=bPlayer && bOpening && Now>=SnazIntro::WalkAt && Now<SnazIntro::CraneAt;
    const auto Cue=[Now](double From,double To){return FMath::SmoothStep(From,To,Now);};
    const double Reach=bLetter ? Cue(SnazIntro::ArriveAt-.1,SnazIntro::TakeAt) : 0.;
    const double Lift=bLetter ? Cue(SnazIntro::TakeAt,SnazIntro::ReadAt) : 0.;
    if (bPlayer)
    {
        // Keep the hips in the seat when the car pitches and banks.
        const FVector Offset=Hero->bDriving ? FVector(0,0,-16.) : bSeated ? Hero->GetActorQuat().RotateVector(FVector(0,0,-31.))
                                      : FVector(0,0,Rise);
        Rig.Base->SetWorldLocation(Feet+Offset);
        // The model looks down -X. Keep her expression in view on each close-up.
        const double Heading = bLetter ? 15.-15.*Reach-6.*Lift :
            Talking.IsNone() ? Hero->GetActorRotation().Yaw+180.+(bDance?Swing*13.:0.)
            : Talking==TEXT("home") ? -22. : -47.;
        const FRotator Dir(0,Heading,0);
        if (bOnRide || Hero->bDriving)
            Rig.Base->SetWorldRotation(Hero->GetActorQuat()*FQuat(FVector::UpVector,PI));
        else Rig.Base->SetWorldRotation(FMath::RInterpTo(Rig.Base->GetComponentRotation(),Dir,Dt,15.f));
    }
    else if (bMermaid)
    {
        const double S=FMath::Max(0.f,ShowTime);
        const double Glide=bShow?FMath::Sin(S*1.3)*26.:0.;
        const double Turn=S>7. && S<15. ? 90.*(S-7.) : 0.;
        const double Bow=S>19.?-33.*FMath::Sin((S-19.)*PI/3.):0.;
        Rig.Base->SetWorldLocationAndRotation(Rig.Anchor+FVector(0,Glide,bShow?3.*FMath::Abs(FMath::Sin(S*3.1)):0.),
            FRotator(-Bow,Turn+Glide*.55,0));
    }
    for (const auto& Joint : Rig.Joints)
    {
        const FName K=Joint.Key;
        USceneComponent* Limb=Joint.Value;
        FRotator R=FRotator::ZeroRotator;
        if (K==TEXT("head")) R=FRotator(Swing*(bTalk?12.f:3.f),FMath::Sin(T*1.4f)*6.f,bTalk?8.f:0.f);
        else if (K==TEXT("left") || K==TEXT("right")) R.Pitch=(K==TEXT("left")?1:-1)*Swing*(bMove?31.f:bDance?14.f:0.f);
        else if (K==TEXT("armL") || K==TEXT("armR"))
        {
            const int32 Side=K==TEXT("armL")?-1:1;
            R.Pitch=Side*Swing*(bMove?32.f:bTalk?14.f:5.f);
            R.Roll=-Side*(bDance?95+Swing*22:bPlayer&&Hero->bFlying?65:0);
        }
        else continue;
        if (bShow && (K==TEXT("armL") || K==TEXT("armR")))
        {
            const float Side=K==TEXT("armL")?-1.f:1.f;
            const float Wave=FMath::Sin(ShowTime*5.72f);
            R.Pitch=ShowTime<7.f?-93.f+Side*Wave*41.f:-25.f;
            R.Roll=-Side*(ShowTime<7.f?19.f:ShowTime<15.f?93.f+Wave*44.f:ShowTime<19.f?147.f:62.f);
        }
        if (bLetter)
        {
            // Follow Fleur, reach down to her muzzle and lift the letter
            // to read. The shoulder joint is 44 cm from the fingertips.
            const double Read=Cue(SnazIntro::ReadAt,SnazIntro::ReadAt+.7);
            if (K==TEXT("head"))
            {
                R.Pitch=13.+15.*Cue(SnazIntro::WalkAt,SnazIntro::ArriveAt)-13.*Lift+2.*Swing;
                R.Yaw=21.-8.*Reach-9.*Read;
                R.Roll=5.*FMath::Sin(2.*Now);
            }
            if (K==TEXT("armL")) { R.Pitch=FMath::Lerp(R.Pitch,-50.-30.*Lift-17.*Read,Reach); R.Yaw=-16.*Read; }
            if (K==TEXT("armR")) { R.Pitch=FMath::Lerp(R.Pitch,-89.,Read); R.Yaw=16.*Read; }
        }
        else if (bPlayer && (bSeated || Hero->bDriving))
        {
            if (K==TEXT("left") || K==TEXT("right")) R.Pitch=Hero->bDriving?-62.:-67.;
            if (K==TEXT("armL") || K==TEXT("armR")) R.Pitch=-42.;
        }
        else if (bPlayer && Pets->Stroking()>0. && !bMove && !bOpening && Talking.IsNone())
        {
            const double Blend=Pets->Stroking();
            if (K==TEXT("armR")) R.Pitch=FMath::Lerp(R.Pitch,-70.+6.*FMath::Sin(Clock*12.),Blend);
            if (K==TEXT("head"))
            {
                R.Yaw-=19.*Blend;
                R.Pitch+=17.*Blend;
            }
        }
        Limb->SetRelativeRotation(R);
    }
}

void ASnazCity::Celebrate(FVector Origin)
{
    Burst=1.55f;
    for (auto* Bit : Confetti)
    {
        Bit->SetRelativeLocation(Origin+FVector(0,0,100));
        Bit->SetVisibility(true);
    }
}

void ASnazCity::Tick(float Dt)
{
    Super::Tick(Dt);
    TickAudio(Dt);
    if (!IsValid(Hero.Get())) return;
    // Keep the ride hub and its passenger on the same frame while the
    // controller is holding a minigame for the help panel.
    ASnazController* PC=Cast<ASnazController>(Hero->GetController());
    if (PC && PC->bActivity && PC->Screen==TEXT("Help")) return;
    Clock+=Dt;
    const FVector Feet=Hero->GetActorLocation(), CameraPos=Hero->GetCameraLocation();
    // Rides evaluate from absolute elapsed time. At a distance a reduced
    // rate is enough, with no catch-up step and no drift when boarding.
    const bool Budget=SnazQuality::Handheld();
    RideTimer-=Dt;
    const bool bRefreshAll=RideTimer<=0.f || !Budget || bOnRide || bOpening;
    if (bRefreshAll) RideTimer=.125f;
    for (const auto& W : Wheels)
        if (bRefreshAll || FVector::DistSquared2D(Feet,W.Origin)<FMath::Square(4100.)) Spin(W);
    for (auto& Rig : Rigs) Animate(Rig,Dt,bRefreshAll);
    if (PC && PC->Screen==TEXT("Battle"))
        for (auto& Rig : Rigs) PC->Battle.Pose(Rig);
    for (const auto& S : Slices)
    {
        // Cut away only scenery intersecting the view to the avatar.
        FVector Start=Feet+FVector(0,0,98);
        const bool Hide=!bOnRide && ShowTime<0.f && FMath::LineBoxIntersection(S.Bounds,Start,CameraPos,CameraPos-Start)
            && !S.Bounds.IsInside(Start);
        if (S.Mesh->IsVisible()==Hide) S.Mesh->SetVisibility(!Hide,true);
    }
    UpdateLights(Feet,Dt);
    for (int32 I=0; I<Flakes.Num(); ++I)
    {
        const float Time=Clock*(.72f+.044f*I);
        Flakes[I]->SetRelativeLocation(Feet+FVector(100.*FMath::Sin(Time+I),54.*FMath::Cos(Time+I),
            1360.-FMath::Fmod(130.f*Time+I*141.f,1430.f)));
    }
    if (Burst>0)
    {
        Burst-=Dt;
        for (int32 I=0; I<Confetti.Num(); ++I)
        {
            const float Angle=I*2.4f;
            auto* Bit=Confetti[I];
            Bit->AddRelativeLocation(FVector(132*FMath::Sin(Angle),132*FMath::Cos(Angle),540-740*(1.55f-Burst)+I*2)*Dt);
            Bit->SetRelativeRotation(FRotator(Clock*120,Angle*60,Clock*215));
            if (Burst<=0) Bit->SetVisibility(false);
        }
    }
}

void ASnazCity::Notify(const FString& Text)
{
    if (Hero) if (auto* PC=Cast<ASnazController>(Hero->GetController())) PC->Notify(Text);
}


void ASnazCity::UpdateLights(FVector Feet,float Dt)
{
    // Budget nearby point lights only. The colored glass and festive string
    // lights are emissive geometry, so the skyline never loses its glow.
    LampTimer-=Dt;
    if (LampTimer>0.f && FVector::DistSquared(Feet,LastLightFocus)<FMath::Square(250.)) return;
    LampTimer=.10f;
    LastLightFocus=Feet;
    const bool Low=SnazQuality::Handheld();
    const double MaxRange=Low?2550.:3800.;
    LightOrder.Reset(Lamps.Num());
    for (int32 I=0; I<Lamps.Num(); ++I)
    {
        UPointLightComponent* Lamp=Lamps[I];
        if (FVector::DistSquared2D(Feet,Lamp->GetComponentLocation())<MaxRange*MaxRange) LightOrder.Add(I);
        else if (Lamp->IsVisible()) Lamp->SetVisibility(false);
    }
    constexpr int32 MaxLights=8;
    if (Low && LightOrder.Num()>MaxLights)
        LightOrder.Sort([&](int32 I,int32 J)
        {
            // Favor already lit fixtures slightly to keep ties from flickering.
            auto Cost=[&](int32 Index)
            {
                const auto* L=Lamps[Index];
                return FVector::DistSquared2D(Feet,L->GetComponentLocation())*(L->IsVisible()?.88:1.);
            };
            return Cost(I)<Cost(J);
        });
    for (int32 N=0; N<LightOrder.Num(); ++N)
    {
        auto* Lamp=Lamps[LightOrder[N]];
        const bool bOn=!Low || N<MaxLights;
        if (Lamp->IsVisible()!=bOn) Lamp->SetVisibility(bOn);
    }
}

FIntVector ASnazCity::GeometryTotals() const
{
    TInlineComponentArray<UProceduralMeshComponent*> Meshes;
    GetComponents(Meshes);
    FIntVector Result(0,0,0);
    for (auto* Mesh:Meshes)
    {
        ++Result.X;
        for (int32 I=0;I<Mesh->GetNumSections();++I)
        {
            if (const auto* Section=Mesh->GetProcMeshSection(I))
            {
                Result.Y+=Section->ProcVertexBuffer.Num();
                Result.Z+=Section->ProcIndexBuffer.Num()/3;
            }
        }
    }
    return Result;
}
