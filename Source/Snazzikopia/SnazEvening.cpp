#include "SnazEvening.h"
#include "SnazController.h"
#include "SnazCity.h"
#include "SnazHUD.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazStreetPeople.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace SnazEveningLocal
{
    using namespace SnazEvening;

    const FName LotId(TEXT("lot")), Statement(TEXT("housewarming"));

    // City.json is large and the city has already read it. Parse only the
    // evening's own section, which older bakes don't have.
    TSharedPtr<FJsonObject> Section()
    {
        FString Payload;
        if (!FFileHelper::LoadFileToString(Payload,*(FPaths::ProjectContentDir()/TEXT("Data/City.json")))) return nullptr;
        const FString Key(TEXT("\"evening\":"));
        const int32 At=Payload.Find(Key,ESearchCase::CaseSensitive);
        if (At==INDEX_NONE) return nullptr;
        const int32 Start=At+Key.Len();
        int32 Depth=0, End=INDEX_NONE;
        bool bQuoted=false;
        for (int32 I=Start; I<Payload.Len(); ++I)
        {
            const TCHAR C=Payload[I];
            if (bQuoted)
            {
                if (C==TEXT('\\')) ++I;
                else if (C==TEXT('"')) bQuoted=false;
            }
            else if (C==TEXT('"')) bQuoted=true;
            else if (C==TEXT('{')) ++Depth;
            else if (C==TEXT('}') && --Depth==0) { End=I; break; }
        }
        if (End==INDEX_NONE) return nullptr;
        TSharedPtr<FJsonObject> Data;
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload.Mid(Start,End-Start+1)),Data);
        return Data;
    }

    // Metres east and south, as in src/world.js, to the city's centimetres.
    FVector Spot(const TArray<TSharedPtr<FJsonValue>>& At)
    {
        return At.Num()<2 ? FVector::ZeroVector : FVector(-100.*At[1]->AsNumber(),100.*At[0]->AsNumber(),1.);
    }

    // The wishes have a field of their own in the journal. Both of these do
    // nothing in a build whose journal has yet to get it.
    template<class T> int32 Wishful(const T& Page)
    {
        if constexpr (requires { Page.HouseRules; }) return SnazHouse::KnownWishes(Page.HouseRules);
        else return 0;
    }
    template<class T> void Wishful(T& Page,int32 Bits)
    {
        if constexpr (requires { Page.HouseRules; }) Page.HouseRules=Bits;
    }

    bool OnFoot(const ASnazController& Game)
    {
        return Game.Screen==TEXT("Play") && !Game.bActivity && !Game.City->bOpening && !Game.City->bOnRide &&
            !Game.Street.OnBus() && !Game.Builder->bDriving && !Game.Home.Active();
    }
}

using namespace SnazEveningLocal;

bool FSnazEvening::ByLot(FVector Feet)
{
    return Feet.X>FSnazHome::MinX*100.-350. && Feet.X<FSnazHome::MaxX*100.+350. &&
        Feet.Y>FSnazHome::MinY*100.-450. && Feet.Y<FSnazHome::MaxY*100.+350.;
}

bool FSnazEvening::OnLot(FVector At)
{
    return At.X>FSnazHome::MinX*100.-60. && At.X<FSnazHome::MaxX*100.+60. &&
        At.Y>FSnazHome::MinY*100.-60. && At.Y<FSnazHome::MaxY*100.+60.;
}

FSnazEvening::FLine FSnazEvening::Line(const FString& Text)
{
    FLine Out;
    if (!Text.Split(TEXT("|"),&Out.Name,&Out.Text)) return Out;
    Out.Kind=Out.Name==TEXT("Fleur") ? FName(TEXT("fleur")) : Out.Name==TEXT("Molly") ? FName(TEXT("molly")) :
        Out.Name==TEXT("Ada") ? FName(TEXT("ada")) : Out.Name.StartsWith(TEXT("Spookerton")) ? FName(TEXT("spook")) : NAME_None;
    return Out;
}

FSnazEvening::FExchange FSnazEvening::Exchange(const TSharedPtr<FJsonValue>& Value)
{
    FExchange Out;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    FString Text;
    if (Value->TryGetArray(Rows)) for (const auto& Row : *Rows) Out.Add(Line(Row->AsString()));
    else if (Value->TryGetString(Text)) Out.Add(Line(Text));
    return Out;
}

void FSnazEvening::Parse(const FJsonObject& Data)
{
    const TSharedPtr<FJsonObject>* Group=nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    const auto Pool=[](FPool& Out,const TArray<TSharedPtr<FJsonValue>>& Lines)
    {
        for (const auto& Row : Lines) if (Out.Lines.Num()<32) Out.Lines.Add(Exchange(Row));
    };
    for (const bool bPlace : {true,false})
        if (Data.TryGetObjectField(bPlace ? TEXT("places") : TEXT("events"),Group))
            for (const auto& Pair : (*Group)->Values)
                Pool((bPlace ? Places : Events).Add(FName(*Pair.Key)),Pair.Value->AsArray());
    if (Data.TryGetArrayField(TEXT("idle"),Rows)) Pool(Idle,*Rows);
    if (Data.TryGetArrayField(TEXT("sights"),Rows))
        for (const auto& Row : *Rows)
        {
            const auto Item=Row->AsObject();
            FSight& Out=Sights.AddDefaulted_GetRef();
            Out.At=Spot(Item->GetArrayField(TEXT("at")));
            Out.Reach=100.*Item->GetNumberField(TEXT("reach"));
            Pool(Out.Pool,Item->GetArrayField(TEXT("lines")));
        }

    if (Data.TryGetObjectField(TEXT("caper"),Group))
    {
        const auto Whole=[&](const TCHAR* Key)
        {
            FExchange Out;
            if ((*Group)->TryGetArrayField(Key,Rows)) for (const auto& Row : *Rows) Out.Add(Line(Row->AsString()));
            return Out;
        };
        Opening=Whole(TEXT("opening"));
        First=Whole(TEXT("first"));
        const auto Add=[&](const FJsonObject& Row)
        {
            FSpot& Out=Spots.AddDefaulted_GetRef();
            Row.TryGetStringField(TEXT("name"),Out.Name);
            Out.At=Spot(Row.GetArrayField(TEXT("at")));
            for (const auto& Said : Row.GetArrayField(TEXT("lines"))) Out.Lines.Add(Line(Said->AsString()));
        };
        const TArray<TSharedPtr<FJsonValue>>* Stops=nullptr;
        const TSharedPtr<FJsonObject>* Bare=nullptr;
        if ((*Group)->TryGetArrayField(TEXT("spots"),Stops)) for (const auto& Row : *Stops) Add(*Row->AsObject());
        // The order of the bits. Anything but nine and a hook is a bad bake.
        if (Spots.Num()==Hook && (*Group)->TryGetObjectField(TEXT("hook"),Bare)) Add(**Bare);
        else Spots.Reset();
    }

    const auto Ask=[](const FJsonObject& Row)
    {
        FAsk Out;
        Row.TryGetStringField(TEXT("ask"),Out.Ask);
        const TArray<TSharedPtr<FJsonValue>>* Two=nullptr;
        if (Row.TryGetArrayField(TEXT("say"),Two) && Two->Num()==2)
            for (int32 I=0; I<2; ++I) Out.Say[I]=(*Two)[I]->AsString();
        if (Row.TryGetArrayField(TEXT("hear"),Two) && Two->Num()==2)
            for (int32 I=0; I<2; ++I) Out.Hear[I]=(*Two)[I]->AsString();
        else Row.TryGetStringField(TEXT("hear"),Out.Hear[1]);
        return Out;
    };
    if (Data.TryGetObjectField(TEXT("replies"),Group))
        for (const auto& Pair : (*Group)->Values) Replies.Add(FName(*Pair.Key),Ask(*Pair.Value->AsObject()));
    if (Data.TryGetObjectField(TEXT("encores"),Group))
    {
        TArray<FString> Usual;
        (*Group)->TryGetStringArrayField(TEXT("say"),Usual);
        for (const auto& Pair : (*Group)->Values)
        {
            const TSharedPtr<FJsonObject>* Row=nullptr;
            if (!Pair.Value->TryGetObject(Row)) continue;
            FAsk& Out=Encores.Add(FName(*Pair.Key),Ask(**Row));
            for (int32 I=0; I<2; ++I) if (Out.Say[I].IsEmpty() && Usual.IsValidIndex(I)) Out.Say[I]=Usual[I];
        }
    }
    if (Data.TryGetObjectField(TEXT("scenes"),Group))
        for (const auto& Pair : (*Group)->Values)
        {
            auto& Out=Scenes.Add(FName(*Pair.Key));
            for (const auto& Row : Pair.Value->AsArray()) Out.Add(Row->AsString());
        }
    if (Data.TryGetArrayField(TEXT("list"),Rows))
        for (const auto& Row : *Rows)
        {
            const auto Item=Row->AsObject();
            FNeed& Out=Needs.AddDefaulted_GetRef();
            Item->TryGetStringField(TEXT("item"),Out.Item);
            Item->TryGetNumberField(TEXT("need"),Out.Need);
            FString Use;
            Item->TryGetStringField(TEXT("use"),Use);
            for (const auto& Id : Item->GetArrayField(TEXT("any"))) Out.Any.AddUnique(FName(*Id->AsString()));
            for (const auto& Said : Item->GetArrayField(TEXT("lines"))) Out.Lines.Add(Exchange(Said));
            if (!Use.IsEmpty()) Out.Use=FName(*Use);
        }
    if (Needs.Num()!=SnazEvening::Needs) Needs.Reset();
    if (Data.TryGetArrayField(TEXT("finished"),Rows)) for (const auto& Row : *Rows) Closing.Add(Line(Row->AsString()));
    if (Data.TryGetObjectField(TEXT("neighbours"),Group))
        for (const auto& Pair : (*Group)->Values)
        {
            auto& More=Neighbours.Add(FName(*Pair.Key)).More;
            for (const auto& Row : Pair.Value->AsArray()) if (More.Num()<20) More.Add(Row->AsString());
        }
    if (Data.TryGetArrayField(TEXT("favours"),Rows))
        for (const auto& Row : *Rows)
        {
            const auto Item=Row->AsObject();
            FFavour& Out=Favours.AddDefaulted_GetRef();
            const auto Name=[&](const TCHAR* Key)
            {
                FString Id;
                return Item->TryGetStringField(Key,Id) && !Id.IsEmpty() ? FName(*Id) : FName();
            };
            Out.Who=Name(TEXT("who"));
            Out.Stop=Name(TEXT("stop"));
            Out.Piece=Name(TEXT("piece"));
            Out.Look=Name(TEXT("look"));
            Item->TryGetStringField(TEXT("ask"),Out.Ask);
            Item->TryGetStringField(TEXT("thanks"),Out.Thanks);
            Item->TryGetStringField(TEXT("errand"),Out.Errand);
            Item->TryGetStringField(TEXT("hint"),Out.Hint);
            Item->TryGetNumberField(TEXT("still"),Out.Still);
            const TArray<TSharedPtr<FJsonValue>>* Said=nullptr;
            if (Item->TryGetArrayField(TEXT("found"),Said)) for (const auto& Text : *Said) Out.Found.Add(Line(Text->AsString()));
            if (Item->TryGetArrayField(TEXT("at"),Said)) Out.At=Spot(*Said);
        }
    // The order of the bits again. Anything but six is a bad bake.
    if (Favours.Num()!=SnazEvening::Favors) Favours.Reset();
    if (Data.TryGetArrayField(TEXT("notes"),Rows)) for (const auto& Row : *Rows) Post.Add(Exchange(Row));
    if (Data.TryGetArrayField(TEXT("keepsakes"),Rows))
        for (const auto& Row : *Rows)
        {
            const auto Item=Row->AsObject();
            Prizes.Add({FName(*Item->GetStringField(TEXT("id"))),Item->GetStringField(TEXT("hint"))});
        }
    if (Data.TryGetArrayField(TEXT("wishes"),Rows))
        for (const auto& Row : *Rows)
        {
            const auto Item=Row->AsObject();
            Wishes.Add({FName(*Item->GetStringField(TEXT("id"))),Item->GetStringField(TEXT("who")),
                Item->GetStringField(TEXT("item")),Item->GetStringField(TEXT("want"))});
        }
    // Once more the order of the bits.
    if (Wishes.Num()!=SnazHouse::Wishes) Wishes.Reset();
    if (Data.TryGetObjectField(TEXT("casefile"),Group))
    {
        (*Group)->TryGetStringField(TEXT("later"),Later);
        (*Group)->TryGetStringField(TEXT("filed"),Filed);
        if ((*Group)->TryGetArrayField(TEXT("suspects"),Rows))
            for (const auto& Row : *Rows)
            {
                const auto Item=Row->AsObject();
                FSuspect& Out=Suspects.Add_GetRef({Item->GetStringField(TEXT("who")),Item->GetStringField(TEXT("says")),Item->GetStringField(TEXT("stamp"))});
                Item->TryGetStringField(TEXT("trace"),Out.Trace);
                FString Stop;
                if (Item->TryGetStringField(TEXT("stop"),Stop)) Out.Stop=FName(*Stop);
            }
    }
}

