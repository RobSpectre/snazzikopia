#include "SnazShelf.h"

#include "SnazCity.h"
#include "SnazController.h"
#include "SnazHUD.h"
#include "SnazPawn.h"
#include "InputCoreTypes.h"

namespace
{
    // What she reaches for while furnishing comes first. A shelf nobody has
    // listed here follows, and the last two have tabs of their own.
    const TCHAR* const Order[]={TEXT("Rooms"),TEXT("Kitchen"),TEXT("Windows & doors"),TEXT("Masonry"),TEXT("Tile & metal"),
        TEXT("Timber"),TEXT("Textiles"),TEXT("City"),TEXT("Signs"),TEXT("Letters"),TEXT("Holiday"),TEXT("Midnight"),
        TEXT("Sweets"),TEXT("Music"),TEXT("Pets"),TEXT("Nature"),TEXT("Keepsakes"),TEXT("Paint")};
    const FString Kits=TEXT("Kits"), Boutique=TEXT("Boutique");
    // In front of a name on the belt that only came along with a pick.
    const FString Loose=TEXT("~");

    FString Plain(const FString& Text)
    {
        FString Result;
        for (TCHAR C : Text) if (FChar::IsAlnum(C)) Result.AppendChar(FChar::ToLower(C));
        return Result;
    }

    ASnazHUD* Paper(const ASnazController& Game) { return Cast<ASnazHUD>(Game.GetHUD()); }

    FString OnSlot(const ASnazController& Game, int32 Slot)
    {
        const TArray<FName>& Belt=Game.Builder->GetBelt();
        return Belt.IsValidIndex(Slot) && !Belt[Slot].IsNone() ? Belt[Slot].ToString() : FString();
    }
}

TArray<FString> FSnazShelf::Names(const ASnazCity& City)
{
    TSet<FString> Stocked;
    TArray<FString> Rest;
    for (const auto& Block : City.Blocks)
    {
        bool bKnown=false;
        Stocked.Add(Block.Category,&bKnown);
        if (!bKnown) Rest.Add(Block.Category);
    }
    TArray<FString> Result={TEXT("Everything"),TEXT("Recent")};
    for (const TCHAR* Name : Order) if (Stocked.Contains(Name)) Result.Add(Name);
    for (const FString& Name : Rest) if (Name!=Kits && Name!=Boutique) Result.AddUnique(Name);
    if (Stocked.Contains(Kits)) Result.Add(Kits);
    if (Stocked.Contains(Boutique)) Result.Add(Boutique);
    return Result;
}

int32 FSnazShelf::Find(const ASnazCity& City, const FString& Name)
{
    const FString Wanted=Plain(Name);
    return Names(City).IndexOfByPredicate([&](const FString& Shelf){return Plain(Shelf).StartsWith(Wanted);});
}

TArray<int32> FSnazShelf::Pieces(const ASnazHUD& HUD, const ASnazCity& City)
{
    if (HUD.Category==1) return HUD.RecentPieces;
    const TArray<FString> Shelves=Names(City);
    TArray<int32> Result;
    // Everything reads like the shelves do, one after another.
    for (int32 Shelf=2; Shelf<Shelves.Num(); ++Shelf)
        if (HUD.Category<1 || HUD.Category==Shelf)
            for (int32 I=0; I<City.Blocks.Num(); ++I)
                if (City.Blocks[I].Category==Shelves[Shelf]) Result.Add(I);
    return Result;
}

// With Rob next to her the purse keeps to her half of the screen.
int32 FSnazShelf::PerPage(const ASnazController& Game)
{
    return Game.Home.Active() ? 9 : 15;
}

void FSnazShelf::Open(ASnazController& Game, const FString& Name, int32 Page)
{
    if (ASnazHUD* HUD=Paper(Game))
    {
        HUD->Category=FMath::Max(0,Find(*Game.City,Name));
        HUD->Shelf=FMath::Max(0,Page);
        HUD->UnderCursor=INDEX_NONE;
    }
}

void FSnazShelf::Step(ASnazController& Game, int32 Shelves)
{
    if (ASnazHUD* HUD=Paper(Game))
    {
        const int32 Count=Names(*Game.City).Num();
        HUD->Category=((HUD->Category+Shelves)%Count+Count)%Count;
        // Nothing to see in an empty pocket.
        if (HUD->Category==1 && HUD->RecentPieces.IsEmpty()) HUD->Category=Shelves<0 ? 0 : 2;
        HUD->Shelf=0;
        HUD->UnderCursor=INDEX_NONE;
    }
}

