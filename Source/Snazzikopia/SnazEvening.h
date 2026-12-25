#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "SnazEveningRules.h"
#include "SnazHouseRules.h"

class ASnazCity;
class ASnazController;
class FJsonObject;
class FJsonValue;
class USceneComponent;
class USnazJournal;

// Everything the pets get up to around the date: their paper cards, the
// ornaments they took, the confession, Molly's list, the post, and the replies
// and keepsakes that come with them. Six neighbours have a small favour to ask. The words are in src/evening.js. The rules
// that need no engine are in SnazEveningRules.h.
struct FSnazEvening
{
    void Init(ASnazController& Game);
    void Load(const USnazJournal& Saved);
    void Store(USnazJournal& Saved) const;
    // A new date. The ornaments go back out, and keepsakes stay hers.
    void Reset();
    // Every frame, on every screen. It decides for itself when to be quiet.
    void Tick(ASnazController& Game,float Dt);
    // Something happened that a pet may want to remark on. Unknown names are ignored.
    void Tell(FName Event,FVector At=FVector::ZeroVector);
    bool Unlocked(FName Block) const;
    // What a locked shelf tile says in place of the name.
    FString Hint(FName Block) const;
    // Empty when the evening has nothing to offer here.
    FString Prompt(const ASnazController& Game) const;
    FString Objective(const ASnazController& Game) const;
    // True when it opened a scene of its own.
    bool Talk(ASnazController& Game,FName Nearby);
    // Adds a question or a second-visit greeting to a scene about to start.
    void Begin(ASnazController& Game,FName ScriptId,TArray<FString>& Lines);
    // Called first by Advance. True means it has dealt with this press.
    bool Next(ASnazController& Game,TArray<FString>& Lines,int32 LineIndex);
    // -1 and 1 move the highlight. -2 and 2 say the first or second reply. In
    // the Snazzidex they turn to the friends or to the case file.
    void Choose(int32 Step);
    bool Choosing() const { return bChoice; }
    // True when it has finished off a scene of its own.
    bool Finished(ASnazController& Game,FName AfterTalk);
    bool Smoke(ASnazController& Game);

    // What a neighbour says when she stops beside them, and Greeted once she
    // can have read it. Card is only for handing back. SnazStreetPeople.cpp
    // calls these, and looks after everything else about a neighbour.
    FString Greeting(const ASnazController& Game,FName Who,const FString& Hello,int32& Card) const;
    void Greeted(ASnazController& Game,FName Who,int32 Card);
    // They have more to say than hello, and get to it while she is there.
    bool Unfinished(const ASnazController& Game,FName Who) const;
    // Somebody wants to draw her. True for as long as she still has to sit.
    bool Sitting(FName Who) const;
    // Called while she keeps still beside them. True when the drawing is done.
    bool HoldStill(ASnazController& Game,FName Who,float Dt);
    // Nobody is talking and nobody just did. Anything that can wait for a
    // quiet moment, like a raccoon with a remark, asks this first.
    bool Quiet() const { return Saying==INDEX_NONE && Pace.Open(); }
    // Whoever had the last word of a scene keeps it for a while.
    bool Hushed() const { return Clock-Talked<SnazEvening::Pace::Gap; }
    // The last page has only just closed.
    // Or the end card of a game or a battle, where one Enter too many would
    // start the whole thing over.
    bool JustTalked() const { return Clock-FMath::Max(Talked,Played)<.8; }
    // Rob's line at the finished lot comes before Ada's head, once an evening.
    bool HeardHome() const { return !bAwake || bHeardHome; }
    // A slip of paper about something she promised is up.
    bool ShowsPromise(const ASnazController& Game) const { return ShowsWish() || (Slip>.01f && !ShowsList(Game)); }
    // One of the pets has just been given what they asked for.
    bool ShowsWish() const { return Wishes.IsValidIndex(LastWish) && Clock-GrantedAt<WishSlip; }

