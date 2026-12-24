#include "SnazHUD.h"
#include "SnazCity.h"
#include "SnazIntro.h"
#include "CanvasItem.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Engine/EngineTypes.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

namespace SnazPrint
{
    struct FPrintText final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };

    static FLinearColor Dye(int32 R, int32 G, int32 B, float Alpha = 1.f)
    {
        FLinearColor Color = FLinearColor::FromSRGBColor(FColor(R, G, B));
        Color.A = Alpha;
        return Color;
    }

    static const FLinearColor Ink = Dye(32, 17, 39);
    static const FLinearColor Mulberry = Dye(64, 35, 69);
    static const FLinearColor Berry = Dye(171, 15, 77);
    static const FLinearColor Pink = Dye(255, 88, 145);
    static const FLinearColor Mint = Dye(115, 245, 211);
    static const FLinearColor Honey = Dye(255, 188, 73);
    static const FLinearColor Paper = Dye(255, 242, 208);
    static const FLinearColor Pulp = Dye(237, 213, 179);
    static const FLinearColor Shade = Dye(17, 6, 27, .64f);

    // Each piece in the case is viewed from the southeast. Keep the miniature
    // true to its recipe, including thin treads, open windows and glowing trim.
    static void Face(TArray<FCanvasUVTri>& Tris, FVector2D A, FVector2D B,
        FVector2D C, FVector2D D, FLinearColor Color)
    {
        FCanvasUVTri T;
        T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = C;
        T.V0_UV = T.V1_UV = T.V2_UV = FVector2D::ZeroVector;
        T.V0_Color = T.V1_Color = T.V2_Color = Color;
        Tris.Add(T);
        T.V1_Pos = C; T.V2_Pos = D;
        Tris.Add(T);
    }
}

// All sizes below are in points on a 1280 by 720 safe area. Extra display
// width or height belongs to the world. Only edge controls use it.
struct FSnazOverlay
{
    ASnazHUD& HUD;
    UCanvas& Surface;
    ASnazController& Game;
    ASnazPawn& Player;
    ASnazCity& City;
    float Scale;
    float Width, Height;
    float MX = -1.f, MY = -1.f;
    float Time;

    FSnazOverlay(ASnazHUD& InHUD, UCanvas& InCanvas, ASnazController& InGame)
        : HUD(InHUD), Surface(InCanvas), Game(InGame), Player(*Game.Builder), City(*Game.City),
          Scale(FMath::Min(Surface.SizeX / 1280.f, Surface.SizeY / 720.f)),
          Width(Surface.SizeX / Scale), Height(Surface.SizeY / Scale),
          Time(InHUD.GetWorld()->GetRealTimeSeconds())
    {
        // UE 5.5 Canvas consults UFont for the cache mode even when the actual
        // face comes from a Slate composite. Keep a runtime font on the HUD.
        if (!HUD.RuntimeFont)
        {
            HUD.RuntimeFont=NewObject<UFont>(&HUD);
            HUD.RuntimeFont->FontCacheType=EFontCacheType::Runtime;
        }
        if (!Game.bGamepad && Game.GetMousePosition(MX, MY))
        {
            MX /= Scale;
            MY /= Scale;
        }
    }

    bool Over(float X, float Y, float W, float H) const
    {
        return MX >= X && MX < X + W && MY >= Y && MY < Y + H;
    }

    bool Region(float X, float Y, float W, float H, FName Action = NAME_None, int32 Value = 0)
    {
        HUD.Controls.Add(ASnazHUD::FControl{X*Scale, Y*Scale, W*Scale, H*Scale, Action, Value});
        if (Game.bGamepad) return Game.Screen!=TEXT("Play") && Game.Pad.Focus==HUD.Controls.Num()-1;
        return Over(X, Y, W, H);
    }

    void Rect(float X, float Y, float W, float H, FLinearColor Color)
    {
        HUD.DrawRect(Color, X*Scale, Y*Scale, W*Scale, H*Scale);
    }

    void Stroke(float X, float Y, float U, float V, float Weight, FLinearColor Color)
    {
        HUD.DrawLine(X*Scale, Y*Scale, U*Scale, V*Scale, Color, Weight*Scale);
    }

    void Notched(float X, float Y, float W, float H, FLinearColor Color, float Cut = 5.f)
    {
        Rect(X+Cut, Y, W-Cut*2.f, Cut, Color);
        Rect(X, Y+Cut, W, H-Cut*2.f, Color);
        Rect(X+Cut, Y+H-Cut, W-Cut*2.f, Cut, Color);
    }

    void Star(float X, float Y, float S, FLinearColor Color)
    {
        Rect(X-S*.5f, Y-S*3.5f, S, S*7.f, Color);
        Rect(X-S*3.5f, Y-S*.5f, S*7.f, S, Color);
        Rect(X-S*1.5f, Y-S*1.5f, S*3.f, S*3.f, Color);
    }

    void Heart(float X, float Y, float S, FLinearColor Color)
    {
        Rect(X-2.5f*S, Y-3*S, 2*S, S, Color);
        Rect(X+.5f*S, Y-3*S, 2*S, S, Color);
        Rect(X-3.5f*S, Y-2*S, 7*S, 2*S, Color);
        for (int32 I=0; I<3; ++I)
            Rect(X-(2.5f-I)*S, Y+I*S, (5-2*I)*S, S, Color);
    }

    // Rasterize at display resolution. Measure and draw with the same face,
    // including when wrapping dialogue or calculating a prompt hit target.
    FSlateFontInfo BodyStyle(float Size) const
    {
        const FName Weight=Size>=26.f ? TEXT("Bold") : Size>=20.f ? TEXT("Medium") : TEXT("Regular");
        return FCoreStyle::GetDefaultFontStyle(Weight,FMath::Max(6.f,Size*Scale*.625f));
    }

    float Measure(const FString& Text, float Size) const
    {
        SnazPrint::FPrintText Line(FVector2D::ZeroVector,FText::FromString(Text),BodyStyle(Size),FLinearColor::White);
        Line.Font=HUD.RuntimeFont;
        return Line.GetTextSize(1.f).X/Scale;
    }

    void Type(const FString& Text, float X, float Y, float Size, FLinearColor Color,
        float MaxWidth, float Align = 0.f)
    {
        if (Text.IsEmpty() || MaxWidth <= 0.f) return;
        SnazPrint::FPrintText Line(FVector2D::ZeroVector,FText::FromString(Text),BodyStyle(Size),Color);
        Line.Font=HUD.RuntimeFont;
        const FVector2D Bounds=Line.GetTextSize(1.f);
        if (Bounds.X>MaxWidth*Scale) Line.Scale=FVector2D(MaxWidth*Scale/Bounds.X);
        Line.Position=FVector2D(FMath::RoundToFloat(X*Scale-Align*Bounds.X*Line.Scale.X),
                                FMath::RoundToFloat(Y*Scale-.5*Bounds.Y*Line.Scale.Y));
        Surface.DrawItem(Line);
    }

    void Copy(const FString& Text, float X, float Y, float W, float H, float Size, FLinearColor Color)
    {
        TArray<FString> Words, Lines;
        Text.ParseIntoArrayWS(Words);
        if (Words.IsEmpty()) return;
        // Reflow at the smaller size before reducing line spacing. This keeps
        // short dialogue and longer letters inside the same paper window.
        for (;;)
        {
            Lines.Reset();
            FString Line;
            for (const FString& Word : Words)
            {
                if (!Line.IsEmpty() && Measure(Line + TEXT(" ") + Word, Size) > W)
                {
                    Lines.Add(Line);
                    Line.Reset();
                }
                if (!Line.IsEmpty()) Line += TEXT(" ");
                Line += Word;
            }
            Lines.Add(Line);
            if (Lines.Num()*Size*1.15f <= H || Size <= 13.f) break;
            Size -= 1.f;
        }
        const float Leading = FMath::Min(H / Lines.Num(), 1.15f*Size);
        float Baseline = Y + H*.5f - (Lines.Num()-1)*Leading*.5f;
        for (const FString& Line : Lines)
        {
            Type(Line, X, Baseline, FMath::Min(Size, Leading), Color, W);
            Baseline += Leading;
        }
    }

    bool Button(float X, float Y, float W, float H, const FString& Label, FName Action,
        int32 Value = 0, bool bActive = false, float Size = 20.f)
    {
        using namespace SnazPrint;
        const bool bOver = Region(X, Y, W, H, Action, Value);
        const FLinearColor Fill = bOver ? Honey : bActive ? Mint : Mulberry;
        Notched(X, Y, W, H, Fill, 4.f);
        Type(Label, X+W*.5f, Y+H*.5f, Size, bOver || bActive ? Ink : Paper, W-14, .5f);
        return bOver;
    }

    void Piece(const FSnazBlock& Block, float X, float Y, float Side);
    void Ticket();
    void BattlePanel();
    void ShopPanel();
    void BusPanel();
    void StreetStatus();
    void BusStatus();
    void MilestoneStatus();
    void MilestoneMap(float SeaX, float SeaY, const TArray<FVector2D>& Pins, int32 Hover,
                      TFunctionRef<FVector2D(double,double)> MapPoint);
    void PadHelp();
    void Dialogue();
    void TwoOfCups(float X, float Y);
    void Play();
    void House();
    void Belt();
    void GoalArrow(float X, float Y);
    void Shelf();
    void Park();
    void ParkFeature(float X, float Y, bool bCoaster);
    void Souvenir(float X, float Y, bool bCycloneShop);
    void Atlas();
    void Snazzidex();
    void Portrait(int32 Index, float X, float Y, bool bStamped);
    void Help();
    void PaperPanel(const FString& Title, float X, float Y, float W, float H);
};

