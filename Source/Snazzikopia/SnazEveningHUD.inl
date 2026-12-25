// The evening's own scraps of paper: how many ornaments, Molly's list, what
// she promised a neighbour, and what Snazzica might say back.

static void Disc(FSnazOverlay& Ui,float X,float Y,float R,FLinearColor Color)
{
    Ui.Surface.K2_DrawPolygon(nullptr,FVector2D(X,Y)*Ui.Scale,FVector2D(R,R)*Ui.Scale,22,Color);
}

// Sits beside the pets' ticket, and hops when the number changes.
void FSnazOverlay::OrnamentTicket(float Y)
{
    using namespace SnazPrint;
    const FSnazEvening& Evening=Game.Evening;
    const int32 Found=Evening.Found();
    if (!Found || (Game.DateStep==Game.DateTotal && (Evening.HouseList&SnazEvening::Confessed))) return;
    int32 Here=0;
    if (City.Pets) for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")}) Here+=City.Pets->Following(Kind);
    const float X=Here ? 75.f+45.f*Here : 20.f;
    const float Age=float(Evening.Clock-Evening.Popped);
    const float Pop=Age<.4f ? FMath::Sin(Age/.4f*PI) : 0.f;
    Region(X,Y,86,46);
    Notched(X-2.f*Pop,Y-5.f*Pop,86+4.f*Pop,46+4.f*Pop,Ink,6);
    const float CX=X+22, CY=Y+26-5.f*Pop, R=11.f+3.f*Pop;
    Rect(CX-1,CY-R-7,2,4,Honey);
    Rect(CX-3.5f,CY-R-3,7,5,Honey);
    Disc(*this,CX,CY,R,Dye(224,48,70));
    Rect(CX-R*.94f,CY-1.5f,R*1.88f,3.5f,Paper);
    Disc(*this,CX-R*.36f,CY-R*.46f,R*.2f,Paper);
    Type(FString::Printf(TEXT("%d / %d"),Found,SnazEvening::Ornaments),X+58,Y+23-5.f*Pop,Found>9 ? 17.f : 19.f,Pop>0.f ? Honey : Paper,46,.5f);
}

// A neighbour's errand, on a scrap that slides out from the edge and goes
// away again by itself. SnazEvening.cpp decides when.
static void Promise(FSnazOverlay& Ui,const FString& Errand,float Still,const FString& Who,int32 Favor,double Held,float Out,float X,float Y)
{
    using namespace SnazPrint;
    const float Left=X-(X+252.f)*(1.f-Out)*(1.f-Out);
    Ui.Region(Left,Y,230,46);
    Ui.Notched(Left,Y,230,46,Ink,6);
    Ui.Notched(Left+3,Y+3,224,40,Paper,5);
    Ui.Heart(Left+16,Y+15,1.4f,Berry);
    const bool bDone=Favor==SnazEvening::Done;
    Ui.Type((bDone ? TEXT("Good news for ") : TEXT("Promised "))+Who,Left+28,Y+14,17,Berry,bDone ? 190 : 118);
    Ui.Type(bDone ? TEXT("Go and tell ")+Who+TEXT(".") : Errand,Left+13,Y+31,17,Ink,206);
    if (bDone || Still<=0.f) return;
    // One box a second, for somebody holding still.
    const int32 Boxes=FMath::Clamp(FMath::RoundToInt32(Still),1,5);
    for (int32 I=0; I<Boxes; ++I)
    {
        const float U=Left+222-15*(Boxes-I);
        Ui.Rect(U,Y+8,12,12,Ink);
        Ui.Rect(U+2,Y+10,8,8,Held>I+.5 ? Mint : Paper);
    }
}

// Somebody got what they asked for. The same scrap of paper, in and out by itself.
static void WishSlip(FSnazOverlay& Ui,const FString& Who,const FString& Item,float Age,float Stay,float X,float Y)
{
    using namespace SnazPrint;
    const float Out=FMath::Clamp(FMath::Min(Age,Stay-Age)*5.f,0.f,1.f), Left=X-(X+252.f)*(1.f-Out)*(1.f-Out);
    Ui.Region(Left,Y,230,46);
    Ui.Notched(Left,Y,230,46,Ink,6);
    Ui.Notched(Left+3,Y+3,224,40,Paper,5);
    Ui.Heart(Left+16,Y+15,1.4f,Berry);
    Ui.Type(Who+TEXT(" got a wish"),Left+28,Y+14,17,Berry,142);
    Ui.Type(Item,Left+13,Y+31,17,Ink,206);
    Ui.Notched(Left+178,Y+5,44,18,Mint,3);
    Ui.Type(FString::Printf(TEXT("+%d cr"),SnazHouse::WishPay),Left+200,Y+14,15,Ink,40,.5f);
}

