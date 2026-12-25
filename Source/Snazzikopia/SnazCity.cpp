#include "SnazCity.h"
#include "SnazIntro.h"
#include "SnazController.h"
#include "SnazGrid.h"
#include "SnazHouseRules.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazStaff.h"
#include "SnazCrowd.h"
#include "SnazStreetLife.h"
#include "SnazRink.h"
#include "SnazMotion.h"
#include "SnazSweep.h"
#include "SnazPerformance.h"
#include "SnazMeshBatch.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Async/ParallelFor.h"
#include "Hash/CityHash.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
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
#include "StaticMeshResources.h"
#include "UObject/Package.h"

#include "SnazLetter.inl"

ASnazCity::ASnazCity()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("NewYork")));
    // The town itself stays put. Everything that moves is a movable child.
    GetRootComponent()->SetMobility(EComponentMobility::Static);
}

USceneComponent* ASnazCity::Node(USceneComponent* Parent, FVector Offset)
{
    auto* C=NewObject<USceneComponent>(this);
    C->SetupAttachment(Parent);
    C->SetRelativeLocation(Offset);
    C->RegisterComponent();
    return C;
}

UStaticMeshComponent* ASnazCity::Place(UStaticMesh* Mesh, FVector Origin, bool bStill)
{
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetMobility(bStill ? EComponentMobility::Static : EComponentMobility::Movable);
    C->SetupAttachment(GetRootComponent());
    C->SetRelativeLocation(Origin);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);
    C->bReceivesDecals=false;
    if (Mesh) C->SetStaticMesh(Mesh);
    C->RegisterComponent();
    return C;
}

UStaticMeshComponent* ASnazCity::Sculpt(FName Id, FVector Origin)
{
    auto* Mesh=SnazMesh::Find(Id);
    return Mesh ? Place(Mesh,Origin) : nullptr;
}

USceneComponent* ASnazCity::Prop(const TArray<FSnazPart>& Parts, FVector Origin, bool bSky, bool bMarquee)
{
    if (Parts.IsEmpty()) return Place(nullptr,Origin);
    SnazData::FBatch Batch;
    Batch.bDistantStars=bSky && SnazQuality::Handheld();
    TArray<float> Print;
    Print.Reserve(Parts.Num()*13);
    for (const auto& P : Parts)
    {
        for (const FVector& V : {P.Center,P.Size}) Print.Append({float(V.X),float(V.Y),float(V.Z)});
        Print.Append({float(P.Rotation.X),float(P.Rotation.Y),float(P.Rotation.Z),float(P.Rotation.W)});
        Print.Append({float(P.Color.R*65536+P.Color.G*256+P.Color.B),float(P.Color.A),float(P.Shape*4+P.bGlow*2+P.bPrint)});
    }
    const uint64 Stamp=CityHash64WithSeed(reinterpret_cast<const char*>(Print.GetData()),Print.Num()*sizeof(float),(bSky?2:0)+(bMarquee?1:0));
    TObjectPtr<UStaticMesh>& Mesh=PropMeshes.FindOrAdd(Stamp);
    if (!Mesh)
    {
        const bool bFlat=bMarquee && SnazQuality::Handheld();
        Batch.Vertices.Reserve(Parts.Num()*24);
        Batch.Indices.Reserve(Parts.Num()*36);
        for (int32 I=0;I<Parts.Num();++I)
        {
            FSnazPart P=Parts[I];
            P.bPrint|=bFlat && I>0;
            Batch.Box(P);
        }
        const SnazMesh::FGeometry* Lod=&Batch;
        Mesh=SnazMesh::Finish(SnazMesh::Cook(MakeArrayView(&Lod,1)),Paint);
    }
    return Place(Mesh,Origin);
}

void ASnazCity::RemoveBlock(USceneComponent* Component)
{
    if (IsValid(Component)) Component->DestroyComponent();
}

