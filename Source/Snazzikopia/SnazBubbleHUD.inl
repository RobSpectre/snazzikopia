#include "SnazBubble.h"

// A neighbour's hello or a pet's opinion, pinned above their head, or beside
// them up close. It takes no clicks and never covers a prompt: every other
// panel is drawn after it. Crown is the top of a head Tall centimetres up. A
// neighbour's name has a heart by it, and a pet's has their face.
static void SpeechCard(FSnazOverlay& Ui,const FString& Name,const FString& Line,FVector Crown,double Tall,float Alpha,int32 Face)
{
    using namespace SnazPrint;
    const FVector Top=Ui.HUD.Project(Crown,false);
    const float X=Top.X/Ui.Scale, Y=Top.Y/Ui.Scale;
    if (Alpha<=.01f || X<0.f || X>Ui.Width || Y<40.f || Y>Ui.Height) return;
    const auto Fade=[Alpha](FLinearColor Color) { Color.A*=Alpha; return Color; };
    const bool bPet=Face!=SnazSticker::None;
    const float Lead=bPet ? 51.f : 31.f;
    constexpr float Size=18.f, Room=278.f;
    const float Words=Ui.Measure(Line,Size);
    const int32 Rows=Words>Room*1.9f ? 3 : Words>Room ? 2 : 1;
    // Two rows of nearly equal length look better than one long and one short.
    const float Text=FMath::Max(Rows==1 ? Words+2.f : FMath::Min(Room,Words/Rows+58.f),Ui.Measure(Name,19.f)+Lead-11.f);
    const float W=Text+32.f, H=37.f+Rows*21.f+9.f;
    const float Pop=6.f*(1.f-Alpha);
    const auto Outline=[&](FVector Head,double Height)
    {
        const FVector High=Ui.HUD.Project(Head,false), Low=Ui.HUD.Project(Head-FVector(0,0,Height),false);
        const double Reach=.24*(Low.Y-High.Y)*FMath::Max(1.,176./Height);
        return SnazBubble::Box{(High.X-Reach)/Ui.Scale,High.Y/Ui.Scale,(High.X+Reach)/Ui.Scale,Low.Y/Ui.Scale};
    };
    const FVector Feet=Ui.Player.GetActorLocation();
    const auto Spot=SnazBubble::Place(Outline(Crown,Tall),Outline(Feet+FVector(0,0,176),176.),
        W,H,Ui.Width,Ui.Height,Ui.Game.Street.Heat()>0,Ui.Game.Evening.ShowsList(Ui.Game) || Ui.Game.Evening.ShowsPromise(Ui.Game));
    const float Left=float(Spot.Left), Up=float(Spot.Top)+Pop;
    const auto Edge=Fade(Ink), Card=Fade(Paper);
    Ui.Notched(Left-3.f,Up-3.f,W+6.f,H+6.f,Edge,7.f);
    // The tail follows the speaker wherever the card found room.
    const float Along=FMath::Clamp(X,Left+18.f,Left+W-18.f), Down=FMath::Clamp(Y+24.f,Up+18.f,Up+H-18.f);
    for (int32 I=0; I<3; ++I)
    {
        const float Out=3.f+I*4.f, Thick=18.f-I*6.f;
        switch (Spot.Side)
        {
        case SnazBubble::Tail::Bottom: Ui.Rect(Along-Thick*.5f,Up+H+Out,Thick,4.f,Edge); break;
        case SnazBubble::Tail::Top: Ui.Rect(Along-Thick*.5f,Up-Out-4.f,Thick,4.f,Edge); break;
        case SnazBubble::Tail::Left: Ui.Rect(Left-Out-4.f,Down-Thick*.5f,4.f,Thick,Edge); break;
        case SnazBubble::Tail::Right: Ui.Rect(Left+W+Out,Down-Thick*.5f,4.f,Thick,Edge); break;
        }
    }
    Ui.Notched(Left,Up,W,H,Card,6.f);
    if (!bPet || !Ui.Sticker(Face,Left+25.f,Up+15.f,46.f,FLinearColor(1.f,1.f,1.f,Alpha))) Ui.Heart(Left+19.f,Up+19.f,1.7f,Fade(Berry));
    Ui.Type(Name,Left+Lead,Up+19.f,19.f,Fade(Berry),W-Lead-13.f);
    Ui.Copy(Line,Left+16.f,Up+34.f,Text,Rows*21.f+3.f,Size,Edge);
}

// One card at a time. A neighbour always goes first.
void FSnazOverlay::StreetBubble()
{
    using namespace SnazPrint;
    const auto* Said=FSnazStreetPeople::Speaking(City);
    if (Said && Said->Hearts>0.f)
    {
        const FVector Top=HUD.Project(Said->Head,false);
        const float X=Top.X/Scale, Y=Top.Y/Scale;
        for (int32 I=0; I<3 && X>=0.f && X<=Width && Y>=40.f && Y<=Height; ++I)
        {
            const float T=FMath::Clamp(Said->Hearts*1.5f-I*.25f,0.f,1.f);
            if (T<=0.f || T>=1.f) continue;
            const float Side=X-46.f-I*13.f+6.f*FMath::Sin(T*7.f+I*2.f);
            FLinearColor Color=Pink;
            Color.A*=FMath::Min(1.f,(1.f-T)*3.f);
            Heart(Side,Y+22.f-54.f*T,2.f+.6f*(I%2),Color);
        }
    }
    if (Said && Said->Alpha>.01f)
    {
        SpeechCard(*this,Said->Name,Said->Line,Said->Head,Said->Tall,Said->Alpha,SnazSticker::None);
        return;
    }
    const auto* Pet=Game.Evening.Speaking();
    if (!Pet || !City.Pets) return;
    const double Tall=Pet->Kind==TEXT("spook") ? 125. : 115.;
    SpeechCard(*this,Pet->Name,Pet->Line,City.Pets->Position(Pet->Kind)+FVector(0,0,Tall),Tall,Pet->Alpha,SnazSticker::Of(Pet->Name));
}