// Only on the lot, and only until everybody is home. Everywhere else its
// place belongs to whatever she has promised.
void FSnazOverlay::MollysList(float X,float Y)
{
    using namespace SnazPrint;
    const FSnazEvening& Evening=Game.Evening;
    if (Evening.ShowsWish())
    {
        const auto& Wish=Evening.Wishes[Evening.LastWish];
        WishSlip(*this,Wish.Who,Wish.Item,float(Evening.Clock-Evening.GrantedAt),float(FSnazEvening::WishSlip),X,Y);
        return;
    }
    if (Evening.ShowsPromise(Game) && Evening.Favours.IsValidIndex(Evening.SlipOf))
    {
        const auto& Favour=Evening.Favours[Evening.SlipOf];
        const auto* Friend=City.Walkers.FindByPredicate([&](const FSnazFigure& F){return F.Id==Favour.Who;});
        const int32 Favor=SnazEvening::FavorAt(Evening.Favors,Evening.SlipOf);
        // She has been thanked, and the slip is on its way out.
        if (Friend) Promise(*this,Favour.Errand,Favour.Still,Friend->Name,Favor==SnazEvening::Thanked ? int32(SnazEvening::Done) : Favor,
            Evening.Clock-Evening.HeldAt<.3 ? Evening.Held : 0.,Evening.Slip,X,Y);
        return;
    }
    if (!Evening.ShowsList(Game)) return;
    const float Age=float(Evening.Clock-Evening.Ticked);
    Region(X,Y,230,46);
    Notched(X,Y,230,46,Ink,6);
    Notched(X+3,Y+3,224,40,Paper,5);
    Type(TEXT("Molly’s list"),X+13,Y+14,17,Berry,96);
    const FString* Next=nullptr;
    for (int32 I=0; I<Evening.Needs.Num(); ++I)
    {
        const bool bDone=Evening.HouseList>>I&1;
        const float U=X+117+17*I;
        Rect(U,Y+8,13,13,Ink);
        Rect(U+2,Y+10,9,9,bDone ? Mint : Paper);
        if (bDone)
        {
            Stroke(U+3,Y+14,U+6,Y+18,2.4f,Ink);
            Stroke(U+6,Y+18,U+13,Y+7,2.4f,Ink);
        }
        else if (!Next) Next=&Evening.Needs[I].Item;
    }
    Type(Next ? TEXT("Next:  ")+*Next : FString(TEXT("Just the last thing now.")),X+13,Y+31,17,Age<1.6f && FMath::Fmod(Age,.4f)<.2f ? Berry : Ink,206);
}

// Two things she could say. X and Y are the corner of the dialogue card.
void FSnazOverlay::Replies(float X,float Y)
{
    using namespace SnazPrint;
    const FSnazEvening& Evening=Game.Evening;
    if (!Evening.bChoice || Game.bListening) return;
    const auto* Ask=(Evening.bEncore ? Evening.Encores : Evening.Replies).Find(Evening.Topic);
    if (!Ask) return;
    // A question that has just been asked gets a beat before the answers.
    const float Said=FMath::Clamp((Time-HUD.AskedAt)*5.f,0.f,1.f);
    const float Slide=18.f*(1.f-Said)*(1.f-Said);
    Sticker(SnazSticker::Hero,X+424+Slide,Y-92,104);
    int32 Under=INDEX_NONE;
    for (int32 I=0; I<2; ++I) if (Over(X+470,Y-138+54*I,410,46)) Under=I;
    // Moving the mouse onto a reply picks it, and the keys can pick again. So
    // the lit one is always what Enter says. A mouse that was already resting
    // there leaves the first reply lit.
    if (Under!=HUD.ReplyUnder)
    {
        if (Under!=INDEX_NONE && HUD.ReplyUnder!=-2) Game.Evening.Choice=Under;
        HUD.ReplyUnder=Under;
    }
    for (int32 I=0; I<2; ++I)
    {
        const float U=X+470+Slide*(1+I), V=Y-138+54*I;
        Region(X+470,V,410,46,TEXT("Choice"),I ? 2 : -2);
        const bool bLit=Evening.Choice==I;
        Notched(U-3,V-3,416,52,Ink,7);
        Notched(U,V,410,46,bLit ? Honey : Paper,6);
        const bool bPad=Game.bGamepad;
        if (!bPad || bLit)
        {
            Notched(U+9,V+8,32,30,Ink,3);
            Type(bPad ? TEXT("A") : I ? TEXT("2") : TEXT("1"),U+25,V+23,18,Paper,28,.5f);
        }
        Type(Ask->Say[I],U+54,V+23,23,Ink,342);
    }
}