void ASnazCity::Dress(USceneComponent* Piece, const FSnazBlock& Block, uint8 Dye, uint8 State) const
{
    auto* Skin=Cast<UStaticMeshComponent>(Piece);
    if (!Skin) return;
    if (!Block.Mesh.IsNone() && !Block.Alt.IsNone())
    {
        // A sculpt can change its shape. One made of parts stays as it is.
        auto* Usual=SnazMesh::Find(Block.Mesh);
        auto* Other=SnazMesh::Find(Block.Alt);
        if (Usual && Other) Skin->SetStaticMesh(State==1 ? Other : Usual);
    }
    // M_Snaz does the rest from eight numbers per piece, so a dyed or dark
    // copy costs no mesh of its own. All zero looks as authored.
    const bool bDark=State==1 && SnazHouse::GoesDark(SnazHouse::Tag(TCHAR_TO_ANSI(*Block.Use.ToString())));
    const FColor Tint=Dye && Dye<=SnazHouse::Dyes ? FColor(SnazHouse::DyeColor(Dye)|0xff000000u) : FColor::Black;
    const float Data[]={bDark?1.f:0.f,Tint.R/255.f,Tint.G/255.f,Tint.B/255.f,Dye?1.f:0.f,
        Block.Key.R/255.f,Block.Key.G/255.f,Block.Key.B/255.f};
    for (int32 I=0; I<UE_ARRAY_COUNT(Data); ++I) Skin->SetCustomPrimitiveDataFloat(I,Dye || bDark ? Data[I] : 0.f);
}

