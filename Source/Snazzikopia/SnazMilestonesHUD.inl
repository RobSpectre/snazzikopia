#include "SnazMilestones.h"

namespace SnazMilestones
{
    static FString Caption(int32 Step)
    {
        if (Step==0) return TEXT("Start here");
        if (Step==ReturnToCats) return TEXT("Back to the cats");
        if (Step>=Finished) return TEXT("All 10 stops");
        return FString::Printf(TEXT("Stop %d of %d"),Number(Step),Count);
    }
}

void FSnazOverlay::MilestoneStatus()
{
    using namespace SnazPrint;
    const int32 Step=Game.DateStep;
    const auto* Goal=City.Date.IsValidIndex(Step) ? City.FindPlace(City.Date[Step]) : nullptr;
    const bool bHover=Region(24,66,437,64,TEXT("Map"));
    if (bHover) Rect(25,67,435,58,Mulberry);
    for (int32 I=0; I<30; ++I) Rect(35+14*I,64,7,2,Mulberry);
    if (Goal) GoalArrow(51,96);
    else Star(51,96,3,Honey);

    const FString Label=SnazMilestones::Caption(Step);
    const float LabelWidth=FMath::Min(Measure(Label,18),124.f);
    Type(Label,81,83,18,Honey,124);
    Type(Goal ? Goal->Name : FString(TEXT("Explore NYC")),94+LabelWidth,83,22,Mint,355-LabelWidth);
    Type(Game.Objective,81,109,20,Paper,368);

    // One counterfoil per destination. The intervening trip to the cats
    // leaves the first nine punched and the tenth waiting for their cue.
    const int32 Done=SnazMilestones::Completed(Step);
    for (int32 I=0; I<SnazMilestones::Count; ++I)
    {
        const bool bNext=I+1==SnazMilestones::Number(Step);
        Rect(34+42*I,126,38,4,I<Done ? Mint : bNext ? Honey : Mulberry);
    }
}