// The second leaf of the Snazzidex: what went missing, who did it, what she
// has promised, and what is still wanted in the East Village.
struct FSnazCase
{
    // A box to tick, 16 units square.
    static void Box(FSnazOverlay& Ui,float X,float Y,bool bDone,FLinearColor Inside=SnazPrint::Paper)
    {
        using namespace SnazPrint;
        Ui.Rect(X,Y,16,16,Ink);
        Ui.Rect(X+2,Y+2,12,12,bDone ? Mint : Inside);
        if (!bDone) return;
        Ui.Stroke(X+4,Y+8,X+7,Y+12,2.6f,Ink);
        Ui.Stroke(X+7,Y+12,X+16,Y-2,2.6f,Ink);
    }

    static void Heading(FSnazOverlay& Ui,const FString& Title,const FString& Tally,float X,float Y)
    {
        using namespace SnazPrint;
        Ui.Type(Title,X,Y,24,Ink,340);
        Ui.Type(Tally,X+491,Y+1,19,Berry,190,1);
        for (int32 N=0; N<26; ++N) Ui.Rect(X+19*N,Y+16,10,2,Berry);
    }

    // Ten hooks on two strings of fir. An empty one only says where to look.
    static void Ornaments(FSnazOverlay& Ui,float X,float Y,bool bClosed)
    {
        using namespace SnazPrint;
        const FSnazEvening& Evening=Ui.Game.Evening;
        const FLinearColor Fir=Dye(28,96,80), Tip=Dye(70,150,112), Faint=Dye(190,160,140), Cord=Dye(120,84,70);
        const FLinearColor Glass[]={Dye(224,48,70),Dye(255,184,62),Dye(62,205,172),Dye(255,98,158),Dye(150,104,222),Dye(74,132,232)};
        for (int32 Row=0; Row<2; ++Row)
        {
            const float V=Y+88*Row;
            Ui.Rect(X,V,491,3,Fir);
            for (int32 N=0; N<41; ++N)
            {
                const float U=X+4+12*N, Drop=6.f+3.f*(N*7%3);
                Ui.Stroke(U,V+1,U-5,V+Drop,2.6f,N%3 ? Fir : Tip);
                Ui.Stroke(U,V+1,U+5,V+Drop-2,2.6f,N%4 ? Fir : Tip);
                if (N%2) Ui.Stroke(U,V+1,U+2,V-5,2.4f,Fir);
            }
        }
        for (int32 I=0; I<Evening.Spots.Num(); ++I)
        {
            const bool bFound=bClosed || (Evening.Baubles>>I&1);
            const float U=X+49+98*(I%5), V=Y+88*(I/5);
            // Each of them hangs a little lower or higher than its neighbour.
            const float C=V+36+4*(I*3%4-1);
            Ui.Stroke(U,V+3,U,C-19,1.6f,Cord);
            Ui.Rect(U-4,C-20,8,6,bFound ? Honey : Faint);
            Disc(Ui,U,C,17,bFound ? Ink : Faint);
            Disc(Ui,U,C,15,bFound ? Glass[I%6] : Paper);
            if (bFound)
            {
                Ui.Rect(U-14.4f,C-2,28.8f,4,Paper);
                Disc(Ui,U-5,C-7,3,Paper);
            }
            else Ui.Type(TEXT("?"),U,C+1,19,Faint,20,.5f);
            Ui.Type(Evening.Spots[I].Name,U,V+69,16,bFound ? Ink : Berry,97,.5f);
        }
    }

