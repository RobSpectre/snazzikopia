// -SnazCapture -SnazScreens[=label,label] writes one still of every panel and
// prompt the HUD can show, over the live game, to check wording and layout.
FString ScreenLabels;
if (FParse::Param(FCommandLine::Get(),TEXT("SnazScreens")) ||
    FParse::Value(FCommandLine::Get(),TEXT("SnazScreens="),ScreenLabels,false))
{
    static const TCHAR* const Panels[]={
        TEXT("walk"),TEXT("map"),TEXT("dex"),TEXT("help"),TEXT("help-pets"),TEXT("pad-help"),TEXT("pad-help-pets"),
        TEXT("talk-fleur"),TEXT("talk-rave"),TEXT("bus"),TEXT("park"),TEXT("handpurse"),TEXT("recent"),TEXT("kits"),TEXT("materials"),
        TEXT("everything"),TEXT("letters"),TEXT("textiles"),TEXT("tile-metal"),TEXT("paint"),TEXT("pad-handpurse"),TEXT("purse-for-two"),TEXT("belt"),
        TEXT("outfits"),TEXT("karts"),TEXT("dex-full"),TEXT("map-full"),TEXT("help-replay"),TEXT("pad-walk"),
        TEXT("booth"),TEXT("talk-ada"),TEXT("talk-spook"),TEXT("last-envelope"),TEXT("snow-day"),
        TEXT("pet-card"),TEXT("reply"),TEXT("pad-reply"),TEXT("encore"),TEXT("housewarming"),TEXT("mollys-list"),TEXT("list-done"),TEXT("ornament"),TEXT("keepsakes"),
        TEXT("first-card"),TEXT("spot-1"),TEXT("spot-2"),TEXT("spot-3"),TEXT("spot-4"),TEXT("spot-5"),TEXT("spot-6"),
        TEXT("spot-7"),TEXT("spot-8"),TEXT("spot-9"),TEXT("spot-hook"),
        TEXT("case-new"),TEXT("case-half"),TEXT("case-full"),TEXT("pad-case")
    };
    auto* Paper=Cast<ASnazHUD>(GetHUD());
    if (!Paper) return EndCapture(TEXT("No HUD"));
    if (Screen==TEXT("Title"))
    {
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
    }
    TArray<FString> Wanted;
    ScreenLabels.ParseIntoArray(Wanted,TEXT(","));
    static int32 Next=0;
    while (Next<int32(UE_ARRAY_COUNT(Panels)) && !Wanted.IsEmpty() && !Wanted.Contains(Panels[Next])) ++Next;
    if (Next>=int32(UE_ARRAY_COUNT(Panels))) return EndCapture(nullptr);
    const FString Panel=Panels[Next++];
    if (Park.Active() || bActivity) Action(TEXT("Stop"));
    if (Screen!=TEXT("Play")) Action(TEXT("Close"));

    // Partway through the evening for the first few, afterwards for the rest.
    const bool bMidway=Next<=9;
    if (Home.Active()) Home.Leave(*this);
    const int32 Step=bMidway ? 6 : DateTotal;
    City->Progress=DateStep=Step;
    Visited.Reset();
    for (int32 I=0; I<Step && City->Date.IsValidIndex(I); ++I) Visited.Add(City->Date[I]);
    if (!bMidway) for (const auto& Spot : City->Places) Visited.Add(Spot.Id);
    Builder->SetBuilding(false);
    bGamepad=Panel.StartsWith(TEXT("pad-"));
    Pad.Focus=INDEX_NONE;
    // Three ornaments so far, and nobody has confessed to anything.
    Evening.Hush(*this);
    Evening.Waiting.Reset();
    Evening.Baubles=bMidway ? 7 : 0;
    Evening.HouseList=0;
    Paper->HelpPage=Panel.EndsWith(TEXT("help-pets")) ? 1 : 0;

    float Hold=.5f;
    if (Panel.EndsWith(TEXT("walk")))
    {
        // Let everybody who is invited catch up with her first.
        Visit(TEXT("bowery"),false);
        Hold=3.f;
    }
    else if (Panel.StartsWith(TEXT("map"))) Action(TEXT("Map"));
    else if (Panel.Contains(TEXT("case")))
    {
        const bool bFull=Panel==TEXT("case-full"), bNew=Panel==TEXT("case-new");
        City->Progress=DateStep=bFull ? DateTotal : bNew ? 1 : 6;
        Evening.Rehearse(bFull ? 2 : bNew ? 0 : 1);
        Action(TEXT("Dex"));
        Action(TEXT("Choice"),1);
    }
    else if (Panel.StartsWith(TEXT("dex"))) Action(TEXT("Dex"));
    else if (Panel.Contains(TEXT("help"))) Action(TEXT("Help"));
    else if (Panel==TEXT("bus")) Action(TEXT("Bus"));
    else if (Panel==TEXT("park")) Action(TEXT("Park"));
    else if (Panel.EndsWith(TEXT("handpurse")) || Panel==TEXT("purse-for-two") || Panel==TEXT("belt") || Panel==TEXT("recent") ||
        Panel==TEXT("everything") || Panel==TEXT("letters") || Panel==TEXT("textiles") || Panel==TEXT("tile-metal") ||
        Panel==TEXT("paint") || Panel==TEXT("kits"))
    {
        // An evening's worth of picks, by name, on the belt and under Recent.
        FSnazShelf::Starter(*this);
        for (const TCHAR* Id : {TEXT("hexfloor"),TEXT("stove"),TEXT("moonpaper"),TEXT("tartan"),TEXT("jukebox"),TEXT("sofa"),TEXT("bigbed"),TEXT("kit_brandy")})
            if (const auto* Block=City->FindBlock(Id))
            {
                const int32 Index=int32(Block-City->Blocks.GetData());
                Paper->RememberPiece(Index);
                FSnazShelf::Took(*this,Index);
                if (Panel==TEXT("belt") && Block->Id==TEXT("stove")) FSnazShelf::Keep(*this,Index,3);
            }
        Builder->Select(TEXT("bigbed"));
        if (Panel==TEXT("belt"))
        {
            // At the cats' corner, where there is always somebody to talk to.
            Visit(TEXT("home"),false);
            Builder->SetBuilding(true);
            Hold=1.5f;
        }
        else
        {
            if (Panel==TEXT("purse-for-two"))
            {
                Visit(TEXT("lot"),false);
                if (!Home.Join(*this)) return EndCapture(TEXT("Rob did not join"));
                Hold=1.5f;
            }
            Action(TEXT("Catalog"));
            const FString Shelf=Panel.EndsWith(TEXT("handpurse")) || Panel==TEXT("purse-for-two") ? FString(TEXT("Rooms")) : Panel;
            if (FSnazShelf::Find(*City,Shelf)==INDEX_NONE) return EndCapture(TEXT("No such shelf"));
            FSnazShelf::Open(*this,Shelf);
            // As if the mouse or the pad had come to rest on the third card.
            if (bGamepad) Pad.Focus=24;
            else SetMouseLocation(662,240);
        }
    }
    else if (Panel==TEXT("materials")) Counter(0);
    else if (Panel==TEXT("outfits")) Counter(1);
    else if (Panel==TEXT("karts")) Counter(2);
    else if (Panel==TEXT("snow-day"))
    {
        if (!Counter(1) || !Buy(1)) return EndCapture(TEXT("Snow Day purchase"));
        Builder->SetActorRotation(FRotator(0,135,0));
        Action(TEXT("Zoom"),4);
        Hold=1.4f;
    }
    else if (Panel==TEXT("booth")) Action(TEXT("Attraction"),37);
    else if (Panel==TEXT("pet-card") || Panel==TEXT("mollys-list") || Panel==TEXT("list-done"))
    {
        const bool bCard=Panel==TEXT("pet-card"), bDone=Panel==TEXT("list-done");
        City->Progress=DateStep=bCard ? 1 : DateTotal;
        Evening.Baubles=bCard ? 1 : 0;
        Evening.HouseList=bCard ? 0 : SnazEvening::Confessed|(bDone ? 63 : 5);
        Visit(bCard ? TEXT("home") : TEXT("lot"),false);
        // The cats only leave their own square once she has.
        if (bCard) Builder->TeleportToSpot(Builder->GetActorLocation()+FVector(760,-560,0));
        // One of every keepsake, side by side at the front of the lot.
        for (int32 I=0; bDone && I<Evening.Prizes.Num(); ++I)
        {
            FSnazPiece Piece;
            Piece.Id=Evening.Prizes[I].Id;
            Piece.Cell=FIntVector(7+2*(I/4)+(I%4)*2,33+2*(I%2),0);
            Builder->PlaceAt(Piece);
        }
        // The card waits for its speaker to walk over, and then stays up.
        FSnazEvening::FRemark Card;
        Card.Lines=bDone ? Evening.Closing : bCard ? Evening.Places[TEXT("home")].Lines[0] : Evening.Needs[2].Lines.Last();
        Card.Rank=SnazEvening::Caper;
        Card.Each=30.f;
        Card.bKeep=true;
        Card.bParty=bDone;
        Evening.Waiting.Add(Card);
        Evening.Pace={};
        Hold=4.f;
    }
    else if (Panel.EndsWith(TEXT("reply")) || Panel==TEXT("encore"))
    {
        if (Panel!=TEXT("encore")) City->Progress=DateStep=City->Date.Find(TEXT("bowery"));
        Visit(TEXT("bowery"));
        for (int32 I=0; I<12 && Screen==TEXT("Talk") && !Evening.Choosing(); ++I) Action(TEXT("Next"));
        if (!Evening.Choosing()) return EndCapture(TEXT("Nobody asked her anything"));
        Hold=2.f;
    }
    else if (Panel==TEXT("ornament"))
    {
        City->Progress=DateStep=2;
        Evening.Baubles=2;
        Builder->TeleportToSpot(Evening.Spots[0].At);
        Hold=.45f;
    }
    else if (Panel==TEXT("first-card"))
    {
        // Nothing is staged here. The cats join, she walks off, and Molly
        // brings up the tree when she is ready.
        City->Progress=DateStep=1;
        Evening.Reset();
        Evening.Pace={};
        Visit(TEXT("home"),false);
        Builder->TeleportToSpot(Builder->GetActorLocation()+FVector(760,-560,0));
        Hold=4.f;
    }
    else if (Panel.StartsWith(TEXT("spot-")))
    {
        // Each ornament the way she first sees it, from its own stop.
        const bool bHook=Panel==TEXT("spot-hook");
        const int32 Index=bHook ? SnazEvening::Hook : FCString::Atoi(*Panel.RightChop(5))-1;
        City->Progress=DateStep=DateTotal-(bHook ? 2 : 3);
        const int32 Near=Evening.Spots.IsValidIndex(Index) ? City->Date.IndexOfByPredicate([&](FName Id)
        {
            const auto* Place=City->Places.FindByPredicate([Id](const FSnazPlace& P){return P.Id==Id;});
            return Place && FVector::Dist2D(Place->Position,Evening.Spots[Index].At)<700.;
        }) : INDEX_NONE;
        if (Near==INDEX_NONE) return EndCapture(TEXT("An ornament without a stop"));
        Visit(City->Date[Near],false);
        Hold=1.f;
    }
    else if (Panel==TEXT("housewarming"))
    {
        Evening.Baubles=SnazEvening::AllOrnaments;
        Visit(TEXT("lot"));
        for (int32 I=0; I<2; ++I) Action(TEXT("Next"));
        Hold=2.f;
    }
    else if (Panel==TEXT("keepsakes"))
    {
        Evening.Keepsakes=1;
        Action(TEXT("Catalog"));
        if (FSnazShelf::Find(*City,TEXT("Keepsakes"))==INDEX_NONE) return EndCapture(TEXT("Keepsakes"));
        FSnazShelf::Open(*this,TEXT("Keepsakes"));
    }
    else
    {
        const FName Stop=Panel==TEXT("talk-rave") ? TEXT("bowery") : Panel==TEXT("talk-ada") ? TEXT("coney") :
            Panel==TEXT("talk-spook") ? TEXT("golf") : TEXT("home");
        if (Panel==TEXT("talk-fleur")) City->Progress=DateStep=0;
        else if (Panel==TEXT("talk-ada")) City->Progress=DateStep=5;
        else if (Panel==TEXT("talk-spook")) City->Progress=DateStep=8;
        Visit(Stop);
        if (Panel==TEXT("last-envelope"))
            for (int32 I=0; I<12 && Screen==TEXT("Talk") && !bShowCups; ++I) Action(TEXT("Next"));
        else if (Panel==TEXT("talk-ada"))
            for (int32 I=0; I<6 && !(City->bAdaPortrait && Speaker==TEXT("Ada")); ++I) Action(TEXT("Next"));
        else if (Panel!=TEXT("talk-fleur"))
            for (int32 I=0; I<5 && Screen==TEXT("Talk") && Speaker==TEXT("Snazzica"); ++I) Action(TEXT("Next"));
        Hold=2.f;
    }
    Toast.Reset();
    Shot(*Panel,Hold);
    return;
}
