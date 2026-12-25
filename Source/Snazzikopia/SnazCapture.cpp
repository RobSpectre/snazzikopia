#include "SnazController.h"

#if !UE_BUILD_SHIPPING
#include "SnazCity.h"
#include "SnazHUD.h"
#include "SnazIntro.h"
#include "SnazMesh.h"
#include "SnazPawn.h"
#include "SnazPets.h"
#include "SnazShelf.h"
#include "SnazStreetPeople.h"
#include "SnazStreetPeopleRoutes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

void ASnazController::RestoreCaptureClock()
{
    if (!Capture.bClockChanged) return;
    FApp::SetFixedDeltaTime(Capture.PreviousStep);
    FApp::SetUseFixedTimeStep(Capture.bWasFixed);
    Capture.bClockChanged=false;
}

void ASnazController::EndPlay(const EEndPlayReason::Type Reason)
{
    RestoreCaptureClock();
    Super::EndPlay(Reason);
}

void ASnazController::EndCapture(const TCHAR* Reason)
{
    RestoreCaptureClock();
    if (Reason)
    {
        UE_LOG(LogTemp,Warning,TEXT("SnazCapture stopped at scene %d: %s (%s)"),
            Capture.Scene+1,Reason,*Capture.Pending);
    }
    else
    {
        UE_LOG(LogTemp,Display,TEXT("SnazCapture complete: %s"),*Capture.Directory);
    }
    Capture.Scene=INDEX_NONE;
    Builder->CancelMove();
    Builder->bOverHUD=false;
    if (FParse::Param(FCommandLine::Get(),TEXT("SnazExitAfterCapture")))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    // The rest of this play session stays isolated from both save slots.
    Notify(TEXT("Your turn    /    Demo session, saving off"));
}