    static void Suspect(FSnazOverlay& Ui,const FSnazEvening::FSuspect& Who,float X,float Y,bool bClosed)
    {
        using namespace SnazPrint;
        Ui.Notched(X,Y,241,120,Pulp,6);
        Ui.Notched(X+8,Y+8,90,104,Mulberry,6);
        // Two of them are a surprise for later in the evening.
        const bool bMet=bClosed || Who.Trace.IsEmpty() || Who.Stop.IsNone() || Ui.Game.DateStep>Ui.City.Date.Find(Who.Stop);
        Ui.Sticker(bMet ? SnazSticker::Of(Who.Who) : int32(INDEX_NONE),X+53,Y+58,104);
        if (!bMet) Ui.Type(TEXT("?"),X+53,Y+60,62,Pulp,80,.5f);
        Ui.Type(bMet ? Who.Who : FString(TEXT("Somebody")),X+108,Y+22,22,Ink,126);
        Ui.Copy(bMet ? Who.Says : Who.Trace,X+108,Y+36,126,76,17,Ink);
        if (!bClosed) return;
        const bool bGuilty=Who.Stamp==TEXT("CONFESSED");
        Ui.Notched(X+1,Y+90,104,24,Ink,4);
        Ui.Notched(X+3,Y+92,100,20,bGuilty ? Berry : Mint,3);
        Ui.Type(Who.Stamp,X+53,Y+103,16,bGuilty ? Paper : Ink,92,.5f);
    }

    static void Promises(FSnazOverlay& Ui,float X,float Y)
    {
        using namespace SnazPrint;
        const FSnazEvening& Evening=Ui.Game.Evening;
        const FLinearColor Pencil=Dye(112,82,104);
        for (int32 I=0; I<Evening.Favours.Num(); ++I)
        {
            const auto& Favour=Evening.Favours[I];
            const int32 At=SnazEvening::FavorAt(Evening.Favors,I);
            const auto* Friend=Ui.City.Walkers.FindByPredicate([&](const FSnazFigure& F){return F.Id==Favour.Who;});
            const float V=Y+27*I;
            Box(Ui,X,V-8,At==SnazEvening::Thanked,At==SnazEvening::Done ? Honey : Paper);
            Ui.Type(Friend ? Friend->Name : FString(),X+26,V,19,At==SnazEvening::Unasked ? Pencil : Berry,80);
            FString Words=At==SnazEvening::Unasked ? Favour.Hint : At==SnazEvening::Promised ? Favour.Errand : FString(TEXT("Done. Go and tell them."));
            if (At==SnazEvening::Thanked)
            {
                const auto* Gift=Evening.Prizes.IsValidIndex(I+1) ? Ui.City.FindBlock(Evening.Prizes[I+1].Id) : nullptr;
                Words=Gift ? Gift->Name+TEXT(" is yours now.") : FString(TEXT("Very grateful."));
            }
            Ui.Type(Words,X+112,V,18,At==SnazEvening::Unasked ? Pencil : Ink,379);
        }
    }