USceneComponent* ASnazCity::MakeBlock(FName Id, FVector BottomCenter, int32 QuarterTurns, bool bGhost,
    uint8 Dye, uint8 State)
{
    const FSnazBlock* Block = FindBlock(Id);
    if (!Block) return nullptr;
    const FRotator Facing(0,90.*QuarterTurns,0);
    if (!bGhost && !Block->Mesh.IsNone())
        if (auto* Figure=Sculpt(Block->Mesh,BottomCenter+Facing.RotateVector(Block->MeshAt)))
        {
            Figure->SetRelativeRotation(Facing);
            Figure->SetRelativeScale3D(FVector(Block->MeshScale));
            Dress(Figure,*Block,Dye,State);
            return Figure;
        }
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
    Mesh->SetRelativeRotation(Facing);
    if (bGhost) CastChecked<UPrimitiveComponent>(Mesh)->SetCastShadow(false);
    else Dress(Mesh,*Block,Dye,State);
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
    // Everyone here finds the way with their own routes. The engine's
    // navigation has nothing to do and still asks for time every frame.
    GetWorld()->SetNavigationSystem(nullptr);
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
        // Everything below arrived later, so an older bake still runs.
        const auto Name=[&](const TCHAR* Field)
        {
            FString Text;
            return Row->TryGetStringField(Field,Text) && !Text.IsEmpty() ? FName(*Text) : FName();
        };
        const auto Ink=[](const SnazData::FObj& From,const TCHAR* Field,FColor Default)
        {
            FString Text;
            return From->TryGetStringField(Field,Text) ? FColor::FromHex(Text) : Default;
        };
        B.Mesh=Name(TEXT("mesh"));
        B.Alt=Name(TEXT("alt"));
        B.Use=Name(TEXT("use"));
        Row->TryGetNumberField(TEXT("scale"),B.MeshScale);
        Row->TryGetNumberField(TEXT("seat"),B.Seat);
        Row->TryGetStringField(TEXT("line"),B.Line);
        Row->TryGetBoolField(TEXT("keepsake"),B.bKeepsake);
        const SnazData::FRow* At=nullptr;
        if (Row->TryGetArrayField(TEXT("at"),At) && At->Num()==3) B.MeshAt=SnazData::Point(*At);
        B.Key=Ink(Row,TEXT("tint"),B.Color);
        const SnazData::FObj* Light=nullptr;
        if (Row->TryGetObjectField(TEXT("light"),Light))
        {
            B.Shine=Ink(*Light,TEXT("color"),B.Color);
            (*Light)->TryGetNumberField(TEXT("radius"),B.ShineRange);
            (*Light)->TryGetNumberField(TEXT("y"),B.ShineHeight);
        }
    }
    for (const auto& V : Data->GetArrayField(TEXT("kits")))
    {
        const auto& Row=V->AsObject();
        FSnazBlock Kit;
        Kit.Id=SnazData::Key(Row);
        Kit.Name=Row->GetStringField(TEXT("name"));
        Kit.Category=TEXT("Kits");
        Row->TryGetStringField(TEXT("line"),Kit.Line);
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
    const double Began=FPlatformTime::Seconds();
    // Without the cast everybody is invisible, but the walls still stop you.
    if (!SnazMesh::Load(Paint)) return false;
    LoadCity(Data);
    LoadProps(Data);
    const double Built=FPlatformTime::Seconds();
    Pets=MakeShared<FSnazPets>();
    LoadActors(Data);
    Staff=MakeShared<FSnazStaff>();
    Staff->Load(*this,Player,Data);
    Crowd=MakeShared<FSnazCrowd>();
    Crowd->Load(*this,Player,Data);
    Life=MakeShared<FSnazStreetLife>();
    Life->Load(*this,Player,Data);
    Rink=MakeShared<FSnazRink>();
    Rink->Load(*this,Player,Data);
    Shore=MakeShared<FSnazShore>();
    Shore->Load(*this,Player,Data);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia built %d blocks and %d cutaways in %.0f ms, %d rigs in %.0f ms"),
        CityBlocks.Num(),Slices.Num(),(Built-Began)*1000.,Rigs.Num(),(FPlatformTime::Seconds()-Built)*1000.);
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
        const FVector Pivot=SnazData::Point(G->GetArrayField(TEXT("pos")));
        USceneComponent* Hub=Node(Parent?Parent:GetRootComponent(),Parent?Pivot-Parent->GetComponentLocation():Pivot);
        Pivots.Add(Key(G),Hub);
        Wheels.Add(FSpin{Hub,float(G->GetNumberField(TEXT("speed"))),FName(*G->GetStringField(TEXT("axis"))),Pivot,INDEX_NONE});
        Wheels.Last().Voyage=SnazRail::Chart(G);
    }
    for (const auto& V : Data->GetArrayField(TEXT("attractions")))
    {
        const auto& Row=V->AsObject();
        auto& Ride=Attractions.AddDefaulted_GetRef();
        Ride.Id=Key(Row);
        Ride.Name=Row->GetStringField(TEXT("name"));
        Ride.Kind=FName(*Row->GetStringField(TEXT("kind")));
        Ride.Group=FName(*Row->GetStringField(TEXT("group")));
        Ride.Position=SnazData::Point(Row->GetArrayField(TEXT("pos")));
        auto* Hub=Pivots.FindRef(Ride.Group);
        Ride.SeatOffset=SnazData::Point(Row->GetArrayField(TEXT("seat")))-(Hub?Hub->GetComponentLocation():FVector::ZeroVector);
        for (const auto& P : Row->GetArrayField(TEXT("circuit"))) Ride.Circuit.Add(SnazData::Point(P->AsArray()));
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
        Track.Add(SnazData::Point(P->AsArray()));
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
    // Everything that never moves is baked in parallel. Tiles below knee
    // height need no cutaway, so they merge into large ones, and so do the
    // curbs, paint and wide floors of a taller tile. The rest of a taller
    // tile keeps its own mesh for the cutaway and also joins a merged block,
    // which is the one drawn while nothing in it is cut.
    constexpr double Block=2400., Knee=150., Curb=20., Floor=300.;
    struct FJob
    {
        TArray<FSnazPart> Parts;
        FVector Origin=FVector::ZeroVector;
        FBox Bounds=FBox(ForceInit);
        USceneComponent* Hub=nullptr;
        bool bStars=false, bShadow=true, bCut=false;
        int32 Block=INDEX_NONE;
        int32 FirstBlocker=0, NumBlockers=0;
        FBatch Batch;
        TUniquePtr<FStaticMeshRenderData> Mesh;
    };
    TArray<FJob> Jobs;
    TMap<FIntPoint,TArray<FSnazPart>> Ground;
    TArray<FSnazPart> Foundations, Still;
    TMap<FIntPoint,int32> BlockAt;
    const auto Tile=[Block](const FVector& P)
    {
        return FIntPoint(FMath::FloorToInt32(P.X/Block),FMath::FloorToInt32(P.Y/Block));
    };
    const bool Low=SnazQuality::Handheld();
    for (const auto& V : Data->GetArrayField(TEXT("regions")))
    {
        const auto& R=V->AsObject();
        FJob Job;
        Job.Hub=Pivots.FindRef(FName(*R->GetStringField(TEXT("group"))));
        Job.Parts=Parts(R);
        const bool bSky=R->HasField(TEXT("sky")), bSign=R->HasField(TEXT("marquee"));
        const auto Extent=[](const FSnazPart& P)
        {
            // Project the oriented half axes before cutting away a street
            // section. Long rails and awnings often run along the other axis.
            const FVector H=P.Size*.5;
            return P.Rotation.GetAxisX().GetAbs()*H.X
                  +P.Rotation.GetAxisY().GetAbs()*H.Y
                  +P.Rotation.GetAxisZ().GetAbs()*H.Z;
        };
        for (const auto& P : Job.Parts)
        {
            Job.Bounds+=P.Center-Extent(P);
            Job.Bounds+=P.Center+Extent(P);
        }
        // Signs show one face per painted stroke on the smaller screen.
        if (bSign && Low) for (int32 I=1; I<Job.Parts.Num(); ++I) Job.Parts[I].bPrint=true;
        if (!bSky && !Job.Hub)
        {
            // Lettering is too thin to shade the wall behind it.
            if (bSign) Still.Append(Job.Parts.GetData(),FMath::Min(1,Job.Parts.Num()));
            else Still.Append(Job.Parts);
        }
        Job.Origin=Job.Hub ? Job.Hub->GetComponentLocation() : Job.Bounds.GetCenter();
        if (bSky) { Job.bStars=Low; Job.bShadow=false; }
        else if (Job.Hub) {}
        else if (WheelBounds.IsValid && R->HasField(TEXT("cutaway")) && R->GetStringField(TEXT("cutaway"))==TEXT("wheel"))
        {
            Job.bCut=true;
            Job.Bounds=WheelBounds;
        }
        else
        {
            const bool bTall=Job.Bounds.Max.Z>Knee, bRail=!bTall && Job.Bounds.Max.Z>Waist;
            // The subway stairs are nothing without the walls around them.
            const bool bWhole=R->HasField(TEXT("whole"));
            TArray<FSnazPart> High;
            const auto Obstruct=[&](const FSnazPart& P)
            {
                const FVector Half=Extent(P);
                if (P.Center.Z+Half.Z>Shin) Blockers.Add({FBox3f(FVector3f(P.Center-Half),FVector3f(P.Center+Half))});
            };
            for (const auto& P : Job.Parts)
            {
                // Shelves, bottles and tables go with the wall they stand at.
                // Left behind, they would hang in the air.
                const FVector Half=Extent(P);
                const double Top=P.Center.Z+Half.Z;
                const bool bFloor=Top<=Curb || (Top<=Knee && FMath::Min(Half.X,Half.Y)*2.>=Floor);
                const bool bHigh=bWhole || (bTall ? bSign || !bFloor : bRail && (bSign || Top>Shin));
                if (!bHigh) Obstruct(P);
                if (bHigh) High.Add(P);
                else if (P.Size.GetMax()>Block) Foundations.Add(P);
                else Ground.FindOrAdd(Tile(P.Center)).Add(P);
            }
            if (High.IsEmpty()) continue;
            Job.FirstBlocker=Blockers.Num();
            for (const auto& P : High) Obstruct(P);
            Job.NumBlockers=Blockers.Num()-Job.FirstBlocker;
            Job.Parts=MoveTemp(High);
            Job.bCut=true;
            int32& Index=BlockAt.FindOrAdd(Tile(Job.Origin),INDEX_NONE);
            if (Index==INDEX_NONE) Index=CityBlocks.AddDefaulted();
            Job.Block=Index;
        }
        Jobs.Add(MoveTemp(Job));
    }
    for (auto& Pair : Ground)
    {
        auto& Job=Jobs.AddDefaulted_GetRef();
        Job.Origin=FVector((Pair.Key.X+.5)*Block,(Pair.Key.Y+.5)*Block,0);
        Job.Parts=MoveTemp(Pair.Value);
    }
    if (!Foundations.IsEmpty())
    {
        // The islands lie under everything and only their quays drop a shadow
        // on open water.
        auto& Job=Jobs.AddDefaulted_GetRef();
        Job.Parts=MoveTemp(Foundations);
        Job.bShadow=false;
    }
    const SnazMesh::FContact Contact(Still);
    ParallelFor(Jobs.Num(),[&](int32 I)
    {
        FJob& Job=Jobs[I];
        Job.Batch.bDistantStars=Job.bStars;
        for (auto& P : Job.Parts)
        {
            P.Center-=Job.Origin;
            Job.Batch.Box(P);
        }
        if (!Job.Hub && Job.bShadow) Contact.Shade(Job.Batch,Job.Origin);
        const SnazMesh::FGeometry* Lod=&Job.Batch;
        Job.Mesh=SnazMesh::Cook(MakeArrayView(&Lod,1));
    });
    TArray<TArray<int32>> Members;
    Members.SetNum(CityBlocks.Num());
    for (int32 I=0; I<Jobs.Num(); ++I) if (Jobs[I].Block!=INDEX_NONE) Members[Jobs[I].Block].Add(I);
    TArray<TUniquePtr<FStaticMeshRenderData>> Merged;
    Merged.SetNum(CityBlocks.Num());
    ParallelFor(Members.Num(),[&](int32 I)
    {
        SnazMesh::FGeometry Whole;
        const FVector Origin=Jobs[Members[I][0]].Origin;
        for (int32 J : Members[I]) Whole.Append(Jobs[J].Batch,FVector3f(Jobs[J].Origin-Origin));
        const SnazMesh::FGeometry* Lod=&Whole;
        Merged[I]=SnazMesh::Cook(MakeArrayView(&Lod,1));
    });
    for (int32 I=0; I<CityBlocks.Num(); ++I)
        CityBlocks[I].Mesh=Place(SnazMesh::Finish(MoveTemp(Merged[I]),Paint),Jobs[Members[I][0]].Origin,true);
    for (auto& Job : Jobs)
    {
        auto* Mesh=Place(SnazMesh::Finish(MoveTemp(Job.Mesh),Paint),Job.Origin,!Job.Hub);
        if (!Job.bShadow) Mesh->SetCastShadow(false);
        if (Job.Hub) Mesh->AttachToComponent(Job.Hub,FAttachmentTransformRules::KeepWorldTransform);
        if (Job.Block!=INDEX_NONE) Mesh->SetVisibility(false);
        if (!Job.bCut) continue;
        for (int32 I=0; I<Job.NumBlockers; ++I) Blockers[Job.FirstBlocker+I].Slice=Slices.Num();
        Slices.Add({Mesh,Job.Bounds,Job.Block});
        Slices.Last().bLow=Job.Bounds.Max.Z<=Knee;
    }
    for (auto& W : Wheels)
    {
        USceneComponent* Hub=W.Node;
        while (Hub->GetAttachParent()!=GetRootComponent()) Hub=Hub->GetAttachParent();
        W.Turn=Wheels.IndexOfByPredicate([Hub](const FSpin& Other){return Other.Node==Hub;});
        TArray<USceneComponent*> Hung;
        W.Node->GetChildrenComponents(true,Hung);
        for (auto* Child : Hung)
            if (auto* Face=Cast<UPrimitiveComponent>(Child)) { W.Face=Face; break; }
    }
    River();
    Steam(Data);
}