void FSnazOverlay::Piece(const FSnazBlock& Block, float X, float Y, float Side)
{
    using namespace SnazPrint;
    TArray<const FSnazPart*, TInlineAllocator<48>> Parts;
    for (const auto& Part : Block.Parts) Parts.Add(&Part);
    Parts.Sort([](const FSnazPart& A, const FSnazPart& B)
    {
        const FVector View(-.72, .46, .53);
        return FVector::DotProduct(A.Center, View) < FVector::DotProduct(B.Center, View);
    });

    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Parts.Num()*6);
    const double Unit = Side*Scale/166.;
    const auto Point = [&](double North, double East, double Up)
    {
        return FVector2D(X*Scale + Unit*(.56*North+.83*East),
            Y*Scale + Unit*(.27*East-.40*North-.87*(Up-Block.Height*.5)));
    };

    // Center depth alone would draw long bricks over the next course up.
    // Sort separated boxes back to front on each visible axis. Two boxes
    // separated in opposite directions cannot cover one another on screen.
    const auto Behind = [](const FSnazPart* A, const FSnazPart* B)
    {
        const FVector Gap = (A->Size+B->Size)*.5;
        const FVector Delta = A->Center-B->Center;
        return Delta.X >= Gap.X-.001 || -Delta.Y >= Gap.Y-.001 || -Delta.Z >= Gap.Z-.001;
    };
    const auto Before = [&](int32 A, int32 B)
    {
        return Behind(Parts[A], Parts[B]) && !Behind(Parts[B], Parts[A]);
    };
    TArray<int32, TInlineAllocator<32>> Dependencies;
    for (int32 I=0; I<Parts.Num(); ++I)
    {
        int32 Count = 0;
        for (int32 J=0; J<Parts.Num(); ++J) if (Before(J, I)) ++Count;
        Dependencies.Add(Count);
    }
    for (int32 Pass=0; Pass<Parts.Num(); ++Pass)
    {
        int32 Next = INDEX_NONE;
        // A cyclic overlap falls back to the farthest of the tied parts.
        for (int32 I=0; I<Parts.Num(); ++I)
            if (Dependencies[I]>=0 && (Next==INDEX_NONE || Dependencies[I]<Dependencies[Next])) Next=I;
        if (Next==INDEX_NONE) break;
        Dependencies[Next] = -1;
        for (int32 I=0; I<Parts.Num(); ++I)
            if (Dependencies[I]>0 && Before(Next, I)) --Dependencies[I];
        const FSnazPart* Part = Parts[Next];
        const FVector Low = Part->Center - Part->Size*.5;
        const FVector High = Part->Center + Part->Size*.5;
        const auto SW = Point(Low.X, Low.Y, High.Z);
        const auto SE = Point(Low.X, High.Y, High.Z);
        const auto NE = Point(High.X, High.Y, High.Z);
        const auto NW = Point(High.X, Low.Y, High.Z);
        const FVector2D Down(0., .87*Part->Size.Z*Unit);
        FLinearColor Color = FLinearColor::FromSRGBColor(Part->Color);
        Color.A = 1.f;
        auto Tint = [Color](float Intensity)
        {
            return FLinearColor(Color.R*Intensity, Color.G*Intensity, Color.B*Intensity, 1.f);
        };
        Face(Tris, SW, SE, SE+Down, SW+Down, Tint(Part->bGlow ? 1.25f : .86f));
        Face(Tris, SE, NE, NE+Down, SE+Down, Tint(Part->bGlow ? 1.f : .53f));
        Face(Tris, NW, NE, SE, SW, Tint(1.12f));
    }
    if (!Tris.IsEmpty()) Surface.K2_DrawTriangle(nullptr, MoveTemp(Tris));
}

#include "SnazTitle.inl"
#include "SnazMilestonesHUD.inl"
#include "SnazTransitHUD.inl"
#include "SnazHomeHUD.inl"
#include "SnazBattleHUD.inl"
#include "SnazShopHUD.inl"
#include "SnazGamepadHUD.inl"

void FSnazOverlay::PaperPanel(const FString& Title, float X, float Y, float W, float H)
{
    using namespace SnazPrint;
    Rect(0, 0, Width, Height, Shade);
    Notched(X-4, Y+4, W+8, H+8, Shade, 12);
    Notched(X-4, Y-4, W+8, H+8, Ink, 12);
    Notched(X, Y, W, H, Paper, 10);
    Notched(X, Y, W, 70, Ink, 8);
    Rect(X, Y+55, W, 15, Ink);
    Star(X+34, Y+35, 4, Pink);
    Type(Title, X+63, Y+34, 38, Paper, W-240);
    Button(X+W-141, Y+13, 125, 43, (Game.bGamepad ? TEXT("Close    B") : TEXT("Close   Esc")), TEXT("Close"));
}

// A little gilt print for the reading. X is the card's center, Y its top.
void FSnazOverlay::TwoOfCups(float X, float Y)
{
    using namespace SnazPrint;
    const auto Gold=Dye(255,206,114), Light=Dye(255,242,180), Bronze=Dye(185,95,52);
    const auto Night=Dye(34,23,62), Dusk=Dye(63,38,89), Violet=Dye(101,54,107);
    const auto Rose=Dye(254,144,163), Port=Dye(111,24,64);

    Notched(X-139,Y+5,278,422,Shade,14);
    Notched(X-139,Y-4,278,422,Ink,14);
    Notched(X-135,Y,270,414,Paper,11);
    Notched(X-128,Y+7,256,400,Ink,8);
    Notched(X-123,Y+12,246,390,Gold,7);
    Notched(X-121,Y+14,242,386,Ink,6);
    Rect(X-112,Y+48,224,299,Night);
    Rect(X-112,Y+191,224,143,Dusk);
    Rect(X-112,Y+238,224,96,Violet);
    Rect(X-112,Y+271,224,63,Dye(168,62,109));
    Rect(X-112,Y+295,224,39,Pink);

    // Finials, corner steps and a hand-set Roman II.
    for (int32 S : {-1,1})
    {
        const float Edge=X+S*112;
        Rect(Edge-1,Y+34,2,319,Gold);
        Rect(X+S*7-2,Y+24,4,21,Light);
        for (int32 Row : {24,43}) Rect(X+S*7-5,Y+Row,10,2,Light);
        for (int32 End : {-1,1})
        {
            const float R=Y+207+End*174;
            Stroke(X+S*32,R,Edge-S*25,R,1.5f,Gold);
            Stroke(Edge-S*25,R,Edge-S*12,R+End*9,1.5f,Gold);
            Stroke(Edge-S*12,R+End*9,Edge,R,1.5f,Gold);
            Star(Edge-S*12,R-End*4,1.6f,Mint);
            Rect(X+S*26-2,R-2,4,4,Pink);
        }
        for (int32 I=0; I<3; ++I)
        {
            Stroke(Edge,Y+86+I*11,Edge-S*(38-I*6),Y+48+I*11,1.4f,Gold);
            Stroke(Edge-S*(38-I*6),Y+48+I*11,Edge-S*(57-I*8),Y+48+I*11,1.4f,Gold);
        }
        for (int32 J=0; J<9; ++J)
            Rect(Edge-S*6-1,Y+137+J*17,2,2,Gold);
    }
    // The ticket heart, with a second impression of red ink under the pink.
    for (int32 I=0; I<24; ++I)
    {
        const float A=I*PI/12.f;
        const float DX=FMath::Cos(A), DY=FMath::Sin(A);
        const float R=I%2 ? 39.f : 48.f;
        Stroke(X+DX*32,Y+99+DY*29,X+DX*R,Y+99+DY*(R-3),I%2?1.4f:2.3f,I%2?Pink:Gold);
    }
    Heart(X,Y+104,7.f,Port);
    Heart(X,Y+99,7.f,Pink);
    Rect(X-17,Y+85,7,5,Paper);
    Rect(X-21,Y+90,4,6,Rose);
    for (int32 S : {-1,1})
    {
        Star(X+S*70,Y+99+S*9,2.8f,Light);
        Star(X+S*36,Y+63,1.4f,Mint);
        Star(X+S*92,Y+119-S*4,1.25f,Pink);
        Star(X+S*17,Y+218+S*17,1.5f,Gold);
        for (int32 I=0; I<19; ++I)
            Rect(X+S*(48+I*19%54)-1,Y+65+(I*41+5*S)%68,2,2,I%3 ? Light : Mint);
    }

    // Manhattan at the water's edge. Setbacks, a lit observation deck,
    // and a trail of lights reflected in the harbor.
    for (int32 I=0; I<16; ++I)
    {
        const int32 Top=269+(I*23+I*I*11)%38;
        Rect(X-111+14*I,Y+Top,13,325-Top,Dusk);
    }
    Rect(X-10,Y+262,20,63,Ink);
    Rect(X-7,Y+250,14,16,Ink);
    Rect(X-4,Y+242,8,10,Ink);
    Rect(X-1,Y+224,2,20,Ink);
    Star(X,Y+223,1.25f,Mint);
    Rect(X-6,Y+251,12,3,Gold);
    for (int32 I=0; I<13; ++I)
    {
        const int32 Top=I==6?265:279+(I*49+I*I*3)%31;
        const float Left=X-110+17*I;
        Rect(Left,Y+Top,16,327-Top,Ink);
        if (I%3==1) Rect(Left+4,Y+Top-7,8,8,Ink);
        for (int32 J=Top+5; J<322; J+=8)
            for (int32 K=0; K<2; ++K)
                if ((I+K*7+J)%5<3) Rect(Left+4+6*K,Y+J,3,4,(J+I)%3?Gold:Mint);
    }
    Rect(X-111,Y+326,222,25,Night);
    for (int32 I=0; I<18; ++I)
        Rect(X-107+(37*I)%186,Y+328+(I*7)%20,6+I%6*2,2,I%3?Violet:Rose);
    Rect(X-14,Y+329,28,2,Gold);
    Rect(X-7,Y+336,14,2,Honey);
    Rect(X-10,Y+343,18,2,Bronze);

    // Mirror two tilted goblets about the point where the rims meet.
    // Bands of foil follow the bowls, stems and feet of each glass.
    TArray<FCanvasUVTri> Foil;
    Foil.Reserve(160);
    for (int32 S : {-1,1})
    {
        const auto At = [&](float U, float V)
        {
            return FVector2D((X+S*(33+.957f*U+.29f*V))*Scale,(Y+149+.957f*V-.29f*U)*Scale);
        };
        const auto Band = [&](float Top, float Bottom, float L, float R, float L2, float R2, FLinearColor Color)
        {
            if (S<0) { Swap(L,R); Swap(L2,R2); }
            Face(Foil, At(L,Top), At(R,Top), At(R2,Bottom), At(L2,Bottom), Color);
        };
        const auto Stripe = [&](float V, float H, float A, float B, FLinearColor Color)
        {
            Band(V,V+H,-A,A,-B,B,Color);
        };
        Band(8,14,25,43,25,48,Gold);
        Band(14,32,42,48,39,45,Honey);
        Band(32,45,39,45,15,23,Bronze);
        Band(28,38,40,46,27,35,Light);
        Stripe(1,32,31,24,Honey);
        Stripe(33,13,24,12,Honey);
        Band(3,33,11,31,10,24,Bronze);
        Band(33,46,10,24,4,12,Bronze);
        Band(3,33,-26,-18,-19,-14,Light);
        Band(33,44,-19,-14,-10,-7,Light);
        Stripe(10,3,30,29,Light);
        Stripe(15,2,29,28,Bronze);
        Stripe(39,3,19,16,Light);
        Stripe(45,6,14,9,Gold);
        Stripe(51,37,6,4,Bronze);
        Band(51,88,-6,1,-4,1,Light);
        Stripe(56,7,6,12,Gold);
        Stripe(63,7,12,6,Honey);
        Stripe(61,4,4,4,Mint);
        Stripe(85,6,6,11,Gold);
        Stripe(91,8,11,23,Honey);
        Stripe(98,5,24,24,Bronze);
        Stripe(97,3,25,25,Light);
        Stripe(-5,10,34,34,Gold);
        Stripe(-3,4,29,30,Port);
        Stripe(3,3,34,34,Light);
        Stripe(19,8,1,7,Port);
        Stripe(27,8,7,1,Port);
        Stripe(22,5,1,4,Mint);
        Stripe(27,5,4,1,Mint);
    }
    Surface.K2_DrawTriangle(nullptr,MoveTemp(Foil));
    Star(X,Y+157,2.4f,Light);
    Rect(X-111,Y+351,222,2,Gold);
    for (int32 S : {-1,1}) Star(X+S*96,Y+367,2.f,Pink);
    Type(TEXT("TWO OF CUPS"),X,Y+367,23,Light,157,.5f);
    Heart(X,Y+383,1.8f,Pink);
}

