// Development-only standalone integration test. No input is sent outside the
// process. The test drives the engine's SDL event queue and waits for normal
// player ticks, including the real movement, camera, HUD and edit pipeline.
#include "GameFramework/PlayerInput.h"
#include "SnazVirtualPads.h"

struct FSnazPadTest
{
    FSnazVirtualPads Pads;
    int32 Frame=0;
    FVector Jess,Rob;
    FVector2D HerAim,HisAim;
    int32 Turned=0;
    static constexpr int32 First=148; // the purse opens

    void Finish(const TCHAR* Error=nullptr)
    {
        Pads.Close();
        if (Error)
        {
            UE_LOG(LogTemp,Error,TEXT("SnazPadTest failed at frame %d: %s"),Frame,Error);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest passed: two SDL controllers, shared edits, independent movement and aim, either one unplugged, the handpurse without a mouse"));
        }
        Frame=-1;
        FPlatformMisc::RequestExit(false);
    }

    void Tick(ASnazController& Game)
    {
        if (Frame<0) return;
        auto& Player=*Game.Builder;
        auto& Partner=Game.Home;
        switch (++Frame)
        {
        case 20:
            if (!Pads.Activate()) return Finish(Pads.Count()>0 ?
                TEXT("A real controller is connected. Switch it off, or start with SDL_GAMECONTROLLER_IGNORE_DEVICES=0x045e/0x02fd (its vendor and product), then run this again") :
                TEXT("Could not attach two virtual controllers"));
            Game.City->Progress=Game.DateStep=Game.DateTotal;
            Game.Action(TEXT("SkipIntro"));
            Game.Action(TEXT("Start"));
            Player.TeleportToSpot(FVector(1050,3600,0));
            Player.Select(TEXT("brick"));
            break;
        case 32:
            if (Pads.Count()!=2 || !Partner.CanJoin(Game) || !Pads.Host(true))
                return Finish(TEXT("Waiting at the lot for both devices"));
            break;
        case 38:
            if (!Game.bGamepad || !Pads.Host(false)) return Finish(TEXT("First controller did not take control"));
            break;
        case 46:
            if (!Pads.Menu(true)) return Finish(TEXT("Sending second controller Menu"));
            break;
        case 54:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: %s P1 %d, P2 %d, P1 cursor %d"),
                *Game.Screen.ToString(),Game.bGamepad,Partner.Active(),Player.bPadCursor);
            if (!Pads.Menu(false) || !Partner.Active() || !Game.bGamepad || !Player.bPadCursor ||
                Game.Screen!=TEXT("Play")) return Finish(TEXT("Second controller did not join independently"));
            if (!Pads.Tool(true)) return Finish(TEXT("Sending guest rotation"));
            break;
        case 62:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: P1 turn %d, P2 turn %d, placeable %d/%d"),
                Player.QuarterTurns,Partner.Turn,Player.bCanPlace,Partner.bCanPlace);
            if (!Pads.Tool(false) || Partner.Turn!=1 || Player.QuarterTurns!=0 || !Player.bBuilding)
                return Finish(TEXT("Guest rotation affected the wrong tool"));
            if (!Pads.Place(true)) return Finish(TEXT("Pulling triggers"));
            break;
        case 70:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: %d blocks after simultaneous RT"),Player.CountLot(Partner.Min(),Partner.Max()));
            if (!Pads.Place(false) || Player.CountLot(Partner.Min(),Partner.Max())!=2)
                return Finish(TEXT("Expected one block per controller"));
            Player.Undo();
            if (Player.Count!=1) return Finish(TEXT("Joint undo"));
            Player.Redo();
            Jess=Player.GetActorLocation();
            Rob=Partner.Feet;
            HerAim=Player.PadCursor;
            HisAim=Partner.Cursor;
            if (!Pads.Aim(true) || !Pads.Oppose(true)) return Finish(TEXT("Sending opposite sticks"));
            break;
        case 78:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: walking %.1f/%.1f cm, cursors %.1f/%.1f px, %d blocks"),
                Player.GetActorLocation().Y-Jess.Y,Partner.Feet.Y-Rob.Y,
                Player.PadCursor.X-HerAim.X,Partner.Cursor.X-HisAim.X,Player.Count);
            if (Player.GetActorLocation().Y<=Jess.Y || Partner.Feet.Y>=Rob.Y ||
                Player.PadCursor.X<=HerAim.X || Partner.Cursor.X>=HisAim.X || Player.Count!=2)
                return Finish(TEXT("Movement, cursor direction or one edit per pull"));
            if (!Pads.Aim(false) || !Pads.Oppose(false)) return Finish(TEXT("Neutral sticks"));
            break;
        case 86:
            if (!Pads.Disconnect(1)) return Finish(TEXT("Unplugging guest"));
            break;
        case 92:
            // Her next move tells the game whose controller is gone.
            if (!Pads.Host(true)) return Finish(TEXT("Moving the host that is left"));
            break;
        case 98:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: guest unplugged, P1 %d, P2 %d, %d blocks, %d controllers"),
                Game.bGamepad,Partner.Active(),Player.Count,Pads.Count());
            if (!Pads.Host(false) || Partner.Active() || !Game.bGamepad || Player.Count!=2 || Pads.Count()!=1)
                return Finish(TEXT("Guest disconnect did not preserve the host and home"));
            if (!Pads.Attach(1)) return Finish(TEXT("Plugging the guest back in"));
            break;
        case 110:
            if (!Pads.Menu(true)) return Finish(TEXT("Sending Menu again"));
            break;
        case 118:
            if (!Pads.Menu(false) || !Partner.Active()) return Finish(TEXT("Second controller did not come back"));
            // This time it is hers that runs out of battery, and he builds on.
            if (!Pads.Disconnect(0)) return Finish(TEXT("Unplugging host"));
            Turned=Partner.Turn;
            break;
        case 126:
            if (!Pads.Tool(true)) return Finish(TEXT("Sending guest rotation alone"));
            break;
        case 134:
            if (!Pads.Tool(false) || !Partner.Active() || Partner.Turn!=(Turned+1)%4 || Player.Count!=2)
                return Finish(TEXT("Host disconnect took the guest off the lot"));
            if (!Pads.Disconnect(1)) return Finish(TEXT("Unplugging both"));
            break;
        case 142:
            if (Partner.Active() || Player.Count!=2 || Pads.Count()!=0) return Finish(TEXT("Guest stayed without a controller"));
            break;
        }
        if (Frame>=First && Frame%4==0) Purse(Game,(Frame-First)/4);
        else if (Frame>First && Frame%4==2 && Held.IsValid()) Button(Game,Held,false);
    }

    // The buttons go in behind the viewport here. The routing of two devices
    // has been through its paces by now.
    FKey Held;
    int32 Turns=0;

    void Button(ASnazController& Game, const FKey& Key, bool bDown)
    {
        Game.InputKey(FInputKeyParams(Key,bDown ? IE_Pressed : IE_Released,bDown ? 1. : 0.,true));
        Held=bDown ? Key : FKey();
    }

    // Y opens the purse, the triggers walk to a shelf, the bumpers turn a page,
    // A takes a piece out, and B closes it again.
    void Purse(ASnazController& Game, int32 Beat)
    {
        auto* HUD=Cast<ASnazHUD>(Game.GetHUD());
        if (!HUD) return Finish(TEXT("No HUD to open the purse on"));
        const TArray<FString> Shelves=FSnazShelf::Names(*Game.City);
        const FString Shelf=Shelves.IsValidIndex(HUD->Category) ? Shelves[HUD->Category] : FString();
        const auto Tap=[&](const FKey& Key){ Button(Game,Key,true); };
        const auto Found=[&](){ return Game.City->FindBlock(Game.Builder->Selected); };
        if (Beat==0) Tap(EKeys::Gamepad_FaceButton_Top);
        else if (Beat==1 && Game.Screen!=TEXT("Catalog")) Finish(TEXT("Y did not open the purse"));
        else if (Turns==0)
        {
            // Beat 60 is further than the last shelf is.
            if (Beat>60) return Finish(TEXT("RT never reached the letters"));
            if (Shelf!=TEXT("Letters")) return Tap(EKeys::Gamepad_RightTrigger);
            Turns=Beat;
            Tap(EKeys::Gamepad_RightShoulder);
        }
        else switch (Beat-Turns)
        {
        case 1:
            if (Shelf!=TEXT("Letters") || HUD->Shelf!=1) return Finish(TEXT("RB did not turn the page"));
            Tap(EKeys::Gamepad_LeftShoulder);
            break;
        case 2:
            if (HUD->Shelf!=0) return Finish(TEXT("LB did not turn it back"));
            Tap(EKeys::Gamepad_LeftTrigger);
            break;
        case 3:
            if (Shelf==TEXT("Letters") || HUD->Shelf!=0) return Finish(TEXT("LT did not go back a shelf"));
            Tap(EKeys::Gamepad_FaceButton_Bottom);
            break;
        case 4:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: %s from the %s shelf, screen %s"),
                *Game.Builder->Selected.ToString(),*Shelf,*Game.Screen.ToString());
            if (Game.Screen!=TEXT("Play") || !Found() || Found()->Category!=Shelf ||
                !Game.City->Blocks.IsValidIndex(FSnazShelf::OnBelt(Game,8)) ||
                Game.City->Blocks[FSnazShelf::OnBelt(Game,8)].Id!=Game.Builder->Selected)
                return Finish(TEXT("A did not take a piece out and put it on the belt"));
            Tap(EKeys::Gamepad_FaceButton_Top);
            break;
        case 5:
            if (Game.Screen!=TEXT("Catalog")) return Finish(TEXT("The purse did not open again"));
            Tap(EKeys::Gamepad_FaceButton_Right);
            break;
        // The case file is behind D-pad left, which means undo while she builds.
        case 6:
            if (Game.Screen!=TEXT("Play")) return Finish(TEXT("B did not close the purse"));
            if (Game.Builder->bBuilding) Tap(EKeys::Gamepad_FaceButton_Left);
            break;
        case 7:
            Tap(EKeys::Gamepad_DPad_Left);
            break;
        case 8:
            if (Game.Screen!=TEXT("Dex")) return Finish(TEXT("D-pad left did not open the Snazzidex"));
            Tap(EKeys::Gamepad_RightShoulder);
            break;
        case 9:
            if (!Game.Evening.bCase) return Finish(TEXT("RB did not turn to the case file"));
            Tap(EKeys::Gamepad_LeftShoulder);
            break;
        case 10:
            if (Game.Evening.bCase) return Finish(TEXT("LB did not turn back to the friends"));
            Tap(EKeys::Gamepad_RightShoulder);
            break;
        case 11:
            if (!Game.Evening.bCase) return Finish(TEXT("RB did not turn to the case file twice"));
            Tap(EKeys::Gamepad_FaceButton_Right);
            break;
        case 12:
            Finish(Game.Screen==TEXT("Play") ? nullptr : TEXT("B did not close the case file"));
            break;
        }
    }
};
