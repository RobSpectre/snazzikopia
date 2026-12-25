// Whoever is out walking with Snazzica rides along on a small ticket stub.
// It's also a quiet reminder of who will stand beside her in a battle.
void FSnazOverlay::Entourage(float X, float Y)
{
    using namespace SnazPrint;
    static const FName Kinds[]={TEXT("fleur"),TEXT("molly"),TEXT("ada"),TEXT("spook")};
    TArray<int32,TInlineAllocator<4>> Here;
    if (City.Pets)
        for (int32 I=0; I<4; ++I) if (City.Pets->Following(Kinds[I])) Here.Add(I);
    if (Here.IsEmpty()) return;
    const float W=47.f+45.f*Here.Num();
    Region(X,Y,W,46);
    Notched(X,Y,W,46,Ink,6);
    Paw(Surface,FVector2D(X+24,Y+24)*Scale,Scale*.72f,Honey);
    for (int32 I=0; I<Here.Num(); ++I)
        Sticker(SnazSticker::Fleur+Here[I],X+66+45*I,Y+23+1.2f*FMath::Sin(Time*2.1f+1.7f*Here[I]),48);
}

void FSnazOverlay::HelpTabs(float X, float Y)
{
    Button(X,Y+13,180,43,TEXT("Controls"),TEXT("HelpPage"),0,HUD.HelpPage==0,21);
    Button(X+190,Y+13,232,43,TEXT("Pets and battles"),TEXT("HelpPage"),1,HUD.HelpPage==1,21);
}

// Shares one page between keyboard and controller. X and Y are the corner of
// a 952 by 372 block of paper.
void FSnazOverlay::HelpPets(float X, float Y)
{
    using namespace SnazPrint;
    struct FFriend { const TCHAR* Name; const TCHAR* Trick; const TCHAR* Does; const TCHAR* Where; };
    static const FFriend Crew[]={
        {TEXT("Fleur"),TEXT("Pounce"),TEXT("Knocks down a guard"),TEXT("Waiting by the tree in Tribeca")},
        {TEXT("Molly"),TEXT("Zoomies"),TEXT("Slows everything down"),TEXT("Waiting by the tree in Tribeca")},
        {TEXT("Ada"),TEXT("Fetch"),TEXT("Catches an attack or a missed throw"),TEXT("Say hello at Coney Island")},
        {TEXT("Spookerton"),TEXT("Hypno-coil"),TEXT("Makes the throw easier"),TEXT("Find him at mini golf")}
    };
    Type(TEXT("They come along"),X,Y+25,30,Berry,452);
    for (int32 I=0; I<4; ++I)
    {
        const bool bMet=I<2 ? Game.DateStep>0 : Game.Visited.Contains(I==2 ? TEXT("coney") : TEXT("golf"));
        const float V=Y+52+80*I;
        Notched(X,V,460,72,Pulp,6);
        Sticker(SnazSticker::Fleur+I,X+45,V+35,82,bMet ? FLinearColor::White : Dye(94,58,98));
        Type(bMet ? Crew[I].Name : TEXT("???"),X+95,V+22,25,Ink,168);
        if (bMet)
        {
            const float W=Measure(Crew[I].Trick,19)+24.f;
            Notched(X+448-W,V+9,W,27,Berry,3);
            Type(Crew[I].Trick,X+448-W*.5f,V+22,19,Paper,W-10,.5f);
        }
        Type(bMet ? Crew[I].Does : Crew[I].Where,X+95,V+51,20,Mulberry,352);
    }

    const float U=X+498;
    const bool bPad=Game.bGamepad;
    Type(TEXT("Catching Snazzimon"),U,Y+25,30,Berry,452);
    const TCHAR* const Moves[][2]={
        {bPad ? TEXT("A") : TEXT("Space"),TEXT("Strike on pink, throw on gold")},
        {bPad ? TEXT("X") : TEXT("Shift"),TEXT("Dodge on mint")},
        {bPad ? TEXT("Y") : TEXT("R"),TEXT("Call a pet with a full Paw Meter")},
        {bPad ? TEXT("LB  /  RB") : TEXT("Q  /  E   or   1 to 4"),TEXT("Choose which pet is on call")}
    };
    for (int32 I=0; I<4; ++I)
    {
        const float V=Y+68+38*I;
        Notched(U,V-16,158,32,Ink,3);
        Type(Moves[I][0],U+79,V,19,Mint,144,.5f);
        Type(Moves[I][1],U+174,V,20,Ink,280);
    }
    // The same strip of lights as a battle, with the star on a Perfect.
    const float V=Y+209;
    Notched(U,V,454,86,Ink,7);
    const float Track=U+24, Mid=V+30;
    Rect(Track,Mid-2,406,4,Dye(110,76,106));
    for (int32 I=0; I<=16; ++I) Rect(Track+406*I/16.f-1.5f,Mid-(I%4 ? 4 : 8),3,I%4 ? 8 : 16,Pulp);
    Notched(Track+232,Mid-13,132,26,Pink,5);
    Rect(Track+281,Mid-13,34,26,Paper);
    Star(Track+298,Mid,5.5f,Ink);
    Star(Track+298,Mid,3.8f,Honey);
    Paw(Surface,FVector2D(U+35,V+66)*Scale,Scale*.62f,Honey);
    const int32 Lit=3+int32(FMath::Fmod(Time*1.6f,8.f));
    for (int32 I=0; I<10; ++I) Notched(U+56+16*I,V+58,13,15,I<Lit ? Honey : Dye(110,76,106),3);
    Type(TEXT("Perfect"),Track+298,V+66,20,Mint,110,.5f);
    Copy(TEXT("Good timing fills the Paw Meter. The bright middle is a Perfect. It fills it faster."),
        U,Y+306,454,52,20,Ink);
}