void FSnazOverlay::Dialogue()
{
    using namespace SnazPrint;
    const float X = Width*.5f-440;
    const float Y = Height-228;
    const bool bOver = Over(X+693, Y+136, 169, 46);
    Region(0, 0, Width, Height, TEXT("Next"));
    if (Game.bShowCups) TwoOfCups(Width-188.f, (Y-414.f)*.5f);
    Notched(X-4, Y+5, 888, 190, Shade, 10);
    Notched(X-4, Y-4, 888, 190, Ink, 10);
    Notched(X, Y, 880, 182, Paper, 8);
    const float W = FMath::Clamp(Measure(Game.Speaker, 27)+68, 154.f, 612.f);
    Notched(X+21, Y-24, W, 48, Pink);
    Heart(X+46, Y, 3, Ink);
    Type(Game.Speaker, X+68, Y, 27, Ink, W-65);
    Copy(Game.Line, X+30, Y+30, 820, 98, 27, Ink);
    if (Game.bVoice)
        Button(X+22, Y+136, 209, 40, Game.bListening ? (Game.bGamepad ? TEXT("Stop voice    X") : TEXT("Stop voice    V")) : (Game.bGamepad ? TEXT("Listen to Rob    X") : TEXT("Listen to Rob    V")),
            TEXT("Voice"), 0, Game.bListening, 20);
    for (int32 I=Game.bVoice ? 11 : 0; I<32; ++I) Rect(X+30+I*20, Y+155, 11, 2, Berry);
    Notched(X+693, Y+136, 169, 40, bOver ? Honey : Ink);
    Type((Game.bGamepad ? TEXT("Next    A") : TEXT("Next    Enter")), X+778, Y+156, 20, bOver ? Ink : Paper, 140, .5f);
}

// Project both endpoints so the compass remains true while the camera turns.
void FSnazOverlay::GoalArrow(float X, float Y)
{
    using namespace SnazPrint;
    const FVector Feet = Player.GetActorLocation();
    const FVector Target(Game.Goal.X, Game.Goal.Y, Feet.Z);
    const FVector Delta = HUD.Project(Target, false) - HUD.Project(Feet, false);
    const FVector2D Direction = FVector2D(Delta.X, Delta.Y).GetSafeNormal();
    const FVector2D Side(-Direction.Y, Direction.X);
    const FVector2D Center(X, Y);
    if (FVector::Dist2D(Feet, Target) < 145.f || Direction.IsNearlyZero())
    {
        Star(X, Y, 4, Mint);
        return;
    }
    const auto Tip = Center+Direction*14.;
    const auto Tail = Center-Direction*12.;
    const auto Left = Center+Direction*2.+Side*11.;
    const auto Right = Center+Direction*2.-Side*11.;
    Stroke(Tail.X, Tail.Y, Tip.X, Tip.Y, 4, Mint);
    Stroke(Left.X, Left.Y, Tip.X, Tip.Y, 4, Mint);
    Stroke(Right.X, Right.Y, Tip.X, Tip.Y, 4, Mint);
}

