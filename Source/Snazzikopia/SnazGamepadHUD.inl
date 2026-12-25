// Uses the same canvas coordinates and hit regions as the keyboard help.
void FSnazOverlay::PadHelp()
{
    using namespace SnazPrint;
    const float X=Width*.5f-578.f, Y=Height*.5f-327.f;
    PaperPanel(TEXT("Xbox controls"),X,Y,1156.f,654.f);
    HelpTabs(X+426.f,Y);

    struct FBinding { const TCHAR* Key; const TCHAR* Effect; };
    static const FBinding Date[]={
        {TEXT("Left stick / RT"),TEXT("Walk or steer / Hold RT to run")},
        {TEXT("A  /  B"),TEXT("Talk, pet or choose / Back or stop")},
        {TEXT("X  /  Y"),TEXT("Build / Browse pieces")},
        {TEXT("View  /  Menu"),TEXT("City map / Help")},
        {TEXT("D-pad left / up"),TEXT("Snazzidex / Luna Park")},
        {TEXT("D-pad right"),TEXT("Shops and stations")},
        {TEXT("Press right stick"),TEXT("Get in or out of your car")},
        {TEXT("LB  /  RB"),TEXT("Turn the camera or flip a page")},
        {TEXT("Right stick"),TEXT("Tilt up or down to zoom")},
        {TEXT("X in dialogue"),TEXT("Listen to Rob")},
        {TEXT("D-pad down"),TEXT("Play the encore at a show")}
    };
    static const FBinding Playbook[]={
        {TEXT("Right stick"),TEXT("Aim a piece / Press to copy one")},
        {TEXT("RT  /  LT"),TEXT("Place / Erase. Hold to draw")},
        {TEXT("D-pad up"),TEXT("Rotate a piece")},
        {TEXT("D-pad left / right"),TEXT("Undo / Redo")},
        {TEXT("D-pad down"),TEXT("Save your work")},
        {TEXT("Press left stick"),TEXT("Fly or land")},
        {TEXT("A  /  B"),TEXT("Jump or rise / Descend in flight")},
        {TEXT("A  /  X"),TEXT("Strike or throw / Dodge in battle")},
        {TEXT("Stick  /  A"),TEXT("Aim farther for power / Putt")},
        {TEXT("A  /  X"),TEXT("Ride again / Change the view")},
        {TEXT("A at a booth"),TEXT("Hit the mint target")}
    };
    auto Column=[&](float U,const TCHAR* Title,const FBinding (&Rows)[11])
    {
        Type(Title,U,Y+105.f,30.f,Berry,520.f);
        for (int32 I=0;I<11;++I)
        {
            const float V=Y+146.f+I*34.f;
            Notched(U,V-14.f,176.f,28.f,Ink,3.f);
            Type(Rows[I].Key,U+88.f,V,19.f,Mint,161.f,.5f);
            Type(Rows[I].Effect,U+190.f,V,21.f,Ink,341.f);
        }
    };
    if (HUD.HelpPage) HelpPets(X+102.f,Y+104.f);
    else
    {
        Column(X+32.f,TEXT("Exploring New York"),Date);
        Column(X+599.f,TEXT("Building and playing"),Playbook);
    }
    for (int32 I=0;I<30;++I) Rect(X+32.f+I*37.f,Y+521.f,20.f,2.f,Berry);
    const bool Replay=Game.DateTotal>0 && Game.DateStep>=Game.DateTotal && !Game.bActivity;
    if (Replay && HUD.bConfirmReplay)
    {
        Type(TEXT("Another date, Jess?"),X+33.f,Y+564.f,27.f,Berry,520.f);
        Type(TEXT("Your builds and stamps stay right where they are."),X+33.f,Y+598.f,21.f,Ink,520.f);
        Button(X+674.f,Y+558.f,150.f,56.f,TEXT("Cancel"),TEXT("CancelReplay"));
        Button(X+836.f,Y+558.f,288.f,56.f,TEXT("Back to Tribeca"),TEXT("ReplayDate"),0,true,24.f);
        return;
    }
    if (Replay)
    {
        Button(X+32.f,Y+558.f,166.f,56.f,TEXT("Replay date"),TEXT("AskReplay"),0,false,22.f);
        Copy(TEXT("Start over and keep your builds and stamps."),X+218.f,Y+542.f,307.f,88.f,20.f,Ink);
    }
    else if (HUD.HelpPage)
    {
        Type(TEXT("Your friends find you wherever you go."),X+32.f,Y+567.f,22.f,Ink,556.f);
        Type(TEXT("You can win without calling anyone."),X+32.f,Y+601.f,22.f,Ink,556.f);
    }
    else
    {
        Type(TEXT("LT near a car to take it. Hold A to slide."),X+32.f,Y+567.f,22.f,Ink,556.f);
        Type(TEXT("Find the free M14 bus on the map."),X+32.f,Y+601.f,22.f,Ink,556.f);
    }
    Button(X+599.f,Y+558.f,179.f,56.f,Game.bMuted?TEXT("Sound off"):TEXT("Sound on"),TEXT("Sound"),0,!Game.bMuted,22.f);
    Button(X+790.f,Y+558.f,135.f,56.f,TEXT("Quit"),TEXT("Quit"));
    Button(X+937.f,Y+558.f,187.f,56.f,TEXT("Back    B"),TEXT("Close"),0,true,23.f);
}