    // What a pet is saying, drawn by SnazBubbleHUD.inl like a neighbour's card.
    struct FCard
    {
        FName Kind;
        FString Name, Line;
        float Age=0.f, Alpha=0.f;
    };
    const FCard* Speaking() const { return Card.Alpha>.01f ? &Card : nullptr; }
    int32 Found() const { return SnazEvening::Count(Baubles); }
    // On the East Village lot, or close enough to see what is missing from it.
    static bool ByLot(FVector Feet);
    static bool OnLot(FVector At);
    // Between the confession and the last tick on Molly's list.
    bool ListOpen(const ASnazController& Game) const;
    // The strip itself, which stays up until Ada has ticked the last thing.
    bool ShowsList(const ASnazController& Game) const;
    // Fills the case file for a still: 0 is nearly empty, 1 halfway, 2 the end.
    void Rehearse(int32 Stage);

private:
    friend struct FSnazOverlay;
    friend struct FSnazCase;
    friend struct FSnazHouse;
    friend struct FSnazPadTest;
    friend class ASnazController;

    // Saved in the journal. Favors has two bits for each of the six.
    int32 Baubles=0, Favors=0, Keepsakes=0, HouseList=0, GateNotes=0, HouseRules=0;

    struct FLine { FName Kind; FString Name, Text; };
    using FExchange=TArray<FLine>;
    struct FPool { TArray<FExchange> Lines; SnazEvening::Deck Deck; double Again=0., Told=-1000.; };
    struct FAsk { FString Ask, Say[2], Hear[2]; };
    struct FNeed { FString Item; int32 Need=1; FName Use; TArray<FName> Any; TArray<FExchange> Lines; };
    struct FPrize { FName Id; FString Hint; };
    // What a pet would like to see in her house. The order is the journal's.
    // Event is the remark they make when it comes true.
    struct FWish { FName Event; FString Who, Item, Want; };
    // Until she has been to Stop there is only Trace of them on the page.
    struct FSuspect { FString Who, Says, Stamp, Trace; FName Stop; };
    struct FSpot
    {
        FString Name;
        FVector At;
        FExchange Lines;
        TWeakObjectPtr<USceneComponent> Stand, Ball, Trail;
        // Seconds since she took it, while the ball hops away.
        float Gone=-1.f;
        bool bNear=false;
    };
    struct FRemark
    {
        FExchange Lines;
        int32 Rank=SnazEvening::Event;
        float Left=30.f, Each=4.8f;
        // Waits as long as it takes, for the ones that matter to the story.
        bool bKeep=false, bParty=false;
        // The post. Only at the gate, and never while she builds.
        bool bPost=false;
        // About something in her house, so only where it can be seen.
        bool bHome=false;
    };
    struct FNeighbour { TArray<FString> More; SnazEvening::SmallTalk Talk; };
    // Something small a neighbour asked for: fetch it, take it to a stop,
    // build it, or keep still. The order is the journal's.
    struct FFavour
    {
        FName Who, Stop, Piece, Look;
        FString Ask, Thanks, Errand, Hint;
        FExchange Found;
        FVector At=FVector::ZeroVector;
        float Still=0.f;
        TWeakObjectPtr<USceneComponent> Thing, Glint;
        // Seconds since she took it.
        float Gone=-1.f;
        bool bNear=false;
    };
    // The rink, the seals and the rest: places with no stop of their own.
    struct FSight { FVector At; double Reach=0.; FPool Pool; };
    TArray<FSight> Sights;
    TMap<FName,FPool> Places, Events;
    FPool Idle;
    TMap<FName,FAsk> Replies, Encores;
    TMap<FName,TArray<FString>> Scenes;
    TArray<FNeed> Needs;
    TArray<FPrize> Prizes;
    TArray<FSpot> Spots;
    TMap<FName,FNeighbour> Neighbours;
    TArray<FFavour> Favours;
    TArray<FExchange> Post;
    FExchange Opening, First, Closing;
    TArray<FWish> Wishes;
    TArray<FSuspect> Suspects;
    FString Later, Filed;

