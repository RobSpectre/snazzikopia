// Optional isolated photo route. Each action goes through gameplay, including
// the driver's handbrake, the police timer and the M14's real moving chassis.
if (FParse::Param(FCommandLine::Get(),TEXT("SnazStreets")))
{
    const bool bFullPursuit=FParse::Param(FCommandLine::Get(),TEXT("SnazPursuit")) && !Capture.bMovie;
    switch (Capture.Scene)
    {
        case 0:
            Action(TEXT("SkipIntro"));
            Action(TEXT("Start"));
            Shot(TEXT("tour-managers"),1.3f);
            break;
        case 1:
            if (!FinishDialogue() || DateStep!=1) return EndCapture(TEXT("First destination"));
            Action(TEXT("Map"));
            Shot(TEXT("ten-stops"),2.0f);
            break;
        case 2:
            Action(TEXT("Close"));
            Builder->TeleportToSpot(Street.BusPosition(0));
            Shot(TEXT("tribeca-traffic"),1.65f);
            break;
        case 3:
            Action(TEXT("StreetUse"));
            if (Screen!=TEXT("Bus") || Street.BusStop()!=0) return EndCapture(TEXT("Bus shelter"));
            Shot(TEXT("m14-board"),1.5f);
            break;
        case 4:
            Action(TEXT("BusRide"),2);
            if (!Street.OnBus() || !Builder->bEnclosed) return EndCapture(TEXT("Boarding M14"));
            Shot(TEXT("bus-lanes"),1.2f);
            break;
        case 5:
            Shot(TEXT("bridge-crossing"),1.4f);
            break;
        case 6:
            Shot(TEXT("surf-avenue"),2.4f);
            break;
        case 7:
            if (Street.OnBus() || Builder->bEnclosed || Street.Heat()!=0 ||
                FVector::Dist2D(Builder->GetActorLocation(),Street.BusPosition(2))>100.)
                return EndCapture(TEXT("M14 arrival"));
            Builder->TeleportToSpot(Street.NearestCar());
            Builder->Zoom(3);
            Shot(TEXT("parked-car"),1.4f);
            break;
        case 8:
            Action(TEXT("StreetUse"));
            if (!Street.Stolen() || Street.Heat()!=1) return EndCapture(TEXT("Street car"));
            Shot(TEXT("getaway"),1.3f);
            break;
        case 9:
            Builder->TeleportToSpot(FVector(-6075,-2800,0));
            Builder->SetActorRotation(FRotator(0,0,0));
            Builder->SetMoveInput(FVector2D(0,1),0,true);
            Builder->bHandbrake=true;
            Shot(TEXT("burnout"),1.5f);
            break;
        case 10:
            Builder->bHandbrake=false;
            Builder->SetMoveInput(FVector2D(.668,.419),0,true);
            Shot(TEXT("launch"),.38f);
            break;
        case 11:
            Builder->bHandbrake=true;
            Builder->SetMoveInput(FVector2D(1.,.8),0,false);
            Shot(TEXT("drift"),.35f);
            break;
        case 12:
            Shot(TEXT("donut"),1.85f);
            break;
        case 13:
            Shot(TEXT("pursuit"),2.8f);
            if (bFullPursuit) Capture.Settle=24.f;
            break;
        case 14:
            if (Street.Heat()<(bFullPursuit?6:2)) return EndCapture(TEXT("Heat progression"));
            Action(TEXT("StreetUse"));
            if (Builder->bDriving || Street.Stolen()) return EndCapture(TEXT("Ditch car"));
            Builder->Zoom(-3);
            Shot(TEXT("practice-lot"),1.1f);
            break;
        default:
            EndCapture(nullptr);
            break;
    }
    return;
}
if (FParse::Param(FCommandLine::Get(),TEXT("SnazCast")))
{
    static const TCHAR* const Stops[]={TEXT("home"),TEXT("picnic"),TEXT("magic"),TEXT("bowery"),
        TEXT("jim"),TEXT("shed"),TEXT("golf"),TEXT("firehouse"),TEXT("coney"),TEXT("irving"),TEXT("townhall"),
        TEXT("lpr"),TEXT("carnegie"),TEXT("terminal5")};
    if (Capture.Scene>=int32(UE_ARRAY_COUNT(Stops))) return EndCapture(nullptr);
    if (!Capture.Scene)
    {
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
        City->Progress=DateStep=DateTotal;
    }
    if (Screen==TEXT("Talk")) Action(TEXT("Close"));
    const FName Id=Stops[Capture.Scene];
    const auto* PlaceInfo=City->FindPlace(Id);
    if (!PlaceInfo) return EndCapture(TEXT("Cast"));
    Builder->TeleportToSpot(PlaceInfo->Position);
    Builder->SetActorRotation(FRotator(0,135,0));
    Refresh();
    Talk(Id);
    Shot(Stops[Capture.Scene],1.35f);
    return;
}
// -SnazCapture -SnazStreetStudio[=label,label] frames the motor pool, the
// neighbours, Rob and the karts up close while they are really moving, for
// art review. Anything that cannot be staged is logged and skipped.
FString StreetLabels;
if (FParse::Param(FCommandLine::Get(),TEXT("SnazStreetStudio")) ||
    FParse::Value(FCommandLine::Get(),TEXT("SnazStreetStudio="),StreetLabels,false))
{
    enum EAct { Stroll, Rest, Hello, Hearts, Pole, Traffic, Getaway, Chase, Transit, Kart, Rob };
    struct FTake
    {
        FString Label;
        EAct Act;
        FString Mesh;       // sculpt that identifies the subject
        int32 Arg=0;        // neighbour, shop kart or bus stop
        double Turn=35.;    // lens position, degrees round from the subject's nose
        double Drop=10.;    // and degrees above it
        double Margin=1.15;
        bool bPlayerView=false; // the real camera with the HUD on
    };
    static TArray<FTake> Takes;
    static struct
    {
        TWeakObjectPtr<ACameraActor> Lens;
        FVector Was=FVector::ZeroVector;
        double Clock=0., Moving=0., Still=0., Hold=0.;
        int32 Index=0, Stage=0;
        bool bStaged=false, bNear=false;
    } Reel;

    if (Takes.IsEmpty())
    {
        static const TCHAR* const People[]={TEXT("slice"),TEXT("carmen"),TEXT("amina"),TEXT("dev"),TEXT("zuzu"),TEXT("murray"),
            TEXT("dot"),TEXT("ellis"),TEXT("stavros"),TEXT("bea"),TEXT("nico"),TEXT("kofi")};
        static_assert(UE_ARRAY_COUNT(People)==SnazStreetPeople::Looks);
        for (int32 I=0; I<int32(UE_ARRAY_COUNT(People)); ++I)
        {
            const FString Id=People[I], Mesh=Id+TEXT("/body");
            Takes.Add({Id+TEXT("-walk"),Stroll,Mesh,I,38.});
            Takes.Add({Id+TEXT("-side"),Stroll,Mesh,I,90.,4.});
            Takes.Add({Id+TEXT("-rest"),Rest,Mesh,I,25.});
            Takes.Add({Id+TEXT("-wave"),Hello,Mesh,I,20.});
            Takes.Add({Id+TEXT("-bubble"),Hello,Mesh,I,0.,0.,1.,true});
            // Zoomed right in, and she walks up to them while they talk.
            Takes.Add({Id+TEXT("-close"),Hello,Mesh,I,0.,0.,1.,true});
        }
        for (const TCHAR* Pet : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")})
            Takes.Add({FString(TEXT("hearts-"))+Pet,Hearts,Pet,0,0.,0.,1.,true});
        Takes.Add({TEXT("pole"),Pole,TEXT("prop/m14-pole"),0,28.,8.});
        for (const TCHAR* Car : {TEXT("sedan"),TEXT("suv"),TEXT("hatch"),TEXT("limo"),TEXT("bus"),TEXT("prius"),TEXT("amg"),TEXT("combine")})
            Takes.Add({FString(TEXT("traffic-"))+Car,Traffic,FString(TEXT("car/"))+Car,0,52.,12.});
        Takes.Add({TEXT("getaway"),Getaway,TEXT("car/"),0,40.,18.});
        Takes.Add({TEXT("getaway-view"),Getaway,TEXT("car/"),0,0.,0.,1.,true});
        Takes.Add({TEXT("chase"),Chase,TEXT("car/police-0"),0,35.,14.});
        Takes.Add({TEXT("chase-view"),Chase,TEXT("car/police-0"),0,0.,0.,1.,true});
        Takes.Add({TEXT("transit"),Transit,TEXT("car/bus-0"),0,48.,16.});
        Takes.Add({TEXT("transit-view"),Transit,TEXT("car/bus-0"),0,0.,0.,1.,true});
        for (int32 I=0; I<3; ++I)
        {
            const FString Id=I==0 ? TEXT("prius") : I==1 ? TEXT("amg") : TEXT("combine"), Mesh=TEXT("car/")+Id+TEXT("-0");
            Takes.Add({TEXT("kart-")+Id,Kart,Mesh,I,38.,16.});
            Takes.Add({TEXT("kart-")+Id+TEXT("-side"),Kart,Mesh,I,90.,5.});
            Takes.Add({TEXT("kart-")+Id+TEXT("-over"),Kart,Mesh,I,150.,38.});
            Takes.Add({TEXT("kart-")+Id+TEXT("-view"),Kart,Mesh,I,0.,0.,1.,true});
        }
        Takes.Add({TEXT("rob-walk"),Rob,TEXT("rob/body"),0,38.});
        Takes.Add({TEXT("rob-side"),Rob,TEXT("rob/body"),0,90.,4.});
        Takes.Add({TEXT("rob-build"),Rob,TEXT("rob/body"),1,38.});
        Takes.Add({TEXT("rob-view"),Rob,TEXT("rob/body"),0,0.,0.,1.,true});
        TArray<FString> Wanted;
        StreetLabels.ParseIntoArray(Wanted,TEXT(","));
        // A label also selects everything it begins: "kart" or "zuzu".
        if (!Wanted.IsEmpty())
            Takes.RemoveAll([&](const FTake& T){return !Wanted.ContainsByPredicate([&](const FString& W){return T.Label==W || T.Label.StartsWith(W+TEXT("-"));});});
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
        City->Progress=DateStep=DateTotal;
        for (const auto& Spot : City->Places) Visited.Add(Spot.Id);
    }
    if (Reel.Index>=Takes.Num()) return EndCapture(nullptr);
    const FTake& T=Takes[Reel.Index];
    auto Next=[&]()
    {
        ++Reel.Index;
        Reel.bStaged=false;
    };
    auto Skip=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Display,TEXT("SnazStreetStudio skipped %s: %s"),*T.Label,Reason);
        Next();
    };
    // The nearest visible sculpt whose id starts as asked.
    auto Seek=[&](const FString& Id,FVector Near,double Range)
    {
        TArray<UStaticMesh*> Meshes;
        if (Id.StartsWith(TEXT("car/")) && !Id.EndsWith(TEXT("-0")))
        {
            for (const TCHAR* Stem : {TEXT("sedan"),TEXT("suv"),TEXT("hatch"),TEXT("limo"),TEXT("bus"),TEXT("prius"),TEXT("amg"),TEXT("combine")})
                for (int32 Coat=0; Coat<6; ++Coat)
                    if (const FString Name=FString::Printf(TEXT("car/%s-%d"),Stem,Coat); Name.StartsWith(Id)) Meshes.Add(SnazMesh::Find(FName(*Name)));
        }
        else Meshes.Add(SnazMesh::Find(FName(*Id)));
        UStaticMeshComponent* Best=nullptr;
        for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
        {
            if (It->GetWorld()!=GetWorld() || !It->IsRegistered() || !It->IsVisible() || !It->GetStaticMesh() || !Meshes.Contains(It->GetStaticMesh())) continue;
            const double Gap=FVector::Dist2D(It->GetComponentLocation(),Near);
            if (Gap<Range) { Range=Gap; Best=*It; }
        }
        return Best;
    };
    auto Span=[](const USceneComponent* Figure)
    {
        FBox Box(ForceInit);
        TArray<USceneComponent*> Joints;
        Figure->GetChildrenComponents(true,Joints);
        Joints.Add(const_cast<USceneComponent*>(Figure));
        for (const auto* Joint : Joints)
            if (const auto* Mesh=Cast<UStaticMeshComponent>(Joint); Mesh && Mesh->GetStaticMesh() && Mesh->IsVisible() && !Mesh->bHiddenInGame)
                Box+=Mesh->Bounds.GetBox();
        return Box;
    };
    // Cars look down +X and people down -X. Follow the subject every frame,
    // so the picture has settled by the time it is taken.
    auto Track=[&](const USceneComponent* Subject,bool bCar)
    {
        FBox Box=Span(Subject);
        if (!Box.IsValid) return false;
        if (T.Act==Kart)
            for (const auto& Rig : City->Rigs) if (Rig.Kind==TEXT("hero")) Box+=Span(Rig.Base);
        int32 W=0,H=0;
        GetViewportSize(W,H);
        const double Aspect=H>0 ? double(W)/H : 16./9., Girth=FMath::Max(Box.GetSize().X,Box.GetSize().Y);
        const FRotator Angle(-T.Drop,Subject->GetComponentRotation().Yaw+(bCar?180.:0.)+T.Turn,0.);
        if (!Reel.Lens.IsValid())
        {
            Reel.Lens=GetWorld()->SpawnActor<ACameraActor>();
            auto* Camera=Reel.Lens->GetCameraComponent();
            Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
            Camera->SetConstraintAspectRatio(false);
            Camera->bAutoCalculateOrthoPlanes=false;
            Camera->bUpdateOrthoPlanes=false;
            Camera->OrthoNearClipPlane=1.f;
            Camera->OrthoFarClipPlane=30000.f;
            Camera->PostProcessSettings=Builder->Camera->PostProcessSettings;
        }
        Reel.Lens->GetCameraComponent()->OrthoWidth=T.Margin*FMath::Max((Box.GetSize().Z+.25*Girth)*Aspect,1.1*Girth);
        Reel.Lens->SetActorLocationAndRotation(Box.GetCenter()-Angle.Vector()*(Girth*.75+30.),Angle);
        SetViewTarget(Reel.Lens.Get());
        if (GetHUD()) GetHUD()->bShowHUD=false;
        return true;
    };
    auto Snap=[&]()
    {
        Shot(*T.Label,0.f);
        RequestFrame(); // This very pose, not the next one.
        Next();
    };
    const FVector Yard(-6075,-2800,0); // open ground on Staten Island

    if (!Reel.bStaged)
    {
        HiddenPrimitiveComponents.Reset();
        SetViewTarget(Builder);
        if (GetHUD()) GetHUD()->bShowHUD=true;
        // Neighbours say hello once in a while, so one hello serves two takes.
        if (T.Act==Hello && Reel.Index>0 && Takes[Reel.Index-1].Act==Hello && Takes[Reel.Index-1].Arg==T.Arg &&
            FSnazStreetPeople::Speaking(*City))
        {
            Reel.Clock=0.;
            Reel.Hold=.6;
            Reel.Stage=1;
            Reel.bStaged=true;
            return;
        }
        City->bHidePassenger=false;
        if (Reel.bNear) Builder->Zoom(-5.9f);
        Reel.bNear=false;
        Builder->CancelMove();
        Builder->bHandbrake=false;
        if (Home.Active() && T.Act!=Rob) Home.Leave(*this);
        if (Street.Stolen() && T.Act!=Chase) Action(TEXT("StreetUse"));
        if (Street.OnBus()) Action(TEXT("StreetUse"));
        if (Shop.IsDriving()) Action(TEXT("ShopRide"));
        if (Screen!=TEXT("Play")) Action(TEXT("Close"));
        Reel.Clock=Reel.Moving=Reel.Still=Reel.Hold=0.;
        Reel.Stage=0;
        Reel.Was=FVector::ZeroVector;
        Reel.bStaged=true;
        switch (T.Act)
        {
        case Stroll: case Rest: case Hello: case Hearts:
        {
            // The walk where this neighbour waits longest, seen from across
            // the pavement: close enough to be alive, too far to be greeted.
            const SnazStreetPeople::FWalk* Walk=nullptr;
            for (const auto& Row : SnazStreetPeople::Walks)
                if (Row.Look==T.Arg && (!Walk || Row.Wait>Walk->Wait)) Walk=&Row;
            const FVector Middle(-100.*Walk->Stop.South,100.*Walk->Stop.East,0.);
            const double Back=Builder->Camera->GetComponentRotation().Yaw+180.;
            FVector Spot=Middle;
            for (double Bend : {0.,40.,-40.,80.,-80.,120.,-120.,180.})
                if (const FVector P=Middle+FRotator(0,Back+Bend,0).Vector()*430.; Builder->PetCanStand(P) && City->IsLand(P)) { Spot=P; break; }
            City->bHidePassenger=T.Act==Stroll || T.Act==Rest;
            Builder->TeleportToSpot(Spot);
            break;
        }
        case Pole:
            Builder->TeleportToSpot(FSnazStreet::BusPosition(T.Arg));
            City->bHidePassenger=true;
            break;
        case Traffic:
            Builder->TeleportToSpot(FSnazStreet::BusPosition(0));
            City->bHidePassenger=true;
            break;
        case Getaway: case Chase:
            if (!Street.Stolen())
            {
                Builder->TeleportToSpot(Street.NearestCar());
                Action(TEXT("StreetUse"));
                if (!Street.Stolen()) return Skip(TEXT("no car to take"));
                Builder->TeleportToSpot(Yard);
            }
            break;
        case Transit:
            Builder->TeleportToSpot(FSnazStreet::BusPosition(0));
            Action(TEXT("StreetUse"));
            Action(TEXT("BusRide"),2);
            if (!Street.OnBus()) return Skip(TEXT("the M14 did not come"));
            break;
        case Kart:
            Builder->TeleportToSpot(Yard);
            Builder->SetActorRotation(FRotator::ZeroRotator);
            Shop.Restore(FString::Printf(TEXT("v1:500:448:0:%d"),T.Arg+1));
            Action(TEXT("ShopRide"));
            if (!Shop.IsDriving()) return Skip(TEXT("the kart would not start"));
            break;
        case Rob:
            if (!Home.Active())
            {
                Builder->TeleportToSpot(City->FindPlace(TEXT("lot"))->Position);
                Refresh();
                Action(TEXT("Join"));
                if (!Home.Active()) return Skip(TEXT("Rob could not join"));
            }
            break;
        }
        return;
    }
    Reel.Clock+=Dt;
    const FVector Here=Builder->GetActorLocation();
    switch (T.Act)
    {
    case Stroll: case Rest: case Hello:
    {
        auto* Body=Seek(T.Mesh,Here,1500.);
        const auto* Root=Body ? Body->GetAttachParent() : nullptr;
        if (!Root)
        {
            if (Reel.Clock>14.) return Skip(TEXT("nobody walked past"));
            return;
        }
        const FVector At=Root->GetComponentLocation(), Travel=At-Reel.Was;
        const bool bMoving=Travel.Size2D()>.4 && Travel.Size2D()<60.;
        Reel.Was=At;
        Reel.Moving=bMoving ? Reel.Moving+Dt : 0.;
        Reel.Still=bMoving ? 0. : Reel.Still+Dt;
        const FVector Nose=-Root->GetForwardVector();
        if (T.Act==Hello)
        {
            const auto* Said=FSnazStreetPeople::Speaking(*City);
            if (Reel.Stage==0)
            {
                // Step into their path, where they can see her.
                const FVector Ahead=Builder->Camera->GetForwardVector().GetSafeNormal2D();
                FVector Side=Nose;
                for (double Bend : {0.,50.,-50.,95.,-95.,140.,-140.,180.})
                {
                    Side=FRotator(0,Bend,0).RotateVector(Nose);
                    // Nobody is drawn between the camera and Snazzica.
                    if (FVector::DotProduct(Side,Ahead)<.15 && Builder->PetCanStand(At+Side*172.)) break;
                }
                Builder->TeleportToSpot(At+Side*172.);
                Builder->SetActorRotation(FRotator(0,(-Side).Rotation().Yaw,0));
                Reel.Stage=1;
                return;
            }
            if (T.bPlayerView ? false : !Track(Root,false)) return Skip(TEXT("no figure here"));
            if (Said && T.Label.EndsWith(TEXT("-close")) && Reel.Stage==1)
            {
                Builder->TeleportToSpot(At+(Here-At).GetSafeNormal2D()*75.);
                Builder->Zoom(5.9f);
                Reel.bNear=true;
                Reel.Hold=-.9; // the lens takes a moment to get there
                Reel.Stage=2;
            }
            if (Said && Said->Alpha>.95f) Reel.Hold+=Dt;
            if (Reel.Hold>.9) return Snap();
            if (Reel.Clock>9.) return Skip(TEXT("no hello"));
            return;
        }
        if (!Track(Root,false)) return Skip(TEXT("no figure here"));
        if (T.Act==Rest)
        {
            if (Reel.Still>1.7) return Snap();
            if (Reel.Clock>24.) return Skip(TEXT("never stood still"));
            return;
        }
        if (Reel.Moving>.5)
        {
            const FString Id=T.Mesh.LeftChop(5);
            const auto* Leg=Seek(Id+TEXT("/legL"),At,60.);
            const auto* Arm=Seek(Id+TEXT("/armL"),At,60.);
            const double Swing=Leg ? -Leg->GetRelativeRotation().Pitch : 0.;
            if (FMath::Abs(Swing)>13. || Reel.Moving>3.)
            {
                UE_LOG(LogTemp,Display,TEXT("SnazStreetStudio %s: nose along travel %.2f, left leg %.0f forward, left arm %.0f forward"),
                    *T.Label,FVector::DotProduct(Nose,Travel.GetSafeNormal2D()),Swing,Arm ? -Arm->GetRelativeRotation().Pitch : 0.);
                return Snap();
            }
        }
        if (Reel.Clock>14.) return Skip(TEXT("never walked"));
        return;
    }
    case Hearts:
    {
        const auto* Body=Seek(TEXT("slice/body"),Here,1500.);
        if (Body && City->Pets && City->Pets->Following(*T.Mesh))
        {
            const FVector At=Body->GetAttachParent()->GetComponentLocation();
            City->Pets->Stage(*T.Mesh,At+FVector(0,0,-1.8)+FRotator(0,Body->GetComponentRotation().Yaw+90.,0).Vector()*62.,0.);
        }
        // Everybody else keeps back, so these hearts can only be for this pet.
        // The last ones have to fade first.
        for (const TCHAR* Other : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")})
            if (City->Pets && T.Mesh!=Other) City->Pets->Stage(Other,Builder->GetActorLocation(),0.);
        const auto* Said=FSnazStreetPeople::Speaking(*City);
        if (!Said || Said->Hearts<=0.f) Reel.Stage=1;
        if (Reel.Stage && Said && Said->Hearts>.3f && Said->Hearts<.8f) { City->Pets->Release(); return Snap(); }
        if (Reel.Clock>24.) { City->Pets->Release(); return Skip(TEXT("no hearts")); }
        return;
    }
    case Traffic:
    {
        auto* Body=Seek(T.Mesh,Here,2400.);
        if (Body && Track(Body,true)) Reel.Hold+=Dt;
        if (Reel.Hold>.4)
        {
            // Tyres on the tarmac, whatever the size of the wheel.
            double Low=1.e9;
            for (const USceneComponent* Wheel : Body->GetAttachChildren())
                if (const auto* Mesh=Cast<UStaticMeshComponent>(Wheel); Mesh && Mesh->GetStaticMesh())
                    Low=FMath::Min(Low,Mesh->GetComponentLocation().Z+Mesh->GetStaticMesh()->GetBoundingBox().Min.Z);
            UE_LOG(LogTemp,Display,TEXT("SnazStreetStudio %s: %d wheels, lowest point %.1f cm"),*T.Label,Body->GetNumChildrenComponents(),Low);
            return Snap();
        }
        // Not on this block. Try the next stop along the M14.
        if (!Body && Reel.Clock>.6*(Reel.Stage+1))
        {
            if (++Reel.Stage>=FSnazStreet::BusCount()) return Skip(TEXT("not on the road tonight"));
            Builder->TeleportToSpot(FSnazStreet::BusPosition(Reel.Stage));
        }
        return;
    }
    case Pole:
        if (const auto* Sign=Seek(T.Mesh,Here,900.); Sign && Track(Sign,true)) Reel.Hold+=Dt;
        if (Reel.Hold>.4) return Snap();
        if (Reel.Clock>4.) return Skip(TEXT("no sign"));
        return;
    case Getaway: case Transit: case Kart:
        // A steady left turn round the yard shows the front wheels working.
        if (T.Act!=Transit)
        {
            const double Way=FMath::DegreesToRadians(Reel.Clock*75.);
            Builder->SetMoveInput(FVector2D(FMath::Sin(Way),FMath::Cos(Way)),0.f,false);
        }
        if (Reel.Clock>.9 && !T.bPlayerView)
        {
            const auto* Body=Seek(T.Mesh,Here,120.);
            if (!Body || !Track(Body,true)) return Skip(TEXT("no vehicle here"));
        }
        if (Reel.Clock>1.5) return Snap();
        return;
    case Chase:
    {
        const double Way=FMath::DegreesToRadians(Reel.Clock*48.);
        Builder->SetMoveInput(FVector2D(FMath::Sin(Way),FMath::Cos(Way)),0.f,false);
        auto* Body=Seek(T.Mesh,Here,1600.);
        if (Body && Reel.Clock>4. && (T.bPlayerView || Track(Body,true))) Reel.Hold+=Dt;
        else Reel.Hold=0.;
        if (Reel.Hold>.4) return Snap();
        if (Reel.Clock>22.) return Skip(TEXT("no police"));
        return;
    }
    case Rob:
    {
        const auto* Body=Seek(T.Mesh,Home.Feet,60.);
        if (!Body) return Skip(TEXT("no figure here"));
        if (T.Arg==0)
        {
            // Pace the lot. The last step before the picture is mid-stride.
            Home.Walk(*this,FVector2D(FMath::Fmod(Reel.Clock,4.)<2. ? 1. : -1.,.2),FMath::Clamp(Dt,.001f,.1f));
            const auto* Leg=Seek(TEXT("rob/legL"),Home.Feet,60.);
            if (Reel.Clock>.8 && Leg && FMath::Abs(Leg->GetRelativeRotation().Pitch)>20.) Reel.Stage=1;
        }
        else if (Reel.Clock>.8 && Reel.Stage==0)
        {
            if (!Home.Edit(*this,false)) return Skip(TEXT("nowhere to build"));
            Reel.Hold=Reel.Clock;
            Reel.Stage=2;
        }
        else if (Reel.Stage==2 && Reel.Clock>Reel.Hold+.14) Reel.Stage=1;
        if (!T.bPlayerView && !Track(Body->GetAttachParent(),false)) return Skip(TEXT("no figure here"));
        if (Reel.Stage==1) return Snap();
        if (Reel.Clock>8.) return Skip(TEXT("Rob stood about"));
        return;
    }
    default: return Skip(TEXT("unknown take"));
    }
}
