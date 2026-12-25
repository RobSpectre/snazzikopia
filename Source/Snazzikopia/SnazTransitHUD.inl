// The night bus uses the same hand-punched paper, lines and ink as the date
// map. Destination labels are built from the live route, never from player saves.
void FSnazOverlay::BusPanel()
{
    using namespace SnazPrint;
    const auto& Line=Game.Street;
    const float X=Width*.5f-508, Y=Height*.5f-292;
    PaperPanel(TEXT("Night bus"),X,Y,1016,584);
    Notched(X+271,Y+12,92,46,Honey,7);
    Type(TEXT("M14"),X+317,Y+34,29,Ink,81,.5f);
    Type(TEXT("Free rides all night"),X+838,Y+34,22,Mint,424,1);
    const int32 Origin=Line.BusStop();
    Type(TEXT("From"),X+34,Y+111,21,Berry,64);
    Type(Line.BusName(Origin),X+102,Y+109,31,Ink,339);
    Type(Game.bGamepad?TEXT("Choose a stop and press A"):TEXT("Choose a stop or press 1–8"),
        X+975,Y+111,21,Berry,418,1);
    static const TCHAR* const Near[]={
        TEXT("Brandy Library and the cats"),TEXT("Beauty & Essex and Bowery Ballroom"),
        TEXT("The boardwalk and Sideshow"),TEXT("Marathon start and Sunday Service"),
        TEXT("Queensboro Bridge"),TEXT("Irving Plaza and the neighborhood"),
        TEXT("Carnegie Hall and Terminal 5"),TEXT("The finish line")};
    static_assert(UE_ARRAY_COUNT(Near)==FSnazStreet::BusCount());
    // A pair of printed stop lists, with numbered transfer punches.
    for (int32 I=0; I<Line.BusCount(); ++I)
    {
        const float U=X+26+I/4*489, V=Y+148+I%4*90;
        const bool bHere=I==Origin;
        const bool bFocus=!bHere && Region(U,V,473,83,TEXT("BusRide"),I);
        if (bFocus || bHere) Notched(U,V,473,83,bFocus?Ink:Pulp,5);
        else Rect(U+82,V+81,375,2,Pulp);
        Rect(U+38,V-4,6,91,bFocus?Mint:Berry);
        Notched(U+17,V+17,48,48,bFocus?Honey:bHere?Berry:Ink,12);
        Type(FString::FromInt(I+1),U+41,V+40,26,bFocus?Ink:Paper,40,.5f);
        Type(Line.BusName(I),U+82,V+25,26,bFocus?Paper:Ink,277);
        Type(Near[I],U+82,V+56,19,bFocus?Mint:Mulberry,380);
        if (bHere) Type(TEXT("HERE"),U+451,V+25,17,Berry,83,1);
        if (bFocus)
        {
            Type(TEXT("Board"),U+423,V+25,19,Honey,76,1);
            Stroke(U+432,V+25,U+453,V+25,3,Honey);
            Stroke(U+453,V+25,U+444,V+17,3,Honey);
            Stroke(U+453,V+25,U+444,V+33,3,Honey);
        }
    }
    for (int32 I=0;I<39;++I) Rect(X+25+I*25,Y+520,14,2,Berry);
    if (Game.Toast.IsEmpty())
    {
        Type(TEXT("One seat for Snazzica. Four tiny stowaways ride free."),X+34,Y+548,21,Ink,750);
        // No peeking at friends she has yet to meet.
        for (int32 I=0;I<4;++I)
        {
            const bool bMet=I<2 ? Game.DateStep>0 : Game.Visited.Contains(I==2 ? TEXT("coney") : TEXT("golf"));
            Sticker(SnazSticker::Fleur+I,X+816+48*I,Y+550,48,bMet ? FLinearColor::White : Dye(94,58,98));
        }
    }
    else Type(Game.Toast,X+34,Y+548,21,Berry,939);
}

void FSnazOverlay::BusStatus()
{
    using namespace SnazPrint;
    const auto& Line=Game.Street;
    const float X=Width*.5f-345;
    Region(X,20,690,93);
    Notched(X,20,690,93,Ink,8);
    Notched(X+14,32,89,48,Honey,5);
    Type(TEXT("M14"),X+58,55,27,Ink,77,.5f);
    Type(TEXT("To ")+Line.BusName(Line.BusDestination()),X+121,54,30,Paper,362);
    Button(X+508,33,167,45,Game.bGamepad?TEXT("Get off    B"):TEXT("Get off    Esc"),TEXT("Stop"),0,true,20);
    const float Distance=658.f*FMath::Clamp(Line.BusProgress(),0.f,1.f);
    Rect(X+16,92,658,4,Mulberry);
    if (Distance>0) Rect(X+16,92,Distance,4,Mint);
    Notched(X+10+Distance,88,12,12,Honey,3);
    if (!Game.Toast.IsEmpty())
    {
        Notched(X+42,Height-78,606,52,Ink);
        Type(Game.Toast,X+345,Height-52,22,Mint,576,.5f);
    }
}

