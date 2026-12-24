// Included once, after FSnazOverlay in SnazHUD.cpp.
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
    const bool bLive=bAttack || bIncoming || bThrow;
    const FLinearColor Accent=bIncoming || bWin ? Mint : bThrow || bRetry ? Honey : Pink;
    const float CX=Width*.5f;
    const float Y=Height-171.f;
    const bool bPad=Game.bGamepad;

    // The whole arena acts as the current timing button. Leave and retry have
    // dedicated targets, so an accidental click can't restart a round.
    if (bLive) Region(0,0,Width,Height,bIncoming ? TEXT("BattleDodge") : TEXT("BattleHit"));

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

    // A strip of venue lights doubles as the timing track. The same data
    // drives the physical throw, hit test, target, stud and button highlight.
    const float Left=CX-491.f;
    Notched(Left,Y,982,140,Ink,10);
    if (bLive)
    {
        const float TrackStart=Left+39, TrackY=Y+92, Length=615;
        const float Pos=TrackStart+Length*Round.Cursor();
        const float Center=TrackStart+Length*Round.Center();
        const float Radius=Length*Round.Radius();
        const bool bReady=Round.Inside();
        FString Cue;
        if (bAttack) Cue=TEXT("Strike when the star enters the pink stripe.");
        else if (bThrow) Cue=Round.Misses ? TEXT("Try again. The gold stripe got wider!") :
                                            TEXT("Throw your Snazziball on gold.");
        else if (Round.bEarly && !bReady) Cue=TEXT("Too soon! Dodge again on mint.");
        else Cue=FString::Printf(TEXT("%s! Dodge on mint."),Duel.Special());
        Type(Cue,TrackStart-5,Y+36,27,Paper,630);
        Rect(TrackStart,TrackY-2,Length,4,Empty);
        for (int32 I=0; I<=24; ++I)
        {
            const float TickHeight=I%4==0 ? 16.f : 8.f;
            Rect(TrackStart+Length*I/24.f-1.5f,TrackY-TickHeight*.5f,3,TickHeight,Pulp);
        }
        Notched(Center-Radius,TrackY-13,2*Radius,26,Accent,5);
        Rect(Center-2,TrackY-10,4,20,Ink);
        if (bReady)
        {
            Rect(Center-Radius+5,TrackY-20,2*Radius-10,3,Paper);
            Rect(Center-Radius+5,TrackY+17,2*Radius-10,3,Paper);
        }
        Star(Pos,TrackY,7,Ink);
        Star(Pos,TrackY,5,Paper);
        Rect(Pos-3,TrackY-3,6,6,Berry);
        const float BX=Left+697;
        const auto BG=bReady ? Accent : Mulberry;
        const auto FG=bReady ? Ink : Paper;
        Notched(BX,Y+26,258,88,BG,6);
        if (Over(BX,Y+26,258,88) && !bPad) Rect(BX+14,Y+106,230,3,FG);
        Type(bThrow ? TEXT("Throw") : bIncoming ? TEXT("Dodge") : TEXT("Strike"),
             BX+73,Y+70,30,FG,125,.5f);
        Notched(BX+148,Y+46,94,48,bReady ? Ink : Paper,5);
        Type(bPad ? (bIncoming ? TEXT("X") : TEXT("A")) : (bIncoming ? TEXT("Shift") : TEXT("Space")),
             BX+195,Y+70,bPad ? 27.f : 21.f,bReady ? Paper : Ink,82,.5f);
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
        if (bWin)
        {
            Color=Mint;
            Result=FString::Printf(TEXT("Caught %s!"),Duel.Name());
            Detail=Duel.Victory();
            Heart(Left+72,Y+69,6,Pink);
            Heart(Left+910,Y+69,6,Pink);
        }
        else if (Phase==EPhase::Clash)
        {
            Result=Round.bHit ? (Round.Guard==0 ? TEXT("Guard broken!") : TEXT("Direct hit!")) : TEXT("Just missed!");
            Detail=Round.Guard==0 ? TEXT("Get your Snazziball ready.") :
                FString::Printf(TEXT("%s is winding up %s."),Duel.Name(),Duel.Special());
        }
        else if (Phase==EPhase::Return)
        {
            Result=Round.bDodged ? TEXT("Nice dodge!") : TEXT("Ouch!");
            Detail=Round.bDodged ? TEXT("Your turn.") : TEXT("Dodge on mint to protect your hearts.");
            Color=Round.bDodged ? Mint : Pink;
        }
        else if (Phase==EPhase::Flight)
        {
            Result=TEXT("Snazziball, go!");
            Detail=FString::Printf(TEXT("Here comes %s."),Duel.Name());
        }
        else
        {
            Result=TEXT("Wriggled free!");
            Detail=TEXT("No charge for another throw.");
        }
        Type(Result,CX,Y+46,36,Color,786,.5f);
        Type(Detail,CX,Y+97,23,Paper,802,.5f);
    }
}
