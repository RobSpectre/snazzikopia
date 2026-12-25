// The handpurse, the belt and the pictures on both. SnazShelf.cpp decides what
// is where. Content/Data/Art/Pieces.png is printed by tools/pieces.mjs.
namespace SnazPrint
{
    // The piece that stands for a shelf in the list.
    static const TCHAR* const Covers[][2]={{TEXT("Rooms"),TEXT("couch")},{TEXT("Kitchen"),TEXT("stove")},
        {TEXT("Windows & doors"),TEXT("catwindow")},{TEXT("Masonry"),TEXT("brick")},{TEXT("Tile & metal"),TEXT("hexfloor")},
        {TEXT("Timber"),TEXT("oak")},{TEXT("Textiles"),TEXT("tartan")},{TEXT("City"),TEXT("hydrant")},{TEXT("Signs"),TEXT("neoncat")},
        {TEXT("Letters"),TEXT("letter_a")},{TEXT("Holiday"),TEXT("gift")},{TEXT("Midnight"),TEXT("pumpkin")},
        {TEXT("Sweets"),TEXT("peppermint")},{TEXT("Music"),TEXT("jukebox")},{TEXT("Pets"),TEXT("bed")},{TEXT("Nature"),TEXT("planter")},
        {TEXT("Keepsakes"),TEXT("pawtree")},{TEXT("Paint"),TEXT("dye_cranberry")}};
}

// Cell n is the nth piece, the kits follow the pieces, then come an open tin and
// the wet paint in it. What the Boutique adds at runtime has no picture.
bool FSnazOverlay::Picture(int32 Index, float X, float Y, float Side, FLinearColor Tint)
{
    constexpr int32 Columns=16, Cell=144;
    UTexture2D* Sheet=HUD.Artwork(TEXT("Pieces.png"));
    const int32 Rows=FMath::DivideAndRoundUp(HUD.Pictured+2,Columns);
    // A sheet from another bake would name the wrong things.
    if (!Sheet || Sheet->GetSizeX()!=Columns*Cell || Sheet->GetSizeY()!=Rows*Cell) return false;
    HUD.DrawTexture(Sheet,(X-Side*.5f)*Scale,(Y-Side*.5f)*Scale,Side*Scale,Side*Scale,
        float(Index%Columns)/Columns,float(Index/Columns)/Rows,1.f/Columns,1.f/Rows,Tint,BLEND_Translucent);
    return true;
}

bool FSnazOverlay::Picture(const FSnazBlock& Block, float X, float Y, float Side, FLinearColor Tint)
{
    if (HUD.Pictured==INDEX_NONE)
    {
        HUD.Pictured=City.Blocks.IndexOfByPredicate([](const FSnazBlock& B)
            {return B.Category==TEXT("Boutique") || B.Category==TEXT("Paint");});
        if (HUD.Pictured==INDEX_NONE) HUD.Pictured=City.Blocks.Num();
    }
    // The shop draws samples that are not in the city's list at all.
    const FSnazBlock* const First=City.Blocks.GetData();
    if (&Block<First || &Block>=First+City.Blocks.Num()) return false;
    const int32 Index=int32(&Block-First);
    if (Index<HUD.Pictured) return Picture(Index,X,Y,Side,Tint);
    return SnazPaint::Pot(Block.Id)>0 && Picture(HUD.Pictured,X,Y,Side,FLinearColor(1,1,1,Tint.A)) &&
        Picture(HUD.Pictured+1,X,Y,Side,FLinearColor::FromSRGBColor(Block.Color).CopyWithNewOpacity(Tint.A));
}

