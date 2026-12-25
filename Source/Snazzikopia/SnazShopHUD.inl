// Included by SnazHUD.cpp after the native canvas and control helpers.
#include "SnazShopMaterials.h"

void FSnazOverlay::ShopPanel()
{
    using namespace SnazPrint;
    const FSnazShop& Store = Game.Shop;
    const int32 Dept = Store.Station();
    const float X = Width*.5f-543, Y = Height*.5f-312;
    PaperPanel(FSnazShop::StationName(Dept), X, Y, 1086, 624);
    Notched(X+691,Y+13,232,43,Honey,7);
    Star(X+716,Y+34,3,Ink);
    Type(FString::Printf(TEXT("%d credits"), Store.Credits()),X+823,Y+34,25,Ink,166,.5f);

    static const TCHAR* const Signs[] = {
        TEXT("Materials   /   Tribeca"), TEXT("Outfits   /   The Shed"), TEXT("Karts   /   Staten Island")
    };
    for (int32 I=0; I<3; ++I)
        Button(X+26+I*348,Y+89,338,49,Signs[I],TEXT("ShopTravel"),I,I==Dept,23);

    static const TCHAR* const Notes[][3] = {
        {TEXT("Subway tiles in mint glaze"), TEXT("Rose stone with brass chips"), TEXT("Glowing stars on all four walls")},
        {TEXT("Pom-pom hat and a shearling coat"), TEXT("Stage bow and studded sleeves"), TEXT("A gold comb and a starry skirt")},
        {TEXT("Jess’s car, axolotl included"), TEXT("Rob’s silver sports sedan"), TEXT("Traffas’s harvest machine")}
    };
    static const TCHAR* const Verbs[] = {TEXT("Build"), TEXT("Wear"), TEXT("Drive")};
    static const FSnazBlock Samples[] = {SnazShopMaterials::Block(0),
        SnazShopMaterials::Block(1), SnazShopMaterials::Block(2)};
    for (int32 I=0; I<3; ++I)
    {
        const float U = X+26+I*348, Mid = U+169, V = Y+160;
        const bool Has = Store.Owned(Dept,I);
        const int32 Cost = FSnazShop::Price(Dept,I);
        const bool Wearing = Dept==1 && Store.Outfit()==I;
        const bool Ready = Has || Store.Credits()>=Cost;
        Notched(U,V,338,169,Ink,8);
        Notched(U+10,V+10,38,33,Mulberry);
        Type(FString::FromInt(I+1),U+29,V+26,20,Paper,30,.5f);
        if (Has) Star(U+310,V+27,3,Honey);
        const float Cy = V+86;
        if (Dept==0)
        {
            Rect(Mid-85,Cy+50,170,6,Mulberry);
            Piece(Samples[I],Mid,Cy,142);
        }
        else
        {
            // Cut-outs of the pieces themselves, lifted a little when chosen.
            const bool bHover = Over(U,V,338,317);
            Star(Mid-124,Cy-34,2.2f,Dept==1 ? Pink : Mint);
            Star(Mid+122,Cy+24,2.6f,Honey);
            Star(Mid+103,Cy-50,1.4f,Mint);
            if (!Sticker((Dept==1 ? SnazSticker::Outfit : SnazSticker::Kart)+I,Mid,Cy-(bHover ? 4 : 0),Dept==1 ? 182 : 206))
                Heart(Mid,Cy,12,Pink);
        }
        Type(Dept==0 ? Samples[I].Name : FSnazShop::ItemName(Dept,I),Mid,V+203,29,Ink,327,.5f);
        Type(Notes[Dept][I],Mid,V+236,20,Mulberry,328,.5f);
        const FString Label = Wearing ? FString(TEXT("Wearing now")) : Has ?
            FString::Printf(TEXT("%s   /   Owned"),Verbs[Dept]) :
            FString::Printf(TEXT("Buy   /   %d credits"),Cost);
        Button(U+6,V+263,326,54,Label,TEXT("ShopItem"),I,Ready,23);
    }

    for (int32 J=0; J<57; ++J) Rect(X+27+J*18,Y+500,10,2,Berry);
    const TCHAR* Hint = Dept==0 ? TEXT("Buy once, then build as much as you like. Find your tiles under Boutique.") :
        Dept==1 ? TEXT("Wear a new look now. Your outfits stay here for free changes.") :
                  Game.bGamepad ? TEXT("Drive with your usual movement controls. Press R3 to park or drive again.") :
                  TEXT("Drive with your usual movement controls. Press K to park or drive again.");
    Type(Store.Message().IsEmpty() ? FString(Hint) : Store.Message(),X+31,Y+532,22,Berry,Dept==1 ? 778 : 1024);
    if (Dept==1) Button(X+827,Y+513,228,41,TEXT("Original outfit"),TEXT("ShopOff"),0,false,20);
    Type(TEXT("Talk or finish an activity for 10 credits. Your first catch of each friend earns 20."),
         X+31,Y+571,20,Ink,1010);
    const TCHAR* ControlsHint = Game.bGamepad ?
        TEXT("D-pad to browse     /     A to choose     /     B to leave     /     D-pad right reopens shops while exploring") :
        TEXT("T or D-pad right opens shops     /     Q and E switch counters     /     1–3 select an item");
    Type(ControlsHint,X+31,Y+600,18,Mulberry,1010);
}