void FSnazEvening::Init(ASnazController& Game)
{
    Host=&Game;
    if (const auto Data=Section()) Parse(*Data);
    else UE_LOG(LogTemp,Display,TEXT("Snazzikopia: this bake has no evening in it"));
    bAwake=!Spots.IsEmpty();
}

void FSnazEvening::Load(const USnazJournal& Saved)
{
    Baubles=Masked(Saved.Baubles,AllOrnaments);
    Favors=Masked(Saved.Favors,AllFavors);
    Keepsakes=Masked(Saved.Keepsakes,AllPrizes)|Earned(Favors);
    HouseList=List(Saved.HouseList);
    GateNotes=Clamped(Saved.GateNotes,Notes);
    HouseRules=Wishful(Saved);
    Read=Leaf();
    bEverybodyHome=(HouseList&SnazEvening::Finished)!=0;
}

void FSnazEvening::Store(USnazJournal& Saved) const
{
    Saved.Baubles=Baubles;
    Saved.Favors=Favors;
    Saved.Keepsakes=Keepsakes;
    Saved.HouseList=HouseList;
    Saved.GateNotes=GateNotes;
    Wishful(Saved,HouseRules);
}

void FSnazEvening::Reset()
{
    Baubles=0;
    bOpened=bCameNear=false;
    bEverybodyHome=(HouseList&SnazEvening::Finished)!=0;
    Asked.Reset();
    Waiting.Reset();
    bAway=true;
    for (auto& Spot : Spots) Spot.Gone=-1.f;
}

bool FSnazEvening::Unlocked(FName Block) const
{
    const int32 Index=Prizes.IndexOfByPredicate([Block](const FPrize& P){return P.Id==Block;});
    return Index==INDEX_NONE || (Keepsakes>>Index&1);
}

FString FSnazEvening::Hint(FName Block) const
{
    const auto* Prize=Prizes.FindByPredicate([Block](const FPrize& P){return P.Id==Block;});
    return Prize ? Prize->Hint : FString();
}

FString FSnazEvening::Prompt(const ASnazController& Game) const
{
    if (!bAwake || Game.Nearby!=LotId || Game.DateStep!=Game.DateTotal || Game.Home.Active()) return {};
    if (!(HouseList&Confessed)) return TEXT("Hear the cats’ statement");
    // Rob's line about the coffee needs something for A to press. While she
    // builds, A stays a jump and the lot stays clear.
    return Game.Prompt.IsEmpty() && !Game.Builder->bBuilding ? FString(TEXT("Home")) : FString();
}

FString FSnazEvening::Objective(const ASnazController& Game) const
{
    if (!bAwake || Game.DateStep!=Game.DateTotal || Game.Home.Active()) return {};
    if (!(HouseList&Confessed)) return TEXT("The cats have a statement. East Village.");
    if (!bEverybodyHome) return {};
    // One wish at a time, after a moment to enjoy the house as it is.
    const int32 Wish=Wishes.IsEmpty() || Clock-HomeAt<30. ? -1 : SnazHouse::NextWish(HouseRules);
    return Wishes.IsValidIndex(Wish) ? Wishes[Wish].Want : FString(TEXT("Everybody’s home."));
}

bool FSnazEvening::ListOpen(const ASnazController& Game) const
{
    return bAwake && !Needs.IsEmpty() && Game.DateStep==Game.DateTotal && (HouseList&Confessed) && !(HouseList&SnazEvening::Finished);
}

bool FSnazEvening::ShowsList(const ASnazController& Game) const
{
    const bool bParty=(Saying!=INDEX_NONE && Now.bParty) || Waiting.ContainsByPredicate([](const FRemark& R){return R.bParty;});
    return (ListOpen(Game) || bParty) && !Game.Home.Active() && ByLot(Game.Builder->GetActorLocation());
}

// Conversations. AfterTalk is always the scene that story.js wrote, so
// battles, golf, stamps and the date go on exactly as they did.

bool FSnazEvening::Talk(ASnazController& Game,FName Nearby)
{
    if (!bAwake || Nearby!=LotId || Game.DateStep!=Game.DateTotal || (HouseList&Confessed) || Game.Home.Active() ||
        Game.Screen!=TEXT("Play") || Game.bActivity || Game.Builder->bDriving) return false;
    const auto* Scene=Scenes.Find(TEXT("confession"));
    if (!Scene || Scene->IsEmpty()) return false;
    if (Game.Builder->bFlying)
    {
        const FVector Feet=Game.Builder->GetActorLocation();
        Game.Builder->TeleportToSpot(FVector(Feet.X,Feet.Y,0.));
    }
    Hush(Game);
    Game.Lines=*Scene;
    Game.Lines.Append(Scenes.FindRef(Found()==Ornaments ? TEXT("all") : TEXT("some")));
    Game.Lines.Append(Scenes.FindRef(TEXT("ending")));
    Game.Conversation=LotId;
    Game.AfterTalk=Statement;
    Game.Builder->CancelMove();
    // Near enough to see who is not looking at her. Tick() steps back again.
    if (const float Wide=Game.Builder->ViewWidth(); Wide>1350.f && Closer==0.f)
    {
        Closer=FMath::Loge(1180.f/Wide)/FMath::Loge(.84f);
        Game.Builder->Zoom(Closer);
    }
    Game.City->Talking=NAME_None;
    Game.City->Song(TEXT("music_finale"));
    Game.City->Sound(TEXT("cat"));
    Game.bVoice=false;
    Game.Screen=TEXT("Talk");
    Game.LineIndex=0;
    bChoice=bEncore=bLeaving=false;
    AskAt=INDEX_NONE;
    Game.Advance();
    return true;
}

void FSnazEvening::Begin(ASnazController& Game,FName ScriptId,TArray<FString>& Lines)
{
    bChoice=bEncore=bLeaving=false;
    Choice=0;
    AskAt=INDEX_NONE;
    Hush(Game);
    if (!bAwake) return;
    const FName Stop=Game.Conversation;
    const bool bOver=Game.DateStep==Game.DateTotal;
    Topic=Stop;
    // Home has a scene for every step. Only the finished date is a repeat.
    const bool bAgain=Stop==TEXT("home") ? bOver && ScriptId==TEXT("finale") :
        ScriptId==Stop && (bOver || Game.City->Date.Find(Stop)<Game.DateStep);
    if (bAgain && Encores.Contains(Stop))
    {
        bEncore=true;
        Original=MoveTemp(Lines);
        Lines={Encores[Stop].Ask};
        AskAt=0;
    }
    else if (!bAgain && ScriptId==Stop && Replies.Contains(Stop) && !Asked.Contains(Stop))
    {
        AskAt=Lines.Num();
        Lines.Add(Replies[Stop].Ask);
    }
}