void FSnazOverlay::Play()
{
    using namespace SnazPrint;
    const float Mid = Width*.5f;
    if (Game.Street.OnBus()) { BusStatus(); return; }
    if (Game.Home.Active()) { House(); return; }
    if (!Game.Street.Stolen() && Game.Home.CanJoin(Game))
        Button(Mid-160,20,320,58,TEXT("Build together    P2 Menu / U"),TEXT("Join"),0,true,23);
    if (Game.bActivity)
    {
        Region(Mid-462, 20, 924, 78);
        Notched(Mid-462, 20, 924, 78, Ink);
        if (Game.bGoal) GoalArrow(Mid-427, 59);
        else Star(Mid-427, 59, 3, Pink);
        FString Heading, Hint;
        if (Game.Activity.Split(TEXT("\n"), &Heading, &Hint))
        {
            Type(Heading, Mid-392, 43, 24, Paper, 706);
            Type(Hint, Mid-392, 73, 22, Mint, 706);
        }
        else Copy(Game.Activity, Mid-392, 25, Game.bCanChangeView ? 584 : 706, 68, 24, Paper);
        if (Game.bCanChangeView)
            Button(Mid+203, 36, 114, 46, (Game.bGamepad ? TEXT("View   X") : TEXT("View   C")), TEXT("View"), 0, true);
        Button(Mid+327, 36, 120, 46, (Game.bGamepad ? TEXT("Stop   B") : TEXT("Stop   Esc")), TEXT("Stop"));
    }
    else
    {
        // North corner stamp, with the next stop on its own tear-off strip.
        const bool bObjective = !Game.Objective.IsEmpty();
        Region(20, 20, 445, bObjective ? 111 : 47);
        Notched(20, 20, 445, bObjective ? 111 : 47, Ink);
        Heart(44, 44, 3.f, Pink);
        Type(Game.District, 67, 43, 24, Paper, 234);
        const bool bDex = Region(309, 26, 149, 35, TEXT("Dex"));
        Notched(309, 26, 149, 35, bDex ? Honey : Mulberry, 4);
        Type(FString::Printf(TEXT("%d / 6 friends"), Game.Friends), 320, 43, 18, bDex ? Ink : Mint, 98);
        if (!Game.bGamepad || !Player.bBuilding)
        {
            Notched(421, 31, 32, 25, Ink, 3);
            Type(Game.bGamepad?TEXT("Left"):TEXT("J"), 437, 43, 17, Paper, 29, .5f);
        }
        if (bObjective) MilestoneStatus();
        if (!Player.bDriving)
        {
            const float X = Width-390;
            Region(X, 20, 370, 58);
            Notched(X, 20, 370, 58, Ink);
            Button(X+6, 26, 125, 46, Player.bBuilding ? (Game.bGamepad ? TEXT("Explore   X") : TEXT("Explore   B")) : (Game.bGamepad ? TEXT("Build   X") : TEXT("Build   B")),
                TEXT("Build"), 0, !Player.bBuilding);
            Button(X+136, 26, 112, 46, (Game.bGamepad ? TEXT("Map   View") : TEXT("Map   M")), TEXT("Map"));
            Button(X+253, 26, 111, 46, (Game.bGamepad ? TEXT("Help   Menu") : TEXT("Help   H")), TEXT("Help"));

            // The park pass stays in reach while exploring and building.
            const bool bPark = Region(X, 88, 158, 49, TEXT("Park"));
            Notched(X, 88, 158, 49, Ink);
            Notched(X+5, 93, 148, 39, bPark ? Mint : Honey, 4);
            if (Game.bGamepad && Player.bBuilding)
                Type(TEXT("Luna Park"), X+79, 112, 20, Ink, 138, .5f);
            else
            {
                Type(TEXT("Luna Park"), X+15, 112, 20, Ink, 93);
                for (int32 I=0; I<6; ++I) Rect(X+114, 94+I*7, 2, 4, Ink);
                Type(Game.bGamepad?TEXT("Up"):TEXT("L"), X+134, 112, 21, Ink, 23, .5f);
            }

            if (!Player.bBuilding)
            {
                const FString ShopText=FString::Printf(TEXT("Shops   %s     %d cr"),Game.bGamepad?TEXT("Right"):TEXT("T"),Game.Shop.Credits());
                Button(X,147,190,43,ShopText,TEXT("Shop"),0,false,19);
                if (Game.Shop.Kart()>=0)
                {
                    const FString RideText=FString(TEXT("Drive kart"))+
                        (Game.bGamepad?TEXT("   R3"):TEXT("   K"));
                    Button(X+200,147,170,43,RideText,TEXT("ShopRide"),0,false,19);
                }
            }
            // The two camera controls are usable without a scroll wheel.
            Region(Width-222, 88, 202, 49);
            Notched(Width-222, 88, 202, 49, Ink);
            for (int32 I=0; I<4; ++I)
            {
                const float U = Width-216+I*48;
                const int32 Step = I % 2 ? 1 : -1;
                const bool bOver = Region(U, 93, 45, 39, I<2 ? TEXT("Turn") : TEXT("Zoom"), Step);
                Notched(U, 93, 45, 39, bOver ? Honey : Mulberry, 3);
                const auto Color = bOver ? Ink : Paper;
                const float CX = U+22;
                if (I<2)
                {
                    const float Head = CX+Step*9;
                    Stroke(CX-Step*8, 121, CX-Step*8, 108, 3, Color);
                    Stroke(CX-Step*8, 108, Head, 108, 3, Color);
                    Stroke(Head, 108, Head-Step*7, 101, 3, Color);
                    Stroke(Head, 108, Head-Step*7, 115, 3, Color);
                }
                else
                {
                    Rect(CX-9, 111, 18, 3, Color);
                    if (I==3) Rect(CX-1, 103, 3, 19, Color);
                }
            }
        }
        StreetStatus();
        if (Player.bBuilding) Belt();
        else if (!Player.bDriving)
        {
            Region(20, Height-70, 314, 50);
            Notched(20, Height-70, 314, 50, Ink);
            Type(Player.bFlying ? (Game.bGamepad ? TEXT("A up   B down") : TEXT("Space up   Ctrl down")) :
                (Game.bGamepad ? TEXT("Left stick to move") : TEXT("Click to walk")), 37,
                Height-46, 19, Paper, 183);
            Button(224, Height-65, 104, 40, Player.bFlying ? (Game.bGamepad ? TEXT("Land   L3") : TEXT("Land   F")) : (Game.bGamepad ? TEXT("Fly   L3") : TEXT("Fly   F")),
                TEXT("Fly"), 0, Player.bFlying);
            if (!City.Performing.IsNone() && !Game.bMuted)
            {
                const FString Record = City.TrackLabel();
                if (!Record.IsEmpty())
                {
                    const float Dock = Width-334;
                    Region(Dock, Height-70, 314, 50);
                    Notched(Dock, Height-70, 314, 50, Ink);
                    Type(Record, Dock+12, Height-46, 18, Paper, 183);
                    Button(Dock+201, Height-65, 107, 40, (Game.bGamepad ? TEXT("Encore   Down") : TEXT("Encore   N")), TEXT("Encore"), 0, true, 17);
                }
            }
        }
    }
    const float Bottom = Height-(Player.bBuilding && !Game.bActivity ? 165 : 26);
    const bool bShowPrompt=!Player.bDriving && !Game.Prompt.IsEmpty() && !(Game.bGamepad && Player.bFlying);
    if (bShowPrompt)
    {
        const float W = FMath::Clamp(Measure(Game.Prompt, 24)+120.f, 248.f, 560.f);
        const bool bOver = Region(Mid-W*.5f, Bottom-53, W, 53, TEXT("Talk"));
        Notched(Mid-W*.5f-3, Bottom-56, W+6, 59, Ink);
        Notched(Mid-W*.5f, Bottom-53, W, 53, bOver ? Mint : Honey);
        Type(Game.Prompt, Mid-W*.5f+21, Bottom-27, 24, Ink, W-112);
        Notched(Mid+W*.5f-80, Bottom-44, 68, 35, Ink, 3);
        Type(Game.bGamepad?TEXT("A"):TEXT("Enter"), Mid+W*.5f-46, Bottom-27, 18, Paper, 55, .5f);
    }

    if (!Game.Toast.IsEmpty())
    {
        const float W = FMath::Clamp(Measure(Game.Toast, 21)+55.f, 164.f, 624.f);
        const float Top = Bottom-(Player.bDriving ? 137 : bShowPrompt ? 116 : 55);
        Notched(Mid-W*.5f, Top, W, 44, Paper);
        Type(Game.Toast, Mid, Top+22, 21, Ink, W-30, .5f);
    }
}

