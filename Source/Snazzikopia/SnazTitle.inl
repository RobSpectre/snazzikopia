// The illustration is printed as one sheet. Type, hit regions and the paw
// cursor are live and share the same 1280 x 720 design space on every display.
namespace SnazPrint
{
    static TSharedPtr<const FCompositeFont> TicketFace(const TCHAR* File)
    {
        return MakeShared<FCompositeFont>(FName(TEXT("Regular")),
            FPaths::ProjectContentDir()/TEXT("Data/Type")/File,
            EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
    }

    static bool OnInvitation(FVector2D Point)
    {
        // Follow the slanted red ticket and the heart-punched stub.
        constexpr double X[]={712, 758, 827, 1240, 1267, 1232, 1181, 1026, 746};
        constexpr double Y[]={552, 418, 364,  456,  496,  610,  641,  650, 597};
        constexpr int32 Corners=UE_ARRAY_COUNT(X);
        for (int32 I=0; I<Corners; ++I)
        {
            const int32 J=(I+1)%Corners;
            if ((X[J]-X[I])*(Point.Y-Y[I]) < (Y[J]-Y[I])*(Point.X-X[I])) return false;
        }
        return true;
    }

    // A cat's ink stamp is the menu caret. Draw a pad with four separate
    // toes in one Canvas batch so it stays crisp on Retina as well as HD.
    static void Paw(UCanvas& Canvas,FVector2D Center,float Scale,FLinearColor Color)
    {
        TArray<FCanvasUVTri> Mark;
        Mark.Reserve(116);
        auto Oval=[&](double X,double Y,double RX,double RY,double Tilt,bool bPad=false)
        {
            auto Edge=[&](double A)
            {
                const double U=RX*FMath::Cos(A), V=RY*FMath::Sin(A);
                const double Bend=bPad ? (2.5*FMath::Cos(A*2.) - 1.2*FMath::Cos(4.*A)) : 0.;
                return Center+FVector2D(X+U*FMath::Cos(Tilt)-V*FMath::Sin(Tilt),
                    Y+Bend+U*FMath::Sin(Tilt)+V*FMath::Cos(Tilt))*Scale;
            };
            const int32 N=bPad?36:20;
            FVector2D Prev=Edge(0.);
            for (int32 I=1; I<=N; ++I)
            {
                const FVector2D Next=Edge(2.*PI*I/N);
                FCanvasUVTri Tri;
                Tri.V0_Pos=Center+FVector2D(X,Y)*Scale;
                Tri.V1_Pos=Prev;
                Tri.V2_Pos=Next;
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Color;
                Mark.Add(Tri);
                Prev=Next;
            }
        };
        Oval(-1,8,11.2,7.8,0,true);
        Oval(-14,-2,3.6,5.2,-.51);
        Oval(-6,-11,4.1,6.2,-.16);
        Oval(5,-12,4.3,6.2,.25);
        Oval(14,-4,3.8,5.2,.6);
        Canvas.K2_DrawTriangle(nullptr,MoveTemp(Mark));
    }
}

void FSnazOverlay::Ticket()
{
    using namespace SnazPrint;
    UTexture2D* Art=HUD.Artwork(TEXT("TwoTickets.png"));
    UTexture2D* Note=HUD.Artwork(TEXT("LoveNote.png"));
    // Unpacked now, behind the black, so that the handpurse opens at once.
    HUD.Artwork(TEXT("Pieces.png"));
    static const auto Sign=TicketFace(TEXT("Calistoga-Regular.ttf"));
    static const auto Italic=TicketFace(TEXT("barlowcondensed-BarlowCondensed-SemiBoldItalic.ttf"));
    static const auto Serial=TicketFace(TEXT("ibmplexmono-IBMPlexMono-Medium.ttf"));
    const auto Print=[&](const TCHAR* Word,const TSharedPtr<const FCompositeFont>& Face,
                         float Points,float X,float Y,FLinearColor Color,float Fit=0.f)
    {
        const FSlateFontInfo Style(Face,Points*Scale);
        FPrintText Letter(FVector2D::ZeroVector,FText::FromString(Word),Style,Color);
        Letter.Font=HUD.RuntimeFont;
        const FVector2D Size=Letter.GetTextSize(1.f);
        if (Fit>0.f && Size.X>Fit*Scale) Letter.Scale=FVector2D(Fit*Scale/Size.X);
        const FVector2D Span=Size*Letter.Scale;
        Letter.Position=FVector2D(FMath::RoundToFloat(X*Scale-Span.X*.5),
                                  FMath::RoundToFloat(Y*Scale-Span.Y*.5));
        Surface.DrawItem(Letter);
        return float(Span.X/Scale);
    };
    const auto Smooth=[](float A){ A=FMath::Clamp(A,0.f,1.f); return A*A*(3.f-2.f*A); };
    const float T=Player.IntroTime;
    const float Black=SnazIntro::Blackout(T);
    const float Bar=Height*.065f*Smooth((SnazIntro::CameraEnd-T)/.65f);
    const auto Night=Dye(7,27,35);
    HUD.TicketScale=0;
    if (Bar>0)
    {
        Rect(0,0,Width,Bar,Night);
        Rect(0,Height-Bar,Width,Bar,Night);
    }
    if (Black>0) Rect(0,0,Width,Height,Dye(7,27,35,Black));
    if (Game.bIntroPlaying) Region(0,0,Width,Height,TEXT("SkipIntro"));
    if (T<=SnazIntro::TitleAt)
    {
        // The little folded letter leaves Fleur's mouth in the world.
        // Open it from Snazzica's hand, then let the camera reveal NYC.
        if (T>=SnazIntro::ReadAt-.04f && T<SnazIntro::CraneAt)
        {
            const float Age=T-SnazIntro::ReadAt;
            const float Open=Smooth(Age/.53f);
            const float Ink=Smooth((Age+.04f)/.12f)*Smooth((SnazIntro::CraneAt-T)/.49f);
            FVector2D Grip(Width*.5,Height*.5);
            FVector2D Projected;
            if (Game.ProjectWorldLocationToScreen(FVector(-640,-35,104),Projected))
                Grip=Projected/Scale;
            const float W=FMath::Lerp(Width*.095f,FMath::Min(Width*.475f,Height*1.04f),Open);
            const float H=W*(Note ? float(Note->GetSizeY())/Note->GetSizeX() : .66667f);
            const float Left=FMath::Lerp(float(Grip.X),Width*.257f,Open)-W*.5f;
            const float Top=FMath::Lerp(float(Grip.Y)+H*.3f,Height*.5f,Open)-H*.5f;
            if (Note)
            {
                HUD.DrawTexture(Note,(Left+1.f)*Scale,(Top+8.f)*Scale,W*Scale,H*Scale,0,0,1,1,
                    FLinearColor(.026f,.012f,.023f,Ink*.28f),BLEND_Translucent);
                HUD.DrawTexture(Note,Left*Scale,Top*Scale,W*Scale,H*Scale,0,0,1,1,
                    FLinearColor(1,1,1,Ink),BLEND_Translucent);
            }
            else if (Open>=1.f)
            {
                Rect(Left,Top,W,H,Dye(255,231,185,Ink));
                const FLinearColor Pen=Dye(53,22,20,Ink);
                Print(TEXT("Jess,"),Sign,28,Left+W*.5f,Top+H*.24f,Pen,W*.9f);
                Print(TEXT("My favorite place in New York"),Sign,26,Left+W*.5f,Top+H*.42f,Pen,W*.9f);
                Print(TEXT("is right next to you."),Sign,26,Left+W*.5f,Top+H*.54f,Pen,W*.9f);
                Print(TEXT("Love, Rob"),Sign,27,Left+W*.5f,Top+H*.76f,Pen,W*.9f);
            }
        }
        const float A=Smooth((T-.3f)/.6f)*(1.f-Smooth((T-5.6f)/.7f));
        if (A>0.f)
        {
            Print(TEXT("For Jessica"),Italic,18,Width*.5f,Height-Bar*.5f,Dye(255,232,192,A));
            if (!Game.bTemporaryPreview())
                Print(Game.bGamepad?TEXT("A   Skip"):FSlateApplication::Get().IsGamepadAttached()?TEXT("A or Enter   Skip"):TEXT("Enter   Skip"),Serial,11,
                      Width-(Game.bGamepad || !FSlateApplication::Get().IsGamepadAttached()?87:104),Height-Bar*.5f,Dye(255,232,192,A*.9f));
        }
        return;
    }

    // Open from the corner nearest Fleur's mouth. Keep the right edge
    // still so even the small rebound never reaches her moving tail.
    const float Pop=FMath::Clamp((T-SnazIntro::TitleAt)/SnazIntro::PopTime,0.f,1.f);
    const float Rest=1.f-Pop;
    const float Curl=Rest*Rest*(2.35f*Rest-1.35f);
    const float Opacity=Smooth(Pop*3.f);
    const float SheetWidth=FMath::Min(Width*.5f,Height*10.f/9.f);
    const float Right=Width*.28f+SheetWidth*.5f;
    const float Factor=SheetWidth/1280.f*(1.f-.16f*Curl);
    const float X=Right/Factor-1280.f;
    const float Y=Height*.5f/Factor-360.f+96.f*Curl;

    // Share one local transform for the print, live buttons, Xbox focus
    // and the two clickable parts of the illustration.
    TGuardValue<float> LocalScale(Scale,Scale*Factor);
    TGuardValue<float> LocalMouseX(MX,MX/Factor);
    TGuardValue<float> LocalMouseY(MY,MY/Factor);
    const FLinearColor Cream=Dye(255,227,188,Opacity);
    const FLinearColor Gold=Dye(255,192,80,Opacity);
    // A narrow paper edge and a soft shadow just under the print leave
    // the snow, Christmas lights and live characters at full brightness.
    constexpr float Edge=10.f;
    for (int32 I=1; I<=10; ++I)
    {
        const float Pad=Edge+I*2.f;
        Rect(X-Pad+3,Y-Pad+15,1280+2*Pad,720+2*Pad,Dye(19,9,28,.048f*Opacity));
    }
    const FLinearColor Paper=Dye(255,239,208,Opacity);
    Rect(X-Edge,Y-Edge,1280+2*Edge,Edge,Paper);
    Rect(X-Edge,Y+720,1280+2*Edge,Edge,Paper);
    Rect(X-Edge,Y,Edge,720,Paper);
    Rect(X+1280,Y,Edge,720,Paper);
    if (Art)
    {
        HUD.DrawTexture(Art,X*Scale,Y*Scale,1280.f*Scale,720.f*Scale,0,0,1,1,
            FLinearColor(1,1,1,Opacity),BLEND_Translucent);
        HUD.TicketOrigin=FVector2D(X,Y)*Scale;
        HUD.TicketScale=Scale;
    }
    else
    {
        Rect(X,Y,1280,720,Dye(7,27,35,Opacity));
        Print(TEXT("Snazzikopia"),Sign,78,X+640,Y+200,Cream);
        Print(TEXT("another holiday ripoff"),Italic,27,X+640,Y+288,Cream);
        Print(TEXT("For Jessica"),Sign,25,X+640,Y+590,Cream);
    }
    if (Opacity<=0.f) return;

    // Sparse flecks of snow fall outside the window. Keep the warm interior
    // and the legible panel of night sky below the lettering clear.
    for (int32 I=0; Art && I<38; ++I)
    {
        const float Age=FMath::Fmod(I*.618034f+Time*(.032f+.006f*(I%5)),1.f);
        const float V=Age*718;
        const float U=24+float((I*193)%552)+15.f*FMath::Sin(Age*7.f+I);
        const float Sky=1.f-Smooth((V-42)/36.f)+Smooth((V-318)/32.f);
        const float Clear=U<64 || U>532 ? 1.f :
            1.f-Smooth((V-350)/20.f)+Smooth((V-511)/26.f);
        const float A=Opacity*FMath::Min(1.f,12*FMath::Min(Age,1.f-Age))*Sky*Clear;
        if (A>.02f)
        {
            const float Size=1.f+.45f*(I%4);
            Rect(X+U,Y+V,Size,Size,Dye(252,227,199,A*.66f));
        }
    }
    const float Center=X+(Art ? 302.f : 640.f);
    const float Upper=Y+403.f, Lower=Y+497.f;
    const bool Start=!Game.bIntroPlaying && Region(Center-250,Upper-47,500,94,TEXT("Start"));
    const bool Help=!Game.bIntroPlaying && Region(Center-170,Lower-47,340,94,TEXT("Help"));
    const bool TicketHover=Art && !Game.bGamepad && OnInvitation(FVector2D(MX-X,MY-Y));
    const bool Bright=Start || TicketHover;
    const TCHAR* Label=Game.DateStep==0 ? TEXT("Start our date") :
        Game.DateStep<Game.DateTotal ? TEXT("Continue date") : TEXT("Explore NYC");
    const float W1=Print(Label,Sign,43,Center,Upper,Help?Cream:Gold,370);
    const float W2=Print(TEXT("How to play"),Sign,28,Center,Lower,Help?Gold:Cream,220);
    // Only the focused option gets a paw. Controller focus, mouse position
    // and pointing at the actual ticket all use the same selection marker.
    const float PX=Center-(Help?W2:W1)*.5f-42.f+(Bright || Help?3.f:0.f);
    const float PY=(Help?Lower:Upper)+3.f;
    Paw(Surface,FVector2D(PX,PY)*Scale,Scale*(Help?1.f:1.25f),Gold);
    if (Game.bGamepad || Bright || Help)
    {
        const float CX=Center+(Help?W2:W1)*.5f+40.f;
        if (Game.bGamepad)
        {
            // A small round brass button printed in the same two inks.
            TArray<FCanvasUVTri> Disc;
            for (int32 I=0; I<36; ++I)
            {
                const float A=I*PI/18.f, B=(I+1)*PI/18.f;
                FCanvasUVTri Tri;
                Tri.V0_Pos=FVector2D(CX,PY)*Scale;
                Tri.V1_Pos=Tri.V0_Pos+FVector2D(FMath::Cos(A),FMath::Sin(A))*(22.f*Scale);
                Tri.V2_Pos=Tri.V0_Pos+FVector2D(FMath::Cos(B),FMath::Sin(B))*(22.f*Scale);
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Gold;
                Disc.Add(Tri);
            }
            Surface.K2_DrawTriangle(nullptr,MoveTemp(Disc));
            Print(TEXT("A"),Sign,21,CX,PY-.5f,Dye(7,27,35,Opacity));
        }
        else Paw(Surface,FVector2D(CX,PY)*Scale,Scale*(Help?1.f:1.25f),Gold);
    }
}
