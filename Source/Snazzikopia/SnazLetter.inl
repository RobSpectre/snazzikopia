// A folded envelope for Fleur. All distances are centimetres in the cat's
// rig, with the upper lip of the flap held at the origin and -X facing out.
namespace SnazLetter
{
    // The mouth is at (-52.4,0,65.5) in the neutral pose, just below the
    // whisker pads. Use the head joint so every nod carries the paper too.
    static const FVector Bite(-35.,0.,8.7);

    static void Attach(ASnazCity& City, FSnazRig& Rig, UMaterialInterface* Paint)
    {
        auto* Head=Rig.Joints.FindRef(TEXT("head"));
        if (!Head) return;
        SnazData::FBatch Paper;
        auto Facet=[&](FVector A,FVector B,FVector C,FColor Ink)
        {
            const int32 First=Paper.Pos.Num();
            const FVector Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
            for (const FVector& P : {A,B,C})
            {
                Paper.Pos.Add(P);
                Paper.Normals.Add(Normal);
                Paper.Colors.Add(Ink);
                Paper.UV.Emplace(.24,0.);
            }
            for (int32 I : {0,2,1}) Paper.Indices.Add(First+I);
        };

        // Buff side gussets, a warm cream pocket and the ivory closing
        // flap. The dark edges are the shadows of the folds in the stock.
        Paper.Box(FSnazPart(FVector(.35,0,-13.5),FVector(1.,42.,27.),FColor(240,196,143)));
        const auto Fold=[&](double X,double Tip,bool Top,FColor Stock)
        {
            const double W=Top?21.:-21., Z=Top?0.:-27.;
            Facet(FVector(X,-W,Z),FVector(X,W,Z),FVector(X,0.,Tip),Stock);
        };
        Fold(-.24,-10.3,false,FColor(183,121,81));
        Fold(-.38,-11.5,false,FColor(255,221,170));
        Fold(-.54,-18.6,true,FColor(159,87,57));
        Fold(-.71,-17.,true,FColor(255,237,198));

        // The seal is a small relief with a dark wax edge, a bright bevel
        // and a scarlet face. Keep a recognizable silhouette at street scale.
        constexpr int32 Sides=48;
        const auto Wax=[](int32 I,double Size,double X)
        {
            const double A=I*(2.*UE_DOUBLE_PI/Sides);
            const double S=FMath::Sin(A);
            const double Z=13.*FMath::Cos(A)-5.*FMath::Cos(2.*A)
                          -2.*FMath::Cos(3.*A)-FMath::Cos(4.*A)+2.5;
            return FVector(X,6.7*Size*S*S*S,-14.+.42*Size*Z);
        };
        for (int32 I=0; I<Sides; ++I)
        {
            const int32 J=(I+1)%Sides;
            const FVector A=Wax(I,1.,-.81), B=Wax(J,1.,-.81);
            const FVector C=Wax(J,.92,-1.52), D=Wax(I,.92,-1.52);
            const FVector E=Wax(J,.81,-1.73), F=Wax(I,.81,-1.73);
            const FColor Edge(118,16,41), Lip(255,81,91);
            Facet(A,B,C,Edge); Facet(A,C,D,Edge);
            Facet(D,C,E,Lip); Facet(D,E,F,Lip);
            Facet(F,E,FVector(-2.,0.,-14.),FColor(222,21,55));
        }
        auto* Mesh=NewObject<UProceduralMeshComponent>(&City);
        Mesh->SetupAttachment(Head);
        Mesh->SetRelativeLocation(Bite);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetMaterial(0,Paint);
        Mesh->CreateMeshSection(0,Paper.Pos,Paper.Indices,Paper.Normals,Paper.UV,
                                Paper.Colors,TArray<FProcMeshTangent>(),false);
        // Two leaves meet at the fold. The audience sees the unprinted
        // back of the page. The handwritten face is toward Snazzica.
        SnazData::FBatch Sheet;
        for (int32 Side : {-1,1})
        {
            const FQuat FoldAngle(FVector::UpVector,-Side*.17);
            const FVector Center=FoldAngle.RotateVector(FVector(0.,Side*10.2,0.));
            FSnazPart Leaf(Center,FVector(.42,20.5,26.),
                           Side<0 ? FColor(255,232,188) : FColor(248,214,165));
            Leaf.Rotation=FoldAngle;
            Sheet.Box(Leaf);
        }
        Mesh->SetMaterial(1,Paint);
        Mesh->CreateMeshSection(1,Sheet.Pos,Sheet.Indices,Sheet.Normals,Sheet.UV,
                                Sheet.Colors,TArray<FProcMeshTangent>(),false);
        Mesh->SetMeshSectionVisible(1,false);
        Mesh->RegisterComponent();
        Rig.Joints.Add(TEXT("letter"),Mesh);
        Rig.Pivots.Add(TEXT("letter"),Bite);
    }

