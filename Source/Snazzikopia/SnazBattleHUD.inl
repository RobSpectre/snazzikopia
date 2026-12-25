// Included once, after FSnazOverlay in SnazHUD.cpp.

// Her time at the finish line, as large as it deserves, with nothing else on
// the screen but the street and four pets.
struct FSnazTape
{
    static void Draw(FSnazOverlay& Art)
    {
        using namespace SnazPrint;
        const auto& Game=Art.Game;
        const float Mid=Art.Width*.5f, Size=118.f;
        const float W=FMath::Clamp(Art.Measure(Game.Banner,Size)+150.f,560.f,Art.Width-60.f), X=Mid-W*.5f, Y=34.f;
        // The tape she just broke, still in the air on both sides.
        for (const float Side : {-1.f,1.f})
        {
            const float From=Side<0.f ? 0.f : X+W-14.f, To=Side<0.f ? X+14.f : Art.Width;
            Art.Rect(From,Y+62,To-From,34,Pink);
            for (float At=From+12.f; At<To-20.f; At+=44.f) Art.Rect(At,Y+75,22,8,Paper);
        }
        Art.Notched(X,Y,W,158,Ink,12);
        Art.Notched(X+9,Y+9,W-18,140,Mulberry,9);
        Art.Star(X+42,Y+66,5,Honey);
        Art.Star(X+W-42,Y+66,5,Honey);
        Art.Type(Game.Banner,Mid,Y+66,Size,Paper,W-130,.5f);
        Art.Type(Game.BannerNote,Mid,Y+127,25,Mint,W-60,.5f);
    }
};

// A face the size of a coat button. One triangle list per portrait, in units
// of its radius with +Y down, so four of them cost four draws.
struct FSnazPetFace
{
    FSnazOverlay& Art;
    float X, Y, R, Light;
    TArray<FCanvasUVTri> Tris;

    static FLinearColor Hex(uint32 Rgb,float Light)
    {
        FLinearColor C=SnazPrint::Dye(Rgb>>16&255,Rgb>>8&255,Rgb&255);
        const float Gray=.09f+.12f*(C.R+C.G+C.B);
        return FLinearColor(FMath::Lerp(Gray,C.R,Light),FMath::Lerp(Gray,C.G,Light),FMath::Lerp(Gray,C.B,Light),1.f);
    }
    FVector2D At(float U,float V) const { return FVector2D(X+U*R,Y+V*R)*Art.Scale; }
    void Tri(FVector2D A,FVector2D B,FVector2D C,uint32 Rgb)
    {
        auto& T=Tris.AddDefaulted_GetRef();
        T.V0_Pos=At(A.X,A.Y); T.V1_Pos=At(B.X,B.Y); T.V2_Pos=At(C.X,C.Y);
        T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        T.V0_Color=T.V1_Color=T.V2_Color=Hex(Rgb,Light);
    }
    void Oval(float U,float V,float A,float B,uint32 Rgb,float Turn=0.f)
    {
        constexpr int32 Sides=18;
        const float C=FMath::Cos(Turn), S=FMath::Sin(Turn);
        auto Rim=[&](int32 I)
        {
            const float T=I*2.f*PI/Sides, P=A*FMath::Cos(T), Q=B*FMath::Sin(T);
            return FVector2D(U+C*P-S*Q,V+S*P+C*Q);
        };
        for (int32 I=0; I<Sides; ++I) Tri(FVector2D(U,V),Rim(I),Rim(I+1),Rgb);
    }
    // A stroke along the bottom of an oval. Mouths and happy eyes.
    void Curve(float U,float V,float A,float B,float From,float To,float Weight,uint32 Rgb)
    {
        constexpr int32 Steps=8;
        auto Edge=[&](int32 I,float Side)
        {
            // Pointed ends, like one pull of a brush.
            const float S=float(I)/Steps, T=FMath::Lerp(From,To,S), W=Side*Weight*(.35f+.65f*FMath::Sin(S*PI));
            return FVector2D(U+(A+W)*FMath::Cos(T),V+(B+W)*FMath::Sin(T));
        };
        for (int32 I=0; I<Steps; ++I)
        {
            Tri(Edge(I,-1.f),Edge(I,1.f),Edge(I+1,1.f),Rgb);
            Tri(Edge(I,-1.f),Edge(I+1,1.f),Edge(I+1,-1.f),Rgb);
        }
    }
    // The part of an eyelid beyond a chord across the eye.
    void Lid(float U,float V,float Size,float Chord,float Side,uint32 Rgb)
    {
        constexpr int32 Steps=10;
        const float From=FMath::Asin(Chord);
        auto Rim=[&](int32 I)
        {
            const float T=FMath::Lerp(From,PI-From,float(I)/Steps);
            return FVector2D(U+Size*FMath::Cos(T),V+Side*Size*FMath::Sin(T));
        };
        for (int32 I=1; I<Steps; ++I) Tri(Rim(0),Rim(I),Rim(I+1),Rgb);
    }
    // Upper is how far the lid has come down, Cheek how far a smile has
    // pushed the lower one up. Look slides the pupil towards the rival.
    void Eye(float U,float V,float Size,uint32 Iris,uint32 Skin,float Upper=0.f,float Cheek=0.f,float Look=0.f)
    {
        Oval(U,V,Size,Size*1.08f,0x1a1020);
        Oval(U,V+.01f,Size*.84f,Size*.90f,Iris);
        Oval(U+Look*Size,V+.02f,Size*.50f,Size*.64f,0x1a1020);
        Oval(U+(Look-.24f)*Size,V-Size*.30f,Size*.27f,Size*.27f,0xffffff);
        Oval(U+(Look+.26f)*Size,V+Size*.34f,Size*.13f,Size*.13f,0xffffff);
        if (Upper>0.f)
        {
            Lid(U,V,Size*1.16f,.86f-2.f*Upper,-1.f,Skin);
            Oval(U,V-Size*(1.f-2.3f*Upper),Size*1.16f,Size*.12f,0x1a1020);
        }
        if (Cheek>0.f) Lid(U,V+.02f,Size*1.2f,.86f-2.f*Cheek,1.f,Skin);
    }