void FSnazShelf::Flip(ASnazController& Game, int32 Pages)
{
    ASnazHUD* HUD=Paper(Game);
    if (!HUD || !Pages) return;
    const auto Last=[&](){ return FMath::Max(0,Pieces(*HUD,*Game.City).Num()-1)/PerPage(Game); };
    const int32 Wanted=HUD->Shelf+Pages;
    if (Wanted>Last()) Step(Game,1);
    else if (Wanted<0)
    {
        // Backwards means the last page of the shelf before.
        Step(Game,-1);
        HUD->Shelf=Last();
    }
    else HUD->Shelf=Wanted;
    HUD->UnderCursor=INDEX_NONE;
}

bool FSnazShelf::Keys(ASnazController& Game)
{
    ASnazHUD* HUD=Paper(Game);
    if (!HUD || !Game.City || Game.Screen!=TEXT("Catalog")) return false;
    const auto Press=[&](const FKey& Key){ return Game.WasInputKeyJustPressed(Key); };
    if (Press(EKeys::MouseScrollDown)) { Flip(Game,1); return true; }
    if (Press(EKeys::MouseScrollUp)) { Flip(Game,-1); return true; }
    // Rob walks his cursor with the arrow keys when they build together.
    const bool bArrows=!Game.Home.Active();
    if (Press(EKeys::S) || (bArrows && Press(EKeys::Down))) { Step(Game,1); return true; }
    if (Press(EKeys::W) || (bArrows && Press(EKeys::Up))) { Step(Game,-1); return true; }
    if (Press(EKeys::D) || (bArrows && Press(EKeys::Right))) { Flip(Game,1); return true; }
    if (Press(EKeys::A) || (bArrows && Press(EKeys::Left))) { Flip(Game,-1); return true; }
    const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for (int32 I=0; I<9; ++I) if (Press(Slots[I]))
    {
        if (HUD->UnderCursor!=INDEX_NONE) Keep(Game,HUD->UnderCursor,I);
        return true;
    }
    return false;
}

int32 FSnazShelf::OnBelt(const ASnazController& Game, int32 Slot)
{
    const auto& Blocks=Game.City->Blocks;
    FString Name=OnSlot(Game,Slot);
    Name.RemoveFromStart(Loose);
    if (!Name.IsEmpty())
        // A piece from a newer game, or one nobody gave her here, is not on it.
        if (const FSnazBlock* Block=Game.City->FindBlock(FName(*Name)); Block && Game.Evening.Unlocked(Block->Id))
            return int32(Block-Blocks.GetData());
    return Slot>=0 && Slot<Blocks.Num() ? Slot : INDEX_NONE;
}

bool FSnazShelf::Kept(const ASnazController& Game, int32 Slot)
{
    const FString Name=OnSlot(Game,Slot);
    return !Name.IsEmpty() && !Name.StartsWith(Loose);
}

void FSnazShelf::Keep(ASnazController& Game, int32 Index, int32 Slot)
{
    ASnazHUD* HUD=Paper(Game);
    if (!HUD || !Game.City->Blocks.IsValidIndex(Index) || !Game.Evening.Unlocked(Game.City->Blocks[Index].Id)) return;
    if (Slot<0)
    {
        // Again on the same piece takes it one key further.
        for (int32 I=0; I<9; ++I) if (Kept(Game,I) && OnBelt(Game,I)==Index) HUD->NextKey=I+1;
        Slot=HUD->NextKey%9;
        HUD->NextKey=Slot+1;
    }
    TArray<FName> Belt=Game.Builder->GetBelt();
    Belt.SetNum(9);
    // It moves. The key it had goes to whatever was here.
    const FString Before=OnSlot(Game,Slot);
    const int32 Here=OnBelt(Game,Slot);
    for (int32 I=0; I<9; ++I)
        if (I!=Slot && OnBelt(Game,I)==Index)
            Belt[I]=!Before.IsEmpty() || Here==INDEX_NONE ? FName(*Before) : FName(*(Loose+Game.City->Blocks[Here].Id.ToString()));
    Belt[Slot]=Game.City->Blocks[Index].Id;
    Game.Builder->SetBelt(MoveTemp(Belt));
    HUD->BeltUse[Slot]=++HUD->BeltClock;
    HUD->Freshest=Slot;
    HUD->FreshAt=Game.GetWorld()->GetRealTimeSeconds();
}