void ASnazController::TickCapture(float Dt)
{
    constexpr int32 FramesPerSecond=15;
    // Replace only player input. The pawn, HUD, cameras, park and city all
    // keep their normal tick order, including while a readback is pending.
    if (WasInputKeyJustPressed(EKeys::Escape)) return EndCapture(TEXT("Cancelled"));
    Builder->bOverHUD=true; // Keep the workstation cursor from creating an extra ghost.
    const bool bTicket=FParse::Param(FCommandLine::Get(),TEXT("SnazTicket"));
    const bool bTicketPad=FParse::Param(FCommandLine::Get(),TEXT("SnazTicketPad"));
    const bool bDelivery=FParse::Param(FCommandLine::Get(),TEXT("SnazDelivery"));
    if (Capture.Warmup>0)
    {
        // Warm the live shot itself, including temporal AA and the font atlas.
        // For the regular film, keep the clock on the opening close-up.
        if (bTicket || bTicketPad) Action(TEXT("SkipIntro"));
        else Builder->IntroTime=0.f;
        --Capture.Warmup;
        return;
    }
    const double Now=FPlatformTime::Seconds();
    if (!Capture.Pending.IsEmpty())
    {
        if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Capture.Pending)<=0)
        {
            if (Now>=Capture.Deadline) return EndCapture(TEXT("PNG write timed out"));
            return;
        }
        ++Capture.Frame;
        if (--Capture.FramesLeft==0)
        {
            // When both flags are present the final movie frame is also the
            // named still. No extra viewport draw or missing movie frame.
            if (Capture.bMovie && Capture.bStills &&
                IFileManager::Get().Copy(*Capture.Still,*Capture.Pending)!=COPY_OK)
                return EndCapture(TEXT("Cannot copy still"));
            UE_LOG(LogTemp,Display,TEXT("SnazCapture saved %s"),*Capture.Pending);
            ++Capture.Scene;
        }
        Capture.Pending.Reset();
        // A cold Vulkan pipeline can block the first readback for tens of
        // seconds. A completed frame always starts a fresh viewport deadline.
        Capture.Deadline=Now+60.;
    }

    auto RequestFrame=[&]()
    {
        if (Now>=Capture.Deadline) return EndCapture(TEXT("Viewport timed out"));
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        Capture.Pending=Capture.bMovie
            ? Capture.Directory/FString::Printf(TEXT("frame-%05d.png"),Capture.Frame)
            : Capture.Still;
        // AHUD is drawn into the game viewport. Omit the surrounding Slate window.
        FScreenshotRequest::RequestScreenshot(Capture.Pending,false,false,false);
        Capture.Deadline=Now+90.;
    };
    if (Capture.FramesLeft>0)
    {
        // Once the lanterns are up, walk both builders onto the front path.
        if (Home.Active() && Capture.Scene==12 && Home.Feet.Y<3740.)
            Home.Walk(*this,FVector2D(1.,0.),FMath::Min(.1f,Dt));
        Capture.Settle-=FMath::Clamp(Dt,0.f,.1f);
        if (Capture.bMovie || Capture.Settle<=0.f || Now>=Capture.Deadline) RequestFrame();
        return;
    }
    auto Shot=[&](const TCHAR* Label,float Seconds)
    {
        Capture.Still=Capture.Directory/FString::Printf(TEXT("%02d-%s.png"),Capture.Scene+1,Label);
        Capture.FramesLeft=Capture.bMovie?FMath::Max(1,FMath::RoundToInt(Seconds*FramesPerSecond)):1;
        Capture.Settle=Seconds;
        Capture.Deadline=Now+Seconds+60.;
        if (Capture.bMovie) RequestFrame();
    };
    auto FinishDialogue=[&](bool bPlayBattle=false)
    {
        for (int32 I=0; I<64 && Screen==TEXT("Talk"); ++I) Action(TEXT("Next"));
        if (bPlayBattle) return Screen==TEXT("Battle");
        if (Screen==TEXT("Battle")) Battle.AutoFinish();
        return Screen==TEXT("Play");
    };
    auto Counter=[&](int32 Index)
    {
        Action(TEXT("ShopTravel"),Index);
        return Screen==TEXT("Shop") && Shop.Station()==Index;
    };
    auto Buy=[&](int32 Index)
    {
        const int32 Balance=Shop.Credits();
        Action(TEXT("ShopItem"),0);
        return Screen==TEXT("Play") && Shop.Owned(Index,0) &&
            Shop.Credits()==Balance-FSnazShop::Price(Index,0);
    };
    auto Visit=[&](FName Id,bool bSpeak=true)
    {
        const int32 Index=City->Places.IndexOfByPredicate([Id](const FSnazPlace& P){return P.Id==Id;});
        if (Index==INDEX_NONE) return false;
        Action(TEXT("Travel"),Index);
        if (Screen!=TEXT("Play") || Nearby!=Id) return false;
        if (!bSpeak) return true;
        Action(TEXT("Talk"));
        return Screen==TEXT("Talk") && AfterTalk==Id;
    };
    auto Place=[&](FName Id,FIntVector Cell)
    {
        const int32 Index=City->Blocks.IndexOfByPredicate([Id](const FSnazBlock& B){return B.Id==Id;});
        if (Index==INDEX_NONE) return false;
        Action(TEXT("Select"),Index);
        FSnazPiece Piece;
        Piece.Id=Builder->Selected;
        Piece.Cell=Cell;
        return Piece.Id==Id && Builder->PlaceAt(Piece);
    };

    if (Capture.Scene==0 && Capture.Directory.IsEmpty())
    {
        Capture.Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            TEXT("SnazzikopiaGameplay")/FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S-%s")));
        if (!IFileManager::Get().MakeDirectory(*Capture.Directory,true))
            return EndCapture(TEXT("Cannot create output directory"));
        if (Capture.bMovie)
        {
            // PNG encoding may be slower than real time. Advance all game
            // systems by the same simulation step regardless of disk speed.
            Capture.bWasFixed=FApp::UseFixedTimeStep();
            Capture.PreviousStep=FApp::GetFixedDeltaTime();
            Capture.bClockChanged=true;
            FApp::SetFixedDeltaTime(1./FramesPerSecond);
            FApp::SetUseFixedTimeStep(true);
            UE_LOG(LogTemp,Display,TEXT("SnazMovie: frame-00000.png onward at %d fps"),FramesPerSecond);
        }
        UE_LOG(LogTemp,Display,TEXT("SnazCapture started: %s (Escape returns control)"),*Capture.Directory);
    }

    // Quick viewport proofs at the actual handoff cues. Keep the clock
    // tied to simulation time, even on machines with slow disk readback.
    if (bDelivery)
    {
        struct FBeat { float At; const TCHAR* Label; };
        static const FBeat Beats[]={
            {.76f,TEXT("fleur")},{2.1f,TEXT("molly")},{3.1f,TEXT("walk-start")},
            {4.3f,TEXT("walk")},{5.95f,TEXT("arrive")},{6.49f,TEXT("offer")},
            {6.85f,TEXT("take")},{7.25f,TEXT("open")},{9.f,TEXT("read")},
            {13.1f,TEXT("crane")},{19.5f,TEXT("title")}
        };
        if (Capture.Scene>=int32(UE_ARRAY_COUNT(Beats))) return EndCapture(nullptr);
        const auto& Beat=Beats[Capture.Scene];
        Builder->IntroTime=Beat.At;
        Shot(Beat.Label,.08f);
        return;
    }

    // Each switch requests one still. With both, capture the clean card
    // first, then focus the actual Start control on the gamepad version.
    if (bTicket || bTicketPad)
    {
        const int32 TicketCount=bTicket && bTicketPad ? 2 : 1;
        if (Capture.Scene>=TicketCount) return EndCapture(nullptr);
        if (Screen!=TEXT("Title") || bIntroPlaying) return EndCapture(TEXT("Title did not settle"));
        bGamepad=bTicketPad && (!bTicket || Capture.Scene==1);
        Pad.Focus=INDEX_NONE;
        if (bGamepad)
        {
            if (const auto* UI=Cast<ASnazHUD>(GetHUD()))
                Pad.Focus=UI->Controls.IndexOfByPredicate([](const auto& C){return C.Action==TEXT("Start");});
            if (Pad.Focus==INDEX_NONE) return EndCapture(TEXT("Title Start control missing"));
        }
        Shot(bGamepad?TEXT("title-pad"):TEXT("title"),1.f/FramesPerSecond);
        return;
    }

