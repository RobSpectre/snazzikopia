// Development-only standalone integration test. No input is sent outside the
// process. The test drives the engine's SDL event queue and waits for normal
// player ticks, including the real movement, camera, HUD and edit pipeline.
#include "SnazVirtualPads.h"

struct FSnazPadTest
{
    FSnazVirtualPads Pads;
    int32 Frame=0;
    FVector Jess,Rob;
    FVector2D First,Second;

    void Finish(const TCHAR* Error=nullptr)
    {
        Pads.Close();
        if (Error)
        {
            UE_LOG(LogTemp,Error,TEXT("SnazPadTest failed at frame %d: %s"),Frame,Error);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest passed: two SDL controllers, shared edits, independent movement and aim, disconnect"));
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
            if (!Pads.Activate()) return Finish(TEXT("Could not attach two virtual controllers"));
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
            First=Player.PadCursor;
            Second=Partner.Cursor;
            if (!Pads.Aim(true) || !Pads.Oppose(true)) return Finish(TEXT("Sending opposite sticks"));
            break;
        case 78:
            UE_LOG(LogTemp,Display,TEXT("SnazPadTest: walking %.1f/%.1f cm, cursors %.1f/%.1f px, %d blocks"),
                Player.GetActorLocation().Y-Jess.Y,Partner.Feet.Y-Rob.Y,
                Player.PadCursor.X-First.X,Partner.Cursor.X-Second.X,Player.Count);
            if (Player.GetActorLocation().Y<=Jess.Y || Partner.Feet.Y>=Rob.Y ||
                Player.PadCursor.X<=First.X || Partner.Cursor.X>=Second.X || Player.Count!=2)
                return Finish(TEXT("Movement, cursor direction or one edit per pull"));
            if (!Pads.Aim(false) || !Pads.Oppose(false)) return Finish(TEXT("Neutral sticks"));
            break;
        case 86:
            if (!Pads.Disconnect(1)) return Finish(TEXT("Unplugging guest"));
            break;
        case 98:
            if (Partner.Active() || !Game.bGamepad || Player.Count!=2 || Pads.Count()!=1)
                return Finish(TEXT("Guest disconnect did not preserve the host and home"));
            Finish();
            break;
        }
    }
};