    static void Pose(const FSnazRig& Rig,const TArray<FSnazRig>& CastRigs,float T,bool bOpening)
    {
        auto* Mesh=Cast<UProceduralMeshComponent>(Rig.Joints.FindRef(TEXT("letter")));
        if (!Mesh) return;
        const bool Carry=bOpening && T<SnazIntro::ReadAt;
        const bool Read=bOpening && T>=SnazIntro::ReadAt && T<SnazIntro::CraneAt;
        // Hiding the sections survives a recursive SetVisibility(true)
        // when a trip back to Tribeca brings the cat into range again.
        if (Mesh->IsMeshSectionVisible(0)!=Carry) Mesh->SetMeshSectionVisible(0,Carry);
        if (Mesh->IsMeshSectionVisible(1)!=Read) Mesh->SetMeshSectionVisible(1,Read);
        if (Read)
        {
            const auto* Reader=CastRigs.FindByPredicate([](const auto& R){return R.Kind==TEXT("hero");});
            auto* Left=Reader ? Reader->Joints.FindRef(TEXT("armL")) : nullptr;
            auto* Right=Reader ? Reader->Joints.FindRef(TEXT("armR")) : nullptr;
            if (!Left || !Right) { Mesh->SetMeshSectionVisible(1,false); return; }
            const FVector L=Left->GetComponentTransform().TransformPosition(FVector(-4.3,-7.8,-43.8));
            const FVector R=Right->GetComponentTransform().TransformPosition(FVector(-4.3,7.8,-43.8));
            const double Age=T-SnazIntro::ReadAt;
            // Pivot at the left palm until the right hand is raised.
            const FVector Span=FMath::Lerp(Reader->Base->GetRightVector()*44.,R-L,
                                           FMath::SmoothStep(.4,.7,Age));
            const FVector Up=FVector::UpVector-Reader->Base->GetForwardVector()*.26;
            const FQuat Angle=FRotationMatrix::MakeFromYZ(Span,Up).ToQuat();
            const double Open=FMath::SmoothStep(0.,.47,Age);
            const FVector Crease=L+Span*(Open*.5)-Angle.GetAxisZ()*(12.-7.*Open)-Angle.GetAxisX()*3.;
            Mesh->SetWorldLocationAndRotation(Crease,Angle);
            return;
        }
        if (!Carry) return;

        const FTransform& Head=Mesh->GetAttachParent()->GetComponentTransform();
        const FRotator Look=Head.Rotator();
        // The paper hangs under gravity, swinging from the edge caught in
        // her teeth. Grip it slightly obliquely to clear her chest on turns.
        const double Twist=FMath::Clamp((-20.-Look.Yaw)*.52,-21.,21.);
        const FRotator Hang(-12.+.5*FMath::Min(0.,Look.Pitch)+2.3*FMath::Sin(T*7.),
                             Look.Yaw+Twist,Look.Roll*.38+3.*FMath::Sin(T*5.));
        const double U=FMath::Clamp((T-SnazIntro::TakeAt)/(SnazIntro::ReadAt-SnazIntro::TakeAt),0.f,1.f);
        const double Lift=U*U*(3.-2.*U);
        const FVector Hand(-640.,-35.,104.);
        const FVector Grip=FMath::Lerp(Head.TransformPosition(Bite),Hand,Lift)
                          +FVector(-8.,2.,3.)*FMath::Sin(UE_DOUBLE_PI*Lift);
        const FQuat Turn=FQuat::Slerp(Hang.Quaternion(),FRotator(-13.,-20.,-3.).Quaternion(),Lift);
        Mesh->SetWorldLocationAndRotation(Grip,Turn);
    }
}
