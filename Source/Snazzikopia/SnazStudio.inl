// -SnazCapture -SnazStudio[=label,label] writes one named still for every
// performer, place and moment, taken in the running game for art review.
// Anything this build cannot stage is logged and skipped. Besides the names
// in the list below it takes, in any order and as often as you like:
//   spot:<north cm>:<east cm>:<width cm>[:<quarter turns of the view>[:<cm above ground>]]
//   view:<north cm>:<east cm>:<width cm>[:<quarter turns of the view>]
//                                          the same through the player's own camera
//   ride:<number>[:<view, 0 or 1>]         on one of the Coney rides
//   talk:<stop>:<page>[:<step>]            a later page of a talk, on that step of the date
//   kit:<kit or block id>                  built on the empty lot
//   shelf:<category>[:<page>]              a page of the catalogue
//   chat-<stop>, wide-<stop>               a talk or a look at any place
// Any of them may end in @<seconds> to wait that long before the picture.
FString StudioLabels;
if (FParse::Param(FCommandLine::Get(),TEXT("SnazStudio")) ||
    FParse::Value(FCommandLine::Get(),TEXT("SnazStudio="),StudioLabels,false))
{
    struct FStudioShot
    {
        FString Label;
        FName Stop;
        // Where the performer stands at the start, from the stop's marker. In
        // a chat, battle or wide view it is where Snazzica stops instead, and
        // on a walk where she is going.
        FVector Mark=FVector::ZeroVector;
        enum EKind { Portrait, Wide, Passerby, Rob, Follow, Idle, Battle, Assist,
            Trot, Gather, Chat, Petting, Outfit, Act, Concert, Spot, View, Ride, Kit, Shelf } Kind=Portrait;
        // Seconds into the scene, or the item on the outfit rail.
        float Cue=0.f;
        // How much street a spot shows, or the page of a shelf.
        double Width=0.;
        int32 Quarter=0;
        // The performer in Studio.Cast, or what a kit or shelf shot is of.
        int32 Figure=INDEX_NONE;
        FString Subject;
        // The step of the date it happens on. Otherwise she has finished it.
        int32 Step=INDEX_NONE;
    };
    static TArray<FStudioShot> Shots={
        {TEXT("hero"),TEXT("home")},
        {TEXT("fleur"),TEXT("home"),{-15,-115,0}},
        {TEXT("molly"),TEXT("home"),{34,100,0}},
        {TEXT("ada"),TEXT("coney"),{20,117,0}},
        {TEXT("spook"),TEXT("golf"),{8,118,0}},
        {TEXT("rave"),TEXT("bowery"),{27,116,0}},
        {TEXT("abra"),TEXT("magic"),{27,116,0}},
        {TEXT("beetel"),TEXT("jim"),{27,116,0}},
        {TEXT("basq"),TEXT("shed"),{27,116,0}},
        {TEXT("boaty"),TEXT("picnic"),{27,116,0}},
        {TEXT("doc"),TEXT("firehouse"),{27,116,0}},
        {TEXT("obsidian"),TEXT("sideshow"),{552,0,69}},
        {TEXT("band-irving"),TEXT("irving"),{451,-204,68}},
        {TEXT("band-townhall"),TEXT("townhall"),{535,0,68}},
        {TEXT("band-bowery"),TEXT("bowery"),{451,204,68}},
        {TEXT("band-lpr"),TEXT("lpr"),{451,-204,68}},
        {TEXT("band-terminal5"),TEXT("terminal5"),{535,0,68}},
        {TEXT("band-carnegie"),TEXT("carnegie"),{451,204,68}},
        {TEXT("rob"),TEXT("lot"),FVector::ZeroVector,FStudioShot::Rob},
        {TEXT("walker-1"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Passerby},
        {TEXT("walker-2"),TEXT("coney"),FVector::ZeroVector,FStudioShot::Passerby},
        {TEXT("walker-3"),TEXT("irving"),FVector::ZeroVector,FStudioShot::Passerby},
        {TEXT("home"),TEXT("home"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("brandy"),TEXT("brandy"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("bowery"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("coney"),TEXT("coney"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("luna"),TEXT("luna"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("lot"),TEXT("lot"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("park"),TEXT("park"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("golf"),TEXT("golf"),FVector::ZeroVector,FStudioShot::Wide},
        {TEXT("follow"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Follow},
        {TEXT("idle"),TEXT("home"),FVector::ZeroVector,FStudioShot::Idle},
        {TEXT("battle"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Battle},
        {TEXT("assist"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Assist},
        {TEXT("gather"),TEXT("brandy"),FVector::ZeroVector,FStudioShot::Gather,2.8f},
        {TEXT("gather-later"),TEXT("lot"),FVector::ZeroVector,FStudioShot::Gather,13.f},
        {TEXT("trot"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Trot,2.2f},
        {TEXT("trot-later"),TEXT("townhall"),FVector::ZeroVector,FStudioShot::Trot,4.f},
        {TEXT("chat-home"),TEXT("home"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-magic"),TEXT("magic"),FVector::ZeroVector,FStudioShot::Chat,2.f},
        {TEXT("chat-jim"),TEXT("jim"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-shed"),TEXT("shed"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-picnic"),TEXT("picnic"),FVector::ZeroVector,FStudioShot::Chat,2.f},
        {TEXT("chat-golf"),TEXT("golf"),FVector::ZeroVector,FStudioShot::Chat,1.8f},
        {TEXT("petting"),TEXT("coney"),FVector::ZeroVector,FStudioShot::Petting},
        {TEXT("petting-out"),TEXT("lot"),FVector::ZeroVector,FStudioShot::Petting},
        {TEXT("concert-irving"),TEXT("irving"),FVector::ZeroVector,FStudioShot::Concert,2.3f},
        {TEXT("concert-townhall"),TEXT("townhall"),FVector::ZeroVector,FStudioShot::Concert,2.7f},
        {TEXT("concert-bowery"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Concert,2.4f},
        {TEXT("concert-lpr"),TEXT("lpr"),FVector::ZeroVector,FStudioShot::Concert,2.5f},
        {TEXT("concert-terminal5"),TEXT("terminal5"),FVector::ZeroVector,FStudioShot::Concert,2.2f},
        {TEXT("concert-carnegie"),TEXT("carnegie"),FVector::ZeroVector,FStudioShot::Concert,2.6f},
        {TEXT("act-pearls"),TEXT("sideshow"),FVector::ZeroVector,FStudioShot::Act,3.4f},
        {TEXT("act-spin"),TEXT("sideshow"),FVector::ZeroVector,FStudioShot::Act,11.f},
        {TEXT("act-ascent"),TEXT("sideshow"),FVector::ZeroVector,FStudioShot::Act,17.6f},
        {TEXT("snow-day"),TEXT("home"),FVector::ZeroVector,FStudioShot::Outfit,0.f},
        {TEXT("encore"),TEXT("home"),FVector::ZeroVector,FStudioShot::Outfit,1.f},
        {TEXT("gala"),TEXT("home"),FVector::ZeroVector,FStudioShot::Outfit,2.f},
        {TEXT("duel-magic"),TEXT("magic"),FVector::ZeroVector,FStudioShot::Battle},
        {TEXT("duel-jim"),TEXT("jim"),FVector::ZeroVector,FStudioShot::Battle},
        {TEXT("duel-shed"),TEXT("shed"),FVector::ZeroVector,FStudioShot::Battle},
        {TEXT("duel-picnic"),TEXT("picnic"),FVector::ZeroVector,FStudioShot::Battle},
        {TEXT("duel-firehouse"),TEXT("firehouse"),FVector::ZeroVector,FStudioShot::Battle},
        {TEXT("chat-brandy"),TEXT("brandy"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-bowery"),TEXT("bowery"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-coney"),TEXT("coney"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        // The same conversation, on the line that cuts to her crooked smile.
        {TEXT("chat-ada"),TEXT("coney"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-firehouse"),TEXT("firehouse"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-lot"),TEXT("lot"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-irving"),TEXT("irving"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-townhall"),TEXT("townhall"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-lpr"),TEXT("lpr"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-terminal5"),TEXT("terminal5"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        {TEXT("chat-carnegie"),TEXT("carnegie"),FVector::ZeroVector,FStudioShot::Chat,1.6f},
        // Players stop short of the marker, from whichever way they came.
        {TEXT("walk-jim"),TEXT("jim"),{0,-250,0},FStudioShot::Chat,1.6f},
        {TEXT("walk-jim-north"),TEXT("jim"),{-200,-200,0},FStudioShot::Chat,1.6f},
        {TEXT("walk-bowery"),TEXT("bowery"),{-120,0,0},FStudioShot::Battle},
        {TEXT("walk-bowery-west"),TEXT("bowery"),{-250,-50,0},FStudioShot::Battle},
        {TEXT("walk-lpr"),TEXT("lpr"),{-150,-100,0},FStudioShot::Chat,1.6f},
        {TEXT("walk-carnegie"),TEXT("carnegie"),{-200,-100,0},FStudioShot::Chat,1.6f},
        {TEXT("behind-beetle"),TEXT("jim"),{255,-420,0},FStudioShot::Wide},
        // The city itself. A spot's mark counts from the middle of the map.
        {TEXT("reveal"),TEXT("home"),{1200,300,0},FStudioShot::Spot,.6f,17000.},
        {TEXT("harbour"),TEXT("home"),{-2750,-300,0},FStudioShot::Spot,.6f,3600.},
        {TEXT("angels"),TEXT("park"),{5470,-1020,0},FStudioShot::Spot,.6f,1500.},
        {TEXT("tracks"),TEXT("park"),{-120,1450,0},FStudioShot::Trot,2.9f,1100.}
    };
    static struct
    {
        TArray<TWeakObjectPtr<USceneComponent>> Cast;
        TWeakObjectPtr<ACameraActor> Lens;
        int32 Index=0;
        float Wait=-1.f; // simulated seconds until the current scene is ready
        float Patience=0.f; // left for a pet to answer or stand still
        float Still=0.f;
        FVector At=FVector::ZeroVector;
        double Facing=0.;
        int32 Turned=0; // quarter turns to give back
    } Studio;

    if (Studio.Cast.IsEmpty())
        for (int32 I=0; I<Shots.Num(); ++I) Shots[I].Figure=I;

    // The city parents every performer to its root. Each has several joints,
    // so the nearest such figure to an opening mark is the one we want.
    TArray<USceneComponent*> Figures;
    for (USceneComponent* Child : City->GetRootComponent()->GetAttachChildren())
    {
        TArray<USceneComponent*> Joints;
        if (Child) Child->GetChildrenComponents(true,Joints);
        if (Joints.Num()>=3) Figures.Add(Child);
    }
    auto Nearest=[&](FVector Mark,double Range)
    {
        USceneComponent* Best=nullptr;
        for (auto* Figure : Figures)
        {
            const double Gap=FVector::Dist2D(Figure->GetComponentLocation(),Mark);
            if (Gap<Range) { Range=Gap; Best=Figure; }
        }
        return Best;
    };
    auto Bounds=[](const USceneComponent* Figure)
    {
        FBox Box(ForceInit);
        TArray<USceneComponent*> Joints;
        Figure->GetChildrenComponents(true,Joints);
        for (const auto* Joint : Joints)
            if (const auto* Mesh=Cast<UPrimitiveComponent>(Joint); Mesh && Mesh->IsVisible() && !Mesh->bHiddenInGame)
                Box+=Mesh->Bounds.GetBox();
        return Box;
    };
    auto Mount=[&]()
    {
        if (Studio.Lens.IsValid()) return Studio.Lens->GetCameraComponent();
        Studio.Lens=GetWorld()->SpawnActor<ACameraActor>();
        auto* Camera=Studio.Lens->GetCameraComponent();
        Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
        Camera->SetConstraintAspectRatio(false);
        Camera->bAutoCalculateOrthoPlanes=false;
        Camera->bUpdateOrthoPlanes=false;
        Camera->OrthoNearClipPlane=1.f;
        Camera->OrthoFarClipPlane=30000.f;
        Camera->PostProcessSettings=Builder->Camera->PostProcessSettings;
        return Camera;
    };
    // The player's own angle, much closer than the wheel allows.
    auto Closer=[&](const FVector& Center,double Width,double Back)
    {
        Mount()->OrthoWidth=Width;
        Mount()->SetUseCameraHeightAsViewTarget(true);
        const FRotator Angle=Builder->Camera->GetComponentRotation();
        Studio.Lens->SetActorLocationAndRotation(Center-Angle.Vector()*Back,Angle);
        SetViewTarget(Studio.Lens.Get());
        if (GetHUD()) GetHUD()->bShowHUD=false;
    };
    // A long lens just off the performer's face. It starts right in front of
    // the pose and steps back until the picture rests on the ground, or until
    // something would come between them.
    auto Frame=[&](const USceneComponent* Figure,double Front,double Margin)
    {
        const FBox Box=Figure?Bounds(Figure):FBox(ForceInit);
        if (!Box.IsValid) return false;
        int32 W=0,H=0;
        GetViewportSize(W,H);
        const double Aspect=H>0?double(W)/H:16./9.;
        const FVector Size=Box.GetSize();
        const double Girth=FMath::Max(Size.X,Size.Y);
        const FRotator Angle(-11.,Figure->GetComponentRotation().Yaw+(Front<0.?0.:180.)+26.,0.);
        const double Width=Margin*FMath::Max((Size.Z+.2*Girth)*Aspect,Girth);
        const FVector Feet(Box.GetCenter().X,Box.GetCenter().Y,Figure->GetComponentLocation().Z);
        const double Distance=City->StandBack({Box.GetCenter(),Angle,Width,Width/Aspect,Feet,Feet},Girth*.72+8.,{});
        Mount()->OrthoWidth=Width;
        Mount()->SetUseCameraHeightAsViewTarget(false);
        Studio.Lens->SetActorLocationAndRotation(Box.GetCenter()-Angle.Vector()*Distance,Angle);
        SetViewTarget(Studio.Lens.Get());
        if (GetHUD()) GetHUD()->bShowHUD=false;
        return true;
    };
    // Four friends come after the hero in the list above. They crowd around
    // her at every stop, so keep them, and Spookerton's travelling body, out
    // of everybody else's portrait.
    auto Alone=[&](const USceneComponent* Subject)
    {
        TArray<USceneComponent*> Extras;
        for (int32 Pet=1; Pet<=4; ++Pet)
            if (const auto* Friend=Studio.Cast[Pet].Get(); Friend && Friend!=Subject)
            {
                TArray<USceneComponent*> Joints;
                Friend->GetChildrenComponents(true,Joints);
                Extras.Append(Joints);
            }
        for (USceneComponent* Child : City->GetRootComponent()->GetAttachChildren())
            if (Child && Child->IsA<UProceduralMeshComponent>() && Child->Bounds.SphereRadius<400.) Extras.Add(Child);
        for (auto* Extra : Extras)
            if (auto* Mesh=Cast<UPrimitiveComponent>(Extra)) HiddenPrimitiveComponents.Add(Mesh);
    };
    auto Gather=[&](FName Stop)
    {
        // Leave the last scene behind, whatever state it finished in.
        HiddenPrimitiveComponents.Reset();
        if (Screen==TEXT("Battle")) this->Battle.AutoFinish();
        if (Home.Active()) Home.Leave(*this);
        if (Park.Active()) Park.Stop();
        if (Screen!=TEXT("Play")) Action(TEXT("Close"));
        if (Shop.Outfit()!=INDEX_NONE)
        {
            Action(TEXT("ShopTravel"),1);
            Action(TEXT("ShopOff"));
        }
        for (int32 I=0; I<64 && Builder->Count; ++I) Builder->Undo();
        Builder->SetBuilding(false);
        if (Studio.Turned) Builder->RotateView(-Studio.Turned);
        Studio.Turned=0;
        Builder->Zoom(FMath::Loge(2400./Builder->ViewWidth())/FMath::Loge(.84));
        SetViewTarget(Builder);
        City->EndCloseUp();
        if (GetHUD()) GetHUD()->bShowHUD=true;
        City->bHidePassenger=false;
        Builder->TeleportToSpot(City->FindPlace(Stop)->Position);
        Builder->SetActorRotation(FRotator(0,135,0));
        Refresh();
    };
    auto Skip=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Display,TEXT("SnazStudio skipped %s: %s"),*Shots[Studio.Index].Label,Reason);
        ++Studio.Index;
        Studio.Wait=-1.f;
    };

    if (Studio.Cast.IsEmpty())
    {
        for (const auto& S : Shots)
        {
            const auto* Spot=City->FindPlace(S.Stop);
            auto* Figure=Spot && S.Kind==FStudioShot::Portrait?Nearest(Spot->Position+S.Mark,200.):nullptr;
            // Fleur has already set off with the letter, so allow some room
            // but never count one figure twice.
            Figures.Remove(Figure);
            Studio.Cast.Add(Figure);
        }
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
        // The evening after the date, with every friend already made.
        City->Progress=DateStep=DateTotal;
        for (const auto& Spot : City->Places) Visited.Add(Spot.Id);

        // Named shots run in the order they were asked for.
        TArray<FString> Wanted;
        StudioLabels.ParseIntoArray(Wanted,TEXT(","));
        TArray<FStudioShot> Order;
        for (const FString& Label : Wanted)
        {
            FString Name=Label, Seconds;
            Label.Split(TEXT("@"),&Name,&Seconds);
            TArray<FString> Bits;
            Name.ParseIntoArray(Bits,TEXT(":"));
            FStudioShot Next;
            bool bKnown=false;
            if (const auto* Listed=Shots.FindByPredicate([&](const FStudioShot& One){return One.Label==Name;}))
            {
                Next=*Listed;
                bKnown=true;
            }
            else if (Bits.Num()>=3 && Bits[0]==TEXT("spot"))
            {
                Next.Kind=FStudioShot::Spot;
                Next.Stop=TEXT("home");
                Next.Mark=FVector(FCString::Atod(*Bits[1]),FCString::Atod(*Bits[2]),Bits.IsValidIndex(5)?FCString::Atod(*Bits[5]):0.);
                Next.Width=Bits.IsValidIndex(3)?FCString::Atod(*Bits[3]):1500.;
                Next.Quarter=Bits.IsValidIndex(4)?FCString::Atoi(*Bits[4]):0;
                Next.Cue=.6f;
                bKnown=true;
            }
            else if (Bits.Num()>=4 && Bits[0]==TEXT("view"))
            {
                Next.Kind=FStudioShot::View;
                Next.Stop=TEXT("home");
                Next.Mark=FVector(FCString::Atod(*Bits[1]),FCString::Atod(*Bits[2]),0.);
                Next.Width=FCString::Atod(*Bits[3]);
                Next.Quarter=Bits.IsValidIndex(4)?FCString::Atoi(*Bits[4]):0;
                Next.Cue=2.f;
                bKnown=true;
            }
            else if (Bits.Num()>=2 && Bits[0]==TEXT("ride"))
            {
                Next.Kind=FStudioShot::Ride;
                Next.Stop=TEXT("coney");
                Next.Figure=FCString::Atoi(*Bits[1]);
                Next.Quarter=Bits.IsValidIndex(2)?FCString::Atoi(*Bits[2]):0;
                Next.Cue=6.f;
                bKnown=true;
            }
            else if (Bits.Num()>=3 && Bits[0]==TEXT("talk"))
            {
                Next.Kind=FStudioShot::Chat;
                Next.Stop=FName(*Bits[1]);
                Next.Width=FCString::Atod(*Bits[2])-1.;
                Next.Cue=1.6f;
                if (Bits.IsValidIndex(3)) Next.Step=FMath::Clamp(FCString::Atoi(*Bits[3]),0,DateTotal);
                bKnown=City->FindPlace(Next.Stop)!=nullptr;
            }
            else if (Bits.Num()>=2 && (Bits[0]==TEXT("kit") || Bits[0]==TEXT("shelf")))
            {
                Next.Kind=Bits[0]==TEXT("kit")?FStudioShot::Kit:FStudioShot::Shelf;
                Next.Stop=TEXT("lot");
                Next.Subject=Bits[1];
                Next.Width=Bits.IsValidIndex(2)?FCString::Atod(*Bits[2])-1.:0.;
                Next.Cue=.6f;
                bKnown=true;
            }
            else if (Name.StartsWith(TEXT("chat-")) || Name.StartsWith(TEXT("wide-")))
            {
                Next.Kind=Name.StartsWith(TEXT("chat-"))?FStudioShot::Chat:FStudioShot::Wide;
                Next.Stop=FName(*Name.RightChop(5));
                Next.Cue=1.6f;
                bKnown=City->FindPlace(Next.Stop)!=nullptr;
            }
            if (!bKnown)
            {
                UE_LOG(LogTemp,Warning,TEXT("SnazStudio skipped %s: no such shot"),*Label);
                continue;
            }
            Next.Label=Label;
            if (!Seconds.IsEmpty()) Next.Cue=FCString::Atof(*Seconds);
            Order.Add(Next);
        }
        if (!Wanted.IsEmpty()) Shots=MoveTemp(Order);
        return; // the first scene needs a frame of ordinary play before it
    }
    if (Studio.Index>=Shots.Num()) return EndCapture(nullptr);
    const auto& S=Shots[Studio.Index];
    auto Performer=[&]() { return Studio.Cast.IsValidIndex(S.Figure)?Studio.Cast[S.Figure].Get():nullptr; };
    if (Studio.Wait<0.f)
    {
        if (!City->FindPlace(S.Stop)) return Skip(TEXT("no such place"));
        City->Progress=DateStep=S.Step==INDEX_NONE?DateTotal:S.Step;
        // One performance runs through all three of the mermaid's acts.
        if (S.Kind!=FStudioShot::Act || City->ShowTime<0.f || City->ShowTime>S.Cue) Gather(S.Stop);
        Studio.Wait=.4f;
        if (!S.Mark.IsZero() && (S.Kind==FStudioShot::Chat || S.Kind==FStudioShot::Battle || S.Kind==FStudioShot::Wide))
            Builder->TeleportToSpot(City->FindPlace(S.Stop)->Position+S.Mark);
        switch (S.Kind)
        {
        case FStudioShot::Portrait:
            City->bHidePassenger=!S.Mark.IsZero();
            Studio.Patience=4.f;
            Studio.Still=0.f;
            break;
        case FStudioShot::Rob:
            // Arriving closes the note, then the second controller joins.
            Action(TEXT("Join"));
            if (!Home.Active()) return Skip(TEXT("Rob could not join"));
            break;
        case FStudioShot::Passerby:
            City->bHidePassenger=true;
            Studio.Wait=1.5f;
            break;
        case FStudioShot::Follow:
            Builder->SetMoveInput(FVector2D::ZeroVector,0.f,false);
            // Uptown, away from home, where the cats would wait at the tree.
            Builder->MoveTo(City->FindPlace(TEXT("townhall"))->Position);
            Studio.Wait=6.f;
            break;
        case FStudioShot::Idle:
            Studio.Wait=8.f;
            break;
        case FStudioShot::Trot:
            Builder->SetMoveInput(FVector2D::ZeroVector,0.f,false);
            Builder->MoveTo(S.Mark.IsZero()?City->FindPlace(S.Stop==TEXT("bowery")?TEXT("townhall"):TEXT("bowery"))->Position:
                City->FindPlace(S.Stop)->Position+S.Mark);
            Studio.Wait=S.Cue;
            break;
        case FStudioShot::Gather:
        case FStudioShot::Concert:
            Studio.Wait=S.Cue;
            break;
        case FStudioShot::Petting:
            Studio.Patience=14.f;
            break;
        case FStudioShot::Chat:
            Action(TEXT("Talk"));
            if (Screen!=TEXT("Talk")) return Skip(TEXT("nobody to talk to"));
            if (S.Label.StartsWith(TEXT("chat-ada")))
                while (!City->bAdaPortrait && LineIndex<Lines.Num()) Action(TEXT("Next"));
            for (int32 Page=0; Page<FMath::RoundToInt(S.Width) && (Evening.Choosing() || LineIndex<Lines.Num()); ++Page) Action(TEXT("Next"));
            Studio.Wait=S.Cue;
            break;
        case FStudioShot::Outfit:
        {
            const int32 Item=FMath::RoundToInt(S.Cue);
            Shop.Reward(FSnazShop::Price(1,Item));
            Action(TEXT("ShopTravel"),1);
            Action(TEXT("ShopItem"),Item);
            if (Shop.Outfit()!=Item) return Skip(TEXT("the outfit was not sold"));
            Builder->TeleportToSpot(City->FindPlace(S.Stop)->Position);
            Studio.Wait=1.f;
            break;
        }
        case FStudioShot::Act:
            if (City->ShowTime<0.f)
            {
                Action(TEXT("Sideshow"));
                if (!FinishDialogue() || !Park.Active()) return Skip(TEXT("no show tonight"));
            }
            Studio.Wait=.05f;
            break;
        case FStudioShot::Battle:
        case FStudioShot::Assist:
            if (!this->Battle.Begin(this,S.Stop)) return Skip(TEXT("the duel did not start"));
            Studio.Wait=1.2f;
            Studio.Patience=8.f;
            break;
        case FStudioShot::Wide:
            Studio.Wait=FMath::Max(.4f,S.Cue);
            break;
        case FStudioShot::Spot:
            // She stands in the middle for scale, unless it is out at sea.
            Builder->TeleportToSpot(FVector(S.Mark.X,S.Mark.Y,0.));
            City->bHidePassenger=S.Width>4000. || !City->IsLand(S.Mark);
            Studio.Wait=S.Cue;
            // Turn the player's own view, so the right walls step aside.
            Studio.Turned=S.Quarter;
            if (S.Quarter) Builder->RotateView(S.Quarter);
            if (S.Quarter) Studio.Wait+=1.2f;
            break;
        case FStudioShot::View:
            Builder->TeleportToSpot(S.Mark);
            Builder->Zoom(FMath::Loge(S.Width/Builder->ViewWidth())/FMath::Loge(.84));
            Studio.Turned=S.Quarter;
            Builder->RotateView(S.Quarter);
            Studio.Wait=S.Cue;
            break;
        case FStudioShot::Ride:
            if (!City->Attractions.IsValidIndex(S.Figure)) return Skip(TEXT("no such ride"));
            Builder->TeleportToSpot(City->Attractions[S.Figure].Position);
            Park.Start(this,City->Attractions[S.Figure].Kind,S.Figure);
            if (!Park.Active()) return Skip(TEXT("the ride is closed"));
            for (int32 I=0; I<S.Quarter; ++I) Park.View();
            Studio.Wait=S.Cue;
            break;
        case FStudioShot::Kit:
        {
            const auto* Block=City->FindBlock(FName(*S.Subject));
            if (!Block) Block=City->FindBlock(FName(*(TEXT("kit_")+S.Subject)));
            if (!Block) return Skip(TEXT("no such piece"));
            FIntVector Low(0,0,0), High(0,0,0);
            for (const auto& Member : Block->Members)
            {
                Low=FIntVector(FMath::Min(Low.X,Member.Offset.X),FMath::Min(Low.Y,Member.Offset.Y),0);
                High=FIntVector(FMath::Max(High.X,Member.Offset.X),FMath::Max(High.Y,Member.Offset.Y),FMath::Max(High.Z,Member.Offset.Z));
            }
            const FIntPoint Middle((Home.Min().X+Home.Max().X)/2,(Home.Min().Y+Home.Max().Y)/2);
            const FVector Size(High.X-Low.X+1,High.Y-Low.Y+1,High.Z*.5+1.2);
            // A kit with an even number of rows sits half a cell off the middle.
            const FVector Center(Middle.X*100.+(Low.X+High.X)%2*50.,Middle.Y*100.+(Low.Y+High.Y)%2*50.,0.);
            // Beside its south-west corner, out of the way.
            Builder->TeleportToSpot(Center-FVector(Size.X*50.+55.,Size.Y*50.+25.,0.));
            Builder->SetActorRotation(FRotator(0,-20,0));
            FSnazPiece Piece;
            Piece.Id=Block->Id;
            Piece.Cell=FIntVector(Middle.X-(Low.X+High.X)/2,Middle.Y-(Low.Y+High.Y)/2,0);
            if (!Builder->PlaceAt(Piece)) return Skip(TEXT("it does not fit the lot"));
            // The street camera looks north-west and down by 37 degrees.
            const double Across=(Size.X+Size.Y+1.2)*71., Tall=Across*.6+Size.Z*80.;
            Studio.At=Center+FVector(0,0,Size.Z*40.);
            Studio.Facing=1.12*FMath::Max(Across,Tall*16./9.);
            Studio.Wait=S.Cue;
            break;
        }
        case FStudioShot::Shelf:
        {
            Action(TEXT("Catalog"));
            if (Screen!=TEXT("Catalog")) return Skip(TEXT("the shelf did not open"));
            if (FSnazShelf::Find(*City,S.Subject)==INDEX_NONE) return Skip(TEXT("no such shelf"));
            FSnazShelf::Open(*this,S.Subject,FMath::RoundToInt(S.Width));
            Studio.Wait=S.Cue;
            break;
        }
        default:
            break;
        }
        return;
    }
    if ((Studio.Wait=FMath::Max(0.f,Studio.Wait-FMath::Clamp(Dt,0.f,.1f)))>0.f) return;

    float Hold=.35f;
    switch (S.Kind)
    {
    case FStudioShot::Portrait:
        // Ada chases her ball around the boardwalk. Wait until she rests.
        if (const auto* Subject=Performer())
        {
            const FVector At=Subject->GetComponentLocation();
            const double Facing=Subject->GetComponentRotation().Yaw;
            const bool bResting=FVector::Dist2D(At,Studio.At)<1. && FMath::Abs(FMath::FindDeltaAngleDegrees(Facing,Studio.Facing))<1.5;
            Studio.Still=bResting?Studio.Still+Dt:0.f;
            Studio.At=At;
            Studio.Facing=Facing;
            if (Studio.Still<.2f && (Studio.Patience-=Dt)>0.f) return;
        }
        if (!Frame(Performer(),-1.,1.12)) return Skip(TEXT("no figure here"));
        Alone(Performer());
        break;
    case FStudioShot::Rob:
        if (!Frame(Nearest(Home.Feet,60.),-1.,1.12)) return Skip(TEXT("no figure here"));
        break;
    case FStudioShot::Passerby:
    {
        // Pedestrians are built on first sight and walk on. Take the nearest
        // person-sized figure that is not one of the cast.
        USceneComponent* Best=nullptr;
        double Range=2600.;
        for (auto* Figure : Figures)
        {
            const double Gap=FVector::Dist2D(Figure->GetComponentLocation(),Builder->GetActorLocation());
            if (Gap<70. || Gap>=Range || Studio.Cast.Contains(Figure)) continue;
            const FBox Box=Bounds(Figure);
            const FVector Size=Box.IsValid?Box.GetSize():FVector::ZeroVector;
            if (Size.Z<95. || Size.Z>230. || FMath::Max(Size.X,Size.Y)>150.) continue;
            Range=Gap;
            Best=Figure;
        }
        if (!Best || !Frame(Best,1.,1.2)) return Skip(TEXT("nobody walked past"));
        Alone(Best);
        Hold=.12f;
        break;
    }
    case FStudioShot::Follow:
    {
        int32 Trailing=0;
        for (int32 Friend=1; Friend<=4; ++Friend)
            if (const auto* Pet=Studio.Cast[Friend].Get())
                Trailing+=FVector::Dist2D(Pet->GetComponentLocation(),Builder->GetActorLocation())<700.;
        if (!Trailing) return Skip(TEXT("no pets are following"));
        Hold=.05f;
        break;
    }
    case FStudioShot::Trot:
        Closer(Builder->GetActorLocation()+FVector(0,0,50)-Builder->GetActorForwardVector()*95.,S.Width>0.?S.Width:760.,2600.);
        Hold=.04f;
        break;
    case FStudioShot::Gather:
        Closer(Builder->GetActorLocation()+FVector(0,0,62),760.,2600.);
        Hold=.1f;
        break;
    case FStudioShot::Concert:
        Closer(City->FindPlace(S.Stop)->Position+FVector(500,0,165),860.,700.);
        Hold=.1f;
        break;
    case FStudioShot::Spot:
        // Far enough back that no roof in the picture is behind the lens.
        Closer(S.Mark+FVector(0,0,60),S.Width,S.Width<1600.?2600.:5600.+S.Width*.4);
        Mount()->OrthoFarClipPlane=30000.f+S.Width;
        Hold=.1f;
        break;
    case FStudioShot::Kit:
        Closer(Studio.At,Studio.Facing,2600.);
        Hold=.6f;
        break;
    case FStudioShot::Petting:
        // Ada comes over in her own time and asks first.
        if (!City->CanPetAda())
        {
            if ((Studio.Patience-=Dt)<=0.f) return Skip(TEXT("Ada did not ask"));
            return;
        }
        Action(TEXT("PetAda"));
        Closer(City->AdaHead()+FVector(0,0,8),330.,900.);
        Hold=.9f;
        break;
    case FStudioShot::Outfit:
        if (!Frame(Studio.Cast[0].Get(),-1.,1.12)) return Skip(TEXT("no figure here"));
        Alone(Studio.Cast[0].Get());
        break;
    case FStudioShot::Act:
        if (City->ShowTime<0.f) return Skip(TEXT("the show closed early"));
        if (City->ShowTime<S.Cue) return;
        Hold=.05f;
        break;
    case FStudioShot::Battle:
        Hold=.1f;
        break;
    case FStudioShot::Assist:
        // A call made between prompts waits for Snazzica's next turn.
        if (this->Battle.State.Phase!=SnazDuel::EPhase::Assist)
        {
            if ((Studio.Patience-=Dt)<=0.f) return Skip(TEXT("no pet answered"));
            this->Battle.State.Fill(SnazDuel::FullMeter);
            this->Battle.Action(TEXT("BattleAssist"));
            return;
        }
        Hold=.7f;
        break;
    default:
        Hold=.6f;
        break;
    }
    ++Studio.Index;
    Studio.Wait=-1.f;
    Shot(*S.Label.Replace(TEXT(":"),TEXT("_")).Replace(TEXT("@"),TEXT("_at_")),Hold);
    return;
}