void FSnazOverlay::Piece(const FSnazBlock& Block, float X, float Y, float Side)
{
    using namespace SnazPrint;
    if (Picture(Block,X,Y,Side*1.04f)) return;
    const auto& Parts=Block.Parts;
    const TArray<uint16>* Order=HUD.PaintOrder.Find(Block.Id);
    if (!Order)
    {
        TArray<uint16> Far, Sorted;
        for (int32 I=0; I<Parts.Num(); ++I) Far.Add(uint16(I));
        Algo::StableSort(Far,[&](uint16 A, uint16 B)
        {
            const FVector View(-.72, .46, .53);
            return FVector::DotProduct(Parts[A].Center,View) < FVector::DotProduct(Parts[B].Center,View);
        });
        // Center depth alone would draw long bricks over the next course up.
        // Sort separated boxes back to front on each visible axis. Two boxes
        // separated in opposite directions cannot cover one another on screen.
        const auto Behind=[&](int32 I, int32 J)
        {
            const FSnazPart& A=Parts[Far[I]];
            const FSnazPart& B=Parts[Far[J]];
            const FVector Gap=(A.Size+B.Size)*.5, Delta=A.Center-B.Center;
            return Delta.X>=Gap.X-.001 || -Delta.Y>=Gap.Y-.001 || -Delta.Z>=Gap.Z-.001;
        };
        const auto Before=[&](int32 I, int32 J){ return Behind(I,J) && !Behind(J,I); };
        TArray<int32> Waits;
        for (int32 I=0; I<Far.Num(); ++I)
        {
            int32 Count=0;
            for (int32 J=0; J<Far.Num(); ++J) if (Before(J,I)) ++Count;
            Waits.Add(Count);
        }
        for (int32 Pass=0; Pass<Far.Num(); ++Pass)
        {
            int32 Next=INDEX_NONE;
            // A cyclic overlap falls back to the farthest of the tied parts.
            for (int32 I=0; I<Far.Num(); ++I)
                if (Waits[I]>=0 && (Next==INDEX_NONE || Waits[I]<Waits[Next])) Next=I;
            if (Next==INDEX_NONE) break;
            Waits[Next]=-1;
            for (int32 I=0; I<Far.Num(); ++I) if (Waits[I]>0 && Before(Next,I)) --Waits[I];
            Sorted.Add(Far[Next]);
        }
        Order=&HUD.PaintOrder.Add(Block.Id,MoveTemp(Sorted));
    }

    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Parts.Num()*6);
    const double Unit=Side*Scale/166.;
    const auto Point=[&](double North, double East, double Up)
    {
        return FVector2D(X*Scale+Unit*(.56*North+.83*East),
            Y*Scale+Unit*(.27*East-.40*North-.87*(Up-Block.Height*.5)));
    };
    for (const uint16 Turn : *Order)
    {
        if (!Parts.IsValidIndex(Turn)) continue;
        const FSnazPart& Part=Parts[Turn];
        const FVector Low=Part.Center-Part.Size*.5;
        const FVector High=Part.Center+Part.Size*.5;
        const auto SW=Point(Low.X,Low.Y,High.Z);
        const auto SE=Point(Low.X,High.Y,High.Z);
        const auto NE=Point(High.X,High.Y,High.Z);
        const auto NW=Point(High.X,Low.Y,High.Z);
        const FVector2D Down(0.,.87*Part.Size.Z*Unit);
        const FLinearColor Color=FLinearColor::FromSRGBColor(Part.Color);
        const auto Shaded=[Color](float K){ return FLinearColor(Color.R*K,Color.G*K,Color.B*K,1.f); };
        Face(Tris,SW,SE,SE+Down,SW+Down,Shaded(Part.bGlow ? 1.25f : .86f));
        Face(Tris,SE,NE,NE+Down,SE+Down,Shaded(Part.bGlow ? 1.f : .53f));
        Face(Tris,NW,NE,SE,SW,Shaded(1.12f));
    }
    if (!Tris.IsEmpty()) Surface.K2_DrawTriangle(nullptr,MoveTemp(Tris));
}

