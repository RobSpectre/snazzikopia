// Die-cut portraits of the real cast, printed by tools/stickers.mjs from the
// same meshes the city loads. This order follows the cells in that script.
namespace SnazSticker
{
    enum EFace : int32
    {
        Hero, Rob, Fleur, Molly, Ada, Spook, Obsidian, Rave, Abra, Beetel, Basq, Boaty, Doc,
        Friend, Outfit=Friend+6, Kart=Outfit+3, Staff=Kart+3, None=-1
    };

    static int32 Of(const FString& Speaker)
    {
        static const TCHAR* const Names[]={
            TEXT("Snazzica"),TEXT("Rob"),TEXT("Fleur"),TEXT("Molly"),TEXT("Ada"),TEXT("Spookerton"),TEXT("Obsidian"),
            TEXT("Raveesonic"),TEXT("Abracodex"),TEXT("Beeteljim"),TEXT("Basquiatrix"),TEXT("Boaty"),TEXT("Doctor Stankman")
        };
        for (int32 I=0; I<int32(UE_ARRAY_COUNT(Names)); ++I)
            if (Speaker.StartsWith(Names[I],ESearchCase::CaseSensitive)) return I;
        // Whoever works at a stop, in the order src/staff.js lists them.
        static const TCHAR* const Crew[]={
            TEXT("The bartender"),TEXT("The ticket taker"),TEXT("The usher"),TEXT("The door goblin"),TEXT("The sound engineer"),
            TEXT("The operator"),TEXT("The balcony attendant"),TEXT("The gatekeeper"),TEXT("The starter"),TEXT("The marshal")
        };
        for (int32 I=0; I<int32(UE_ARRAY_COUNT(Crew)); ++I)
            if (Speaker.Equals(Crew[I],ESearchCase::CaseSensitive)) return Staff+I;
        return None;
    }
}

// X and Y mark the centre. A dark tint leaves only the silhouette.
bool FSnazOverlay::Sticker(int32 Which,float X,float Y,float Side,FLinearColor Tint)
{
    UTexture2D* Sheet=Which<0 ? nullptr : HUD.Artwork(TEXT("Stickers.png"));
    if (!Sheet) return false;
    // Five square cells across, and as many rows as the sheet was printed with.
    constexpr float U=.2f;
    const float V=U*Sheet->GetSizeX()/FMath::Max(1,Sheet->GetSizeY());
    if ((Which/5+1)*V>1.001f) return false;
    HUD.DrawTexture(Sheet,(X-Side*.5f)*Scale,(Y-Side*.5f)*Scale,Side*Scale,Side*Scale,
        U*(Which%5),V*(Which/5),U,V,Tint,BLEND_Translucent);
    return true;
}