#include "SnazStreetTour.inl"
#include "SnazStudio.inl"
#include "SnazDuelTour.inl"
#include "SnazScreens.inl"

    // -SnazHouse records a separate ending reel. Leave the first movie's
    // frame numbers, event timings and screenshot labels untouched.
    const bool bHouse=FParse::Param(FCommandLine::Get(),TEXT("SnazHouse"));
    auto Row=[&](FName Id,int32 X,int32 From,int32 To,int32 Z)
    {
        for (int32 Y=From; Y<=To; ++Y)
            if (!Place(Id,FIntVector(X,Y,Z))) return false;
        return true;
    };
    auto Rob=[&](FName Id,FIntVector Cell,bool bCommit=true)
    {
        // Use the guest's real cursor and shared picking ray. Verify which
        // face was hit before committing so a camera change cannot silently
        // put a lamp or chair on the other side of the house.
        Home.Index=City->Blocks.IndexOfByPredicate([Id](const FSnazBlock& B){return B.Id==Id;});
        const FVector Point(Cell.X*100.,Cell.Y*100.,Cell.Z*50.);
        FIntVector Target,Remove;
        bool bPlace=false,bRemove=false;
        if (Home.Index==INDEX_NONE || !ProjectWorldLocationToScreen(Point,Home.Cursor) ||
            !Builder->GuestTarget(Home.Cursor,Id,Home.Turn,Target,Remove,bPlace,bRemove) ||
            !bPlace || Target!=Cell || !Home.Aim(*this)) return false;
        return !bCommit || Home.Edit(*this,false);
    };
    switch (Capture.Scene+(bHouse?100:0))
    {
    case 0:
        Builder->IntroTime=0.f;
        Shot(TEXT("fleur"),.8f);
        break;
    case 1:
        Shot(TEXT("molly"),1.3f);
        break;
    case 2:
        Shot(TEXT("city-reveal"),4.f+SnazIntro::DeliveryTime);
        break;
    case 3:
        // Hold the ticket before the guided date begins.
        Shot(TEXT("title"),7.f);
        break;
    case 4:
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        if (Screen!=TEXT("Talk") || AfterTalk!=TEXT("home")) return EndCapture(TEXT("Opening dialogue"));
        Shot(TEXT("fleur-and-molly"),1.4f);
        break;
    case 5:
        if (!FinishDialogue() || !Visit(TEXT("brandy"))) return EndCapture(TEXT("Brandy Library"));
        Action(TEXT("Next"));
        Action(TEXT("Next"));
        Shot(TEXT("brandy-library"),1.5f);
        break;
    case 6:
        if (!FinishDialogue() || !Counter(0)) return EndCapture(TEXT("Block & Mortar"));
        Shot(TEXT("materials-shop"),1.4f);
        break;
    case 7:
        if (!Buy(0) || Builder->Selected!=TEXT("shop_metro")) return EndCapture(TEXT("Mint Metro purchase"));
        Action(TEXT("Zoom"),3);
        if (!Visit(TEXT("home"),false) || !Place(TEXT("shop_metro"),FIntVector(-5,-4,0)))
            return EndCapture(TEXT("Placing Mint Metro in Tribeca"));
        Shot(TEXT("mint-metro"),1.1f);
        break;
    case 8:
        // Pull back for the six-metre heart before leaving the catalogue.
        Action(TEXT("Zoom"),-3);
        Action(TEXT("Catalog"));
        Shot(TEXT("catalog"),.8f);
        break;
    case 9:
        if (!Place(TEXT("gift"),FIntVector(-5,-4,2))) return EndCapture(TEXT("Stacking a present"));
        Shot(TEXT("stack"),.8f);
        break;
    case 10:
        if (!Place(TEXT("kit_heart"),FIntVector(-4,3,0))) return EndCapture(TEXT("Building the heart"));
        Shot(TEXT("pink-heart"),1.f);
        break;
    case 11:
        Action(TEXT("Undo"));
        if (Builder->Count!=2) return EndCapture(TEXT("Undo"));
        Shot(TEXT("undo"),.6f);
        break;
    case 12:
        Action(TEXT("Redo"));
        if (Builder->Count<=2) return EndCapture(TEXT("Redo"));
        Shot(TEXT("redo"),.9f);
        break;
    case 13:
        Action(TEXT("Build"));
        Action(TEXT("Zoom"),3);
        if (!Counter(1)) return EndCapture(TEXT("Velvet Voltage"));
        Shot(TEXT("outfit-shop"),1.4f);
        break;
    case 14:
        if (!Buy(1) || Shop.Outfit()!=0) return EndCapture(TEXT("Snow Day purchase"));
        Builder->SetActorRotation(FRotator(0,135,0));
        Action(TEXT("Zoom"),2);
        Shot(TEXT("snow-day"),1.4f);
        break;
    case 15:
        if (!Counter(2)) return EndCapture(TEXT("Sunday Service"));
        Shot(TEXT("kart-shop"),1.4f);
        break;
    case 16:
        if (!Buy(2) || !Shop.IsDriving()) return EndCapture(TEXT("Starting the kart"));
        // Leave Sunday Service on the diagonal and line up with the bridge.
        Builder->SetMoveInput(FVector2D(.645,-.764),0.f,false);
        Shot(TEXT("sunday-service-kart"),2.5f);
        break;
    case 17:
        Builder->CancelMove();
        if (FVector::Dist2D(Builder->GetActorLocation(),FSnazShop::Entrance(2))<1000.)
            return EndCapture(TEXT("Kart did not reach the bridge"));
        Action(TEXT("ShopRide"));
        if (Shop.IsDriving()) return EndCapture(TEXT("Parking"));
        Action(TEXT("Zoom"),-5);
        for (const TCHAR* Stop : {TEXT("picnic"),TEXT("magic")})
            if (!Visit(Stop) || !FinishDialogue()) return EndCapture(Stop);
        if (!Visit(TEXT("bowery"))) return EndCapture(TEXT("Bowery Ballroom"));
        Shot(TEXT("bowery-ballroom"),1.2f);
        break;
    case 18:
        if (!FinishDialogue(true)) return EndCapture(TEXT("Raveesonic encounter"));
        // PlayerTick plays this entire battle through the normal input path.
        Shot(TEXT("feedback-blast"),1.5f);
        break;
    case 19:
        Shot(TEXT("counterattack"),3.4f);
        break;
    case 20:
        Shot(TEXT("snazziball"),2.6f);
        break;
    case 21:
        // The rocks, the click and the party.
        Shot(TEXT("caught"),3.1f);
        break;
    case 22:
        Shot(TEXT("snazzidex-entry"),1.8f);
        break;
    case 23:
        if (Screen==TEXT("Battle") && !Capture.bMovie) Battle.AutoFinish();
        if (Screen!=TEXT("Play") || !Visited.Contains(TEXT("bowery"))) return EndCapture(TEXT("Catching Raveesonic"));
        if (!Visit(TEXT("coney"))) return EndCapture(TEXT("Coney Island"));
        Action(TEXT("Next"));
        Action(TEXT("Next"));
        if (!City->bAdaPortrait) return EndCapture(TEXT("Ada portrait"));
        Shot(TEXT("ada"),1.65f);
        break;
    case 24:
        if (!FinishDialogue()) return EndCapture(TEXT("Ada dialogue"));
        Action(TEXT("Board"));
        if (!FinishDialogue() || !Park.Active()) return EndCapture(TEXT("Boarding the Cyclone"));
        Action(TEXT("View"));
        Shot(TEXT("cyclone"),3.5f);
        break;
    case 100:
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
        City->Progress=DateStep=DateTotal-1;
        if (!Visit(TEXT("lot")) || Builder->CountLot(Home.Min(),Home.Max())!=0)
            return EndCapture(TEXT("East Village arrival"));
        // Rob's invitation and Jess's answer are the last two lines.
        while (LineIndex<Lines.Num()-1) Action(TEXT("Next"));
        Shot(TEXT("two-keys"),2.1f);
        break;
    case 101:
        Action(TEXT("Next"));
        Shot(TEXT("two-windowsills"),1.8f);
        break;
    case 102:
        if (!FinishDialogue() || !Home.CanJoin(*this)) return EndCapture(TEXT("Unlocking the lot"));
        Action(TEXT("Join"));
        if (!Home.Active() || !Builder->bBuilding) return EndCapture(TEXT("Rob joining"));
        Builder->SetMoveInput(FVector2D(1,0),0.f,true);
        Shot(TEXT("build-together"),.66f);
        break;
    case 103:
        Builder->MoveTo(FVector(790,4110,0));
        if (!Rob(TEXT("deck"),FIntVector(13,42,0),false)) return EndCapture(TEXT("Aiming the first board"));
        Shot(TEXT("the-first-board"),1.3f);
        break;
    case 104:
        if (!Rob(TEXT("deck"),FIntVector(13,42,0)) || !Row(TEXT("deck"),13,34,41,0) ||
            !Row(TEXT("deck"),12,34,42,0)) return EndCapture(TEXT("First floorboards"));
        Action(TEXT("Zoom"),1);
        Shot(TEXT("foundations"),.53f);
        break;
    case 105:
        if (!Row(TEXT("deck"),11,34,42,0) || !Row(TEXT("deck"),10,34,42,0) ||
            !Row(TEXT("brick"),13,34,42,1)) return EndCapture(TEXT("Deck and brick"));
        Shot(TEXT("brick-and-oak"),.46f);
        break;
    case 106:
        for (int32 Z : {3,5})
        {
            if (!Place(TEXT("walnut"),FIntVector(13,34,Z)) || !Place(TEXT("walnut"),FIntVector(13,42,Z)) ||
                !Row(TEXT("brick"),13,37,39,Z)) return EndCapture(TEXT("Timbers"));
        }
        if (!Rob(TEXT("glass"),FIntVector(13,35,3),false)) return EndCapture(TEXT("Window preview"));
        Shot(TEXT("window-frames"),.53f);
        break;
    case 107:
        for (int32 Z : {3,5})
        {
            for (int32 Y : {35,36})
                if (!Rob(TEXT("glass"),FIntVector(13,Y,Z))) return EndCapture(TEXT("Rob's window"));
            if (!Row(TEXT("glass"),13,40,41,Z)) return EndCapture(TEXT("Jess's window"));
        }
        if (!Place(TEXT("walnut"),FIntVector(12,35,1)) || !Place(TEXT("walnut"),FIntVector(12,41,1)))
            return EndCapture(TEXT("Windowsills"));
        Shot(TEXT("frosted-windows"),.53f);
        break;
    case 108:
        if (!Row(TEXT("birch"),13,36,40,7) || !Row(TEXT("birch"),13,37,39,9) ||
            !Row(TEXT("roof"),13,33,35,7) || !Row(TEXT("roof"),13,41,43,7) ||
            !Place(TEXT("roof"),FIntVector(13,36,9)) || !Place(TEXT("roof"),FIntVector(13,40,9)) ||
            !Row(TEXT("roof"),13,37,39,11)) return EndCapture(TEXT("Gabled roof"));
        if (!Rob(TEXT("sofa"),FIntVector(11,37,1),false)) return EndCapture(TEXT("Chair preview"));
        Shot(TEXT("slate-roof"),.6f);
        break;
    case 109:
        if (!Place(TEXT("fireplace"),FIntVector(12,38,1)) || !Rob(TEXT("sofa"),FIntVector(11,37,1)) ||
            !Place(TEXT("sofa"),FIntVector(11,39,1)) || !Place(TEXT("table"),FIntVector(11,38,1)) ||
            !Place(TEXT("candle"),FIntVector(11,38,3))) return EndCapture(TEXT("Two seats at the fire"));
        if (!Rob(TEXT("bed"),FIntVector(12,35,3),false)) return EndCapture(TEXT("Fleur's window"));
        Shot(TEXT("seats-for-two"),.6f);
        break;
    case 110:
        if (!Rob(TEXT("bed"),FIntVector(12,35,3)) || !Place(TEXT("cat"),FIntVector(12,41,3)) ||
            !Row(TEXT("picket"),10,35,36,1) || !Row(TEXT("picket"),10,40,41,1) ||
            !Rob(TEXT("lantern"),FIntVector(10,34,1),false)) return EndCapture(TEXT("A window for each cat"));
        Shot(TEXT("room-for-the-cats"),.66f);
        break;
    case 111:
        if (!Rob(TEXT("lantern"),FIntVector(10,34,1)) || !Place(TEXT("lantern"),FIntVector(10,42,1)) ||
            !Place(TEXT("fir"),FIntVector(12,33,0)) || !Place(TEXT("fir"),FIntVector(12,43,0)))
            return EndCapture(TEXT("Finishing the porch"));
        Shot(TEXT("porch-lanterns"),.53f);
        break;
    case 112:
        if (!Row(TEXT("lights"),12,35,41,5) || !Home.Active() || Builder->Count!=Builder->CountLot(Home.Min(),Home.Max()))
            return EndCapture(TEXT("Switching on the lights"));
        // Rest the cursor beyond the fence so the last view has no ghost.
        ProjectWorldLocationToScreen(FVector(930,4620,0),Home.Cursor);
        Home.Aim(*this);
        Builder->MoveTo(FVector(790.,3870.,0.));
        Shot(TEXT("our-first-home"),2.f);
        break;
    case 113:
        EndCapture(nullptr);
        break;
    default:
        Action(TEXT("Stop"));
        EndCapture(nullptr);
        break;
    }
}
#endif