void ASnazCity::LoadProps(const TSharedPtr<FJsonObject>& Data)
{
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if (!Data->TryGetArrayField(TEXT("props"),Rows)) return;
    TMap<TPair<FName,FIntPoint>,UInstancedStaticMeshComponent*> Beds;
    for (const auto& V : *Rows)
    {
        const auto& Row=V->AsObject();
        const FName Id(*Row->GetStringField(TEXT("mesh")));
        auto* Mesh=SnazMesh::Find(Id);
        if (!Mesh) continue;
        double Yaw=0., Scale=1.;
        Row->TryGetNumberField(TEXT("yaw"),Yaw);
        Row->TryGetNumberField(TEXT("scale"),Scale);
        const FTransform At(FRotator(0,-FMath::RadiansToDegrees(Yaw),0),SnazData::Point(Row->GetArrayField(TEXT("pos"))),FVector(Scale));
        const FBox Bounds=Mesh->GetBoundingBox().TransformBy(At);
        if (Bounds.Max.Z>Shin)
        {
            // Trees and lamps step out of the picture one at a time, and in a
            // close-up so do benches. Copies of a mesh still share a draw.
            auto* Single=Place(Mesh,At.GetLocation());
            Single->SetRelativeTransform(At);
            if (const FString Kind=Id.ToString(); Kind.StartsWith(TEXT("prop/tree")) || Kind.StartsWith(TEXT("prop/snowman")) || Kind==TEXT("prop/trash"))
                Fixtures.Emplace(Id,Single);
            FSlice Own{Single,Bounds};
            Own.bLow=Bounds.Max.Z<=150.;
            // A wreath, and what goes on in a window or up on a roof, belongs
            // to its building and is never seen without it.
            const FString Name=Id.ToString();
            const bool bWreath=Id==TEXT("prop/wreath"), bScene=Name.StartsWith(TEXT("prop/roof-")) || Name.StartsWith(TEXT("prop/window-"));
            if (bWreath || bScene)
            {
                const FVector Foot=bWreath ? Bounds.GetCenter() : At.GetLocation();
                double Least=FMath::Square(bWreath ? 60. : 150.);
                for (const auto& Wall : Blockers)
                {
                    const FBox Side(Wall.Box);
                    const double Gap=Side.ComputeSquaredDistanceToPoint(Foot);
                    // A scene asks for the wall itself, not the trim on it.
                    if (Wall.bStreet && Wall.Slice!=INDEX_NONE && !Slices[Wall.Slice].bLow && Gap<Least && (bWreath || Side.GetSize().GetMin()>=140.))
                    {
                        Least=Gap;
                        Own.Host=Wall.Slice;
                    }
                }
                if (Own.Host==INDEX_NONE) { UE_LOG(LogTemp,Warning,TEXT("Snazzikopia: %s at %s has no wall"),*Name,*At.GetLocation().ToCompactString()); }
                else if (bScene) Slices[Own.Host].Bounds+=Bounds;
            }
            Blockers.Add({FBox3f(Bounds),Own.Host==INDEX_NONE ? Slices.Num() : Own.Host,false});
            Slices.Add(Own);
            continue;
        }
        const FIntPoint Cell(FMath::FloorToInt32(At.GetLocation().X/2400.),FMath::FloorToInt32(At.GetLocation().Y/2400.));
        auto*& Bed=Beds.FindOrAdd({Id,Cell});
        if (!Bed)
        {
            Bed=NewObject<UInstancedStaticMeshComponent>(this);
            Bed->SetMobility(EComponentMobility::Static);
            Bed->SetupAttachment(GetRootComponent());
            Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Bed->SetGenerateOverlapEvents(false);
            Bed->SetCanEverAffectNavigation(false);
            Bed->bReceivesDecals=false;
            Bed->SetStaticMesh(Mesh);
        }
        Bed->AddInstance(At);
    }
    for (const auto& Pair : Beds) Pair.Value->RegisterComponent();
}

