// The building belt stays with Snazzica. Rob's controls occupy the far side
// of the gate so the two cursors can share the whole central plot.
void FSnazOverlay::House()
{
    using namespace SnazPrint;
    const FSnazHome& Home=Game.Home;
    const auto& Block=City.Blocks[Home.Index];
    const float Right=Width-290.f, Middle=Right+135.f;
    const float Mid=Width*.5f;
    // Her open handpurse lies over the left half. His card and cursor stay.
    const bool bShelf=Game.Screen==TEXT("Catalog");
    if (!bShelf) CursorFrame();

    constexpr float Low=318.f;
    Region(Right,20,270,Low-20);
    Notched(Right,20,270,Low-20,Ink,7);
    Type(TEXT("Rob    /    P2"),Right+19,43,21,Mint,190);
    Sticker(SnazSticker::Rob,Right+240,45,42);
    // The piece in his hand between the one before and the one after it.
    Notched(Middle-35,62,70,62,Mulberry,4);
    Piece(Block,Middle,93,50);
    if (Home.Shelf().Num()>1)
    {
        Piece(City.Blocks[Home.Along(-1)],Middle-62,95,30);
        Piece(City.Blocks[Home.Along(1)],Middle+62,95,30);
        const bool bLetters=Home.bKeys && Home.bLetters;
        Type(bLetters ? TEXT("[") : Home.bKeys ? TEXT("PgUp") : TEXT("LB"),Right+27,95,15,Pulp,44,.5f);
        Type(bLetters ? TEXT("]") : Home.bKeys ? TEXT("PgDn") : TEXT("RB"),Right+243,95,15,Pulp,44,.5f);
    }
    Type(Block.Name,Middle,140,22,Paper,244,.5f);
    Type(FString::Printf(TEXT("%s    %s  next shelf"),*Block.Category,
        !Home.bKeys ? TEXT("D-pad") : Home.bLetters ? TEXT("'") : TEXT("+")),Middle,161,16,Mint,244,.5f);
    Rect(Right+15,175,240,2,Mulberry);
    // What to press on the left, in the colour of a key, and what it does.
    struct FKeys { const TCHAR *Key, *Does; };
    static const FKeys Pad[]={{TEXT("LS"),TEXT("Walk")},{TEXT("RS"),TEXT("Aim")},{TEXT("RT"),TEXT("Place")},{TEXT("LT"),TEXT("Erase")},
        {TEXT("X"),TEXT("Rotate")},{TEXT("Y"),TEXT("Copy P1")},{TEXT("B"),TEXT("Use")},{TEXT("A"),TEXT("Aim slowly")}};
    static const FKeys Numbers[]={{TEXT("8 4 6 2"),TEXT("Walk")},{TEXT("Arrows"),TEXT("Aim")},{TEXT("0  Ins"),TEXT("Place")},{TEXT(".  Del"),TEXT("Erase")},
        {TEXT("1  End"),TEXT("Rotate")},{TEXT("7  Home"),TEXT("Copy P1")},{TEXT("5"),TEXT("Use")},{TEXT("I J K L"),TEXT("Walk too")}};
    static const FKeys Letters[]={{TEXT("I J K L"),TEXT("Walk")},{TEXT("Arrows"),TEXT("Aim")},{TEXT("O"),TEXT("Place")},{TEXT("Bksp"),TEXT("Erase")},
        {TEXT("\\"),TEXT("Rotate")},{TEXT("Home"),TEXT("Copy P1")},{TEXT(";"),TEXT("Use")},{TEXT("8 4 6 2"),TEXT("Walk too")}};
    const FKeys* Rows=!Home.bKeys ? Pad : Home.bLetters ? Letters : Numbers;
    for (int32 I=0; I<8; ++I)
    {
        const float X=Right+(I&1 ? 139.f : 17.f), Y=190.f+(I/2)*22, W=Measure(Rows[I].Key,16);
        Type(Rows[I].Key,X,Y,16,Honey,62);
        Type(Rows[I].Does,X+W+8,Y,17,Paper,(I&1 ? 118.f : 114.f)-W);
    }
    Button(Right+10,274,250,35,Home.bKeys?TEXT("Leave    U"):TEXT("Leave    Menu"),TEXT("Join"),0,false,18);

    if (!bShelf)
    {
        Region(20,20,273,86);
        Notched(20,20,273,86,Ink,7);
        Heart(47,46,3.f,Pink);
        Type(TEXT("East Village"),71,46,27,Paper,202);
        const int32 Pieces=Player.CountLot(Home.Min(),Home.Max());
        Type(FString::Printf(TEXT("Our place    /    %d %s"),Pieces,Pieces==1 ? TEXT("piece") : TEXT("pieces")),40,81,19,Mint,233);
        Button(20,117,132,42,Player.bBuilding ?
            (Game.bGamepad?TEXT("Walk   X"):TEXT("Walk   B")) :
            (Game.bGamepad?TEXT("Build   X"):TEXT("Build   B")),TEXT("Build"),0,false,19);
        Button(158,117,135,42,Game.bGamepad?TEXT("Map   View"):TEXT("Map   M"),TEXT("Map"),0,false,19);
        if (Player.bBuilding) Belt();
        else Button(20,Height-66,242,46,Game.bGamepad?TEXT("Choose pieces   Y"):TEXT("Choose pieces   Tab"),TEXT("Catalog"),0,true,20);
    }
    const FString Note=Home.HintTime>0 ? Home.Hint : bShelf ? FString() : Game.Toast;
    if (!Note.IsEmpty())
    {
        const float W=FMath::Min(510.f,Measure(Note,20)+38.f);
        // Over the purse it would be read by the wrong person.
        const float X=bShelf ? Width-20.f-W*.5f : Mid, Y=bShelf ? Low+12.f : 22.f;
        Notched(X-W*.5f,Y,W,42,Paper);
        Type(Note,X,Y+21,20,Ink,W-22,.5f);
    }
    if (!bShelf && Player.bBuilding) { PromptTag(Width-20,Low+12); CursorTag(); }
    else if (!bShelf && !Game.Prompt.IsEmpty() && !(Game.bGamepad && Player.bFlying))
    {
        const float W=FMath::Clamp(Measure(Game.Prompt,24)+120.f,248.f,560.f), Foot=Height-26.f;
        const bool bOver=Region(Mid-W*.5f,Foot-53,W,53,TEXT("Talk"));
        Notched(Mid-W*.5f-3,Foot-56,W+6,59,Ink);
        Notched(Mid-W*.5f,Foot-53,W,53,bOver ? Mint : Honey);
        Type(Game.Prompt,Mid-W*.5f+21,Foot-27,24,Ink,W-112);
        Notched(Mid+W*.5f-80,Foot-44,68,35,Ink,3);
        Type(Game.bGamepad ? TEXT("A") : TEXT("Enter"),Mid+W*.5f-46,Foot-27,18,Paper,55,.5f);
    }
    // His own offer floats over the piece it is about.
    FVector Spot;
    FVector2D Mark;
    FBox2D Taken(ForceInit);
    if (const FString Offer=Game.House.GuestPrompt(Game,&Spot); !Offer.IsEmpty() &&
        Game.ProjectWorldLocationToScreen(Spot+FVector(0,0,118),Mark))
    {
        const FString Text=(!Home.bKeys ? TEXT("B    ") : Home.bLetters ? TEXT(";    ") : TEXT("Num 5    "))+Offer;
        const float W=Measure(Text,18)+24.f;
        const float X=FMath::Clamp(float(Mark.X/Scale)-W*.5f,8.f,Width-W-8.f), Y=FMath::Max(float(Mark.Y/Scale)-30.f,8.f);
        Notched(X,Y,W,30,Ink,4);
        Type(Text,X+W*.5f,Y+15,18,Mint,W-12,.5f);
        Taken=FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+30));
    }
    const float CX=Home.Cursor.X/Scale, CY=Home.Cursor.Y/Scale;
    const auto AimColor=Home.bCanPlace ? Mint : Home.bCanErase ? Honey : Pink;
    for (int32 I=0; I<2; ++I)
    {
        const float Thick=I==0?6:3;
        const auto C=I==0?Ink:AimColor;
        for (const int32 Side : {-1,1})
        {
            Stroke(CX+4*Side,CY,CX+15*Side,CY,Thick,C);
            Stroke(CX,CY+4*Side,CX,CY+15*Side,Thick,C);
        }
    }
    // His name goes under the cursor when the offer is over it.
    const bool bUnder=Taken.bIsValid && Taken.Intersect(FBox2D(FVector2D(CX+12,CY-32),FVector2D(CX+48,CY-9)));
    const float Tag=bUnder ? CY+9 : CY-32;
    Notched(CX+12,Tag,36,23,Ink,3);
    Type(TEXT("P2"),CX+30,Tag+11,16,AimColor,28,.5f);
}