bool FSnazEvening::Next(ASnazController& Game,TArray<FString>& Lines,int32 LineIndex)
{
    if (Game.AfterTalk==Statement && Lines.IsValidIndex(LineIndex) && Game.City->Pets)
        Game.City->Pets->Cheer(Line(Lines[LineIndex]).Kind);
    if (bLeaving && LineIndex>=Lines.Num())
    {
        Game.Action(TEXT("Close"));
        bLeaving=false;
        return true;
    }
    if (AskAt==INDEX_NONE) return false;
    if (!bChoice)
    {
        if (LineIndex==AskAt) { bChoice=true; Choice=0; }
        return false;
    }
    if (Game.City->Narrating())
    {
        // Rob first. Stop the recording and come back to the question.
        Game.City->Narrate(NAME_None);
        Game.bListening=false;
        Lines[AskAt].Split(TEXT("|"),&Game.Speaker,&Game.Line);
        return true;
    }
    const FAsk Ask=(bEncore ? Encores : Replies).FindRef(Topic);
    const int32 Said=FMath::Clamp(Choice,0,1);
    bChoice=false;
    AskAt=INDEX_NONE;
    if (!bEncore)
    {
        Asked.Add(Topic);
        Lines.Add(TEXT("Snazzica|")+Ask.Say[Said]);
        if (!Ask.Hear[Said].IsEmpty()) Lines.Add(Ask.Hear[Said]);
        return false;
    }
    bEncore=false;
    if (!Said)
    {
        // The old scene from its first line, with nothing added to it.
        Lines=MoveTemp(Original);
        Game.LineIndex=0;
        return false;
    }
    if (Ask.Hear[1].IsEmpty())
    {
        Game.Action(TEXT("Close"));
        return true;
    }
    Lines={Ask.Hear[1]};
    Game.LineIndex=0;
    bLeaving=true;
    return false;
}

void FSnazEvening::Choose(int32 Step)
{
    if (Step && Host.IsValid() && Host->Screen==TEXT("Dex"))
    {
        if (bCase!=(Step>0)) Host->City->Sound(TEXT("select"),Step>0 ? .94f : 1.06f,.5f);
        bCase=Step>0;
        return;
    }
    if (!bChoice || !Step || !Host.IsValid()) return;
    const int32 Before=Choice;
    Choice=Step>0 ? 1 : 0;
    if (Choice!=Before) Host->City->Sound(TEXT("select"),Choice ? .94f : 1.06f,.5f);
    if (FMath::Abs(Step)>1) Host->Action(TEXT("Next"));
}

bool FSnazEvening::Finished(ASnazController& Game,FName AfterTalk)
{
    if (AfterTalk!=Statement) return false;
    HouseList|=Confessed;
    // Nobody wonders about ornaments any more once Fleur has owned up.
    Waiting.RemoveAll([](const FRemark& R){return R.Rank==SnazEvening::Caper && !R.bPost && !R.bParty;});
    // The post comes when she has been out and come home again.
    bAway=false;
    if (Found()==Ornaments) Pay(Game,50);
    Keepsakes|=1;
    const FName Tree=Prizes.IsEmpty() ? NAME_None : Prizes[0].Id;
    const int32 Index=Game.City->Blocks.IndexOfByPredicate([Tree](const FSnazBlock& B){return B.Id==Tree;});
    if (Index!=INDEX_NONE)
    {
        Game.Builder->Select(Tree);
        Game.Builder->SetBuilding(true);
        Game.bEraser=false;
        if (auto* Panel=Cast<ASnazHUD>(Game.GetHUD())) Panel->RememberPiece(Index);
        Game.Notify(TEXT("New keepsake    /    ")+Game.City->Blocks[Index].Name);
    }
    Game.City->Celebrate(Game.Builder->GetActorLocation());
    Game.City->Sound(TEXT("cheer"));
    LastBuilt=Unknown;
    Pace.Spoke(FMath::Rand());
    Game.SaveDate();
    return true;
}

void FSnazEvening::Pay(ASnazController& Game,int32 Credits)
{
    if (!bRehearsal) Game.Shop.Reward(Credits);
}

// Somebody has what they asked for. They say so themselves, unless they just did.
void FSnazEvening::Grant(ASnazController& Game,int32 Wish)
{
    const int32 Before=HouseRules;
    HouseRules=SnazHouse::Granted(HouseRules,Wish);
    if (HouseRules==Before || !Wishes.IsValidIndex(Wish)) return;
    const FWish& Mine=Wishes[Wish];
    Pay(Game,SnazHouse::WishPay);
    LastWish=Wish;
    GrantedAt=Clock;
    ASnazCity& City=*Game.City;
    City.Sound(TEXT("cheer"),1.08f,.6f);
    if (City.Pets) City.Celebrate(City.Pets->Position(Line(Mine.Who+TEXT("|")).Kind),.35f);
    Game.SaveDate();
    const FPool* Pool=Events.Find(Mine.Event);
    if (!Pool || Pool->Lines.IsEmpty()) return;
    const FString& Words=Pool->Lines[0][0].Text;
    if (auto* Same=Waiting.FindByPredicate([&](const FRemark& R){return R.Lines[0].Text==Words;}))
    {
        Same->Rank=Chore;
        Same->bKeep=Same->bHome=true;
    }
    else if (Clock-Pool->Told>90.)
    {
        Queue(Pool->Lines[0],Chore,true);
        Waiting.Last().bHome=true;
    }
}

// Cards.

bool FSnazEvening::Able(const ASnazCity& City,const FExchange& Lines) const
{
    if (Lines.IsEmpty() || !City.Pets) return false;
    for (const auto& Said : Lines) if (Said.Kind.IsNone() || !City.Pets->Beside(Said.Kind)) return false;
    return true;
}

void FSnazEvening::Queue(const FExchange& Lines,int32 Rank,bool bKeep)
{
    if (Lines.IsEmpty()) return;
    if (Rank<=SnazEvening::Event)
    {
        // Only the last two small things are still worth mentioning.
        int32 Small=0;
        for (int32 I=Waiting.Num()-1; I>=0; --I)
            if (Waiting[I].Rank<=SnazEvening::Event && ++Small>=2) Waiting.RemoveAt(I);
    }
    FRemark& Out=Waiting.AddDefaulted_GetRef();
    Out.Lines=Lines;
    Out.Rank=Rank;
    Out.bKeep=bKeep;
}

void FSnazEvening::Tell(FName Event,FVector At)
{
    if (!bAwake) return;
    if (!bRehearsal && Host.IsValid() && OnLot(At))
    {
        // Gone again before anybody could look twice.
        const auto* Pets=Host->City->Pets.Get();
        if (Event==TEXT("dish")) Wished|=1<<SnazHouse::FullDish;
        else if (Event==TEXT("couch")) Wished|=1<<SnazHouse::Couch;
        else if (Event==TEXT("present") && Pets && Pets->Beside(TEXT("ada")) &&
            FVector::DistSquared2D(Pets->Position(TEXT("ada")),At)<FMath::Square(900.)) Wished|=1<<SnazHouse::Present;
    }
    auto* Pool=Events.Find(Event);
    // Once an evening is plenty for any of these.
    const int32 Pick=Pool ? Pool->Deck.Deal(Pool->Lines.Num(),FMath::Rand(),[](int){return true;}) : INDEX_NONE;
    // The train line is only true on the doorstep, so it goes before anything.
    if (Pick==INDEX_NONE) return;
    Pool->Told=Clock;
    Queue(Pool->Lines[Pick],Event==TEXT("train") ? SnazEvening::Caper+1 : SnazEvening::Event);
}

void FSnazEvening::Say(ASnazController& Game,int32 Index)
{
    Saying=Index;
    const FLine& Said=Now.Lines[Index];
    Card={Said.Kind,Said.Name,Said.Text,0.f,.02f};
    Game.City->Say(Said.Name,Said.Text);
    UE_LOG(LogTemp,Verbose,TEXT("Said, %s: %s"),*Said.Name,*Said.Text);
    if (Cues++%3==0)
        Game.City->Sound(Said.Kind==TEXT("ada") ? TEXT("dog") : Said.Kind==TEXT("spook") ? TEXT("snake") : TEXT("cat"),
            Said.Kind==TEXT("molly") ? .94f : 1.06f,.4f);
}

// Take the card down, for a conversation or anything else in the way.
void FSnazEvening::Hush(ASnazController& Game)
{
    if (Saying==INDEX_NONE) return;
    if (Game.City && Game.City->Speaking==Card.Name) Game.City->Say(FString(),FString());
    // What matters is said again later if hardly anybody can have read it.
    if (Now.Rank>=Chore && Card.Age<2.f)
    {
        Now.Lines.RemoveAt(0,Saying);
        Waiting.Insert(Now,0);
    }
    else
    {
        if (Now.bParty) { bEverybodyHome=true; HomeAt=Clock; }
        Settle(Game);
    }
    Saying=INDEX_NONE;
    Card.Alpha=0.f;
    Pace.Spoke(FMath::Rand());
}