    void Draw(int32 Who)
    {
        using namespace SnazDuel;
        switch (Who)
        {
        case Fleur:
            Oval(0,0,1,1,0x7a3fa8);
            Tri({-.84f,-.86f},{-.14f,-.50f},{-.74f,-.04f},0x2c2434);
            Tri({.84f,-.86f},{.14f,-.50f},{.74f,-.04f},0xe0883f);
            Tri({-.71f,-.64f},{-.34f,-.42f},{-.64f,-.20f},0xe0718c);
            Tri({.71f,-.64f},{.34f,-.42f},{.64f,-.20f},0xffb6a2);
            Oval(0,.10f,.76f,.62f,0x3a2a38);
            Oval(.42f,.02f,.36f,.48f,0xe0883f,.12f);
            Oval(-.50f,.36f,.26f,.24f,0xe0883f,.5f);
            Oval(-.28f,-.26f,.20f,.13f,0xe0883f,-.4f);
            Tri({-.11f,-.50f},{.13f,-.50f},{.02f,.24f},0xffd2a4);
            // Eyes on the prize. She has already decided how this ends.
            Eye(-.33f,.04f,.27f,0xffb52e,0x3a2a38,.22f,.10f,.24f);
            Eye(.35f,.04f,.27f,0xffb52e,0xe0883f,.13f,.10f,.24f);
            Tri({-.60f,.01f},{-.50f,-.10f},{-.75f,-.15f},0x1a1020);
            Tri({.62f,-.03f},{.52f,-.14f},{.77f,-.19f},0x1a1020);
            Oval(.38f,-.34f,.13f,.035f,0x3a2a38,-.12f);
            Oval(-.13f,.42f,.21f,.16f,0xffd2a4);
            Oval(.13f,.42f,.21f,.16f,0xffd2a4);
            Oval(-.54f,.37f,.12f,.07f,0xff8f86);
            Oval(.56f,.37f,.12f,.07f,0xff7f78);
            // One corner of the mouth knows more than the other.
            Curve(-.10f,.36f,.11f,.10f,.1f,2.7f,.026f,0x3a1b30);
            Curve(.17f,.33f,.18f,.16f,-.35f,2.75f,.032f,0x3a1b30);
            Tri({.17f,.49f},{.27f,.46f},{.24f,.59f},0xffffff);
            break;
        case Molly:
            Oval(0,0,1,1,0x1fae9e);
            Tri({-.80f,-.82f},{-.12f,-.58f},{-.72f,-.02f},0x2c2434);
            Tri({.80f,-.82f},{.12f,-.58f},{.72f,-.02f},0xe0883f);
            Tri({-.68f,-.62f},{-.32f,-.46f},{-.62f,-.2f},0xffa592);
            Tri({.68f,-.62f},{.32f,-.46f},{.62f,-.2f},0xffa592);
            for (const float Side : {-1.f,1.f})
                for (int32 I=0; I<3; ++I) Oval(Side*(.62f-.05f*I),.12f+.19f*I,.25f,.17f,0xfff8e6,Side*.35f*(1-I));
            Oval(0,.14f,.74f,.62f,0xfff8e6);
            Oval(-.36f,-.14f,.34f,.31f,0xe0883f,-.4f);
            Oval(.36f,-.14f,.34f,.31f,0x2c2434,.4f);
            Oval(0,.02f,.15f,.52f,0xfff8e6);
            Oval(0,.42f,.36f,.21f,0xffffff);
            Eye(-.32f,.06f,.27f,0x6fe0b0,0xfff8e6,0.f,.05f);
            Eye(.32f,.06f,.27f,0x6fe0b0,0xfff8e6,0.f,.05f);
            Oval(-.33f,-.33f,.09f,.045f,0xfff8e6,-.3f);
            Oval(.33f,-.33f,.09f,.045f,0xfff8e6,.3f);
            Oval(-.55f,.36f,.13f,.08f,0xffa9a6);
            Oval(.55f,.36f,.13f,.08f,0xffa9a6);
            // Mid-mew, and delighted about it.
            Oval(0,.50f,.11f,.12f,0x5b2340);
            Oval(0,.56f,.08f,.06f,0xff7d98);
            Curve(-.11f,.36f,.12f,.10f,0.f,2.8f,.026f,0x3a2230);
            Curve(.11f,.36f,.12f,.10f,.34f,3.14f,.026f,0x3a2230);
            break;
        case Ada:
            Oval(0,0,1,1,0xff5da5);
            Oval(0,.76f,.60f,.16f,0x241c30);
            for (int32 I=-2; I<=2; ++I) Oval(I*.24f,.78f+.03f*(4-I*I)-.06f,.06f,.06f,0xd8e7f3);
            Oval(-.70f,.02f,.25f,.52f,0x3d373f,.16f);
            Oval(.70f,.02f,.25f,.52f,0x3d373f,-.16f);
            Oval(0,.04f,.66f,.62f,0xf5e9d9);
            for (int32 I=-3; I<=3; ++I)
            {
                Oval(I*.17f,-.42f+.03f*I*I,.14f,.27f,I&1 ? 0xf5e9d9 : 0xc8c3bb,I*.24f);
                Oval(I*.15f,.52f-.025f*I*I,.11f,.19f,I&1 ? 0xfff9ef : 0xe5dbce,I*-.2f);
            }
            Oval(0,.32f,.40f,.23f,0xfff9ef);
            Eye(-.31f,-.04f,.24f,0xa2603d,0xf5e9d9,0.f,.05f);
            Eye(.31f,-.04f,.24f,0xa2603d,0xf5e9d9,0.f,.05f);
            // A grin with her tongue out and the one big fang.
            Oval(0,.42f,.25f,.17f,0x5b2338);
            Oval(0,.35f,.30f,.11f,0xfff9ef);
            Oval(-.05f,.55f,.12f,.15f,0xff7d98);
            Oval(-.05f,.52f,.02f,.10f,0xe85c7f);
            Tri({.10f,.42f},{.24f,.40f},{.19f,.60f},0xffffff);
            Curve(-.14f,.33f,.15f,.11f,.1f,3.05f,.024f,0x5b3a40);
            Curve(.14f,.33f,.15f,.11f,.1f,3.05f,.024f,0x5b3a40);
            Oval(0,.21f,.17f,.13f,0x1f1722);
            Oval(-.05f,.16f,.05f,.03f,0xffffff);
            break;
        default:
            Oval(0,0,1,1,0x4a3570);
            Oval(0,.76f,.52f,.17f,0xfff6de);
            for (int32 I=-2; I<=2; ++I) Oval(I*.21f,.78f,.03f,.12f,0xd9c7ac);
            Oval(0,.18f,.72f,.52f,0xffd586);
            Oval(0,-.10f,.57f,.42f,0xff7545);
            Oval(0,-.34f,.17f,.14f,0x2a2138);
            Tri({-.32f,-.42f},{-.36f,-.90f},{-.06f,-.52f},0xffb548);
            Tri({.32f,-.42f},{.36f,-.90f},{.06f,-.52f},0xffb548);
            Tri({-.20f,-.46f},{0.f,-.96f},{.20f,-.46f},0xffd05e);
            Oval(0,-.48f,.34f,.09f,0xffb548);
            Oval(0,-.62f,.06f,.07f,0xff5da5);
            // Half asleep, entirely in charge and secretly very fond of you.
            Eye(-.34f,.04f,.25f,0xffc64f,0xff7545,.24f,.06f);
            Eye(.34f,.04f,.25f,0xffc64f,0xff7545,.24f,.06f);
            Oval(-.09f,.27f,.03f,.04f,0x2a2138);
            Oval(.09f,.27f,.03f,.04f,0x2a2138);
            Oval(-.54f,.36f,.11f,.07f,0xff9a78);
            Oval(.54f,.36f,.11f,.07f,0xff9a78);
            Curve(0,.28f,.40f,.19f,.25f,2.9f,.03f,0x7a3a35);
            Oval(.10f,.55f,.035f,.10f,0xe84258);
            Tri({.07f,.62f},{.13f,.62f},{.01f,.76f},0xe84258);
            Tri({.07f,.62f},{.13f,.62f},{.21f,.76f},0xe84258);
            break;
        }
        if (Who==SnazDuel::Fleur || Who==SnazDuel::Molly)
        {
            const uint32 Hair=Who==SnazDuel::Fleur ? 0xffe2b0 : 0x5a4a58;
            Tri({-.075f,.27f},{.075f,.27f},{0.f,.37f},0xf0627f);
            for (const float Side : {-1.f,1.f})
                for (int32 I=0; I<2; ++I) Oval(Side*.66f,.38f+.11f*I,.22f,.014f,Hair,Side*(I ? .10f : -.16f));
        }
        Art.Surface.K2_DrawTriangle(nullptr,MoveTemp(Tris));
    }