// The offer to talk while she builds, small and out of the way of her work.
void FSnazOverlay::PromptTag(float Right, float Top)
{
    using namespace SnazPrint;
    if (Game.Prompt.IsEmpty() || Player.bDriving || (Game.bGamepad && Player.bFlying)) return;
    const float Key=Game.bGamepad ? 30.f : 54.f;
    const float W=FMath::Clamp(Measure(Game.Prompt,18)+Key+31.f,120.f,370.f), X=Right-W;
    const bool bOver=Region(X,Top,W,38,TEXT("Talk"));
    Notched(X-2,Top-2,W+4,42,Ink,5);
    Notched(X,Top,W,38,bOver ? Mint : Honey,4);
    Type(Game.Prompt,X+12,Top+19,18,Ink,W-Key-26);
    Notched(X+W-Key-7,Top+6,Key,26,Ink,3);
    Type(Game.bGamepad ? TEXT("A") : TEXT("Enter"),X+W-Key*.5f-7,Top+19,16,Paper,Key-8,.5f);
}

// Drawn before every card and panel, so it never crosses a line of text.
void FSnazOverlay::CursorFrame()
{
    using namespace SnazPrint;
    // A piece behind a building can still be found by its outline. Where the
    // piece is in view these lines lie on its own bright edges.
    FBox Room;
    bool bStop=false;
    if (Player.bBuilding && Player.GhostRoom(Room,bStop))
        for (int32 Axis=0; Axis<3; ++Axis)
            for (int32 Side=0; Side<4; ++Side)
            {
                FVector From=Room.Min;
                From[(Axis+1)%3]=Side&1 ? Room.Max[(Axis+1)%3] : Room.Min[(Axis+1)%3];
                From[(Axis+2)%3]=Side&2 ? Room.Max[(Axis+2)%3] : Room.Min[(Axis+2)%3];
                FVector To=From;
                To[Axis]=Room.Max[Axis];
                const FVector A=HUD.Project(From,false), B=HUD.Project(To,false);
                HUD.DrawLine(A.X,A.Y,B.X,B.Y,(bStop ? Pink : Mint).CopyWithNewOpacity(.55f),1.5f*Scale);
            }
}

// Why a piece does not fit, or how many she is drawing, beside the cursor.
void FSnazOverlay::CursorTag()
{
    using namespace SnazPrint;
    const bool bWarns=Player.BrushNote.IsEmpty();
    const FString& Note=bWarns ? Player.Refusal : Player.BrushNote;
    if (Note.IsEmpty() || !Player.bBuilding) return;
    const FVector2D At=Game.bGamepad ? Player.PadCursor/Scale : FVector2D(MX,MY);
    if (At.X<0. || (!Game.bGamepad && Player.bOverHUD)) return;
    const float W=Measure(Note,17)+26.f;
    float X=At.X+22.f;
    const float Y=FMath::Min(float(At.Y)+20.f,Height-190.f);
    if (X+W>Width-8.f) X=At.X-22.f-W;
    Notched(X-2,Y-2,W+4,34,bWarns ? Pink : Mint,5);
    Notched(X,Y,W,30,Ink,4);
    Type(Note,X+W*.5f,Y+15,17,Paper,W-14,.5f);
}

void ASnazHUD::RememberPiece(int32 Index)
{
    // City.Blocks stays in the same order throughout a session.
    RecentPieces.Remove(Index);
    RecentPieces.Insert(Index, 0);
    if (RecentPieces.Num()>15) RecentPieces.Pop();
}