void ASnazCity::Assemble(const FSnazFigure& Figure, USceneComponent* Base,
    TMap<FName,USceneComponent*>& Joints, TMap<FName,FVector>& Pivots)
{
    // Parents first, whatever order the bake wrote them in.
    for (int32 Pass=0; Pass<2; ++Pass) for (const auto& J : Figure.Joints)
    {
        const auto* Host=Figure.Joints.FindByPredicate([&](const auto& Other){return Other.Id==J.Parent;});
        if ((Host!=nullptr)!=(Pass==1)) continue;
        USceneComponent* Limb=J.Mesh.IsNone() ? nullptr : Sculpt(J.Mesh,J.Pivot);
        if (!Limb) Limb=Prop(J.Parts,J.Pivot);
        // Float 8 is Star in M_Snaz: soft light on the cast, wherever they stand.
        if (auto* Skin=Cast<UPrimitiveComponent>(Limb)) Skin->SetCustomPrimitiveDataFloat(8,1.f);
        const FVector Rest=Host ? J.Pivot-Host->Pivot : J.Pivot;
        USceneComponent* Parent=Host ? Joints.FindRef(Host->Id) : Base;
        Limb->AttachToComponent(Parent?Parent:Base,FAttachmentTransformRules::KeepRelativeTransform);
        Limb->SetRelativeLocation(Parent?Rest:J.Pivot);
        if (J.Id==TEXT("lids") || J.Id.ToString().StartsWith(TEXT("mood"))) Limb->SetHiddenInGame(true);
        Joints.Add(J.Id,Limb);
        Pivots.Add(J.Id,Parent?Rest:J.Pivot);
    }
}

