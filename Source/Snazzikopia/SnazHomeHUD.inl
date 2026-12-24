// The building belt stays with Snazzica. Rob's controls occupy the far side
// of the gate so the two cursors can share the whole central plot.
void FSnazOverlay::House()
{
    using namespace SnazPrint;
    const FSnazHome& Home=Game.Home;
    const auto& Block=City.Blocks[Home.Index];
    const float Right=Width-290.f;
    const float Mid=Width*.5f;
    Region(20,20,273,86);
    Notched(20,20,273,86,Ink,7);
    Heart(47,46,3.f,Pink);
    Type(TEXT("East Village"),71,46,27,Paper,202);
    Type(FString::Printf(TEXT("Our place    /    %d pieces"),Player.CountLot(Home.Min(),Home.Max())),
        40,81,19,Mint,233);
    Region(Right,20,270,233);
    Notched(Right,20,270,233,Ink,7);
    Piece(Block,Right+44,65,53);
    Type(TEXT("Rob    /    P2"),Right+84,46,21,Mint,170);
    Type(Block.Name,Right+84,75,23,Paper,170);
    Rect(Right+15,100,240,2,Mulberry);
    const TCHAR* Pad[]={TEXT("Walk     LS     Aim     RS"),TEXT("LB / RB    Pick a piece"),
        TEXT("RT   Place     LT   Erase"),TEXT("X   Rotate     Y   Copy P1")};
    const TCHAR* Keys[]={TEXT("Numpad    /    Arrow keys"),TEXT("PgUp / PgDn    Pick a piece"),
        TEXT("Ins    Place    Del    Erase"),TEXT("End   Rotate    Home   Copy")};
    for (int32 I=0;I<4;++I)
        Type(Home.bKeys?Keys[I]:Pad[I],Right+19,122+I*25,19,Paper,232);
    Button(Right+10,207,250,37,Home.bKeys?TEXT("Leave    U"):TEXT("Leave    Menu"),TEXT("Join"),0,false,18);
    Button(20,117,132,42,Player.bBuilding ?
        (Game.bGamepad?TEXT("Walk   X"):TEXT("Walk   B")) :
        (Game.bGamepad?TEXT("Build   X"):TEXT("Build   B")),TEXT("Build"),0,false,19);
    Button(158,117,135,42,Game.bGamepad?TEXT("Map   View"):TEXT("Map   M"),TEXT("Map"),0,false,19);
    if (Player.bBuilding) Belt();
    else Button(20,Height-66,242,46,Game.bGamepad?TEXT("Choose pieces   Y"):TEXT("Choose pieces   Tab"),TEXT("Catalog"),0,true,20);
    const FString Note=Home.HintTime>0 ? Home.Hint : Game.Toast;
    if (!Note.IsEmpty())
    {
        const float W=FMath::Min(510.f,Measure(Note,20)+38.f);
        Notched(Mid-W*.5f,22,W,42,Paper);
        Type(Note,Mid,43,20,Ink,W-22,.5f);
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
    Notched(CX+12,CY-32,36,23,Ink,3);
    Type(TEXT("P2"),CX+30,CY-21,16,AimColor,28,.5f);
}