    static bool Page(FSnazOverlay& Ui,float X,float Y)
    {
        using namespace SnazPrint;
        const FSnazEvening& Evening=Ui.Game.Evening;
        if (!Evening.bCase || Evening.Spots.IsEmpty()) return false;
        const bool bClosed=Ui.Game.DateStep==Ui.Game.DateTotal && (Evening.HouseList&SnazEvening::Confessed);
        Ui.PaperPanel(TEXT("Snazzidex"),X,Y,1094,620);
        Ui.Type(bClosed ? FString(TEXT("Case closed")) : FString::Printf(TEXT("%d of %d ornaments"),Evening.Found(),SnazEvening::Ornaments),
            X+927,Y+35,23,Mint,300,1);
        Tabs(Ui,X,Y);
        // The same ring binder as the friends live in.
        Ui.Rect(X+545,Y+71,4,546,Pulp);
        for (int32 I=0; I<9; ++I)
        {
            const float V=Y+110+58*I;
            Ui.Notched(X+527,V-6,12,12,Ink,3);
            Ui.Notched(X+555,V-6,12,12,Ink,3);
            Ui.Rect(X+533,V-2,28,4,Berry);
        }
        const float L=X+26, R=X+577;
        Heading(Ui,TEXT("The Paw-Height Caper"),bClosed ? FString(TEXT("All back on a tree")) : FString(TEXT("Missing from our tree")),L,Y+97);
        Ornaments(Ui,L,Y+130,bClosed);
        Ui.Type(TEXT("Suspects"),L,Y+322,24,Ink,200);
        for (int32 I=0; I<Evening.Suspects.Num() && I<4; ++I) Suspect(Ui,Evening.Suspects[I],L+250*(I%2),Y+342+128*(I/2),bClosed);

        int32 Kept=0;
        for (int32 I=0; I<Evening.Favours.Num(); ++I) Kept+=SnazEvening::FavorAt(Evening.Favors,I)==SnazEvening::Thanked;
        Heading(Ui,TEXT("Promises"),FString::Printf(TEXT("%d of %d kept"),Kept,SnazEvening::Favors),R,Y+97);
        Promises(Ui,R,Y+132);
        if (!bClosed)
        {
            // Whatever comes after the date is not to be read during it.
            Ui.Notched(R,Y+306,491,294,Pulp,10);
            for (int32 N=0; N<24; ++N) Ui.Rect(R+10+20*N,Y+306,10,3,Paper);
            Ui.Sticker(SnazSticker::Molly,R+92,Y+452,150);
            Ui.Copy(Evening.Later,R+182,Y+352,276,200,25,Ink);
            return true;
        }
        Heading(Ui,TEXT("Molly’s list"),FString::Printf(TEXT("%d of %d"),SnazEvening::Count(Evening.HouseList&SnazEvening::AllNeeds),SnazEvening::Needs),R,Y+314);
        for (int32 I=0; I<Evening.Needs.Num(); ++I)
        {
            const float U=R+168*(I%3), V=Y+348+27*(I/3);
            Box(Ui,U,V-8,Evening.HouseList>>I&1);
            Ui.Type(Evening.Needs[I].Item,U+26,V,18,Ink,130);
        }
        Heading(Ui,TEXT("Wishes for the house"),FString::Printf(TEXT("%d of %d"),SnazEvening::Count(Evening.HouseRules),int32(SnazHouse::Wishes)),R,Y+420);
        for (int32 I=0; I<Evening.Wishes.Num(); ++I)
        {
            const float U=R+250*(I%2), V=Y+454+27*(I/2);
            Box(Ui,U,V-8,Evening.HouseRules>>I&1);
            Ui.Type(Evening.Wishes[I].Item,U+26,V,18,Ink,212);
        }
        Ui.Type(Evening.Filed,R+245,Y+580,18,Berry,480,.5f);
        return true;
    }

    static void Tabs(FSnazOverlay& Ui,float X,float Y)
    {
        using namespace SnazPrint;
        const FSnazEvening& Evening=Ui.Game.Evening;
        if (Evening.Spots.IsEmpty()) return;
        for (int32 I=0; I<2; ++I)
        {
            const float U=X+262+158*I, V=Y+16;
            const bool bOn=Evening.bCase==(I==1), bOver=Ui.Region(U,V,150,40,TEXT("Choice"),I ? 1 : -1) && !bOn;
            const FLinearColor Card=bOver ? Honey : bOn ? Paper : Mulberry;
            Ui.Notched(U,V,150,40,Card,6);
            // The open one is part of the page.
            if (bOn) Ui.Rect(U,V+20,150,35,Card);
            Ui.Type(I ? TEXT("The case") : TEXT("Friends"),U+75,V+21,21,bOver || bOn ? Ink : Paper,120,.5f);
            // Something in there has moved since she last looked.
            if (I && !bOn && Evening.Read!=Evening.Leaf()) Ui.Star(U+136,V+12,2.4f,Honey);
        }
        if (Ui.Game.bGamepad) Ui.Type(TEXT("LB   RB"),X+592,Y+37,17,Pulp,80);
    }
};

// SnazHUD.cpp calls these two from the Snazzidex. The first is true when it
// has drawn the whole panel, and the second adds the tabs to the friends.
[[maybe_unused]] static bool CaseFile(FSnazOverlay& Ui,float X,float Y) { return FSnazCase::Page(Ui,X,Y); }
[[maybe_unused]] static void CaseTabs(FSnazOverlay& Ui,float X,float Y) { FSnazCase::Tabs(Ui,X,Y); }