void ASnazHUD::RememberPiece(int32 Index)
{
    // City.Blocks stays in the same order throughout a session.
    RecentPieces.Remove(Index);
    RecentPieces.Insert(Index, 0);
    if (RecentPieces.Num()>12) RecentPieces.Pop();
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
    for (int32 I=0; I<9 && I<City.Blocks.Num(); ++I)
    {
        const float U = X+209+69*I;
        const auto& B = City.Blocks[I];
        const bool bSelected = !Game.bEraser && B.Id==Player.Selected;
        // Count number-key picks as well as clicks. A restored selection or
        // a prize from a booth shouldn't displace something Jess picked.
        if (bSelected && Game.WasInputKeyJustPressed(Keys[I])) HUD.RememberPiece(I);
        const bool bOver = Region(U, Y+10, 64, 64, TEXT("Select"), I);
        if (bOver) Hovered = &B;
        Notched(U, Y+10, 64, 64, bOver ? Honey : bSelected ? Mint : Pulp, 4);
        Piece(B, U+34, Y+43, 50);
        Type(FString::FromInt(I+1), U+4, Y+20, 14, Ink, 12);
    }
    const auto* Preview = Hovered ? Hovered : Selected;
    if (Game.bEraser && !Hovered)
    {
        Type(TEXT("Erase"), X+19, Y+28, 24, Pink, 172);
        Type((Game.bGamepad ? TEXT("LT erases") : TEXT("Click a built piece")), X+19, Y+55, 18, Paper, 172);
    }
    else if (Preview)
    {
        Piece(*Preview, X+39, Y+42, 53);
        Type(Preview->Name, X+72, Y+30, 21, Mint, 127);
        Type(Hovered ? (Game.bGamepad ? TEXT("RT to place") : TEXT("Click to select")) : FString::Printf(TEXT("%d placed"), Player.Count),
            X+72, Y+55, 16, Paper, 127);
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
    const float X = Width*.5f-557;
    const float Y = Height*.5f-322;
    PaperPanel(TEXT("The capacious handpurse"), X, Y, 1114, 644);

    TArray<FString> Categories;
    Categories.Add(TEXT("Everything"));
    Categories.Add(TEXT("Recent"));
    for (const auto& B : City.Blocks) Categories.AddUnique(B.Category);
    HUD.Category = FMath::Clamp(HUD.Category, 0, Categories.Num()-1);
    const bool bRecent = HUD.Category==1;
    TArray<int32> Index;
    if (bRecent) Index=HUD.RecentPieces;
    else
    {
        for (int32 I=0; I<City.Blocks.Num(); ++I)
            if (!HUD.Category || City.Blocks[I].Category==Categories[HUD.Category]) Index.Add(I);
    }

    constexpr int32 Columns = 5;
    constexpr int32 PerShelf = Columns * 3;
    const int32 Last = FMath::Max(0, Index.Num()-1)/PerShelf;
    HUD.Shelf = FMath::Clamp(HUD.Shelf, 0, Last);

    const float Pitch = FMath::Min(52.f, 464.f/Categories.Num());
    for (int32 I=0; I<Categories.Num(); ++I)
    {
        const float Top = Y+92+I*Pitch;
        const bool bOver = Region(X+20, Top, 177, Pitch-4, TEXT("Category"), I);
        if (bOver || HUD.Category==I) Notched(X+20, Top, 177, Pitch-4, bOver ? Honey : Ink, 4);
        Type(Categories[I], X+36, Top+Pitch*.5f-2, 22, HUD.Category==I && !bOver ? Mint : Ink, 148);
        if (I==1 && !HUD.RecentPieces.IsEmpty())
        {
            Notched(X+149, Top+Pitch*.5f-14, 36, 24, Mint, 3);
            Type(FString::FromInt(HUD.RecentPieces.Num()), X+167, Top+Pitch*.5f-2, 17, Ink, 31, .5f);
        }
    }
    for (int32 I=0; I<27; ++I) Rect(X+214, Y+91+I*17, 2, 9, Berry);

    for (int32 Cell=0; Cell<PerShelf; ++Cell)
    {
        const int32 Slot = HUD.Shelf*PerShelf+Cell;
        if (!Index.IsValidIndex(Slot)) break;
        const int32 Key = Index[Slot];
        const auto& Block = City.Blocks[Key];
        const float U = X+235+(Cell%Columns)*172;
        const float V = Y+90+(Cell/Columns)*157;
        const bool bSelected = Block.Id==Player.Selected;
        const bool bHover = Region(U, V, 164, 148, TEXT("Select"), Key);
        Notched(U, V, 164, 148, bHover ? Honey : bSelected ? Mint : Pulp, 5);
        if (bSelected) Star(U+18, V+18, 3, Ink);
        Piece(Block, U+82, V+(bHover ? 54 : 60), 107);
        Type(Block.Name, U+82, V+127, 19, Ink, 147, .5f);
    }
    Rect(X+24, Y+568, 1066, 2, Ink);
    if (bRecent && Index.IsEmpty())
    {
        const float Mid=X+661;
        Heart(Mid, Y+225, 7.f, Pink);
        Type(TEXT("Nothing tucked away yet"), Mid, Y+288, 30, Ink, 708, .5f);
        Type(TEXT("Pick a block or kit and it will show up here."), Mid, Y+333, 22, Mulberry, 708, .5f);
        Button(Mid-126, Y+376, 252, 54, TEXT("Browse everything"), TEXT("Category"), 0, true, 22);
    }
    if (bRecent)
        Type(TEXT("Your last 12 picks this session    /    Newest first"), X+31, Y+604, 21, Ink, 875);
    else
        Type(FString::Printf(TEXT("%d pieces    /    Click one to start building"), Index.Num()),
            X+31, Y+604, 21, Ink, 545);
    if (Last > 0)
    {
        if (HUD.Shelf>0) Button(X+681, Y+582, 123, 44, TEXT("Previous"), TEXT("Shelf"), HUD.Shelf-1);
        Type(FString::Printf(TEXT("%d  /  %d"), HUD.Shelf+1, Last+1),
            X+888, Y+604, 21, Ink, 124, .5f);
        if (HUD.Shelf<Last) Button(X+965, Y+582, 123, 44, TEXT("Next"), TEXT("Shelf"), HUD.Shelf+1);
    }
}

void FSnazOverlay::ParkFeature(float X, float Y, bool bCoaster)
{
    using namespace SnazPrint;
    const bool bHover = Region(X, Y, 532, 96, bCoaster ? TEXT("Board") : TEXT("Sideshow"));
    const FLinearColor Stock = bHover ? Honey : bCoaster ? Mint : Pink;
    Notched(X, Y, 532, 96, Stock, 7);
    Notched(X, Y, 124, 96, Ink, 7);
    if (bCoaster)
    {
        // Trestle, two rails and a little red car at the crest.
        static const int32 Track[] = {65,54,37,22,16,18,30,46,62,64,58,46,42,45};
        for (int32 I=0; I<14; ++I)
        {
            const float U = X+10+8*I;
            const float Top = Y+Track[I];
            Rect(U-1, Top+5, 2, Y+81-Top, Berry);
            if (I%2==0 && I<12)
            {
                Stroke(U, Top+6, U+16, Y+85, 2, Berry);
                Stroke(U+16, Y+Track[I+2]+6, U, Y+85, 2, Berry);
            }
        }
        for (int32 I=0; I<13; ++I)
        {
            const float U = X+10+8*I;
            Stroke(U, Y+Track[I], U+8, Y+Track[I+1], 3, Paper);
            Stroke(U, Y+Track[I]+6, U+8, Y+Track[I+1]+6, 2, Mint);
        }
        Rect(X+8, Y+84, 108, 3, Pink);
        Rect(X+37, Y+7, 17, 6, Pink);
        Rect(X+39, Y+13, 4, 4, Honey);
        Rect(X+49, Y+13, 4, 4, Honey);
        Star(X+90, Y+21, 2, Honey);
        Star(X+107, Y+31, 1, Mint);
    }
    else
    {
        // A scalloped canvas canopy and an open pair of curtains.
        Rect(X+60, Y+9, 3, 16, Paper);
        Rect(X+63, Y+9, 16, 7, Pink);
        for (int32 Row=0; Row<7; ++Row)
        {
            const float Stripe = 2+Row*2;
            for (int32 I=0; I<7; ++I)
                Rect(X+62+(I-3.5f)*Stripe, Y+21+4*Row, Stripe, 4, I%2 ? Paper : Pink);
        }
        Rect(X+19, Y+49, 86, 35, Berry);
        Rect(X+30, Y+49, 64, 35, Pink);
        for (int32 Row=0; Row<5; ++Row)
            Rect(X+55-4*Row, Y+49+7*Row, 14+8*Row, 7, Ink);
        for (int32 I=0; I<7; ++I)
            Notched(X+13+14*I, Y+45, 14, 11, I%2 ? Paper : Pink, 3);
        Rect(X+15, Y+82, 94, 4, Honey);
        Star(X+62, Y+67, 2, Mint);
        Star(X+23, Y+20, 2, Honey);
        Star(X+100, Y+26, 1.5f, Mint);
    }
    for (int32 I=0; I<9; ++I) Rect(X+133, Y+5+I*10, 2, 6, Ink);
    Type(bCoaster ? TEXT("Cyclone") : TEXT("Coney Island Sideshow"), X+153, Y+33, 31, Ink, 310);
    Type(bCoaster ? TEXT("Board the coaster") : TEXT("Start the show"), X+153, Y+67, 21, Ink, 310);
    const float End = X+(bHover ? 513 : 508);
    Stroke(End-24, Y+48, End, Y+48, 4, Ink);
    Stroke(End-10, Y+38, End, Y+48, 4, Ink);
    Stroke(End-10, Y+58, End, Y+48, 4, Ink);
}

void FSnazOverlay::Souvenir(float X, float Y, bool bCycloneShop)
{
    using namespace SnazPrint;
    Notched(X-258, Y-109, 516, 218, Ink, 6);
    for (int32 I=-8; I<=8; ++I)
    {
        const float U = X+I*30;
        const FLinearColor Color = I%2 ? Paper : bCycloneShop ? Mint : Pink;
        Notched(U-15, Y-105, 30, 27, Color, 6);
        Rect(U-15, Y-105, 30, 18, Color);
    }
    Star(X-154, Y-27, 3, Honey);
    Star(X-129, Y-42, 1.5f, Mint);
    Star(X-110, Y+53, 2, Pink);
    Star(X+112, Y-15, 2, Mint);
    Star(X+163, Y+44, 3, Honey);
    Star(X+146, Y+61, 1.5f, Pink);
    // Both souvenirs are the same building pieces awarded at these shops.
    const auto* Gift = City.FindBlock(bCycloneShop ? TEXT("roller") : TEXT("ferry"));
    if (Gift) Piece(*Gift, X, Y+(bCycloneShop ? 5 : -3), bCycloneShop ? 202 : 244);
    else Heart(X, Y+12, 15, Pink);
}

void FSnazOverlay::Park()
{
    using namespace SnazPrint;
    static const TCHAR* const Labels[] = {TEXT("Rides"), TEXT("Games"), TEXT("Food"), TEXT("Shops")};
    static const FName Kinds[] = {TEXT("ride"), TEXT("game"), TEXT("food"), TEXT("shop")};
    int32 Total[4] = {}, Done[4] = {};
    int32 Stamps = 0;
    TArray<int32> Entries;
    for (int32 Index=0; Index<City.Attractions.Num(); ++Index)
    {
        const auto& Stop = City.Attractions[Index];
        for (int32 Section=0; Section<4; ++Section)
        {
            if (Stop.Kind!=Kinds[Section]) continue;
            ++Total[Section];
            if (Game.Visited.Contains(Stop.Id))
            {
                ++Done[Section];
                ++Stamps;
            }
            // Preserve the city's original indices through filtering and paging.
            if (Section==HUD.ParkSection) Entries.Add(Index);
            break;
        }
    }
    const float X = Width*.5f-562;
    const float Y = Height*.5f-324;
    PaperPanel(TEXT("Luna Park    /    Coney Island"), X, Y, 1124, 648);
    Type(FString::Printf(TEXT("%d / %d stamps"), Stamps, City.Attractions.Num()),
        X+954, Y+35, 22, Mint, 260, 1);
    ParkFeature(X+24, Y+85, true);
    ParkFeature(X+568, Y+85, false);

    for (int32 I=0; I<4; ++I)
    {
        const float U = X+24+I*272;
        const bool bTab = Region(U, Y+197, 260, 46, TEXT("ParkSection"), I);
        const bool bSelected = HUD.ParkSection==I;
        Notched(U, Y+197, 260, 46, bTab ? Honey : bSelected ? Ink : Pulp);
        Type(Labels[I], U+17, Y+220, 25, bSelected && !bTab ? Paper : Ink, 127);
        Type(FString::Printf(TEXT("%d / %d"), Done[I], Total[I]), U+243, Y+220, 19,
            bSelected && !bTab ? Mint : Berry, 86, 1);
        if (bSelected) Rect(U+7, Y+241, 246, 4, Pink);
    }

    constexpr int32 PerPage=18;
    const bool bShops = HUD.ParkSection==3 && Entries.Num()<=2;
    const bool bWide = Entries.Num()<=8;
    const int32 Columns = bWide ? 2 : 3;
    const float CardWidth = bWide ? 532 : 352;
    const float CardHeight = bShops ? 304 : bWide ? 68 : 44;
    const int32 Last = FMath::Max(Entries.Num()-1, 0)/PerPage;
    HUD.ParkPage = FMath::Clamp(HUD.ParkPage, 0, Last);
    for (int32 I=0; I<PerPage; ++I)
    {
        const int32 Ordinal = HUD.ParkPage*PerPage+I;
        if (!Entries.IsValidIndex(Ordinal)) break;
        const int32 Index = Entries[Ordinal];
        const auto& Stop = City.Attractions[Index];
        const float U = X+24+(I%Columns)*(bWide ? 544 : 362);
        const float V = Y+261+(I/Columns)*(bWide ? 78 : 52);
        const bool bOver = Region(U, V, CardWidth, CardHeight, TEXT("Attraction"), Index);
        const bool bStamped = Game.Visited.Contains(Stop.Id);
        Notched(U, V, CardWidth, CardHeight, bOver ? Honey : Pulp);
        if (bShops) Souvenir(U+266, V+117, I==1);
        const float Center = V+(bShops ? 264 : CardHeight*.5f);
        const float Stub = U+(bWide ? 39 : 24);
        Notched(Stub-19, Center-17, 38, 34, bStamped ? Mint : Ink, 4);
        if (bStamped) Heart(Stub, Center, 3, Berry);
        else Type(FString::Printf(TEXT("%02d"), Ordinal+1), Stub, Center, 18, Paper, 31, .5f);
        Type(Stop.Name, Stub+32, Center, bWide ? 25 : 21, Ink, bWide ? 400 : 265);
        const float Arrow = U+CardWidth+(bOver ? -11 : -16);
        Stroke(Arrow-6, Center-6, Arrow, Center, 2, Berry);
        Stroke(Arrow-6, Center+6, Arrow, Center, 2, Berry);
    }

    for (int32 I=0; I<49; ++I) Rect(X+24+I*22, Y+579, 14, 2, Berry);
    Heart(X+43, Y+612, 3.2f, Berry);
    Type(TEXT("Pick a stop to go there. Hearts mark your visits."), X+68, Y+612, 21, Ink, 566);
    if (Last>0)
    {
        if (HUD.ParkPage>0)
            Button(X+698, Y+591, 131, 42, TEXT("Previous"), TEXT("ParkPage"), HUD.ParkPage-1);
        Type(FString::Printf(TEXT("%d  /  %d"), HUD.ParkPage+1, Last+1),
            X+897, Y+612, 21, Ink, 114, .5f);
        if (HUD.ParkPage<Last)
            Button(X+965, Y+591, 131, 42, TEXT("Next"), TEXT("ParkPage"), HUD.ParkPage+1);
    }
}

void FSnazOverlay::Atlas()
{
    using namespace SnazPrint;
    const float X = Width*.5f-600;
    const float Y = Height*.5f-324;
    PaperPanel(TEXT("The five boroughs"), X, Y, 1200, 648);
    Type(Game.bGamepad?TEXT("A to travel"):TEXT("Click a stop to travel"), X+1029, Y+35, 22, Mint, 366, 1);

    // Keep downtown at street scale. Compress the long boardwalk east of
    // Queens and the shore south of Manhattan. Pin hits, player position,
    // bridge ends and both halves of the coaster use the same projection.
    const float SeaX = X+20, SeaY = Y+89;
    const auto MapPoint = [&](double N, double E)
    {
        const double East = FMath::Min(E, 7800.)*.024 + FMath::Max(0., E-7800.)*.0155;
        const double South = FMath::Min(-N, 2100.)*.0255 + FMath::Max(0., -N-2100.)*.0127;
        return FVector2D(SeaX+210.+East, SeaY+259.+South);
    };
    Notched(SeaX, SeaY, 602, 526, Ink, 6);
    for (int32 I=1; I<11; ++I) Rect(SeaX+I*54.7f, SeaY+2, 1, 522, Mulberry);
    for (int32 I=1; I<10; ++I) Rect(SeaX+2, SeaY+I*52.6f, 598, 1, Mulberry);
    int32 Hover = INDEX_NONE;
    for (const auto& Land : City.Land)
    {
        const FVector2D A = MapPoint(Land.Max.X, Land.Min.Y);
        const FVector2D B = MapPoint(Land.Min.X, Land.Max.Y);
        const bool bTrack = Land.Min.Y>=15500.;
        const bool bPark = !bTrack && Land.Min.Y>=7800.;
        Rect(A.X, A.Y, B.X-A.X, B.Y-A.Y, bTrack ? Mulberry : bPark ? Dye(98, 54, 93) : Dye(131, 87, 129));
        if (bTrack || bPark)
        {
            // The whole midway leads to its gate. The numbered entrance
            // buttons are registered later and always have priority.
            const FName Gate = bTrack ? TEXT("cyclone") : TEXT("luna");
            for (int32 I=0; I<City.Places.Num(); ++I)
                if (City.Places[I].Id==Gate && Region(A.X, A.Y, B.X-A.X, B.Y-A.Y, TEXT("Travel"), I))
                    Hover = I;
        }
    }
    for (const auto& Stop : City.Attractions)
    {
        const auto Lamp = MapPoint(Stop.Position.X, Stop.Position.Y);
        const float Side = Stop.Kind==TEXT("ride") ? 5.f : 3.f;
        Rect(Lamp.X-Side*.5f, Lamp.Y-Side*.5f, Side, Side, Game.Visited.Contains(Stop.Id) ? Mint : Pink);
    }
    // Sample the actual rail circuit at map resolution, including the
    // return to the station. The pin sits at the entrance beside the track.
    if (City.Track.Num()>1)
    {
        const auto Start = MapPoint(City.Track[0].X, City.Track[0].Y);
        auto From = Start;
        for (int32 I=1; I<City.Track.Num(); ++I)
        {
            const auto To = MapPoint(City.Track[I].X, City.Track[I].Y);
            if ((To-From).SizeSquared()<9.) continue;
            Stroke(From.X, From.Y, To.X, To.Y, 1.8f, Honey);
            From=To;
        }
        if ((From-Start).SizeSquared()>.01) Stroke(From.X, From.Y, Start.X, Start.Y, 1.8f, Honey);
    }
    Type(TEXT("BRONX"), SeaX+279, SeaY+44, 15, Paper, 75, .5f);
    Type(TEXT("QUEENS"), SeaX+362, SeaY+215, 15, Paper, 65, .5f);
    Type(TEXT("BROOKLYN"), SeaX+304, SeaY+397, 16, Paper, 151, .5f);
    Type(TEXT("STATEN ISLAND"), SeaX+96, SeaY+397, 16, Paper, 143, .5f);
    Type(TEXT("MANHATTAN"), SeaX+174, SeaY+91, 16, Paper, 135, .5f);
    Type(TEXT("LUNA PARK"), SeaX+449, SeaY+397, 17, Paper, 87, .5f);
    Star(SeaX+398, SeaY+397, 1.5f, Honey);
    Star(SeaX+500, SeaY+397, 1.5f, Honey);
    Type(TEXT("CYCLONE"), SeaX+547, SeaY+228, 16, Honey, 87, .5f);
    Type(TEXT("N"), SeaX+25, SeaY+22, 21, Mint, 20, .5f);
    Stroke(SeaX+25, SeaY+54, SeaX+25, SeaY+38, 3, Mint);
    Stroke(SeaX+17, SeaY+46, SeaX+25, SeaY+38, 3, Mint);
    Stroke(SeaX+33, SeaY+46, SeaX+25, SeaY+38, 3, Mint);

    const int32 Count = City.Places.Num();
    TArray<FVector2D> Pins;
    for (const auto& Place : City.Places)
    {
        auto Pin = MapPoint(Place.Position.X, Place.Position.Y);
        // Tuck the gate marker under the last row of midway lights.
        if (Place.Id==TEXT("luna")) Pin=Pin+FVector2D(-12., 9.);
        Pins.Add(Pin);
    }
    // Share the displacement between nearby pins. A cluster in Lower
    // Manhattan should never push one stop clear across the East River.
    for (int32 Pass=0; Pass<24; ++Pass)
    {
        bool bMoved=false;
        for (int32 I=0; I<Count; ++I)
        {
            for (int32 J=I+1; J<Count; ++J)
            {
                const auto Delta = Pins[J]-Pins[I];
                const bool bAcross = FMath::Abs(Delta.X)>FMath::Abs(Delta.Y);
                const double Gap = bAcross ? Delta.X : Delta.Y;
                if (FMath::Abs(Gap)>=35.) continue;
                const double Push = (Gap<0. ? -.5 : .5)*(35.5-FMath::Abs(Gap));
                if (bAcross) { Pins[I].X-=Push; Pins[J].X+=Push; }
                else { Pins[I].Y-=Push; Pins[J].Y+=Push; }
                bMoved=true;
            }
        }
        if (!bMoved) break;
    }
    MilestoneMap(SeaX,SeaY,Pins,Hover,MapPoint);
    Button(X+1009,Y+89,172,54,Game.bGamepad?TEXT("M14 bus"):TEXT("M14 bus    V"),TEXT("Bus"),0,true,21);
}

// Half rows of an 18 x 17 souvenir print. The jester wears a different
// colored cap and shoe on each side. Each run is one canvas draw.
void FSnazOverlay::Portrait(int32 Index, float X, float Y, bool bStamped)
{
    using namespace SnazPrint;
    static const char* const Plates[][17] = {
        {
            "........P", ".......AP", "..P...APP", "..TH.ATHP", "..KTHBTTH",
            "..KKBTBTH", "..BCBBBTB", ".HOBBBCBT", "OCHCBWWCB", "HCKCBWPKB",
            "OCHCBBBBB", ".HO.BBBBC", "...ACCHCC", "..HOBCKHC", ".ABCCCTPP",
            ".PP.BBBBB", "....WWCBC"
        },
        {
            "....KKKKK", "....KCCCC", "....KCCCA", "....KCCAK", "....KCCCA",
            "....AAAAA", ".KKKKKKKK", "...CKKKKK", "...WKAAKK", "....WKAKK",
            "...WWKKKK", "...WWWDKK", "....KWDDK", "...KCKWDK", "..DDKCWWK",
            ".AW.DKCCK", "..KKKKK.K"
        },
        {
            ".....GG.L", "...GGLLGL", "..LGGLLGG", "..GGLGGGL", "...GLGKKG",
            "...GGGWKG", "....GGKKK", "...GGGWRR", "..KKWWKRR", ".KKWWKKWK",
            ".WKKWKWWW", "WWWWKWWWD", "KKWKKDWWW", ".KKK.KDWD", "....KKDKK",
            "...WWKK..", "..WKWKK.."
        },
        {
            ".........", "....BBBB.", "...BBAABB", "..BBBAABB", ".BBKWWWWW",
            ".BKKWKKWW", "HH..WWKWR", "OH..WWWRR", "....WKKKK", ".....WKKW",
            "....BHWWW", "...BAHHHH", "..BBWKBHH", "..WKPKKBA", "....BBAKK",
            "...AAAB..", "..BBBBB.."
        },
        {
            ".........", ".DD.DD...", ".KK.KK.WW", "..DD.D.DD", "..KKKKDWW",
            "...DWWWWW", "...KCAACA", "..DWWWWWW", "..KCKACKA", ".DKCCCCCC",
            ".CCWHCWHC", ".CCKKKKKK", "..DDCCCCC", "...KDDDKK", ".DKK.CKK.",
            ".CCC.BCC.", "WWWW.DDWW"
        },
        {
            ".K.......", ".MK......", "..MK.....", "..PMK...M", "..PMKMMMM",
            "...PMMPMP", "....MMKMM", "....MPWKP", "....MMMMK", "....MPPKD",
            "...OKMMMZ", "..OOKKZMM", "..ZZKHOKZ", "..HHHKOZZ", "..OZ.KKKH",
            "..MM.ZZZ.", ".....KKK."
        }
    };
    auto Swatch = [bStamped](char Dot) -> FLinearColor
    {
        if (!bStamped)
        {
            if (Dot=='K' || Dot=='C') return Ink;
            if (Dot=='W' || Dot=='H' || Dot=='A') return Paper;
            return Dye(153, 93, 124);
        }
        switch (Dot)
        {
            case 'A': return Dye(67, 225, 255);
            case 'B': return Dye(65, 98, 185);
            case 'C': return Dye(64, 63, 101);
            case 'D': return Dye(156, 185, 213);
            case 'G': return Dye(19, 140, 101);
            case 'L': return Dye(100, 245, 117);
            case 'H': return Honey;
            case 'O': return Dye(196, 100, 41);
            case 'P': return Pink;
            case 'M': return Dye(178, 88, 127);
            case 'R': return Dye(235, 48, 70);
            case 'T': return Mint;
            case 'W': return Paper;
            case 'Z': return Dye(143, 99, 66);
            default: return Ink;
        }
    };
    constexpr float Step = 5.5f;
    for (int32 Row=0; Row<17; ++Row)
    {
        const char* Strip = Plates[Index][Row];
        int32 Start = 0;
        char Last = '.';
        for (int32 Col=0; Col<=18; ++Col)
        {
            char Dot = Col==18 ? '.' : Strip[Col<9 ? Col : 17-Col];
            if (Index==3 && Col>=9)
            {
                if (Dot=='B') Dot='R';
                else if (Dot=='A') Dot='P';
            }
            if (Dot!=Last)
            {
                if (Last!='.') Rect(X+(Start-9)*Step, Y+(Row-8.5f)*Step,
                    Step*(Col-Start)+.2f, Step+.2f, Swatch(Last));
                Last=Dot;
                Start=Col;
            }
        }
    }
}

void FSnazOverlay::Snazzidex()
{
    using namespace SnazPrint;
    struct FEntry { const TCHAR* Stop; const TCHAR* Name; const TCHAR* Clue; const TCHAR* Note; };
    static const FEntry Book[] = {
        {TEXT("bowery"), TEXT("Raveesonic"), TEXT("Wears the speakers. Both of them."),
            TEXT("Saved you two spots at the rail and a pair of earplugs.")},
        {TEXT("magic"), TEXT("Abracodex"), TEXT("Check the hat rack at the pawn shop."),
            TEXT("Can pull a table for twelve out of a hat on a Friday.")},
        {TEXT("jim"), TEXT("Beeteljim"), TEXT("Still carving pumpkins in December."),
            TEXT("Declares tomorrow the eighty-seventh of October.")},
        {TEXT("shed"), TEXT("Basquiatrix"), TEXT("Keeps a lost and found for lost words."),
            TEXT("Filed six vowels under 'utterly smitten'.")},
        {TEXT("picnic"), TEXT("Boaty McBoatface"), TEXT("The only yacht that needs four shoes."),
            TEXT("Can detect a fake yawn from three nautical miles away.")},
        {TEXT("firehouse"), TEXT("Doctor Stankman"), TEXT("Investigates suspicious giggling."),
            TEXT("Closed the case. The man is smitten and beyond saving.")}
    };
    const float X = Width*.5f-547;
    const float Y = Height*.5f-310;
    PaperPanel(TEXT("Snazzidex"), X, Y, 1094, 620);
    Type(Game.Friends==6 ? FString(TEXT("All six caught, Jess!")) :
         FString::Printf(TEXT("%d of 6 caught"), Game.Friends), X+927, Y+35, 23, Mint, 323, 1);

    Rect(X+545, Y+71, 4, 546, Pulp);
    for (int32 I=0; I<9; ++I)
    {
        const float V = Y+110+58*I;
        Notched(X+527, V-6, 12, 12, Ink, 3);
        Notched(X+555, V-6, 12, 12, Ink, 3);
        Rect(X+533, V-2, 28, 4, Berry);
    }
    for (int32 I=0; I<6; ++I)
    {
        const FEntry& Entry = Book[I];
        int32 Stop = INDEX_NONE;
        for (int32 J=0; J<City.Places.Num(); ++J)
            if (City.Places[J].Id==Entry.Stop) { Stop=J; break; }
        if (Stop==INDEX_NONE) continue;
        const auto& Place = City.Places[Stop];
        const bool bMet = Game.Visited.Contains(Place.Id);
        const float U = X + (I<3 ? 24.f : 575.f);
        const float V = Y+80+174*(I%3);
        if (I%3) for (int32 N=0; N<26; ++N) Rect(U+19*N, V, 10, 2, Berry);
        const bool bHover = bMet ?
            Button(U+382, V+102, 107, 44, TEXT("Rematch"), TEXT("Rematch"), Stop, false, 20) :
            Button(U+414, V+102, 75, 44, TEXT("Go"), TEXT("Travel"), Stop, false, 23);
        Notched(U, V+24, 124, 122, Mulberry, 9);
        Portrait(I, U+62, V+85-(bHover ? 5 : 0), bMet || bHover);
        if (bMet)
        {
            Notched(U+43, V+132, 88, 29, Mint, 4);
            Heart(U+60, V+147, 2.5f, Berry);
            Type(TEXT("CAUGHT"), U+74, V+146, 17, Ink, 54);
        }
        Type(Entry.Name, U+147, V+40, 30, Ink, 343);
        Type(Place.Name, U+147, V+77, 21, Berry, 341);
        Copy(bMet ? Entry.Note : Entry.Clue, U+147, V+90, bMet ? 222 : 252, 68, 19, Ink);
    }
}

void FSnazOverlay::Help()
{
    using namespace SnazPrint;
    const float X = Width*.5f-508;
    const float Y = Height*.5f-293;
    PaperPanel(TEXT("How to play"), X, Y, 1016, 586);
    struct FBinding { const TCHAR* Keys; const TCHAR* Result; };
    static const FBinding Adventure[] = {
        {TEXT("Click"), TEXT("Walk to a spot")},
        {TEXT("WASD   /   Shift"), TEXT("Move   /   Hold to run")},
        {TEXT("Enter"), TEXT("Talk or continue")},
        {TEXT("M   /   J"), TEXT("Map   /   Snazzidex")},
        {TEXT("L   /   C"), TEXT("Luna Park   /   Ride view")},
        {TEXT("Q  /  E"), TEXT("Turn the camera")},
        {TEXT("Scroll"), TEXT("Zoom in or out")},
        {TEXT("Esc"), TEXT("Close or stop an activity")}
    };
    static const FBinding Workshop[] = {
        {TEXT("B   /   Tab"), TEXT("Build mode or piece catalog")},
        {TEXT("Click"), TEXT("Place on the highlighted face")},
        {TEXT("Right click"), TEXT("Erase a piece you placed")},
        {TEXT("1 to 9"), TEXT("Select a starter piece")},
        {TEXT("R"), TEXT("Rotate the piece")},
        {TEXT("Z   /   Y"), TEXT("Undo or redo")},
        {TEXT("F"), TEXT("Toggle flight")},
        {TEXT("Space   /   Ctrl"), TEXT("Jump or rise   /   Descend")}
    };
    auto Bindings = [&](const FBinding* Set, float Start, const FString& Title)
    {
        Type(Title, Start, Y+109, 30, Berry, 401);
        for (int32 I=0; I<8; ++I)
        {
            const float Top = Y+136+I*38;
            Notched(Start, Top, 145, 32, Ink, 3);
            Type(Set[I].Keys, Start+72, Top+16, 19, Mint, 131, .5f);
            Type(Set[I].Result, Start+163, Top+16, 21, Ink, 288);
        }
    };
    Bindings(Adventure, X+32, TEXT("Date night"));
    Bindings(Workshop, X+530, TEXT("Building"));
    for (int32 I=0; I<26; ++I) Rect(X+32+I*37, Y+457, 20, 2, Berry);
    if (Game.DateTotal>0 && Game.DateStep>=Game.DateTotal && !Game.bActivity)
    {
        if (HUD.bConfirmReplay)
        {
            // The confirm button is deliberately across the page from the
            // first click. A double-click on Replay cannot restart the date.
            Type(TEXT("Another date, Jess?"), X+33, Y+500, 27, Berry, 495);
            Type(TEXT("Your builds and stamps stay right where they are."), X+33, Y+534, 21, Ink, 495);
            Button(X+555, Y+489, 150, 56, TEXT("Cancel"), TEXT("CancelReplay"), 0, false, 21);
            Button(X+717, Y+489, 268, 56, TEXT("Back to Tribeca"), TEXT("ReplayDate"), 0, true, 24);
            return;
        }
        Button(X+32, Y+489, 193, 56, TEXT("Replay date"), TEXT("AskReplay"), 0, false, 23);
        Copy(TEXT("Start the date again and keep your builds and stamps."), X+241, Y+470, 248, 93, 19, Ink);
    }
    else
    {
        Copy(TEXT("V for a bus. G takes or leaves a street car. T shops, K calls your kart. Hold Space while steering to drift. Builds autosave."),
            X+33, Y+470, 456, 93, 22, Ink);
    }
    Button(X+511, Y+489, 162, 56, Game.bMuted ? TEXT("Sound off") : TEXT("Sound on"),
        TEXT("Sound"), 0, !Game.bMuted, 21);
    Button(X+685, Y+489, 118, 56, TEXT("Quit"), TEXT("Quit"));
    Button(X+815, Y+489, 170, 56, TEXT("Back"), TEXT("Close"), 0, true, 24);
}

void ASnazHUD::DrawHUD()
{
    Super::DrawHUD();
    Controls.Reset();
    auto* Game = Cast<ASnazController>(GetOwningPlayerController());
    if (!Canvas || !GEngine || !Game || Canvas->SizeX <= 0 || Canvas->SizeY <= 0) return;
    LastScreen = Game->Screen;
    if (LastScreen!=TEXT("Help") || Game->DateStep<Game->DateTotal || Game->bActivity)
        bConfirmReplay = false;
    if (!Game->Builder || !Game->City)
    {
        DrawText(Game->Toast.IsEmpty() ? FString(TEXT("Opening the box office...")) : Game->Toast,
            SnazPrint::Paper, 32.f, 32.f, GEngine->GetLargeFont(), 1.f);
        return;
    }
    FSnazOverlay Art(*this, *Canvas, *Game);
    if (LastScreen==TEXT("Title")) Art.Ticket();
    else if (LastScreen==TEXT("Catalog")) Art.Shelf();
    else if (LastScreen==TEXT("Park")) Art.Park();
    else if (LastScreen==TEXT("Map")) Art.Atlas();
    else if (LastScreen==TEXT("Dex")) Art.Snazzidex();
    else if (LastScreen==TEXT("Talk")) Art.Dialogue();
    else if (LastScreen==TEXT("Shop")) Art.ShopPanel();
    else if (LastScreen==TEXT("Bus")) Art.BusPanel();
    else if (LastScreen==TEXT("Battle")) Art.BattlePanel();
    else if (LastScreen==TEXT("Help"))
    {
        if (Game->bGamepad) Art.PadHelp(); else Art.Help();
    }
    else Art.Play();
    if (Game->bGamepad && LastScreen!=TEXT("Play") && LastScreen!=TEXT("Title") && Controls.IsValidIndex(Game->Pad.Focus))
    {
        const auto& C=Controls[Game->Pad.Focus];
        if (C.Width<Canvas->SizeX*.97 && !C.Action.IsNone())
        {
            const float Weight=FMath::Max(2.f,3.f*Art.Scale);
            for (const int32 SX : {-1,1}) for (const int32 SY : {-1,1})
            {
                const float X=(SX<0?C.X:C.X+C.Width)+SX*Weight;
                const float Y=(SY<0?C.Y:C.Y+C.Height)+SY*Weight;
                for (int32 Layer=0;Layer<2;++Layer)
                {
                    const FLinearColor Tint=Layer?SnazPrint::Mint:SnazPrint::Ink;
                    const float W=Layer?Weight:Weight*2.f;
                    DrawLine(X,Y,X-SX*Weight*5,Y,Tint,W);
                    DrawLine(X,Y,X,Y-SY*Weight*5,Tint,W);
                }
            }
        }
    }
    if (Game->bGamepad && LastScreen==TEXT("Play") && Game->Builder->bPadCursor)
    {
        const FVector2D P=Game->Builder->PadCursor;
        for (int32 D : {-1,1}) for (int32 Layer=0; Layer<2; ++Layer)
        {
            const FLinearColor Color=Layer?SnazPrint::Paper:SnazPrint::Ink;
            DrawLine(P.X+D*5,P.Y,P.X+D*14,P.Y,Color,Layer?2.f:5.f);
            DrawLine(P.X,P.Y+D*5,P.X,P.Y+D*14,Color,Layer?2.f:5.f);
        }
    }
}

const ASnazHUD::FControl* ASnazHUD::FindControl(float X, float Y) const
{
    // A click on the red ticket in Fleur's mouth is a shortcut to the primary
    // action. It shouldn't introduce a third stop for controller navigation.
    if (LastScreen==TEXT("Title") && TicketScale>0.f && SnazPrint::OnInvitation(
        (FVector2D(X,Y)-TicketOrigin)/TicketScale))
        for (const auto& Control : Controls)
            if (Control.Action==TEXT("Start")) return &Control;
    // A tray consumes empty space but buttons painted over it take priority.
    for (int32 I=Controls.Num()-1; I>=0; --I)
        if (Controls[I].Contains(X, Y)) return &Controls[I];
    return nullptr;
}

bool ASnazHUD::BlocksWorld(float X, float Y) const
{
    return LastScreen!=TEXT("Play") || FindControl(X, Y)!=nullptr;
}

bool ASnazHUD::Click(float X, float Y)
{
    auto* Game = Cast<ASnazController>(GetOwningPlayerController());
    if (!Game || LastScreen!=Game->Screen) return true;
    if (const FControl* Hit = FindControl(X, Y))
    {
        if (Hit->Action==TEXT("Category"))
        {
            Category = Hit->Value;
            Shelf = 0;
        }
        else if (Hit->Action==TEXT("Shelf")) Shelf = Hit->Value;
        else if (Hit->Action==TEXT("ParkSection"))
        {
            ParkSection = Hit->Value;
            ParkPage = 0;
        }
        else if (Hit->Action==TEXT("ParkPage")) ParkPage = Hit->Value;
        else if (Hit->Action==TEXT("AskReplay")) bConfirmReplay = true;
        else if (Hit->Action==TEXT("CancelReplay")) bConfirmReplay = false;
        else if (Hit->Action==TEXT("ReplayDate"))
        {
            if (bConfirmReplay && Game->DateTotal>0 && Game->DateStep>=Game->DateTotal && !Game->bActivity)
            {
                bConfirmReplay = false;
                Game->Action(TEXT("ReplayDate"));
            }
        }
        else if (!Hit->Action.IsNone())
        {
            if (Hit->Action==TEXT("Select")) RememberPiece(Hit->Value);
            Game->Action(Hit->Action, Hit->Value);
        }
        return LastScreen!=TEXT("Battle") || !Hit->Action.IsNone();
    }
    return LastScreen!=TEXT("Play") && LastScreen!=TEXT("Battle");
}