void FSnazShelf::Took(ASnazController& Game, int32 Index)
{
    ASnazHUD* HUD=Paper(Game);
    // A finished room is taken once. It would only be in the way down there.
    if (!HUD || !Game.City->Blocks.IsValidIndex(Index) || !Game.City->Blocks[Index].Members.IsEmpty()) return;
    int32 Oldest=INDEX_NONE;
    for (int32 I=8; I>=0; --I)
    {
        if (OnBelt(Game,I)==Index) { HUD->BeltUse[I]=++HUD->BeltClock; return; }
        // From the right, so the first bricks stay where they always were.
        if (!Kept(Game,I) && (Oldest==INDEX_NONE || HUD->BeltUse[I]<HUD->BeltUse[Oldest])) Oldest=I;
    }
    if (Oldest==INDEX_NONE) return;
    TArray<FName> Belt=Game.Builder->GetBelt();
    Belt.SetNum(9);
    Belt[Oldest]=FName(*(Loose+Game.City->Blocks[Index].Id.ToString()));
    Game.Builder->SetBelt(MoveTemp(Belt));
    HUD->BeltUse[Oldest]=++HUD->BeltClock;
    HUD->Freshest=Oldest;
    HUD->FreshAt=Game.GetWorld()->GetRealTimeSeconds();
}

void FSnazShelf::Starter(ASnazController& Game)
{
    Game.Builder->SetBelt({});
    if (ASnazHUD* HUD=Paper(Game))
    {
        FMemory::Memzero(HUD->BeltUse);
        HUD->NextKey=0;
    }
}

// Leaves the belt and the purse the way it found them.
bool FSnazShelf::Smoke(ASnazController& Game)
{
    ASnazHUD* HUD=Paper(Game);
    if (!HUD) return true;
    const TArray<FName> Before=Game.Builder->GetBelt();
    const int32 Category=HUD->Category, Page=HUD->Shelf;
    const auto Finish=[&](bool bGood)
    {
        Starter(Game);
        Game.Builder->SetBelt(Before);
        HUD->Category=Category;
        HUD->Shelf=Page;
        return bGood;
    };
    const TArray<FString> Shelves=Names(*Game.City);
    TSet<int32> Seen;
    for (int32 I=2; I<Shelves.Num(); ++I)
    {
        HUD->Category=I;
        const TArray<int32> Here=Pieces(*HUD,*Game.City);
        if (Here.IsEmpty()) return Finish(false);
        Seen.Append(Here);
    }
    if (Seen.Num()!=Game.City->Blocks.Num()) return Finish(false);
    // Every page forwards comes round to where it started.
    HUD->Category=HUD->Shelf=0;
    int32 Pages=0;
    do Flip(Game,1); while (++Pages<200 && (HUD->Category || HUD->Shelf));
    for (int32 I=0; I<Pages; ++I) Flip(Game,-1);
    if (Pages>=200 || HUD->Category || HUD->Shelf) return Finish(false);

    Starter(Game);
    const int32 Table=int32(Game.City->FindBlock(TEXT("table"))-Game.City->Blocks.GetData());
    const int32 Sofa=int32(Game.City->FindBlock(TEXT("sofa"))-Game.City->Blocks.GetData());
    if (OnBelt(Game,3)!=3 || Kept(Game,3)) return Finish(false);
    Took(Game,Table);
    Took(Game,Table);
    Keep(Game,Sofa,3);
    if (OnBelt(Game,8)!=Table || Kept(Game,8) || OnBelt(Game,7)!=7 || OnBelt(Game,3)!=Sofa || !Kept(Game,3)) return Finish(false);
    Keep(Game,Table,3);
    if (OnBelt(Game,3)!=Table || OnBelt(Game,8)!=Sofa) return Finish(false);
    // A name from a newer game counts as an empty key.
    Game.Builder->SetBelt({FName(TEXT("no_such_piece"))});
    return Finish(OnBelt(Game,0)==0 && OnBelt(Game,8)==8);
}