FSnazFigure SnazData::Figure(const FObj& Row)
{
    FSnazFigure Figure;
    FString Text;
    if (Row->TryGetStringField(TEXT("id"),Text)) Figure.Id=FName(*Text);
    Row->TryGetStringField(TEXT("name"),Figure.Name);
    Row->TryGetStringField(TEXT("line"),Figure.Line);
    for (const auto& Joint : Row->GetArrayField(TEXT("joints")))
    {
        const auto& Source=Joint->AsObject();
        auto& J=Figure.Joints.AddDefaulted_GetRef();
        J.Id=Key(Source);
        J.Pivot=Point(Source->GetArrayField(TEXT("pos")));
        if (Source->TryGetStringField(TEXT("mesh"),Text)) J.Mesh=FName(*Text);
        if (Source->TryGetStringField(TEXT("parent"),Text)) J.Parent=FName(*Text);
        J.Parts=Parts(Source);
        for (auto& P : J.Parts) P.Center-=J.Pivot;
    }
    return Figure;
}

void ASnazCity::LoadActors(const TSharedPtr<FJsonObject>& Data)
{
    using namespace SnazData;
    const TArray<TSharedPtr<FJsonValue>>* People=nullptr;
    if (Data->TryGetArrayField(TEXT("walkers"),People))
        for (const auto& V : *People) Walkers.Add(SnazData::Figure(V->AsObject()));
    const FObj* Rob=nullptr;
    if (Data->TryGetObjectField(TEXT("partner"),Rob)) Partner=SnazData::Figure(*Rob);
    for (const auto& V : Data->GetArrayField(TEXT("rigs")))
    {
        const auto& Row=V->AsObject();
        auto& Rig=Rigs.AddDefaulted_GetRef();
        FSnazFigure Figure=SnazData::Figure(Row);
        Rig.Kind=Figure.Id;
        Rig.Stop=FName(*Row->GetStringField(TEXT("stop")));
        Rig.Unlock=Row->GetIntegerField(TEXT("unlock"));
        Rig.Anchor=SnazData::Point(Row->GetArrayField(TEXT("pos")));
        Rig.Base=Node(GetRootComponent(),Rig.Anchor);
        Rig.Base->SetRelativeRotation(FRotator(0,-FMath::RadiansToDegrees(Row->GetNumberField(TEXT("yaw"))),0));
        Rig.Phase=Rigs.Num()*1.832f;
        // A sweep joint contains centerline samples. Avoid constructing
        // an intermediate stack of cylinders before building its skin.
        const auto Bends=[&](const FSnazFigure::FJoint& J)
        {
            const bool bTail=J.Id==TEXT("tail");
            return J.Parts.Num()>1 && ((J.Id==TEXT("coil") && Rig.Kind==TEXT("spook")) ||
                (bTail && (Rig.Kind==TEXT("fleur") || Rig.Kind==TEXT("molly") || Rig.Kind==TEXT("rave") ||
                           Rig.Kind==TEXT("abra") || Rig.Kind==TEXT("beetel") || Rig.Kind==TEXT("doc"))));
        };
        TArray<FSnazFigure::FJoint> Sweeps;
        for (int32 I=Figure.Joints.Num()-1; I>=0; --I)
            if (SnazMesh::Find(Figure.Joints[I].Mesh)==nullptr && Bends(Figure.Joints[I]))
            {
                Sweeps.Add(MoveTemp(Figure.Joints[I]));
                Figure.Joints.RemoveAt(I);
            }
        Assemble(Figure,Rig.Base,Rig.Joints,Rig.Pivots);
        for (const auto& J : Sweeps)
        {
            USceneComponent* Limb=nullptr;
            if (Rig.Kind==TEXT("fleur") || Rig.Kind==TEXT("molly"))
            {
                // The cats' tails bend every frame.
                auto* Tail=NewObject<UProceduralMeshComponent>(this);
                Tail->SetupAttachment(Rig.Base);
                Tail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Tail->SetCanEverAffectNavigation(false);
                Tail->SetMaterial(0,Paint);
                Tail->RegisterComponent();
                Pets->SetTail(Rig.Kind,J.Parts,Tail);
                Limb=Tail;
            }
            else
            {
                SnazMesh::FGeometry Skin;
                FSnazSweep::BuildStatic(J.Parts,Skin);
                const SnazMesh::FGeometry* Lod=&Skin;
                Limb=Place(SnazMesh::Finish(SnazMesh::Cook(MakeArrayView(&Lod,1)),Paint),FVector::ZeroVector);
                Limb->AttachToComponent(Rig.Base,FAttachmentTransformRules::KeepRelativeTransform);
            }
            Limb->SetRelativeLocation(J.Pivot);
            Rig.Joints.Add(J.Id,Limb);
            Rig.Pivots.Add(J.Id,J.Pivot);
        }
        if (Rig.Kind==TEXT("fleur")) SnazLetter::Attach(*this,Rig,Paint.Get());
    }
}