void FSnazOverlay::MilestoneMap(float SeaX,float SeaY,const TArray<FVector2D>& Pins,int32 Hover,
                               TFunctionRef<FVector2D(double,double)> MapPoint)
{
    using namespace SnazPrint;
    struct FEntry
    {
        int32 Place, Step, Row;
        FString Mark;
        bool Detour() const { return Step==INDEX_NONE; }
    };
    const int32 Step=Game.DateStep;
    const int32 Done=SnazMilestones::Completed(Step);
    const float Left=SeaX+619, Right=Left+279, Top=SeaY+102;
    constexpr float RowHeight=33.f, Column=263.f;
    TArray<FEntry,TInlineAllocator<24>> Rows;
    int32 Next=INDEX_NONE;
    for (int32 At=1; At<=SnazMilestones::LastStop && City.Date.IsValidIndex(At); ++At)
    {
        const int32 Index=City.Places.IndexOfByPredicate([&](const FSnazPlace& P){return P.Id==City.Date[At];});
        if (Index==INDEX_NONE) continue;
        const int32 Number=SnazMilestones::Number(At);
        if (At==SnazMilestones::RowStep(Step)) Next=Index;
        Rows.Add(FEntry{Index,At,Rows.Num(),Number ? FString::FromInt(Number) : FString()});
    }
    int32 Detours=0;
    for (int32 I=0; I<City.Places.Num(); ++I)
    {
        if (City.Date.Contains(City.Places[I].Id)) continue;
        Rows.Add(FEntry{I,INDEX_NONE,Detours,FString::Chr(TCHAR('A'+Detours))});
        ++Detours;
    }

    // The pin and the text always travel to the original place index.
    // Register all duplicates before the rows so the D-pad can skip them.
    for (const auto& Entry : Rows)
    {
        const FVector P=City.Places[Entry.Place].Position;
        const FVector2D Exact=MapPoint(P.X,P.Y), Pin=Pins[Entry.Place];
        if ((Exact-Pin).SizeSquared()>225.) Stroke(Exact.X,Exact.Y,Pin.X,Pin.Y,3,Paper);
        if (Region(Pin.X-16,Pin.Y-16,32,32,TEXT("Travel"),Entry.Place)) Hover=Entry.Place;
    }
    // Molly invites Jess to click the star. Give the whole star a target,
    // including the two rays that extend beyond the corner of the pin.
    const FVector2D Beacon=Next==INDEX_NONE ? FVector2D::ZeroVector : Pins[Next]+FVector2D(16,-16);
    if (Next!=INDEX_NONE && Region(Beacon.X-11,Beacon.Y-11,22,22,TEXT("Travel"),Next)) Hover=Next;
    const bool bShortcut=Next!=INDEX_NONE && Region(Left,SeaY,358,54,TEXT("Travel"),Next);
    if (bShortcut) Hover=Next;
    for (const auto& Entry : Rows)
    {
        if (Region(Entry.Detour()?Right:Left,Top+Entry.Row*RowHeight,Column,RowHeight,
                   TEXT("Travel"),Entry.Place)) Hover=Entry.Place;
    }

    // Leave the right end of this line for the bus timetable.
    Notched(Left,SeaY,358,54,bShortcut?Honey:Ink);
    if (Next!=INDEX_NONE)
    {
        Star(Left+25,SeaY+27,3,bShortcut?Ink:Honey);
        Type(SnazMilestones::Caption(Step),Left+50,SeaY+15,17,bShortcut?Ink:Honey,264);
        Type(City.Places[Next].Name,Left+50,SeaY+36,23,bShortcut?Ink:Paper,264);
        Stroke(Left+326,SeaY+20,Left+333,SeaY+27,3,bShortcut?Ink:Mint);
        Stroke(Left+333,SeaY+27,Left+326,SeaY+34,3,bShortcut?Ink:Mint);
    }
    else
    {
        Heart(Left+26,SeaY+27,3,Pink);
        Type(TEXT("All ten stops. Merry Christmas, Jess!"),Left+50,SeaY+27,21,Paper,292);
    }
    Type(TEXT("Our date"),Left+4,SeaY+80,28,Ink,148);
    Type(FString::Printf(TEXT("%d of %d done"),Done,SnazMilestones::Count),
         Left+Column-4,SeaY+81,18,Berry,109,1);
    Type(TEXT("Detours"),Right+4,SeaY+80,28,Ink,Column-8);
    Rect(Left,SeaY+97,Column,2,Berry);
    Rect(Right,SeaY+97,Column,2,Berry);
    Rect(Left+20,Top+RowHeight*.5f,3,RowHeight*10,Pulp);

    // Numbered tickets are chronological. Lettered destinations can be
    // visited in any order. A paw marks the cats at both ends of the trip.
    for (const auto& Entry : Rows)
    {
        const auto& Place=City.Places[Entry.Place];
        const bool bNext=Entry.Place==Next, bFocus=Entry.Place==Hover;
        const bool bCats=Entry.Step==SnazMilestones::ReturnToCats;
        const bool bDone=Entry.Detour() ? Game.Visited.Contains(Place.Id) : Step>Entry.Step;
        const FLinearColor Color=bNext || bFocus ? Honey : bDone ? Mint : Paper;
        const FVector2D Pin=Pins[Entry.Place];
        const float X=Entry.Detour()?Right:Left, Y=Top+RowHeight*(Entry.Row+.5f);
        if (bFocus) Notched(X,Y-15,Column,30,Honey,4);
        else if (bNext) Notched(X,Y-15,Column,30,Pulp,4);

        const auto Mark=[&](float U,float V,FLinearColor Tint)
        {
            if (bCats) Paw(Surface,FVector2D(U,V)*Scale,Scale*.51f,Tint);
            else Type(Entry.Mark,U,V,19,Tint,23,.5f);
        };
        Notched(Pin.X-15,Pin.Y-15,30,30,Ink,5);
        Notched(Pin.X-13,Pin.Y-13,26,26,Color,4);
        if (Entry.Detour()) Notched(Pin.X-11,Pin.Y-11,22,22,Ink,3);
        Mark(Pin.X,Pin.Y,Entry.Detour()?Color:Ink);
        Notched(X+6,Y-12,31,24,Ink,4);
        Mark(X+21.5f,Y,Color);
        Type(bCats ? FString(TEXT("Tribeca · the cats")) : Place.Name,X+47,Y,20,Ink,Column-76);
        if (bNext) Star(X+Column-14,Y,2.3f,Berry);
        else if (bDone)
        {
            Stroke(X+Column-21,Y,X+Column-16,Y+5,2.4f,Berry);
            Stroke(X+Column-16,Y+5,X+Column-7,Y-5,2.4f,Berry);
        }
    }

    // Preserve the true position between stops. At a shared stop offset
    // the heart and the gold star to opposite corners of its pin.
    const FVector Feet=Player.GetActorLocation();
    FVector2D Here=MapPoint(Feet.X,Feet.Y);
    int32 AtPin=INDEX_NONE;
    for (int32 I=0; I<Pins.Num(); ++I)
    {
        if (FVector::Dist2D(City.Places[I].Position,Feet)<360.) { AtPin=I; break; }
        if (FMath::Abs(Here.X-Pins[I].X)<19. && FMath::Abs(Here.Y-Pins[I].Y)<17.) AtPin=I;
    }
    if (AtPin!=INDEX_NONE) Here=Pins[AtPin]+FVector2D(-18,-18);
    if (Next!=INDEX_NONE && FMath::Abs(Here.X-Beacon.X)<21. && FMath::Abs(Here.Y-Beacon.Y)<20.)
        Here.Y+=32.;
    if (!Sticker(SnazSticker::Hero,Here.X,Here.Y-1.f-2.f*FMath::Abs(FMath::Sin(Time*2.4f)),32)) Heart(Here.X,Here.Y,3.1f,Pink);
    if (Next!=INDEX_NONE) Star(Beacon.X,Beacon.Y,3,Honey);
    if (!Sticker(SnazSticker::Hero,SeaX+34,SeaY+505,34)) Heart(SeaX+37,SeaY+507,3,Pink);
    Type(TEXT("You"),SeaX+54,SeaY+507,18,Paper,80);
    Star(SeaX+209,SeaY+507,3,Honey);
    Type(TEXT("Next stop"),SeaX+227,SeaY+507,18,Paper,138);
    Notched(SeaX+427,SeaY+498,18,18,Mint,3);
    Type(TEXT("Visited"),SeaX+454,SeaY+507,18,Paper,120);

    Rect(Left,SeaY+475,542,2,Pulp);
    FString Hint=Game.Objective;
    if (City.Places.IsValidIndex(Hover))
    {
        const auto& Place=City.Places[Hover];
        // The map stays open for exploration, even before the last scene.
        // Keep the plans for this address secret until the conversation.
        if (Place.Id==TEXT("lot") && Step<SnazMilestones::LastStop)
            Hint=TEXT("A snowy lot by the East River.");
        else if (Hover!=Next)
            Hint=Place.Act.IsEmpty() ? InHand(Game,Place.Description) : Place.Act+TEXT(" at ")+Place.Name;
    }
    Copy(Hint,Left+4,SeaY+481,534,50,21,Ink);
}