void FSnazOverlay::Belt()
{
    using namespace SnazPrint;
    const float X = Width*.5f-524;
    const float Y = Height-148;
    Region(X, Y, 1048, 128);
    Notched(X, Y, 1048, 128, Ink, 8);
    const FSnazBlock* Selected = City.FindBlock(Player.Selected);
    const FSnazBlock* Hovered = nullptr;
    static const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
                              EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for (int32 I=0; I<9; ++I)
    {
        const int32 Index = FSnazShelf::OnBelt(Game, I);
        if (!City.Blocks.IsValidIndex(Index)) continue;
        const float U = X+209+69*I;
        const auto& B = City.Blocks[Index];
        const bool bSelected = !Game.bEraser && B.Id==Player.Selected;
        // Count number-key picks as well as clicks. A restored selection or
        // a prize from a booth shouldn't displace something Jess picked.
        if (bSelected && Game.WasInputKeyJustPressed(Keys[I]))
        {
            HUD.RememberPiece(Index);
            FSnazShelf::Took(Game, Index);
        }
        const bool bOver = Region(U, Y+10, 64, 64, TEXT("Select"), Index);
        if (bOver) Hovered = &B;
        // Something new lands with a hop.
        const float Age = HUD.Freshest==I ? Time-HUD.FreshAt : 9.f;
        const float Hop = Age<.8f ? 16.f*FMath::Abs(FMath::Cos(Age*9.f))*FMath::Exp(-4.f*Age) : 0.f;
        const bool bKept = FSnazShelf::Kept(Game, I);
        Notched(U, Y+10, 64, 64, bOver ? Honey : bSelected ? Mint : Pulp, 4);
        Piece(B, U+34, Y+43-Hop, 56);
        if (bKept) Notched(U+1, Y+11, 17, 18, Berry, 3);
        Type(FString::FromInt(I+1), U+(bKept ? 6 : 5), Y+20, 14, bKept ? Paper : Ink, 12);
        if (const uint8 Dye=bSelected ? Player.HandDye() : 0)
        {
            // A drop of the color the next one comes out in.
            Notched(U+46, Y+56, 15, 15, Ink, 3);
            Notched(U+48, Y+58, 11, 11, FLinearColor::FromSRGBColor(FColor(SnazHouse::DyeColor(Dye)|0xff000000u)), 2);
        }
    }
    const auto* Preview = Hovered ? Hovered : Selected;
    if (Game.bEraser && !Hovered)
    {
        Type(TEXT("Erase"), X+19, Y+28, 24, Pink, 172);
        Type((Game.bGamepad ? TEXT("LT erases") : TEXT("Click a built piece")), X+19, Y+55, 18, Paper, 172);
    }
    else if (Preview)
    {
        // The card behind it keeps ink-blue pieces from sinking into the belt.
        Notched(X+10, Y+10, 58, 64, Pulp, 4);
        Piece(*Preview, X+39, Y+42, 52);
        Type(Preview->Name, X+77, Y+30, 21, Mint, 124);
        Type(Hovered ? (Game.bGamepad ? TEXT("RT to place") : TEXT("Click to select")) : FString::Printf(TEXT("%d placed"), Player.Count),
            X+77, Y+55, 16, Paper, 124);
    }
    Button(X+837, Y+10, 201, 64, (Game.bGamepad ? TEXT("All pieces    Y") : TEXT("All pieces    Tab")), TEXT("Catalog"), 0, true, 23);
    if (Game.bGamepad) Type(TEXT("RT place  /  LT erase"), X+104, Y+99, 18, Paper, 184, .5f);
    else Button(X+10, Y+81, 189, 37, Game.bEraser ? TEXT("Place pieces") : TEXT("Erase pieces"),
        TEXT("Erase"), 0, Game.bEraser, 18);
    Button(X+209, Y+81, 152, 37, (Game.bGamepad ? TEXT("Rotate   Up") : TEXT("Rotate   R")), TEXT("Rotate"), 0, false, 18);
    Button(X+367, Y+81, 150, 37, (Game.bGamepad ? TEXT("Undo   Left") : TEXT("Undo   Z")), TEXT("Undo"), 0, false, 18);
    Button(X+523, Y+81, 150, 37, (Game.bGamepad ? TEXT("Redo   Right") : TEXT("Redo   Y")), TEXT("Redo"), 0, false, 18);
    Button(X+679, Y+81, 147, 37, Player.bFlying ? (Game.bGamepad ? TEXT("Land   L3") : TEXT("Land   F")) : (Game.bGamepad ? TEXT("Fly   L3") : TEXT("Fly   F")),
        TEXT("Fly"), 0, Player.bFlying, 18);
    Button(X+837, Y+81, 201, 37, Game.bGamepad?TEXT("Save   Down"):TEXT("Save"), TEXT("Save"), 0, false, 18);
}