    static void Paint(FSnazOverlay& Art,int32 Who,float X,float Y,float R,float Light=1.f)
    {
        FSnazPetFace Face{Art,X,Y,R,Light};
        Face.Draw(Who);
    }
    static void Paw(FSnazOverlay& Art,float X,float Y,float R,uint32 Rgb)
    {
        FSnazPetFace Print{Art,X,Y,R,1.f};
        Print.Oval(0,.34f,.56f,.44f,Rgb);
        for (int32 I=0; I<4; ++I)
            Print.Oval(-.72f+.48f*I,I%3 ? -.52f : -.14f,.20f,.27f,Rgb,(I-1.5f)*.24f);
        Art.Surface.K2_DrawTriangle(nullptr,MoveTemp(Print.Tris));
    }
    static void Dot(FSnazOverlay& Art,float X,float Y,float R,uint32 Rgb)
    {
        FSnazPetFace Disc{Art,X,Y,R,1.f};
        Disc.Oval(0,0,1,1,Rgb);
        Art.Surface.K2_DrawTriangle(nullptr,MoveTemp(Disc.Tris));
    }
};
void FSnazOverlay::BattlePanel()
{
    using namespace SnazPrint;
    using SnazDuel::EPhase;
    const auto& Duel=Game.Battle;
    const auto& Round=Duel.State;
    const EPhase Phase=Round.Phase;
    const bool bAttack=Phase==EPhase::Strike;
    const bool bIncoming=Phase==EPhase::Incoming;
    const bool bThrow=Phase==EPhase::Aim;
    const bool bRetry=Phase==EPhase::Retry;
    const bool bWin=Phase==EPhase::Catch;
    const bool bCaught=Duel.Caught();
    const bool bHail=Duel.Hailing();
    const bool bLive=!bHail && (bAttack || bIncoming || bThrow);
    const FLinearColor Accent=bIncoming || bWin ? Mint : bThrow || bRetry ? Honey : Pink;
    const float CX=Width*.5f;
    const float Y=Height-171.f;
    const bool bPad=Game.bGamepad;

    // The whole arena acts as the current timing button. Leave and retry have
    // dedicated targets, so an accidental click can't restart a round.
    if (bLive || bHail) Region(0,0,Width,Height,bIncoming ? TEXT("BattleDodge") : TEXT("BattleHit"));

    // Opposite marquees leave an unobstructed sightline to both faces.
    Notched(22,22,262,88,Ink,8);
    Type(TEXT("Snazzica"),43,47,29,Paper,194);
    const FLinearColor Empty=Dye(110,76,106);
    for (int32 I=0; I<3; ++I)
    {
        Heart(56+37*I,84,3.65f,I<Round.Hearts ? Pink : Empty);
        if (I<Round.Hearts) Rect(49+37*I,78,5,3,Paper);
    }
    Type(TEXT("Hearts"),162,83,20,Pulp,92);
    Notched(Width-328,22,306,88,Ink,8);
    Type(Duel.Name(),Width-42,47,29,Paper,265,1);
    Type(TEXT("Guard"),Width-185,83,20,Pulp,104,1);
    for (int32 I=0; I<3; ++I)
    {
        const float U=Width-168.f+43.f*I;
        const auto Fill=I<Round.Guard ? Mint : Empty;
        for (int32 Row=0; Row<5; ++Row) Rect(U+4*Row,91-4*Row,34,4,Fill);
    }
    if (!bWin) Button(CX-73,22,146,44,bPad ? TEXT("Leave    B") : TEXT("Leave    Esc"),TEXT("Close"),0,false,20);

    // Whoever came along waits under her name. A lit portrait is on call.
    const bool bReady=Round.Ready();
    const float Pulse=.5f+.5f*FMath::Sin(Time*7.f);
    Notched(22,118,262,132,Ink,8);
    for (int32 Who=0; Who<SnazDuel::PetCount; ++Who)
    {
        const float PX=57+64*Who, PY=152;
        const bool bJoined=Round.Joined(Who), bActive=bJoined && Round.Pet==Who;
        if (bJoined)
        {
            const bool bOver=Region(PX-29,PY-29,58,58,TEXT("BattleAssist"),1+Who);
            if (bActive) FSnazPetFace::Dot(*this,PX,PY,28.f+(bReady ? 1.5f*Pulse : 0.f),bReady ? 0x73f5d3 : 0xffbc49);
            else if (bOver) FSnazPetFace::Dot(*this,PX,PY,27.f,0xfff2d0);
            FSnazPetFace::Paint(*this,Who,PX,PY,24.f,bActive || bOver ? 1.f : .5f);
        }
        else
        {
            FSnazPetFace::Dot(*this,PX,PY,24.f,0x402345);
            Type(TEXT("?"),PX,PY,26,Pulp,30,.5f);
        }
    }
    if (Round.Queued!=SnazDuel::Nobody)
        Type(FString::Printf(TEXT("%s is on the way!"),FSnazBattle::PetName(Round.Queued)),153,215,22,Mint,236,.5f);
    else if (bReady)
    {
        const bool bOver=Region(32,188,242,52,TEXT("BattleAssist"));
        Notched(32,188,242,52,bOver ? Honey : Mint,5);
        Type(FSnazBattle::Assist(Round.Pet),48,214,28,Ink,160);
        Notched(218,195,46,38,Ink,5);
        Type(bPad ? TEXT("Y") : TEXT("R"),241,214,25,Mint,38,.5f);
    }
    else
    {
        FSnazPetFace::Paw(*this,45,201,11.f,0xffbc49);
        const int32 Lit=Round.Meter*10/SnazDuel::FullMeter;
        for (int32 I=0; I<10; ++I) Notched(64+21*I,192,18,17,I<Lit ? Honey : Empty,3);
        Type(TEXT("Paw Meter"),34,229,20,Pulp,96);
        Type(bPad ? TEXT("LB  RB  switch") : TEXT("Q  E  switch"),272,229,20,Pulp,132,1);
    }
    // A hint for the curious. It is never needed to win.
    const int32 Fan=SnazDuel::Weakness(Round.Rival);
    Notched(Width-250,118,228,46,Ink,7);
    Type(TEXT("Soft spot"),Width-237,141,20,Pulp,86);
    FSnazPetFace::Paint(*this,Fan,Width-128,141,18.f,Round.Joined(Fan) ? 1.f : .35f);
    Type(Round.Joined(Fan) ? FSnazBattle::PetName(Fan) : TEXT("???"),Width-104,141,20,Paper,74);

    // A strip of venue lights doubles as the timing track. The same data
    // drives the physical throw, hit test, target, stud and button highlight.
    const float Left=CX-491.f;
    Notched(Left,Y,982,140,Ink,10);
    if (bHail)
    {
        // A glove thrown down, politely. Nothing moves until she picks it up.
        const float In=FMath::Min(1.f,FMath::Max(0.f,Duel.SinceStart())/.18f);
        Notched(Left+30,Y-23,FMath::Clamp(Measure(Duel.Name(),24)+48.f,150.f,420.f),46,Honey,6);
        Type(Duel.Name(),Left+54,Y+1,24,Ink,372);
        Type(Duel.Challenge(),Left+34,Y+57,28.f*(1.12f-.12f*In),Paper,640);
        FString Rules=TEXT("Strike on pink, dodge on mint, throw the Snazziball on gold.");
        if (Game.Visited.Contains(Duel.Stop())) Rules=TEXT("A friendly rematch.");
        else if (Game.Friends>0) Rules=FString::Printf(TEXT("Win, and %s joins your Snazzidex."),Duel.Name());
        Type(Rules,Left+34,Y+102,21,Pulp,640);
        Button(Left+697,Y+34,255,72,bPad ? TEXT("You’re on    A") : TEXT("You’re on    Space"),TEXT("BattleHit"),0,true,25);
    }
    else if (bLive)
    {
        const float TrackStart=Left+39, TrackY=Y+92, Length=615;
        const float Pos=TrackStart+Length*Round.Cursor();
        const float Center=TrackStart+Length*Round.Center();
        const float Radius=Length*Round.Radius();
        const bool bInside=Round.Inside();
        FString Cue;
        if (bIncoming && Round.Ward) Cue=FString::Printf(TEXT("%s! Ada’s got this one."),Duel.Special());
        else if (bAttack && Round.Slow) Cue=TEXT("Zoomies! Strike slowly on the pink stripe.");
        else if (bAttack) Cue=TEXT("Strike when the star enters the pink stripe.");
        else if (bThrow && Round.bFetched) Cue=TEXT("Ada brought it back! Throw on the wide gold stripe.");
        else if (bThrow && Round.Trance) Cue=TEXT("So sleepy. Throw while the gold stripe is wide.");
        else if (bThrow) Cue=Round.Misses ? TEXT("Try again. The gold stripe got wider!") :
                                            TEXT("Throw your Snazziball on gold.");
        else if (Round.bEarly && !bInside) Cue=TEXT("Too soon! Dodge again on mint.");
        else Cue=FString::Printf(TEXT("%s! Dodge on mint."),Duel.Special());
        Type(Cue,TrackStart-5,Y+36,27,Paper,630);
        Rect(TrackStart,TrackY-2,Length,4,Empty);
        for (int32 I=0; I<=24; ++I)
        {
            const float TickHeight=I%4==0 ? 16.f : 8.f;
            Rect(TrackStart+Length*I/24.f-1.5f,TrackY-TickHeight*.5f,3,TickHeight,Pulp);
        }
        Notched(Center-Radius,TrackY-13,2*Radius,26,Accent,5);
        // The bright middle is a Perfect. It fills the Paw Meter faster.
        const float Sweet=Length*Round.SweetRadius();
        Rect(Center-Sweet,TrackY-13,2*Sweet,26,Round.Sweet() ? FLinearColor::White : Paper);
        Rect(Center-2,TrackY-10,4,20,Ink);
        if (bInside)
        {
            Rect(Center-Radius+5,TrackY-20,2*Radius-10,3,Paper);
            Rect(Center-Radius+5,TrackY+17,2*Radius-10,3,Paper);
        }
        Star(Pos,TrackY,7,Ink);
        Star(Pos,TrackY,5,Paper);
        Rect(Pos-3,TrackY-3,6,6,Berry);
        const float BX=Left+697;
        const auto BG=bInside ? Accent : Mulberry;
        const auto FG=bInside ? Ink : Paper;
        Notched(BX,Y+26,258,88,BG,6);
        if (Over(BX,Y+26,258,88) && !bPad) Rect(BX+14,Y+106,230,3,FG);
        Type(bThrow ? TEXT("Throw") : bIncoming ? TEXT("Dodge") : TEXT("Strike"),
             BX+73,Y+70,30,FG,125,.5f);
        Notched(BX+148,Y+46,94,48,bInside ? Ink : Paper,5);
        Type(bPad ? (bIncoming ? TEXT("X") : TEXT("A")) : (bIncoming ? TEXT("Shift") : TEXT("Space")),
             BX+195,Y+70,bPad ? 27.f : 21.f,bInside ? Paper : Ink,82,.5f);
    }
    else if (bRetry)
    {
        Type(TEXT("Ready for another round?"),Left+32,Y+45,34,Paper,620);
        Type(TEXT("Free rematch. Three fresh hearts and an easier target."),Left+32,Y+96,23,Pulp,634);
        Button(Left+687,Y+34,265,72,bPad ? TEXT("Retry    A") : TEXT("Retry    Space"),TEXT("BattleHit"),0,true,26);
    }
    else
    {
        FString Result, Detail;
        FLinearColor Color=Honey;
        float Pop=1.f;
        if (bWin)
        {
            // Three rocks of the ball before anybody is allowed to cheer.
            const int32 Rock=Round.Elapsed<.68f ? 0 : Round.Elapsed<.95f ? 1 : Round.Elapsed<1.22f ? 2 : 3;
            static const TCHAR* Count[]={TEXT("Is that..."),TEXT("One..."),TEXT("Two..."),TEXT("Three...")};
            Color=bCaught ? Mint : Honey;
            Result=bCaught ? FString::Printf(TEXT("Caught %s!"),Duel.Name()) : FString(Count[Rock]);
            Detail=bCaught ? Duel.Victory() : TEXT("Hold your breath.");
            if (bCaught)
            {
                // The whole crew signs the ticket, bouncing in turn.
                const float Since=Round.Elapsed-1.5f;
                Pop=1.f+.3f*FMath::Exp(-7.f*Since)*FMath::Cos(15.f*Since);
                for (int32 Who=0; Who<SnazDuel::PetCount; ++Who) if (Round.Joined(Who))
                {
                    const float In=FMath::Clamp((Since-.07f*Who)/.16f,0.f,1.f);
                    const float FX=Left+(Who<2 ? 58.f+66.f*Who : 726.f+66.f*Who);
                    const float FY=Y+73.f-9.f*FMath::Abs(FMath::Sin(8.f*Since-.6f*Who));
                    FSnazPetFace::Dot(*this,FX,FY,30.f*In,Who&1 ? 0xffbc49 : 0x73f5d3);
                    FSnazPetFace::Paint(*this,Who,FX,FY,26.f*In);
                }
            }
            else for (const float Side : {-1.f,1.f})
                for (int32 I=0; I<3; ++I) Heart(CX+Side*(419.f-I*30.f),Y+69,3.4f,I<Rock ? Pink : Empty);
        }
        else if (Phase==EPhase::Assist)
        {
            // The whole ticket becomes the banner, with the star of the show
            // at both ends of it.
            const float In=FMath::Min(1.f,Round.Elapsed/.16f);
            Pop=1.22f-.22f*In;
            Color=Mint;
            Notched(Left+4,Y+4,974,132,Berry,8);
            for (const float Side : {-1.f,1.f})
            {
                const float FX=CX+Side*414.f, FY=Y+70.f+3.f*FMath::Sin(Round.Elapsed*11.f+Side);
                FSnazPetFace::Dot(*this,FX,FY,48.f*(.4f+.6f*In),0x73f5d3);
                FSnazPetFace::Paint(*this,Round.Helper,FX,FY,43.f*(.4f+.6f*In));
            }
            Result=FString::Printf(TEXT("%s, %s!"),FSnazBattle::PetName(Round.Helper),FSnazBattle::Assist(Round.Helper));
            if (Round.bWeak) Result+=TEXT(" It’s a soft spot!");
            Detail=Round.bWeak ? Duel.Quip() : FSnazBattle::Effect(Round.Helper);
        }
        else if (Phase==EPhase::Clash)
        {
            Result=!Round.bHit ? TEXT("Just missed!") : Round.Guard==0 ? TEXT("Guard broken!") :
                Round.bPerfect ? TEXT("Right on the beat!") : TEXT("Direct hit!");
            Detail=Round.Guard==0 ? TEXT("Get your Snazziball ready.") :
                FString::Printf(TEXT("%s is winding up %s."),Duel.Name(),Duel.Special());
        }
        else if (Phase==EPhase::Return)
        {
            const bool bBall=Round.bBlocked && Fan==SnazDuel::Ada;
            Result=Round.bBlocked ? TEXT("Ada caught it!") : Round.bDodged ? TEXT("Nice dodge!") : TEXT("Ouch!");
            Detail=bBall ? Duel.Quip() : Round.bBlocked ? TEXT("Good girl! Right back at them.") :
                Round.bDodged ? TEXT("Your turn.") : TEXT("Dodge on mint to protect your hearts.");
            Color=Round.bDodged ? Mint : Pink;
        }
        else if (Phase==EPhase::Flight)
        {
            Result=TEXT("Snazziball, go!");
            Detail=FString::Printf(TEXT("Here comes %s."),Duel.Name());
        }
        else
        {
            Result=Round.bFetched ? TEXT("Fetch!") : TEXT("Wriggled free!");
            Detail=Round.bFetched ? TEXT("Ada is bringing your Snazziball back.") : TEXT("No charge for another throw.");
        }
        Type(Result,CX,Y+46,36*Pop,Color,700,.5f);
        Type(Detail,CX,Y+97,23,Paper,700,.5f);
    }

    // A sticker on the lip of the ticket, below everybody's face.
    const bool bPerfect=Round.bPerfect && (Phase==EPhase::Clash || Phase==EPhase::Return || Phase==EPhase::Flight);
    const bool bRescue=bIncoming && Round.Helper!=SnazDuel::Nobody && Duel.SinceCall()<1.15f;
    if (bPerfect || bRescue)
    {
        const float In=FMath::Min(1.f,(bPerfect ? Round.Elapsed : Duel.SinceCall())/.13f), Pop=1.f+.2f*(1.f-In);
        const float W=(bPerfect ? 250.f : 230.f)*(.3f+.7f*In), BX=CX-W*.5f;
        Notched(BX-4,Y-39,W+8,56,Ink,9);
        Notched(BX,Y-35,W,48,bPerfect ? Honey : Mint,8);
        if (bPerfect)
        {
            Type(TEXT("Perfect!"),CX,Y-10,34*Pop,Ink,W-80,.5f);
            Star(BX+26,Y-11,3.6f*Pop,Berry);
            Star(BX+W-26,Y-11,3.6f*Pop,Berry);
        }
        else
        {
            FSnazPetFace::Paint(*this,Round.Helper,BX+36,Y-11,27.f*Pop);
            Type(FString::Printf(TEXT("%s!"),FSnazBattle::Assist(Round.Helper)),BX+76,Y-10,34*Pop,Ink,W-88);
        }
    }
}