void FSnazEvening::Speak(ASnazController& Game,float Dt,bool bOut)
{
    ASnazCity& City=*Game.City;
    const auto* Other=FSnazStreetPeople::Speaking(City);
    const bool bNeighbour=Other && Other->Alpha>.01f;
    if (Saying!=INDEX_NONE)
    {
        const bool bNoPost=Now.bPost && (Game.Builder->bBuilding || !ByLot(Game.Builder->GetActorLocation()));
        if (!bOut || bNeighbour || bNoPost || !City.Pets || !City.Pets->Beside(Card.Kind)) { Hush(Game); return; }
        Card.Age+=Dt;
        Card.Alpha=FMath::Clamp(FMath::Min(Card.Age*5.f,(Now.Each-Card.Age)*4.f),.02f,1.f);
        if (Card.Age<Now.Each) return;
        if (Now.Lines.IsValidIndex(Saying+1)) { Say(Game,Saying+1); return; }
        Card.Alpha=0.f;
        Saying=INDEX_NONE;
        City.Say(FString(),FString());
        Pace.Spoke(FMath::Rand());
        Settle(Game);
        if (Now.bParty)
        {
            bEverybodyHome=true;
            HomeAt=Clock;
            City.Celebrate(FSnazHome::Center());
            City.Sound(TEXT("cheer"));
            for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")}) City.Pets->Cheer(Kind);
        }
        return;
    }
    Pace.Tick(Dt);
    // Whoever has the last line of a scene keeps it for a while. Often that is Rob.
    if (Game.Screen==TEXT("Talk")) Pace.Rest=FMath::Max(Pace.Rest,SnazEvening::Pace::Gap);
    // Two strangers and a cat should not all be talking at once.
    if (bNeighbour) Pace.Rest=FMath::Max(Pace.Rest,5.);
    // Somebody has just caught up with her, and there is a note about that.
    int32 Here=0;
    if (City.Pets) for (const TCHAR* Kind : {TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")}) Here+=City.Pets->Following(Kind);
    if (Here>Company) Pace.Rest=FMath::Max(Pace.Rest,1.);
    Company=Here;
    // Nor right behind a note at the bottom of the screen.
    if (!Game.Toast.IsEmpty()) Pace.Rest=FMath::Max(Pace.Rest,4.);
    if (!bOut) return;
    for (int32 I=Waiting.Num()-1; I>=0; --I)
        if (!Waiting[I].bKeep && (Waiting[I].Left-=Dt)<=0.f) Waiting.RemoveAt(I);
    if (!Pace.Open() || bNeighbour || !Game.Toast.IsEmpty() || !City.Pets ||
        (Game.Builder->bBuilding && Game.IsInputKeyDown(EKeys::LeftMouseButton))) return;
    const auto Seen=[&](FName Kind)
    {
        FVector2D At;
        int32 W=0, H=0;
        Game.GetViewportSize(W,H);
        const FVector Paws=City.Pets->Position(Kind);
        return Game.ProjectWorldLocationToScreen(Paws+FVector(0,0,90),At) &&
            At.X>W*.03 && At.X<W*.97 && At.Y>H*.08 && At.Y<H*.95 && FSnazStreetPeople::InSight(City,*Game.Builder,Paws,90.);
    };
    const auto Ready=[&](const FExchange& Lines){return Able(City,Lines) && Seen(Lines[0].Kind);};
    const int32 Best=SnazEvening::Choose(Waiting.Num(),[&](int32 I){return Waiting[I].Rank;},[&](int32 I)
    {
        // What is said about the house is said at the house, or once she is back.
        const bool bHere=(!Waiting[I].bPost || !Game.Builder->bBuilding) &&
            (!(Waiting[I].bPost || Waiting[I].bHome) || ByLot(Game.Builder->GetActorLocation()));
        return bHere && Ready(Waiting[I].Lines);
    });
    if (Best!=INDEX_NONE)
    {
        Now=Waiting[Best];
        Waiting.RemoveAt(Best);
        Say(Game,0);
        return;
    }
    if (!Pace.Chatty()) return;
    // Let an ornament have the floor.
    for (int32 I=0; I<Spots.Num(); ++I)
        if (Out(Game,I) && FVector::DistSquared2D(Spots[I].At,Game.Builder->GetActorLocation())<FMath::Square(1100.)) return;
    for (const auto& Favour : Favours)
        if (Favour.bNear && Favour.Gone<0.f && FVector::DistSquared2D(Favour.At,Game.Builder->GetActorLocation())<FMath::Square(1100.)) return;
    FName Where=NAME_None;
    const int32 Near=NearestPlace(Game);
    if (Near!=INDEX_NONE) Where=City.Places[Near].Id;
    for (int32 I=0; I<3; ++I)
        if (FVector::Dist2D(Game.Builder->GetActorLocation(),FSnazShop::Entrance(I))<320.) Where=TEXT("shop");
    if (Where==LotId && Game.DateStep>=Game.DateTotal-1) Where=NAME_None;
    const auto Deal=[&](FPool* Pool)
    {
        if (!Pool || Clock<Pool->Again) return false;
        const int32 Pick=Pool->Deck.Deal(Pool->Lines.Num(),FMath::Rand(),[&](int I){return Ready(Pool->Lines[I]);});
        if (Pick==INDEX_NONE) return false;
        if (Pool->Deck.Spent(Pool->Lines.Num()))
        {
            // Everything has been said here. Leave it a good while.
            Pool->Deck={};
            Pool->Again=Clock+900.;
        }
        Now=FRemark();
        Now.Lines=Pool->Lines[Pick];
        Now.Rank=Chatter;
        Say(Game,0);
        return true;
    };
    FPool* Around=Places.Find(Where);
    if (Where!=TEXT("shop"))
        for (FSight& Sight : Sights)
            if (FVector::DistSquared2D(Sight.At,Game.Builder->GetActorLocation())<FMath::Square(Sight.Reach)) Around=&Sight.Pool;
    if (!Deal(Around) && Still>25. && !Game.Builder->bBuilding) Deal(&Idle);
}

int32 FSnazEvening::NearestPlace(const ASnazController& Game) const
{
    const FVector Feet=Game.Builder->GetActorLocation();
    int32 Best=INDEX_NONE;
    double Range=FMath::Square(850.);
    for (int32 I=0; I<Game.City->Places.Num(); ++I)
    {
        const double Away=FVector::DistSquared2D(Feet,Game.City->Places[I].Position);
        if (Away<Range) { Range=Away; Best=I; }
    }
    return Best;
}

// The ornaments.

bool FSnazEvening::Out(const ASnazController& Game,int32 Index) const
{
    if (!Spots.IsValidIndex(Index) || (Baubles>>Index&1)) return false;
    if (Index==Hook) return Game.DateStep>=Game.DateTotal-2 && !(Game.DateStep==Game.DateTotal && (HouseList&Confessed));
    // Once they have confessed, the cats went back for the rest.
    return !(Game.DateStep==Game.DateTotal && (HouseList&Confessed));
}

// A glass ball on a curled twig, stuck in a handful of snow by somebody with
// paws. The hook on the big tree is only a hook, and a loop of torn ribbon.
void FSnazEvening::Stock(ASnazCity& City,int32 Index)
{
    FSpot& Spot=Spots[Index];
    if (Spot.Stand.IsValid()) return;
    const auto Shape=[](TArray<FSnazPart>& Into,FVector At,FVector Size,FColor Color,uint8 Form,bool bGlow=false)->FSnazPart&
    {
        FSnazPart& Part=Into.Emplace_GetRef(At,Size,Color,bGlow);
        Part.Shape=Form;
        return Part;
    };
    const auto Rod=[&](TArray<FSnazPart>& Into,FVector A,FVector B,double Thick,FColor Color)
    {
        auto& Part=Shape(Into,(A+B)*.5,FVector(Thick,(B-A).Size()+Thick*.35,Thick),Color,2);
        Part.Rotation=FQuat::FindBetweenNormals(FVector(0,1,0),(B-A).GetSafeNormal());
    };
    // Across the picture from the usual camera, so the curl can be read.
    const FVector Across=FVector(1,1,0).GetSafeNormal()*(Index%2 ? -1. : 1.);
    const FColor Bark(92,58,46), Snow(242,247,255), Brass(246,183,68), Ribbon(215,56,72);
    TArray<FSnazPart> Stand, Ball, Prints;
    if (Index==Hook)
    {
        const FVector Out(-1,0,0);
        Rod(Stand,FVector(18,0,92),FVector(-2,0,88),3.4,Bark);
        Rod(Stand,FVector(-2,0,88),FVector(-5,0,79),2.4,Brass);
        Rod(Stand,FVector(-5,0,79),FVector(-10,0,76),2.4,Brass);
        Rod(Stand,FVector(-10,0,76),FVector(-14,0,80),2.4,Brass);
        // What is left of the ribbon.
        for (int32 I=0; I<2; ++I)
        {
            auto& End=Shape(Ball,FVector(-10,I ? 3.5 : -3.,-8.-3.*I),FVector(1.4,4.6,15.),Ribbon,3);
            End.Rotation=FRotator(0,0,I ? 24. : -17.).Quaternion();
        }
        Shape(Ball,FVector(-10,0,-1),FVector(6,8,5.5),FColor(240,84,98),1);
        Spot.Stand=City.Prop(Stand,Spot.At);
        Spot.Ball=City.Prop(Ball,Spot.At+FVector(0,0,77));
        return;
    }
    static const FVector2D Curl[]={{0,0},{-4,17},{-4,34},{1,49},{11,59},{23,60},{31,53},{32,46}};
    for (int32 I=1; I<int32(UE_ARRAY_COUNT(Curl)); ++I)
        Rod(Stand,Across*Curl[I-1].X+FVector(0,0,Curl[I-1].Y),Across*Curl[I].X+FVector(0,0,Curl[I].Y),5.2-.42*I,Bark);
    Rod(Stand,Across*-4.+FVector(0,0,30),Across*-15.+FVector(0,0,41),2.6,Bark);
    Shape(Stand,FVector(0,0,3),FVector(38,38,19),Snow,1);
    Shape(Stand,Across*14.+FVector(3,-3,1),FVector(24,24,12),Snow,1);
    Shape(Stand,Across*-13.+FVector(-4,4,1),FVector(20,20,11),Snow,1);

    static const FColor Glass[]={FColor(224,48,70),FColor(255,184,62),FColor(62,205,172),FColor(255,98,158),
        FColor(150,104,222),FColor(74,132,232)};
    const FColor Tint=Glass[Index%6], Band(255,244,214);
    // The origin is the wire at the end of the twig, so that it can swing.
    Rod(Ball,FVector(0,0,0),FVector(0,0,-6),1.6,Brass);
    Shape(Ball,FVector(0,0,-7),FVector(8,8,6),Brass,3);
    Shape(Ball,FVector(0,0,-23),FVector(29,29,29),Tint,1);
    Shape(Ball,FVector(0,0,-23),FVector(29.8,29.8,6.5),Band,1);
    for (const FVector Side : {Across,-Across,FVector(-Across.Y,Across.X,0),FVector(Across.Y,-Across.X,0)})
        Shape(Ball,Side*12.4+FVector(0,0,-14),FVector(4.6,4.6,4.6),Band,1);
    // A window's worth of light on the shoulder nearest the camera.
    Shape(Ball,FVector(-8.6,3.4,-13.4),FVector(5.2,5.2,6.),FColor(255,252,240),1,true);

    // Prints leading in from the stop, curving the way a cat walks.
    const FSnazPlace* Stop=nullptr;
    double Nearest=1.e12;
    for (const auto& Place : City.Places)
        if (const double Away=FVector::DistSquared2D(Place.Position,Spot.At); Away<Nearest) { Nearest=Away; Stop=&Place; }
    if (Stop)
    {
        const FVector In=(Spot.At-Stop->Position).GetSafeNormal2D(), Left(In.Y,-In.X,0);
        const FColor Pressed(176,190,218);
        for (int32 I=0; I<12; ++I)
        {
            const double T=I/11., Bend=UE_DOUBLE_PI*T;
            const FVector Heading=(In+Left*(.42*FMath::Cos(Bend))).GetSafeNormal(), Side(Heading.Y,-Heading.X,0);
            const FVector Step=In*(-235.+205.*T)+Left*(27.*FMath::Sin(Bend))+Side*(I%2 ? 5.5 : -5.5)+FVector(0,0,.6);
            const FQuat Turn=Heading.ToOrientationQuat();
            const auto Press=[&](double Ahead,double Aside,double Long,double Wide)
            {
                Prints.Emplace_GetRef(Step+Heading*Ahead+Side*Aside,FVector(Long,Wide,.7),Pressed).Rotation=Turn;
            };
            Press(-1.4,0,4.6,5.6);
            Press(3.1,-3.4,2.5,2.1);
            Press(4.4,-1.2,2.7,2.);
            Press(4.4,1.2,2.7,2.);
            Press(3.1,3.4,2.5,2.1);
        }
        Spot.Trail=City.Prop(Prints,Spot.At);
    }
    Spot.Stand=City.Prop(Stand,Spot.At);
    Spot.Ball=City.Prop(Ball,Spot.At+Across*32.+FVector(0,0,46));
}

void FSnazEvening::Collect(ASnazController& Game,int32 Index)
{
    FSpot& Spot=Spots[Index];
    Baubles|=1<<Index;
    Spot.Gone=0.f;
    Popped=Clock;
    ASnazCity& City=*Game.City;
    City.Sound(TEXT("select"),.92f+.05f*Found(),1.f);
    City.Celebrate(Spot.At-FVector(0,0,60),.3f);
    Pay(Game,5);
    Game.SaveDate();
    if (Found()==1) bMention=bCase=true;
    // The one about it being strange has had its moment.
    Waiting.RemoveAll([](const FRemark& R){return R.Rank==Caper;});
    bCameNear=true;
    if (Able(City,Spot.Lines)) Queue(Spot.Lines,Caper);
    else Game.Notify(FString::Printf(TEXT("Ornament %d of %d"),Found(),Ornaments));
}

void FSnazEvening::Animate(ASnazController& Game,float Dt)
{
    const FVector Feet=Game.Builder->GetActorLocation();
    for (int32 I=0; I<Spots.Num(); ++I)
    {
        FSpot& Spot=Spots[I];
        if (!Spot.bNear || !Spot.Ball.IsValid()) continue;
        if (Spot.Gone<0.f)
        {
            // A slow turn and swing, only for somebody close enough to notice.
            if (FVector::DistSquared2D(Feet,Spot.At)>FMath::Square(1200.)) continue;
            Spot.Ball->SetWorldRotation(FRotator(5.*FMath::Sin(Clock*1.7+I),10.*FMath::Sin(Clock*.9+I*2.),4.*FMath::Cos(Clock*1.3+I)));
            continue;
        }
        // Up into the bag, with a hop.
        Spot.Gone+=Dt;
        const double T=FMath::Clamp(Spot.Gone/.55,0.,1.);
        const FVector From=Spot.Ball->GetComponentLocation();
        Spot.Ball->SetWorldLocation(FMath::Lerp(From,Feet+FVector(0,0,96.+46.*FMath::Sin(T*UE_DOUBLE_PI)),T*T));
        Spot.Ball->SetWorldScale3D(FVector(FMath::Max(.02,1.-T*T*T)));
        if (T>=1.)
        {
            Spot.Ball->DestroyComponent();
            Spot.Ball=nullptr;
        }
    }
    for (int32 I=0; I<Favours.Num(); ++I)
    {
        FFavour& Favour=Favours[I];
        USceneComponent* Thing=Favour.Thing.Get();
        if (!Thing) { Favour.Gone=-1.f; continue; }
        if (Favour.Gone<0.f)
        {
            if (FVector::DistSquared2D(Feet,Favour.At)>FMath::Square(2000.)) continue;
            // An impatient little hop every few seconds, and the stars turn.
            const double Beat=FMath::Fmod(Clock+I,3.4)/.34;
            Thing->SetWorldLocation(Favour.At+FVector(0,0,Beat<1. ? 9.*FMath::Sin(Beat*UE_DOUBLE_PI) : 0.));
            if (!Favour.Glint.IsValid()) continue;
            Favour.Glint->SetWorldRotation(FRotator(0,Clock*40.,0));
            Favour.Glint->SetWorldScale3D(FVector(.92+.16*FMath::Sin(Clock*3.1)));
            continue;
        }
        if (Favour.Glint.IsValid()) { Favour.Glint->DestroyComponent(); Favour.Glint=nullptr; }
        Favour.Gone+=Dt;
        const double T=FMath::Clamp(Favour.Gone/.6,0.,1.);
        Thing->SetWorldLocation(FMath::Lerp(Thing->GetComponentLocation(),Feet+FVector(0,0,96.+52.*FMath::Sin(T*UE_DOUBLE_PI)),T*T));
        Thing->SetWorldScale3D(Thing->GetComponentScale()*FMath::Max(.7,1.-3.*Dt*T));
        if (T<1.) continue;
        Thing->DestroyComponent();
        Favour.Thing=nullptr;
        Favour.Gone=-1.f;
    }
}

// The neighbours. What is owed belongs to the face, not to the walker, since
// each of them is out in several boroughs at once.

FString FSnazEvening::Greeting(const ASnazController& Game,FName Who,const FString& Hello,int32& Card) const
{
    Card=0;
    const FNeighbour* Known=bAwake ? Neighbours.Find(Who) : nullptr;
    if (!Known) return Hello;
    const int32 Index=FavourOf(Who);
    Card=Known->Talk.Next(Known->More.Num()+1,FavorAt(Favors,Index),Index!=INDEX_NONE && Game.DateStep>0,FMath::Rand());
    if (Card==SmallTalk::Ask) return Favours[Index].Ask;
    if (Card==SmallTalk::Thanks) return Favours[Index].Thanks;
    return Known->More.IsValidIndex(Card-1) ? Known->More[Card-1] : Hello;
}

void FSnazEvening::Greeted(ASnazController& Game,FName Who,int32 Said)
{
    FNeighbour* Known=bAwake ? Neighbours.Find(Who) : nullptr;
    if (!Known) return;
    Known->Talk.Said(Said,Known->More.Num()+1);
    const int32 Index=FavourOf(Who);
    if (Index==INDEX_NONE) return;
    if (Said==SmallTalk::Ask)
    {
        SlipOf=Index;
        Fresh=Clock+9.;
        const int32 Before=Favors;
        Favors=Step(Favors,Index,Unasked);
        if (Favors==Before) return;
        Game.City->Sound(TEXT("select"),.9f,.5f);
        Game.SaveDate();
    }
    else if (Said==SmallTalk::Thanks && FavorAt(Favors,Index)==Done)
    {
        Favors=Step(Favors,Index,Done);
        const int32 Prize=Index+1;
        const bool bNew=!(Keepsakes>>Prize&1);
        Keepsakes|=Earned(Favors);
        if (SlipOf==Index) Fresh=0.;
        if (const FSnazBlock* Block=Prizes.IsValidIndex(Prize) && bNew ? Game.City->FindBlock(Prizes[Prize].Id) : nullptr)
            Game.Notify(TEXT("New keepsake    /    ")+Block->Name);
        Game.City->Sound(TEXT("cheer"),1.f,.6f);
        Game.SaveDate();
    }
}

bool FSnazEvening::Unfinished(const ASnazController& Game,FName Who) const
{
    const int32 Index=bAwake && Game.DateStep>0 ? FavourOf(Who) : INDEX_NONE;
    const int32 At=FavorAt(Favors,Index);
    return Index!=INDEX_NONE && (At==Unasked || At==Done);
}

bool FSnazEvening::Sitting(FName Who) const
{
    const int32 Index=FavourOf(Who);
    return Index!=INDEX_NONE && Favours[Index].Still>0.f && FavorAt(Favors,Index)==Promised;
}

bool FSnazEvening::HoldStill(ASnazController& Game,FName Who,float Dt)
{
    if (!Sitting(Who)) return false;
    const int32 Index=FavourOf(Who);
    // Any gap means that she moved, and he starts again.
    Held=Clock-HeldAt>.3 ? 0. : Held+Dt;
    HeldAt=Clock;
    SlipOf=Index;
    Fresh=FMath::Max(Fresh,Clock+1.);
    if (Held<Favours[Index].Still) return false;
    Did(Game,Index);
    return true;
}

void FSnazEvening::Did(ASnazController& Game,int32 Index)
{
    const int32 Before=Favors;
    Favors=Step(Favors,Index,Promised);
    if (Favors==Before) return;
    FFavour& Favour=Favours[Index];
    ASnazCity& City=*Game.City;
    City.Sound(TEXT("select"),1.12f,1.f);
    SlipOf=Index;
    Fresh=Clock+9.;
    if (Favour.Thing.IsValid())
    {
        Favour.Gone=0.f;
        City.Celebrate(Favour.At-FVector(0,0,60),.3f);
    }
    Game.SaveDate();
    // The cats may be at home just now. It keeps until they catch up.
    Queue(Favour.Found,Chore,true);
}

// What rolled off, flew off or walked out, and a few stars to find it by.
void FSnazEvening::Fetch(ASnazCity& City,int32 Index)
{
    FFavour& Favour=Favours[Index];
    if (Favour.Thing.IsValid()) return;
    const auto Shape=[](TArray<FSnazPart>& Into,FVector At,FVector Size,FColor Color,uint8 Form,FRotator Turn=FRotator::ZeroRotator)
    {
        FSnazPart& Part=Into.Emplace_GetRef(At,Size,Color);
        Part.Shape=Form;
        Part.Rotation=Turn.Quaternion();
    };
    // Sculpts face -X. This turns them to the usual camera, a little askew.
    double Turn=-34., Scale=1.;
    if (Favour.Look==TEXT("yarn"))
    {
        Favour.Thing=City.Sculpt(TEXT("prop/piece-yarn"),Favour.At);
        Scale=.8;
        if (!Favour.Thing.IsValid())
        {
            const FColor Red(216,56,72), Dark(168,36,60);
            TArray<FSnazPart> Ball;
            Shape(Ball,FVector(0,0,24),FVector(48,48,48),Red,1);
            for (int32 I=0; I<6; ++I) Shape(Ball,FVector(0,0,24),FVector(50,50,5),I%2 ? Red : Dark,1,FRotator(31.*I,58.*I,0));
            for (int32 I=0; I<5; ++I) Shape(Ball,FVector(4.*I,30.+11.*I,2),FVector(4,14,4),Red,1,FRotator(0,I%2 ? 24. : -24.,0));
            Favour.Thing=City.Prop(Ball,Favour.At);
            Scale=.75;
        }
    }
    else if (Favour.Look==TEXT("pigeon"))
    {
        Favour.Thing=City.Sculpt(TEXT("prop/pigeon-loaf"),Favour.At);
        Scale=1.5;
    }
    else
    {
        Favour.Thing=City.Sculpt(TEXT("prop/day-manager"),Favour.At);
        if (!Favour.Thing.IsValid())
        {
            const FColor Fur(240,145,63), Dark(184,95,40), Cream(255,240,220), Ink(38,26,48), Nose(226,96,124);
            TArray<FSnazPart> Cat;
            Shape(Cat,FVector(6,0,16),FVector(48,32,32),Fur,1);
            Shape(Cat,FVector(-19,0,33),FVector(24,28,24),Fur,1);
            Shape(Cat,FVector(-13,0,10),FVector(20,25,18),Cream,1);
            for (const double Side : {-1.,1.})
            {
                Shape(Cat,FVector(-18,8.*Side,45),FVector(8,10,12),Fur,4,FRotator(0,0,-14.*Side));
                Shape(Cat,FVector(-24,6.*Side,4),FVector(12,8,8),Cream,1);
                Shape(Cat,FVector(-30,5.6*Side,35.5),FVector(3,4.6,5.4),Ink,1);
                Shape(Cat,FVector(-30,3.*Side,28.5),FVector(6,7,6),Cream,1);
            }
            Shape(Cat,FVector(-33,0,31),FVector(3,4,3),Nose,1);
            for (int32 I=0; I<3; ++I) Shape(Cat,FVector(-2.+11.*I,0,31.6-1.6*I*I*.5),FVector(4.6,17,4),Dark,1);
            for (int32 I=0; I<6; ++I) Shape(Cat,FVector(27.-5.*I,17.+1.5*I-.7*I*I,6),FVector(12,10,10),I>3 ? Cream : I%2 ? Dark : Fur,1);
            Favour.Thing=City.Prop(Cat,Favour.At);
        }
    }
    if (!Favour.Thing.IsValid()) return;
    Favour.Thing->SetWorldRotation(FRotator(0,Turn,0));
    Favour.Thing->SetWorldScale3D(FVector(Scale));
    TArray<FSnazPart> Stars;
    for (int32 I=0; I<7; ++I)
    {
        const double A=I*2.39996, R=30.+7.*(I%3), Size=I%3 ? 3.4 : 5.;
        for (int32 Arm=0; Arm<2; ++Arm)
        {
            auto& Star=Stars.Emplace_GetRef(FVector(R*FMath::Cos(A),R*FMath::Sin(A),6.+9.*(I%5)),
                Arm ? FVector(Size*.5,Size*.5,Size*3.) : FVector(Size*.5,Size*3.,Size*.5),I%2 ? FColor(255,205,96) : FColor(255,246,214),true);
            Star.Rotation=FRotator(0.,FMath::RadiansToDegrees(A),I*17.).Quaternion();
        }
    }
    Favour.Glint=City.Prop(Stars,Favour.At+FVector(0,0,12));
}

// Four times a second.
void FSnazEvening::Errands(ASnazController& Game,bool bOut)
{
    const FVector Feet=Game.Builder->GetActorLocation();
    for (int32 I=0; I<Favours.Num(); ++I)
    {
        FFavour& Favour=Favours[I];
        const bool bOpen=FavorAt(Favors,I)==Promised;
        if (!Favour.Look.IsNone())
        {
            const double Away=FVector::DistSquared2D(Feet,Favour.At);
            const bool bNear=bOpen && Away<FMath::Square(3200.);
            if (bNear) Fetch(*Game.City,I);
            else if (Favour.Gone<0.f)
                for (auto* Node : {&Favour.Thing,&Favour.Glint})
                    if (Node->IsValid()) { (*Node)->DestroyComponent(); *Node=nullptr; }
            if (Favour.Glint.IsValid() && Favour.Glint->IsVisible()!=(bNear && Away<FMath::Square(2000.)))
                Favour.Glint->SetVisibility(bNear && Away<FMath::Square(2000.));
            Favour.bNear=bNear;
        }
        if (!Favour.Piece.IsNone())
        {
            // One more of them than there were, by whoever's hand.
            const int32 Have=bOpen ? Game.Builder->CountKind(MakeArrayView(&Favour.Piece,1),FIntPoint(-99999,-99999),FIntPoint(99999,99999)) : Unknown;
            const bool bBuilt=bOpen && Snowmen!=Unknown && Have>Snowmen;
            Snowmen=bOpen && Snowmen!=Unknown ? FMath::Min(Snowmen,Have) : Have;
            if (bBuilt) Did(Game,I);
        }
        if (!Favour.Stop.IsNone() && bOpen && bOut && !Game.Builder->bFlying)
            if (const FSnazPlace* Place=Game.City->FindPlace(Favour.Stop); Place && FVector::DistSquared2D(Feet,Place->Position)<FMath::Square(450.)) Did(Game,I);
    }
}

// Which promise the slip of paper is about, if any. It comes up for something
// new, near the place, and whenever she stands about for a moment.
void FSnazEvening::Remind(const ASnazController& Game,float Dt,bool bOut)
{
    int32 Which=INDEX_NONE;
    const auto Open=[&](int32 I) { const int32 At=FavorAt(Favors,I); return At==Promised || At==Done; };
    if (bOut && !Favours.IsEmpty())
    {
        if (Clock<Fresh && Open(SlipOf)) Which=SlipOf;
        for (int32 I=0; I<Favours.Num() && Which==INDEX_NONE; ++I)
            if ((Favours[I].bNear && FVector::DistSquared2D(Favours[I].At,LastFeet)<FMath::Square(1300.)) || (Game.Builder->bBuilding && !Favours[I].Piece.IsNone() && FavorAt(Favors,I)==Promised)) Which=I;
        if (Which==INDEX_NONE && Still>3. && !Game.Builder->bBuilding)
        {
            // All of them in turn, for as long as she stands there.
            int32 Many=0;
            for (int32 I=0; I<Favours.Num(); ++I) Many+=Open(I);
            int32 Turn=Many ? int32(Still/4.5)%Many : 0;
            for (int32 I=0; I<Favours.Num() && Many; ++I) if (Open(I) && Turn--==0) Which=I;
        }
    }
    if (Which!=INDEX_NONE) SlipOf=Which;
    Slip=FMath::Clamp(Slip+(Which==INDEX_NONE ? -Dt : Dt)*5.f,0.f,1.f);
}

// The post. One note each time she comes back from somewhere else, once the
// lot has been quiet for a moment.
void FSnazEvening::Deliver(ASnazController& Game,bool bOut)
{
    if (Game.DateStep!=Game.DateTotal || !(HouseList&Confessed)) return;
    const FVector Feet=Game.Builder->GetActorLocation();
    const int32 Letter=Waiting.IndexOfByPredicate([](const FRemark& R){return R.bPost;});
    if (FVector::DistSquared2D(Feet,FSnazHome::Center())>FMath::Square(2500.))
    {
        bAway=true;
        if (Letter!=INDEX_NONE) Waiting.RemoveAt(Letter);
        return;
    }
    if (!bAway || !bOut || Letter!=INDEX_NONE || (Saying!=INDEX_NONE && Now.bPost) || Game.Builder->bBuilding || Game.Builder->bFlying ||
        !ByLot(Feet) || Clock-Talked<15. || !Post.IsValidIndex(GateNotes)) return;
    bAway=false;
    Queue(Post[GateNotes],Chore,true);
    Waiting.Last().Each=6.f;
    Waiting.Last().bPost=true;
}

void FSnazEvening::Settle(ASnazController& Game)
{
    if (!Now.bPost) return;
    Now.bPost=false;
    GateNotes=Clamped(GateNotes+1,Notes);
    Game.SaveDate();
}

// Watching what she does.

void FSnazEvening::Built(ASnazController& Game,int32 Before,int32 After)
{
    const ASnazPawn& Builder=*Game.Builder;
    if (After<Before)
    {
        if (Fuss.Undone(Clock)) Tell(TEXT("undo"));
        return;
    }
    if (Before==0 && After==1) { Tell(TEXT("first")); return; }
    if (Before<100 && After>=100) { Tell(TEXT("hundred")); return; }
    const FName Piece=Builder.Selected;
    if (After-Before>1)
    {
        if (Piece==TEXT("kit_heart")) Tell(TEXT("heart"));
        return;
    }
    const FIntPoint Cell(FMath::RoundToInt32(Builder.Target.X/100.),FMath::RoundToInt32(Builder.Target.Y/100.));
    const FIntPoint Low=Cell-FIntPoint(2,2), High=Cell+FIntPoint(2,2);
    static const FName Trees[]={TEXT("tree"),TEXT("fir"),TEXT("pawtree")}, Lanterns[]={TEXT("pumpkin")};
    const bool bTree=MakeArrayView(Trees).Contains(Piece);
    if ((bTree && Builder.CountKind(Lanterns,Low,High)) || (Piece==Lanterns[0] && Builder.CountKind(Trees,Low,High))) Tell(TEXT("pumpkin"));
    else if (Piece==TEXT("snowman")) Tell(TEXT("snowman"));
    else if (Piece==TEXT("cat")) Tell(TEXT("statue"));
    else if (Piece==TEXT("bowl")) Tell(TEXT("bowl"));
    else if (Piece==TEXT("lantern")) Tell(TEXT("lamp"));
    else if (const FName Put(*(TEXT("put_")+Piece.ToString())); Events.Contains(Put)) Tell(Put);
    else if (Builder.Target.Z>=400.) Tell(TEXT("high"));
}

void FSnazEvening::CheckList(ASnazController& Game)
{
    if (!ListOpen(Game)) return;
    int32 New=0;
    FExchange Said;
    for (int32 I=0; I<Needs.Num(); ++I)
    {
        FNeed& Need=Needs[I];
        if (HouseList>>I&1) continue;
        // The boutique's lantern joins the city's blocks only once it is hers.
        if (!Need.Use.IsNone())
            for (const auto& Block : Game.City->Blocks) if (Block.Use==Need.Use) Need.Any.AddUnique(Block.Id);
        const int32 Have=Game.Builder->CountKind(Need.Any,FSnazHome::Min(),FSnazHome::Max());
        // The first of the two windows gets a word of its own.
        if (Need.Need>1 && Have==1 && !bWindow && Need.Lines.Num()>1)
        {
            bWindow=true;
            Queue(Need.Lines[0],Chore,true);
        }
        if (Have<Need.Need) continue;
        New|=1<<I;
        // A kit can tick three at once. Three remarks in a row are enough.
        if (Need.Need>1) bWindow=true;
        if (Said.Num()<3 && !Need.Lines.IsEmpty()) Said.Append(Need.Lines.Last());
    }
    if (!New) return;
    HouseList|=New;
    Ticked=Clock;
    Game.City->Sound(TEXT("place"),1.3f,.8f);
    const bool bDone=(HouseList&AllNeeds)==AllNeeds;
    Queue(Said,Chore,true);
    if (bDone)
    {
        HouseList|=SnazEvening::Finished;
        Pay(Game,100);
        Queue(Closing,Chore,true);
        Waiting.Last().Each=3.f;
        Waiting.Last().bParty=true;
    }
    Game.SaveDate();
}

void FSnazEvening::Watch(ASnazController& Game,bool bOut)
{
    const auto& Builder=*Game.Builder;
    const bool bBus=Game.Street.OnBus(), bKart=Game.Shop.IsDriving(), bStolen=Game.Street.Stolen();
    const bool bPetting=Game.City->Pets && Game.City->Pets->Stroking()>0.;
    if (bWasBus && !bBus) Tell(TEXT("bus"));
    if (bWasKart && !bKart) Tell(TEXT("kart"));
    if (bWasStolen && !bStolen) Tell(Game.Toast.StartsWith(TEXT("Car impounded")) ? TEXT("impound") : TEXT("stolen"));
    if (bWasPetting && !bPetting) Tell(TEXT("pet"));
    // A hop over a wall doesn't count. Up there for a while does.
    if (bWasFlying && !Builder.bFlying && Clock-Flew>5.) Tell(TEXT("landed"));
    if (Builder.bFlying && !bWasFlying) Flew=Clock;
    bWasBus=bBus;
    bWasKart=bKart;
    bWasStolen=bStolen;
    bWasPetting=bPetting;
    bWasFlying=Builder.bFlying;
    // The first lick of paint, and then not until there is a whole wall of it.
    if (LastPaint<1 && Game.House.Painted>=1) Tell(TEXT("paint"));
    if (LastPaint<12 && Game.House.Painted>=12) Tell(TEXT("painted"));
    LastPaint=Game.House.Painted;
    if (LastCount!=Builder.Count)
    {
        if (LastCount!=Unknown && bOut) Built(Game,LastCount,Builder.Count);
        LastCount=Builder.Count;
    }
}

// Four times a second.
void FSnazEvening::Survey(ASnazController& Game,bool bOut)
{
    const FVector Feet=Game.Builder->GetActorLocation();
    const double Wide=Game.Builder->bBuilding || Game.Builder->bFlying ? 4200. : 3200.;
    for (int32 I=0; I<Spots.Num(); ++I)
    {
        FSpot& Spot=Spots[I];
        const double Away=FVector::DistSquared2D(Feet,Spot.At);
        const bool bOutThere=Out(Game,I);
        // An empty twig stays until she has turned her back on it.
        const bool bNear=(bOutThere && Away<FMath::Square(Wide)) || (Spot.bNear && !bOutThere && Away<FMath::Square(1100.));
        if (bNear && !Spot.bNear && Spot.Gone<0.f) Stock(*Game.City,I);
        if (bOutThere && Spot.Stand.IsValid() && !Spot.Ball.IsValid())
        {
            // Back out for another date.
            for (auto* Node : {&Spot.Stand,&Spot.Trail}) if (Node->IsValid()) (*Node)->DestroyComponent();
            Spot.Stand=Spot.Trail=nullptr;
            Stock(*Game.City,I);
        }
        if (bNear==Spot.bNear) continue;
        Spot.bNear=bNear;
        for (auto* Node : {&Spot.Stand,&Spot.Ball,&Spot.Trail}) if (Node->IsValid()) (*Node)->SetVisibility(bNear);
    }
    if (LastBuilt!=Game.Builder->Count)
    {
        LastBuilt=Game.Builder->Count;
        CheckList(Game);
    }
    Errands(Game,bOut);
    Deliver(Game,bOut);
    if (Wishes.IsEmpty() || bRehearsal || Game.DateStep!=Game.DateTotal) Wished=0;
    // One at a time, so that each has its own slip of paper. The cats speak
    // first, and nobody cheers right behind the last word of a scene.
    else if (HouseRules!=SnazHouse::AllWishes && (HouseList&Confessed) && Game.Screen==TEXT("Play") && !Hushed() && Clock-GrantedAt>WishSlip)
    {
        const int32 True=(Wished|(ByLot(Feet) ? Game.House.Content(Game) : 0))&~HouseRules;
        for (int32 I=0; I<SnazHouse::Wishes; ++I)
        {
            if (!(True>>I&1)) continue;
            Wished&=~(1<<I);
            Grant(Game,I);
            break;
        }
    }
    if (!bOut || Game.DateStep<1) return;
    if (!bOpened && !Baubles && !(HouseList&Confessed))
    {
        bOpened=true;
        Queue(Opening,Caper,true);
    }
    if (!bCameNear && !Baubles)
        for (int32 I=0; I<Hook; ++I)
            if (Out(Game,I) && FVector::DistSquared2D(Feet,Spots[I].At)<FMath::Square(900.))
            {
                bCameNear=true;
                Queue(First,Caper);
                break;
            }
}

void FSnazEvening::Tick(ASnazController& Game,float Dt)
{
    if (!bAwake || !Game.City || !Game.Builder) return;
    Clock+=Dt;
    if (Game.Screen==TEXT("Play")) bChoice=bLeaving=false;
    else if (Game.Screen==TEXT("Talk")) Talked=Clock;
    if (Game.bActivity || Game.Screen==TEXT("Battle")) Played=Clock;
    bHeardHome|=Game.Screen==TEXT("Talk") && Game.AfterTalk==TEXT("lotAgain");
    if (Closer!=0.f && Game.Screen!=TEXT("Talk"))
    {
        Game.Builder->Zoom(-Closer);
        Closer=0.f;
    }
    const bool bOut=OnFoot(Game);
    const FVector Feet=Game.Builder->GetActorLocation();
    Still=bOut && FVector::DistSquared2D(Feet,LastFeet)<4. ? Still+Dt : 0.;
    LastFeet=Feet;
    Watch(Game,bOut);
    if (Clock>=Poll)
    {
        Poll=Clock+.25;
        Survey(Game,bOut);
    }
    if (bOut && Feet.Z<140. && !Game.Builder->bFlying)
    {
        for (int32 I=0; I<Spots.Num(); ++I)
            if (Spots[I].bNear && Out(Game,I) &&
                FVector::DistSquared2D(Feet,Spots[I].At)<FMath::Square(I==Hook ? 150. : 95.)) Collect(Game,I);
        for (int32 I=0; I<Favours.Num(); ++I)
            if (Favours[I].bNear && FavorAt(Favors,I)==Promised && FVector::DistSquared2D(Feet,Favours[I].At)<FMath::Square(115.)) Did(Game,I);
    }
    Animate(Game,Dt);
    Remind(Game,Dt,bOut);
    Speak(Game,Dt,bOut);
    if (Game.Screen==TEXT("Dex") && bCase)
    {
        // Nobody has to be told about a page they have just read.
        Read=Leaf();
        bMention=false;
    }
    // After the first ornament, once everybody has had their say about it.
    if (bMention && bOut && Quiet() && Waiting.IsEmpty() && Game.Toast.IsEmpty() && !Game.Builder->bBuilding)
    {
        bMention=false;
        Game.Notify(Game.bGamepad ? TEXT("There is a file on this    /    D-pad left") : TEXT("There is a file on this    /    J"));
    }
}

void FSnazEvening::Rehearse(int32 Stage)
{
    Baubles=Stage==0 ? 0 : Stage==1 ? 0x57 : AllOrnaments;
    // One of each step: not asked, promised, done and thanked.
    Favors=Stage==0 ? 0 : Stage==1 ? 0|1<<2|2<<4|3<<6|1<<8 : AllFavors;
    Keepsakes=Earned(Favors);
    HouseList=Stage==2 ? Confessed|0x15 : 0;
    HouseRules=Stage==2 ? 0x4b : 0;
}

bool FSnazEvening::Smoke(ASnazController& Game)
{
    if (!bAwake || Needs.IsEmpty() || Prizes.Num()!=SnazEvening::Prizes || !Encores.Contains(TEXT("home"))) return false;
    ASnazPawn& Builder=*Game.Builder;
    ASnazCity& City=*Game.City;
    TGuardValue<bool> Unpaid(bRehearsal,true);
    const int32 Pieces=Builder.Count, Credits=Game.Shop.Credits();
    const FVector WasAt=Builder.GetActorLocation();
    const FName WasSelected=Builder.Selected;
    const auto Visit=[&](FName Id)
    {
        Game.Action(TEXT("Travel"),City.Places.IndexOfByPredicate([Id](const FSnazPlace& P){return P.Id==Id;}));
        Game.Action(TEXT("Talk"));
        return Game.Screen==TEXT("Talk");
    };
    const auto Finish=[&]()
    {
        for (int32 I=0; I<64 && Game.Screen==TEXT("Talk"); ++I) Game.Action(TEXT("Next"));
        return Game.Screen==TEXT("Play");
    };

    // Walk up to the ornament outside the Brandy Library. One bit, once, and
    // a journal that remembers it.
    Reset();
    HouseList=Keepsakes=Favors=GateNotes=0;
    Builder.TeleportToSpot(Spots[0].At);
    Tick(Game,.3f);
    Tick(Game,.3f);
    if (Baubles!=1) return false;
    auto* Page=NewObject<USnazJournal>();
    Store(*Page);
    FSnazEvening Reader;
    Reader.Load(*Page);
    if (Reader.Baubles!=1) return false;
    Page->Baubles=-5; Page->Keepsakes=1<<20; Page->HouseList=SnazEvening::Finished; Page->GateNotes=99;
    Reader.Load(*Page);
    if (Reader.Baubles || Reader.Keepsakes || Reader.HouseList || Reader.GateNotes!=Notes) return false;

    // The confession, once, then Rob's coffee exactly as it was.
    const FName Tree=Prizes[0].Id;
    if (Unlocked(Tree)) return false;
    if (!Visit(LotId) || Game.AfterTalk!=Statement || !Finish()) return false;
    if (City.FindBlock(Tree) && (Builder.Selected!=Tree || !Builder.bBuilding)) return false;
    if (!Unlocked(Tree) || !(HouseList&Confessed)) return false;
    Builder.SetBuilding(false);
    if (!Visit(LotId) || Game.AfterTalk!=TEXT("lotAgain") || !Game.Speaker.StartsWith(TEXT("Rob")) || Game.LineIndex!=Game.Lines.Num()) return false;
    // Hearing him out pays ten credits, and this check must not earn any.
    Game.Action(TEXT("Close"));

    // A window, a second one, then away with both. A tick stays ticked.
    FSnazPiece Pane;
    Pane.Id=TEXT("glass");
    for (int32 I=0; I<2; ++I)
    {
        Pane.Cell=FIntVector(8+I*2,40,0);
        if (!Builder.PlaceAt(Pane)) return false;
        CheckList(Game);
        if (bool(HouseList&1)!=bool(I)) return false;
    }
    Builder.Undo();
    Builder.Undo();
    CheckList(Game);
    if (!(HouseList&1) || Builder.Count!=Pieces) return false;

    // A locked keepsake cannot be picked, but a build that has one keeps it.
    const FName Bird=Prizes[2].Id;
    const int32 Shelf=City.Blocks.IndexOfByPredicate([Bird](const FSnazBlock& B){return B.Id==Bird;});
    if (Shelf!=INDEX_NONE)
    {
        const FName Held=Builder.Selected;
        Game.Action(TEXT("Select"),Shelf);
        Pane.Id=Bird;
        if (Unlocked(Bird) || Builder.Selected!=Held || !Builder.PlaceAt(Pane)) return false;
        Builder.Undo();
        Builder.SetBuilding(false);
        Game.Action(TEXT("Close"));
    }

    // Going back: hello, and both answers.
    if (!Visit(TEXT("bowery")) || !Choosing()) return false;
    Choose(2);
    if (Game.Screen!=TEXT("Play")) return false;
    if (!Visit(TEXT("bowery")) || !Choosing()) return false;
    Game.Action(TEXT("Next"));
    if (Choosing() || Game.Line!=Line(City.Script[TEXT("bowery")][0]).Text) return false;
    Game.Action(TEXT("Close"));

    // Every favour, from the ask to the thing on the shelf. A neighbour never
    // says the same thing twice running, and each step takes the last one.
    if (Favours.Num()!=SnazEvening::Favors || Post.Num()!=Notes || Neighbours.Num()<int32(City.Walkers.Num())) return false;
    const auto Pass=[&](float Seconds) { for (float T=0.f; T<Seconds; T+=.3f) Tick(Game,.3f); };
    for (int32 I=0; I<Favours.Num(); ++I)
    {
        FFavour& Favour=Favours[I];
        const FName Prize=Prizes[I+1].Id;
        int32 Said=0;
        const auto Meet=[&]()
        {
            const FString Words=Greeting(Game,Favour.Who,TEXT("Hello"),Said);
            Greeted(Game,Favour.Who,Said);
            return Words;
        };
        Neighbours[Favour.Who].Talk={};
        if (Meet()!=TEXT("Hello") || FavorAt(Favors,I)!=Unasked || Meet()!=Favour.Ask || FavorAt(Favors,I)!=Promised) return false;
        if (const FString More=Meet(); More==TEXT("Hello") || More==Favour.Ask) return false;
        Pass(.6f);
        if (!Favour.Look.IsNone())
        {
            Builder.TeleportToSpot(Favour.At+FVector(-420,0,0));
            Pass(.6f);
            if (!Favour.Thing.IsValid() || FavorAt(Favors,I)!=Promised) return false;
            Builder.TeleportToSpot(Favour.At);
        }
        else if (!Favour.Stop.IsNone()) Builder.TeleportToSpot(City.FindPlace(Favour.Stop)->Position);
        else if (!Favour.Piece.IsNone())
        {
            FSnazPiece Made;
            Made.Id=Favour.Piece;
            Made.Cell=FIntVector(8,40,0);
            if (!Builder.PlaceAt(Made)) return false;
        }
        else for (int32 T=0; T<40 && !HoldStill(Game,Favour.Who,.2f); ++T) Tick(Game,.2f);
        Pass(.6f);
        if (!Favour.Piece.IsNone()) Builder.Undo();
        if (FavorAt(Favors,I)!=Done || Unlocked(Prize)) return false;
        if (Meet()!=Favour.Thanks || FavorAt(Favors,I)!=Thanked || !Unlocked(Prize)) return false;
        // A journal that lost the keepsake still owes it to her.
        Store(*Page);
        Page->Keepsakes=0;
        Reader.Load(*Page);
        if (Reader.Favors!=Favors || !(Reader.Keepsakes>>(I+1)&1)) return false;
    }
    if (Keepsakes!=AllPrizes || Builder.Count!=Pieces) return false;

    // Two walks home, two notes. None for staying put, and none while she builds.
    HouseList=Confessed;
    const auto Letters=[&]()
    {
        const bool bCame=bAway;
        Hush(Game);
        Waiting.Reset();
        Deliver(Game,true);
        const int32 Letter=Waiting.IndexOfByPredicate([](const FRemark& R){return R.bPost;});
        if (Letter==INDEX_NONE) return FString();
        if (!bCame) return FString(TEXT("?"));
        Now=Waiting[Letter];
        Settle(Game);
        return Now.Lines[0].Text;
    };
    Builder.TeleportToSpot(City.FindPlace(LotId)->Position);
    Talked=Clock-100.;
    GateNotes=0;
    bAway=true;
    const FString Morning=Letters();
    if (Morning!=Post[0][0].Text || GateNotes!=1 || !Letters().IsEmpty()) return false;
    bAway=true;
    if (Letters()!=Post[1][0].Text || GateNotes!=2) return false;
    bAway=true;
    Builder.SetBuilding(true);
    if (!Letters().IsEmpty()) return false;
    Builder.SetBuilding(false);
    GateNotes=Notes;
    if (!Letters().IsEmpty()) return false;

    // Every wish comes true once, in any order, and the journal remembers it.
    HouseRules=0;
    for (int32 I=0; I<SnazHouse::Wishes; ++I)
    {
        const int32 Wish=(I*5+3)%SnazHouse::Wishes, Had=HouseRules;
        Grant(Game,Wish);
        const double Once=GrantedAt;
        Clock+=1.;
        Grant(Game,Wish);
        if (HouseRules!=(Had|1<<Wish) || (!Wishes.IsEmpty() && (LastWish!=Wish || GrantedAt!=Once))) return false;
        Store(*Page);
        Reader.Load(*Page);
        if (Wishful(*Page)!=Reader.HouseRules || (Reader.HouseRules && Reader.HouseRules!=HouseRules)) return false;
    }
    if (HouseRules!=SnazHouse::AllWishes) return false;
    // Nothing rehearsed counts, and nobody pays for it.
    Tell(TEXT("dish"),FSnazHome::Center());
    if (Wished) return false;
    HouseRules=0;
    LastWish=INDEX_NONE;
    GrantedAt=-100.;
    // Both pages of the Snazzidex, and the way out from either.
    Game.Action(TEXT("Dex"));
    Game.Action(TEXT("Choice"),1);
    if (Game.Screen!=TEXT("Dex") || !bCase) return false;
    Game.Action(TEXT("Choice"),-1);
    if (bCase) return false;
    Game.Action(TEXT("Close"));
    if (Game.Screen!=TEXT("Play")) return false;

    Hush(Game);
    Reset();
    Waiting.Reset();
    bMention=false;
    HouseList=Confessed;
    Favors=GateNotes=0;
    Keepsakes&=1;
    Fresh=Slip=0.f;
    SlipOf=INDEX_NONE;
    Now=FRemark();
    for (auto& Each : Neighbours) Each.Value.Talk={};
    Builder.Selected=WasSelected;
    Builder.SetBuilding(false);
    Builder.TeleportToSpot(WasAt);
    Game.Refresh();
    return Builder.Count==Pieces && Game.Shop.Credits()==Credits;
}