void FSnazOverlay::Shelf()
{
    using namespace SnazPrint;
    // Beside Rob it is a narrower purse on her half of the screen.
    const bool bHalf=Game.Home.Active();
    const float W=bHalf ? FMath::Min(Width*.5f-24.f,660.f) : 1114.f;
    const float X=bHalf ? 12.f : Width*.5f-557;
    const float Y=Height*.5f-322;
    if (!bHalf) Rect(0,0,Width,Height,Shade);
    Region(X-4,Y-4,W+8,656);
    Notched(X-4,Y+4,W+8,652,Shade,12);
    Notched(X-4,Y-4,W+8,652,Ink,12);
    Notched(X,Y,W,644,Paper,10);
    Notched(X,Y,W,70,Ink,8);
    Rect(X,Y+55,W,15,Ink);
    Star(X+34,Y+35,4,Pink);
    Type(bHalf ? TEXT("The handpurse") : TEXT("The capacious handpurse"),X+63,Y+34,bHalf ? 32 : 34,Paper,bHalf ? W-220 : 372);
    Button(X+W-141,Y+13,125,43,Game.bGamepad ? TEXT("Close    B") : TEXT("Close   Esc"),TEXT("Close"));

    const TArray<FString> Shelves=FSnazShelf::Names(City);
    HUD.Category=FMath::Clamp(HUD.Category,0,Shelves.Num()-1);
    const bool bRecent=HUD.Category==1;
    const TArray<int32> Index=FSnazShelf::Pieces(HUD,City);
    const int32 Columns=bHalf ? 3 : 5, PerPage=FSnazShelf::PerPage(Game);
    const int32 Last=FMath::Max(0,Index.Num()-1)/PerPage;
    HUD.Shelf=FMath::Clamp(HUD.Shelf,0,Last);

    // Tabs for what is not a shelf, then the shelves down the side.
    const float TabW=bHalf ? (W-40.f-18.f)/4.f : 122.f;
    TArray<int32,TInlineAllocator<20>> Side;
    int32 Tab=0;
    for (int32 I=0; I<Shelves.Num(); ++I)
    {
        if (I>1 && Shelves[I]!=TEXT("Kits") && Shelves[I]!=TEXT("Boutique")) { Side.Add(I); continue; }
        const float U=bHalf ? X+20+Tab*(TabW+6) : X+446+Tab*128, V=bHalf ? Y+80 : Y+13, H=bHalf ? 34 : 43;
        ++Tab;
        const bool bOver=Region(U,V,TabW,H,TEXT("Category"),I), bOn=HUD.Category==I;
        Notched(U,V,TabW,H,bOver ? Honey : bOn ? Mint : Mulberry,4);
        const bool bChip=I==1 && !HUD.RecentPieces.IsEmpty();
        Type(Shelves[I],U+(bChip ? TabW-32 : TabW)*.5f,V+H*.5f,19,bOver||bOn ? Ink : Paper,TabW-(bChip ? 46 : 14),.5f);
        if (bChip)
        {
            Notched(U+TabW-34,V+H*.5f-11,28,22,bOn&&!bOver ? Ink : Mint,3);
            Type(FString::FromInt(HUD.RecentPieces.Num()),U+TabW-20,V+H*.5f,16,bOn&&!bOver ? Mint : Ink,24,.5f);
        }
    }
    const float Top=bHalf ? Y+124 : Y+86, SideW=bHalf ? 134 : 190;
    const float Pitch=FMath::Min(30.f,(Y+563-Top)/FMath::Max(1,Side.Num()));
    for (int32 Row=0; Row<Side.Num(); ++Row)
    {
        const int32 I=Side[Row];
        const float V=Top+Row*Pitch, Mid=V+(Pitch-2)*.5f;
        const bool bOver=Region(X+16,V,SideW,Pitch-2,TEXT("Category"),I), bOn=HUD.Category==I;
        if (bOver || bOn) Notched(X+16,V,SideW,Pitch-2,bOver ? Honey : Ink,4);
        if (!bHalf)
        {
            const FSnazBlock* Cover=nullptr;
            for (const auto& Pair : Covers) if (Shelves[I]==Pair[0]) Cover=City.FindBlock(Pair[1]);
            if (!Cover) Cover=City.Blocks.FindByPredicate([&](const FSnazBlock& B){return B.Category==Shelves[I];});
            if (bOn && !bOver) Notched(X+19,V+1,29,Pitch-4,Pulp,3);
            if (Cover) Piece(*Cover,X+33.5f,Mid,Pitch-3);
        }
        Type(Shelves[I],X+(bHalf ? 26 : 54),Mid,FMath::Min(19.f,Pitch*.72f),bOn && !bOver ? Mint : Ink,SideW-(bHalf ? 18 : 44));
    }
    const float GridX=bHalf ? X+160 : X+235, GridY=bHalf ? Y+124 : Y+88;
    const float PitchX=bHalf ? (W-160-6)/3.f : 172.f, PitchY=bHalf ? 148.f : 159.f, CardW=PitchX-8, CardH=PitchY-9;
    for (float V=Top+3; V<Y+560; V+=17) Rect(GridX-15,V,2,9,Berry);

    const int32 WasUnder=HUD.UnderCursor;
    HUD.UnderCursor=INDEX_NONE;
    for (int32 Cell=0; Cell<PerPage; ++Cell)
    {
        const int32 Slot=HUD.Shelf*PerPage+Cell;
        if (!Index.IsValidIndex(Slot)) break;
        const int32 Key=Index[Slot];
        const auto& Block=City.Blocks[Key];
        const float U=GridX+(Cell%Columns)*PitchX, V=GridY+(Cell/Columns)*PitchY, Mid=U+CardW*.5f;
        const bool bSelected=Block.Id==Player.Selected;
        const bool bOver=Region(U,V,CardW,CardH,TEXT("Select"),Key);
        if (bOver)
        {
            HUD.UnderCursor=Key;
            if (WasUnder!=Key) HUD.UnderSince=Time;
        }
        const float Name=V+CardH-19, Art=FMath::Min(CardW-20,CardH-28);
        Notched(U,V,CardW,CardH,bOver ? Honey : bSelected ? Mint : Pulp,5);
        if (!Game.Evening.Unlocked(Block.Id))
        {
            // A keepsake somebody has yet to give her, and who to ask.
            if (!Picture(Block,Mid,V+4+Art*.5f,Art,Dye(62,34,66,.55f))) Heart(Mid,V+4+Art*.5f,9,Dye(62,34,66,.55f));
            Type(TEXT("?"),Mid,V+Art*.5f+(bOver ? 1 : 5),62,Paper,80,.5f);
            Type(Game.Evening.Hint(Block.Id),Mid,Name,18,Berry,CardW-14,.5f);
            continue;
        }
        // It leans in when it is looked at.
        const float Said=Time-HUD.UnderSince;
        const float Lift=bOver ? 3.f+7.f*FMath::Abs(FMath::Sin(Said*8.f))*FMath::Exp(-3.f*Said) : 0.f;
        Piece(Block,Mid,V+4+Art*.5f-Lift,(Art+(bOver ? 7.f : 0.f))/1.04f);
        Type(Block.Name,Mid,Name,18,Ink,CardW-14,.5f);
        for (int32 I=0; I<9; ++I) if (FSnazShelf::OnBelt(Game,I)==Key)
        {
            const bool bKept=FSnazShelf::Kept(Game,I);
            Notched(U+6,V+6,21,22,bKept ? Berry : Mulberry,3);
            Type(FString::FromInt(I+1),U+16.5f,V+17,16,Paper,16,.5f);
            break;
        }
    }

    Rect(X+24,Y+569,W-48,2,Ink);
    const float Low=Y+606;
    if (bRecent && Index.IsEmpty())
    {
        const float Mid=(GridX+X+W)*.5f, Room=X+W-GridX-30;
        Heart(Mid,Y+225,7.f,Pink);
        Type(TEXT("Nothing tucked away yet"),Mid,Y+288,30,Ink,Room,.5f);
        Type(TEXT("Pick a piece or a kit and it will show up here."),Mid,Y+333,22,Mulberry,Room,.5f);
        Button(Mid-126,Y+376,252,54,TEXT("Browse everything"),TEXT("Category"),0,true,22);
    }
    // Pages at the right, and the piece she is looking at on the left.
    const float Pager=Last>0 ? (bHalf ? 176.f : 268.f) : 0.f;
    if (Last>0)
    {
        const float U=X+W-24-Pager, B=bHalf ? 44.f : 78.f, V=bHalf ? Y+576 : Y+584, H=bHalf ? 28 : 42;
        if (HUD.Shelf>0) Button(U,V,B,H,bHalf ? TEXT("<") : TEXT("Back"),TEXT("Shelf"),HUD.Shelf-1,false,19);
        if (HUD.Shelf<Last) Button(U+Pager-B,V,B,H,bHalf ? TEXT(">") : TEXT("Next"),TEXT("Shelf"),HUD.Shelf+1,false,19);
        Type(FString::Printf(TEXT("%d  /  %d"),HUD.Shelf+1,Last+1),U+Pager*.5f,V+H*.5f+1,20,Ink,Pager-2*B-8,.5f);
    }
    const float Room=W-62-(Pager>0 ? Pager+16 : 0);
    if (HUD.UnderCursor!=INDEX_NONE)
    {
        const auto& Block=City.Blocks[HUD.UnderCursor];
        const bool bHers=Game.Evening.Unlocked(Block.Id);
        const FString Name=bHers ? Block.Name : FString(TEXT("Not in the purse yet"));
        Type(Name,X+31,Y+590,21,Ink,Room);
        const float After=X+31+FMath::Min(Room,Measure(Name,21))+20;
        if (bHers || Game.bGamepad)
            Type(Game.bGamepad ? TEXT("LT RT shelf    /    LB RB page") : TEXT("1 to 9 keeps it on that key"),After,Y+591,16,Berry,FMath::Max(0.f,X+31+Room-After));
        FString Line=bHers ? Block.Line : Game.Evening.Hint(Block.Id);
        if (Line.IsEmpty() && !Block.Members.IsEmpty())
            Line=FString::Printf(TEXT("%d pieces, already arranged."),Block.Members.Num());
        Type(Line,X+31,Y+619,20,Mulberry,bHalf ? W-62 : Room);
        return;
    }
    FString Note=bRecent ? FString::Printf(TEXT("Your last %d picks, newest first"),Index.Num()) :
        FString::Printf(TEXT("%d %s%s"),Index.Num(),Shelves[HUD.Category]==TEXT("Kits") ? TEXT("kit") : TEXT("piece"),Index.Num()==1 ? TEXT("") : TEXT("s"));
    if (bRecent && Index.IsEmpty()) Note=TEXT("An empty pocket");
    Note+=Game.bGamepad ? TEXT("    /    LT RT shelf    /    LB RB page    /    A take it") :
        bHalf ? TEXT("    /    Scroll for more") : TEXT("    /    Scroll for more, click one to take it out");
    Type(Note,X+31,bHalf ? Y+619 : Low,20,Ink,bHalf ? W-62 : Room);
}