    FCard Card;
    FRemark Now;
    int32 Saying=INDEX_NONE;
    TArray<FRemark> Waiting;
    SnazEvening::Pace Pace;
    SnazEvening::Fuss Fuss;
    double Clock=0., Poll=0., Still=0., Popped=-10., Ticked=-10., Flew=0.;
    int32 Cues=0, Company=0;
    FVector LastFeet=FVector::ZeroVector;
    bool bAwake=false, bOpened=false, bCameNear=false, bWindow=false, bEverybodyHome=false, bRehearsal=false, bHeardHome=false;
    // What she was up to a moment ago, to notice when it stops.
    bool bWasBus=false, bWasKart=false, bWasStolen=false, bWasFlying=false, bWasPetting=false;
    static constexpr int32 Unknown=-100;
    int32 LastCount=Unknown, LastBuilt=Unknown, LastPaint=0;
    // The slip of paper: which favour, how far it is out, and until when it
    // stays up for something new.
    int32 SlipOf=INDEX_NONE;
    float Slip=0.f;
    double Fresh=0., Talked=-100., Played=-100., Held=0., HeldAt=-100.;
    // Snowmen before the one she builds for a bet.
    int32 Snowmen=Unknown;
    // She has been away from the lot since the last note.
    bool bAway=true;
    // Wishes that came true for a moment only, until Survey() looks. The slip
    // that says so stays up for WishSlip seconds.
    static constexpr double WishSlip=6.;
    int32 Wished=0, LastWish=INDEX_NONE;
    double GrantedAt=-100., HomeAt=-100.;
    // The Snazzidex is open at the case file, and what was in it last time.
    bool bCase=false, bMention=false;
    uint32 Read=0;

    TWeakObjectPtr<ASnazController> Host;
    bool bChoice=false, bEncore=false, bLeaving=false;
    int32 Choice=0, AskAt=INDEX_NONE;
    // How far the camera leaned in to hear the confession.
    float Closer=0.f;
    FName Topic;
    // Questions she has answered tonight. Nobody asks twice.
    TSet<FName> Asked;
    TArray<FString> Original;

    static FLine Line(const FString& Text);
    static FExchange Exchange(const TSharedPtr<FJsonValue>& Value);
    void Parse(const FJsonObject& Data);
    void Stock(ASnazCity& City,int32 Index);
    bool Out(const ASnazController& Game,int32 Index) const;
    bool Able(const ASnazCity& City,const FExchange& Lines) const;
    void Queue(const FExchange& Lines,int32 Rank,bool bKeep=false);
    void Say(ASnazController& Game,int32 Index);
    void Hush(ASnazController& Game);
    void Speak(ASnazController& Game,float Dt,bool bOut);
    void Watch(ASnazController& Game,bool bOut);
    void Survey(ASnazController& Game,bool bOut);
    void Collect(ASnazController& Game,int32 Index);
    void Animate(ASnazController& Game,float Dt);
    int32 FavourOf(FName Who) const { return Favours.IndexOfByPredicate([Who](const FFavour& F){return F.Who==Who;}); }
    void Fetch(ASnazCity& City,int32 Index);
    void Errands(ASnazController& Game,bool bOut);
    void Did(ASnazController& Game,int32 Index);
    void Remind(const ASnazController& Game,float Dt,bool bOut);
    void Deliver(ASnazController& Game,bool bOut);
    void Settle(ASnazController& Game);
    void Built(ASnazController& Game,int32 Before,int32 After);
    void CheckList(ASnazController& Game);
    int32 NearestPlace(const ASnazController& Game) const;
    void Pay(ASnazController& Game,int32 Credits);
    void Grant(ASnazController& Game,int32 Wish);
    uint32 Leaf() const { return HashCombine(uint32(Baubles|Favors<<10),uint32(HouseList|HouseRules<<8)); }
};