void FSnazOverlay::StreetStatus()
{
    using namespace SnazPrint;
    const auto& Street=Game.Street;
    const int32 Heat=FMath::Clamp(Street.Heat(),0,6);
    if (Heat>0)
    {
        // Six five-point enamel badges. The entire strip disappears at zero.
        const float X=Width-390, Y=Player.bDriving?20:201;
        Region(X,Y,370,58);
        Notched(X,Y,370,58,Ink,7);
        Type(TEXT("WANTED"),X+16,Y+29,21,Heat<4?Honey:Pink,91);
        TArray<FCanvasUVTri> Badges;
        Badges.Reserve(60);
        for (int32 I=0;I<6;++I)
        {
            const float CX=X+133+I*42, CY=Y+29;
            const bool bLit=I<Heat;
            const FLinearColor Color=bLit?(I<3?Honey:Pink):Dye(135,105,137);
            // Five filled points and an inner notch, distinct from the four-ray
            // lights that mark destinations on the date map.
            for (int32 J=0;J<5;++J)
            {
                const double A=J*2.*UE_DOUBLE_PI/5.-UE_DOUBLE_PI*.5;
                const FVector2D Mid(CX,CY);
                const auto Dot=[&](double Angle,double R)
                {
                    return Mid+FVector2D(FMath::Cos(Angle)*R,FMath::Sin(Angle)*R);
                };
                const auto P=Dot(A,17.), R=Dot(A+.2*UE_DOUBLE_PI,8.2), L=Dot(A-.2*UE_DOUBLE_PI,8.2);
                if (bLit) Face(Badges,Mid*Scale,L*Scale,P*Scale,R*Scale,Color);
                else
                {
                    // One polygonal outline for each empty point.
                    const auto Inner=Mid*.25;
                    Face(Badges,L*Scale,P*Scale,(P*.75+Inner)*Scale,(L*.75+Inner)*Scale,Color);
                    Face(Badges,P*Scale,R*Scale,(R*.75+Inner)*Scale,(P*.75+Inner)*Scale,Color);
                }
            }
        }
        Surface.K2_DrawTriangle(nullptr,MoveTemp(Badges));
    }
    if (Player.bBuilding || Player.bFlying) return;
    const float Bottom=Height-20;
    if (!Player.bDriving)
    {
        const FString Message=Street.Prompt();
        if (!Message.IsEmpty())
        {
            Button(20,Bottom-109,314,48,Message+(Game.bGamepad?TEXT("    LT"):TEXT("    G")),
                   TEXT("StreetUse"),0,true,20);
        }
        return;
    }
    const float Right=Width-390, Top=Heat?87:20;
    Region(Right,Top,370,56);
    Notched(Right,Top,370,56,Ink);
    Button(Right+5,Top+5,116,46,Game.bGamepad?TEXT("Map   View"):TEXT("Map   M"),TEXT("Map"));
    Button(Right+126,Top+5,117,46,Game.bGamepad?TEXT("M14 bus"):TEXT("M14   V"),TEXT("Bus"));
    Button(Right+248,Top+5,117,46,Game.bGamepad?TEXT("Help   Menu"):TEXT("Help   H"),TEXT("Help"));
    const bool bTaken=Street.Stolen();
    const float X=20,Y=Bottom-103;
    Region(X,Y,404,103);
    Notched(X,Y,404,103,Ink,6);
    const double Speed=Player.StreetSpeed();
    const int32 Mph=FMath::RoundToInt(Speed*.02236936);
    Type(FString::FromInt(Mph),X+76,Y+35,50,Paper,67,1);
    Type(TEXT("MPH"),X+85,Y+42,17,Mint,46);
    const FString Trick=Player.Drive.Status();
    const FString Model=bTaken?Street.VehicleName():
        (Game.Shop.Kart()==0?TEXT("Jess’s Prius"):Game.Shop.Kart()==1?TEXT("Rob’s E63 AMG"):TEXT("Traffas Combine"));
    Type(Trick.IsEmpty()?Model:Trick,X+145,Y+33,Trick.IsEmpty()?23:29,Trick.IsEmpty()?Paper:Honey,243);
    for (int32 I=0; I<28; ++I)
        Rect(X+13+I*13.5f,Y+63,11,5,(I+.3f)*1450./28.>Speed?Mulberry:I<20?Mint:Pink);
    Type(Game.bGamepad?TEXT("Hold A to slide     RT to boost"):TEXT("Hold Space to slide     Shift to boost"),
         X+14,Y+84,18,Paper,378);
    Button(Width-226,Bottom-58,206,58,
           bTaken?(Game.bGamepad?TEXT("Get out    LT"):TEXT("Get out    G")):
                  (Game.bGamepad?TEXT("Park kart    R3"):TEXT("Park kart    K")),
           bTaken?TEXT("StreetUse"):TEXT("ShopRide"),0,true,22);
}
