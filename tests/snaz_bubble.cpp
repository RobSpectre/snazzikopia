#include "../Source/Snazzikopia/SnazBubble.h"

#include <cassert>
#include <cmath>
#include <cstdio>

using namespace SnazBubble;

// Somebody 176 cm tall whose hat is at X, Y, at the zoom that draws Tall units.
static Box Person(double X,double Y,double Tall) { return {X-.24*Tall,Y,X+.24*Tall,Y+Tall}; }

static bool Clear(const Spot& S,double W,double H,const Box& Other)
{
    return Other.Shared({S.Left,S.Top,S.Left+W,S.Top+H})<=0.;
}

int main()
{
    const double W=310., H=88., Wide=1280., High=720.;
    const Box Buttons{Wide-390,20,Wide-20,190}, Date{20,20,465,131}, Pets{20,137,247,183},
        Ornaments{255,137,341,183}, List{20,190,250,236};

    // Plenty of sky: the card stands over the hat, centred.
    Spot S=Place(Person(640,300,75),Person(640,420,75),W,H,Wide,High,false);
    assert(S.Side==Tail::Bottom && S.Left==640-W/2 && S.Top==300-H-15);

    // Zoomed right in on someone up the street. No room above, so it moves
    // beside them and leaves both faces alone.
    const Box Near=Person(640,81,200), Jess=Person(640,240,200);
    S=Place(Near,Jess,W,H,Wide,High,false);
    assert(S.Side==Tail::Left || S.Side==Tail::Right);
    assert(Clear(S,W,H,Near) && Clear(S,W,H,Jess) && Clear(S,W,H,Buttons) && Clear(S,W,H,Date) && Clear(S,W,H,Pets) && Clear(S,W,H,Ornaments));

    // Up and to the right, the card gives way to the buttons and still
    // stands over the speaker.
    S=Place(Person(790,235,140),Person(640,300,140),W,H,Wide,High,false);
    assert(S.Side==Tail::Bottom && S.Left+W<=Wide-400 && S.Left<790 && S.Left+W>790);

    // Somebody small, close by on the left. The card leaves Molly's list alone
    // while there is one, and uses the room when there isn't.
    const Box Cat{150,250,206,330}, Her=Person(330,230,140);
    const Spot Listed=Place(Cat,Her,W,H,Wide,High,false,true);
    assert(Clear(Listed,W,H,Cat) && Clear(Listed,W,H,List) && Clear(Listed,W,H,Pets));

    // All around her, at every zoom and on a wider window, the card stays on
    // screen and off the speaker. It should hardly ever have to brush past
    // Snazzica or a panel, and then only by a corner.
    int Brushed=0, Count=0;
    for (double Window : {1280.,1720.})
        for (double Tall=48.; Tall<=212.; Tall+=4.)
            for (int A=0; A<48; ++A)
            {
                const double Turn=A*.1308997, Reach=1.45*Tall;
                const Box Hero=Person(Window*.5,360-Tall,Tall);
                const double X=Window*.5+Reach*std::cos(Turn), Y=360-Tall-.65*Reach*std::sin(Turn);
                if (Y<40.) continue;
                for (double Rows : {67.,88.,109.})
                {
                    const Box Who=Person(X,Y,Tall);
                    const Spot P=Place(Who,Hero,W,Rows,Window,High,false);
                    const Box Card{P.Left,P.Top,P.Left+W,P.Top+Rows};
                    assert(P.Left>=12 && Card.R<=Window-12 && P.Top>=112 && Card.B<=High-12);
                    assert(Clear(P,W,Rows,Who));
                    const double Over=Card.Shared(Hero)+Card.Shared(Date)+Card.Shared(Pets)+Card.Shared(Ornaments)+
                        Card.Shared({Window-390,20,Window-20,190});
                    assert(Over<.2*W*Rows);
                    ++Count;
                    Brushed+=Over>0.;
                }
            }
    std::printf("Speech cards: %d of %d brush a panel or Snazzica\n",Brushed,Count);
    assert(Brushed*20<Count);
}
