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
        Rect(Mid-85,Cy+50,170,6,Mulberry);
        if (Dept==0)
        {
            Piece(Samples[I],Mid,Cy,142);
        }
        else if (Dept==1)
        {
            // Miniature tailor's forms. Show each hem, collar and trim against the ink.
            const FLinearColor Cloth = I==0 ? Dye(99,214,234) : I==1 ? Pink : Dye(126,91,221);
            const FLinearColor Edge = I==0 ? Dye(31,119,160) : I==1 ? Mulberry : Dye(68,50,140);
            const FLinearColor Trim = I==2 ? Honey : Paper;
            Notched(Mid-7,Cy-65,14,19,Honey,3);
            for (float Sign : {-1.f,1.f})
            {
                Stroke(Mid+Sign*32,Cy-37,Mid+Sign*59,Cy+(I==1 ? -10 : 12),23,I==1 ? Cloth : Edge);
                Stroke(Mid+Sign*52,Cy+(I==1 ? -17 : 1),Mid+Sign*63,Cy+(I==1 ? -7 : 16),23,Trim);
            }
            Notched(Mid-42,Cy-46,84,70,Cloth,10);
            for (int32 Row=0; Row<4; ++Row)
                Rect(Mid-39-Row*4,Cy+15+Row*9,78+Row*8,9,Edge);
            Rect(Mid-51,Cy+45,102,5,I==1 ? Pink : Trim);
            Notched(Mid-33,Cy-53,66,14,Trim,5);
            if (I==0)
            {
                for (int32 Row=0; Row<3; ++Row)
                {
                    Rect(Mid-42,Cy-21+Row*16,84,2,Edge);
                    Rect(Mid-3,Cy-30+Row*16,6,6,Paper);
                }
                Rect(Mid+10,Cy-43,13,34,Paper);
            }
            else if (I==1)
            {
                for (float Sign : {-1.f,1.f})
                {
                    Stroke(Mid+Sign*23,Cy-35,Mid,Cy-6,10,Ink);
                    Rect(Mid+Sign*27-3,Cy-31,6,6,Paper);
                }
                Rect(Mid-42,Cy+5,84,12,Ink);
                for (int32 J=-3; J<=3; ++J) Rect(Mid+11*J-2,Cy+9,4,4,Paper);
                Notched(Mid-8,Cy+3,16,16,Honey,3);
            }
            else
            {
                Star(Mid,Cy-12,4,Honey);
                Rect(Mid-42,Cy+11,84,6,Honey);
                for (int32 J=-1; J<=1; ++J) Star(Mid+28*J,Cy+31,2,Honey);
            }
        }
        else
        {
            // Illustrated side elevations in the livery of each Sunday Service driver.
            const FLinearColor Paint = I==0 ? Dye(65,63,85) : I==1 ? Dye(163,186,202) : Dye(218,30,46);
            const FLinearColor Trim = I==0 ? Mint : I==1 ? Paper : Honey;
            const float Deck = Cy+13;
            if (I==2)
            {
                Notched(Mid-88,Cy-37,97,60,Paint,7);
                Rect(Mid-94,Cy-43,105,8,Trim);
                Rect(Mid-76,Cy-24,57,10,Paper);
                Rect(Mid+5,Cy-57,60,79,Paint);
                Rect(Mid+11,Cy-49,48,36,Mint);
                Rect(Mid,Cy-64,72,8,Paper);
                Stroke(Mid+61,Cy+7,Mid+101,Cy+30,15,Paint);
                Notched(Mid+85,Cy+14,34,34,Honey,9);
                Rect(Mid+100,Cy+17,4,28,Ink);
                Rect(Mid+88,Cy+29,28,4,Ink);
            }
            else
            {
                const float Top = Cy-(I==0 ? 40 : 32);
                Notched(Mid-66,Top,119,56,Paint,17);
                Notched(Mid-56,Top+6,99,43,Mint,12);
                Rect(Mid-12,Top+5,7,38,Paint);
                Notched(Mid-101,Deck-27,202,52,Paint,11);
                Rect(Mid-88,Deck+12,177,5,Trim);
                Rect(Mid+75,Deck-18,21,10,Paper);
                Rect(Mid-99,Deck-19,14,13,Pink);
                Rect(Mid+5,Deck-16,13,4,Ink);
                if (I==1) Rect(Mid-105,Deck-36,32,6,Paper);
                else Heart(Mid-17,Deck-5,3,Trim);
            }
            for (float Sign : {-1.f,1.f})
            {
                const float Axle = Mid+Sign*(I==2 ? 46 : 60);
                const float R = I==2 ? 26 : 21;
                Notched(Axle-R-2,Cy+51-2*R,2*R+4,2*R+4,Ink,10);
                Notched(Axle-14,Cy+39-R,28,28,Trim,8);
                Notched(Axle-7,Cy+46-R,14,14,Mulberry,4);
            }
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
                  TEXT("Drive with your usual movement controls. Press K or R3 to park or drive again.");
    Type(Store.Message().IsEmpty() ? FString(Hint) : Store.Message(),X+31,Y+532,22,Berry,Dept==1 ? 778 : 1024);
    if (Dept==1) Button(X+827,Y+513,228,41,TEXT("Original outfit"),TEXT("ShopOff"),0,false,20);
    Type(TEXT("Talk or finish an activity for 10 credits. Your first catch of each friend earns 20."),
         X+31,Y+571,20,Ink,1010);
    const TCHAR* ControlsHint = Game.bGamepad ?
        TEXT("D-pad to browse     /     A to choose     /     B to leave     /     D-pad right reopens shops while exploring") :
        TEXT("T or D-pad right opens shops     /     Q and E switch counters     /     1–3 select an item");
    Type(ControlsHint,X+31,Y+600,18,Mulberry,1010);
}