void ASnazCity::Say(const FString& Speaker,const FString& Line)
{
    Speaking=Line.IsEmpty() ? FString() : Speaker;
    SpokeAt=GetWorld() ? GetWorld()->GetTimeSeconds() : 0.;
}

void ASnazCity::Celebrate(FVector Origin,float Size)
{
    Burst=1.55f;
    BurstSize=Size;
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
    // Rides evaluate from absolute elapsed time. Out of sight a reduced rate
    // is enough, with no catch-up step and no drift when boarding. Everything
    // comes round eight times a second, an eighth of it at a time, so that no
    // single frame pays for the whole city.
    const bool bRefreshAll=!SnazQuality::Handheld() || bOnRide || bOpening;
    const int64 Done=FMath::FloorToInt64(Round);
    Round+=FMath::Min(Dt,.125f)*64.;
    const auto Due=[&](int32 I)
    {
        return bRefreshAll || ((I-Done-1)%8+8)%8<FMath::FloorToInt64(Round)-Done;
    };
    for (const auto& W : Wheels)
        if (Due(W.Turn) || !W.Face.IsValid() || W.Face->WasRecentlyRendered(.25f)) Spin(W);
    for (int32 I=0; I<Rigs.Num(); ++I) Animate(Rigs[I],Dt,Due(I));
    if (PC && PC->Screen==TEXT("Battle"))
        for (auto& Rig : Rigs) PC->Battle.Pose(Rig);
    // Her putting stance, and both arms up at the finish line.
    if (PC && PC->Games.Posing())
        for (auto& Rig : Rigs) PC->Games.Pose(Rig);
    Staff->Tick(*this,Dt);
    Crowd->Tick(*this,Dt);
    Life->Tick(*this,Dt);
    Rink->Tick(*this,Dt);
    Cutaway(Feet,CameraPos);
    // After the cutaway: the train leaves in the same frame as its track.
    Shore->Tick(*this,Dt);
    // Two players share a view of the lot, so its middle chooses the lamps.
    UpdateLights(PC && PC->Home.Active() ? FSnazHome::Center() : Feet,Dt);
    for (int32 I=0; I<Flakes.Num(); ++I)
    {
        const float Time=Clock*(.72f+.044f*I);
        Flakes[I]->SetRelativeLocation(Feet+FVector(100.*FMath::Sin(Time+I),54.*FMath::Cos(Time+I),
            1360.-FMath::Fmod(130.f*Time+I*141.f,1430.f)));
        // One of these right in front of the lens is a grey hexagon.
        Flakes[I]->SetVisibility(!bOpening);
    }
    if (Burst>0)
    {
        Burst-=Dt;
        for (int32 I=0; I<Confetti.Num(); ++I)
        {
            const float Angle=I*2.4f;
            auto* Bit=Confetti[I];
            Bit->AddRelativeLocation(FVector(132*FMath::Sin(Angle),132*FMath::Cos(Angle),540-740*(1.55f-Burst)+I*2)*Dt*BurstSize);
            Bit->SetRelativeRotation(FRotator(Clock*120,Angle*60,Clock*215));
            if (Burst<=0) Bit->SetVisibility(false);
        }
    }
}

void ASnazCity::Notify(const FString& Text)
{
    if (Hero) if (auto* PC=Cast<ASnazController>(Hero->GetController())) PC->Notify(Text);
}


// Components, vertices and triangles in the scene right now at their finest
// level. Hidden pieces hold no place in the renderer and are left out.
FIntVector ASnazCity::GeometryTotals() const
{
    FIntVector Result(0,0,0);
    TInlineComponentArray<UPrimitiveComponent*> Parts;
    GetComponents(Parts);
    for (const auto* Part : Parts)
    {
        if (!Part->IsVisible()) continue;
        if (const auto* Still=Cast<UStaticMeshComponent>(Part))
        {
            const auto* Mesh=Still->GetStaticMesh().Get();
            if (!Mesh) continue;
            const auto* Bed=Cast<UInstancedStaticMeshComponent>(Still);
            const int32 Copies=Bed ? Bed->GetInstanceCount() : 1;
            ++Result.X;
            Result.Y+=Copies*Mesh->GetNumVertices(0);
            Result.Z+=Copies*Mesh->GetNumTriangles(0);
        }
        else if (const auto* Moving=Cast<UProceduralMeshComponent>(Part))
        {
            ++Result.X;
            for (int32 I=0; I<Moving->GetNumSections(); ++I)
                if (const auto* Section=const_cast<UProceduralMeshComponent*>(Moving)->GetProcMeshSection(I))
                {
                    Result.Y+=Section->ProcVertexBuffer.Num();
                    Result.Z+=Section->ProcIndexBuffer.Num()/3;
                }
        }
    }
    return Result;
}

bool ASnazCity::OnIce(FVector Feet) const
{
    return Rink && Rink->OnIce(Feet);
}

bool ASnazCity::SmokeLife()
{
    const TCHAR* Wrong=!Staff || !Staff->Smoke(*this) ? TEXT("staff") : !Crowd || !Crowd->Smoke(*this) ? TEXT("crowd") :
        !Life || !Life->Smoke(*this) ? TEXT("birds") : !Rink || !Rink->Smoke(*this) ? TEXT("rink") :
        !Shore || !Shore->Smoke(*this) ? TEXT("shore") : nullptr;
    if (Wrong) UE_LOG(LogTemp,Error,TEXT("Snazzikopia street life failed: %s"),Wrong);
    return !Wrong;
}
