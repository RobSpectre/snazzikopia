#include "SnazController.h"
#include "SnazCity.h"
#include "SnazHUD.h"
#include "SnazIntro.h"
#include "SnazPawn.h"
#include "SnazViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Framework/Application/SlateApplication.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if PLATFORM_LINUX && !UE_BUILD_SHIPPING
#include "SnazPadTest.inl"
#endif

namespace SnazTrip
{
    const TCHAR* SaveSlot=TEXT("Snazzikopia_Date");
    FName Recording(FName Stop)
    {
        return FName(*FString::Printf(TEXT("voice_%s"),*Stop.ToString().ToLower()));
    }
    bool CanPet(const ASnazController& Game)
    {
        return Game.Screen==TEXT("Play") && !Game.bActivity && !Game.Builder->bBuilding &&
            Game.City->CanPetAda();
    }
    bool OverAda(const ASnazController& Game,float X,float Y)
    {
        FVector2D Head=FVector2D::ZeroVector;
        if (!Game.ProjectWorldLocationToScreen(Game.City->AdaHead(),Head)) return false;
        int32 Width=0, Height=0;
        Game.GetViewportSize(Width,Height);
        // Match her ears at the current orthographic zoom, with a minimum
        // pointer target when the camera is pulled back to see the boardwalk.
        const double Radius=FMath::Max(24.,50.*Width/FMath::Max(1.f,Game.Builder->Camera->OrthoWidth));
        return (Head-FVector2D(X,Y)).SizeSquared()<=Radius*Radius;
    }
    FString Invitation(FName Id, int32 Step)
    {
        if (Id==TEXT("lot")) return Step>=11 ? TEXT("Open the East Village gate") : TEXT("Read the note");
        if (Id==TEXT("home")) return Step>=10?TEXT("Open the last envelope"):TEXT("Talk to Fleur and Molly");
        if (Id==TEXT("coney")) return Step>=5?TEXT("Say hello to Ada"):TEXT("Visit the ticket booth");
        if (Id==TEXT("golf")) return Step>=8?TEXT("Meet Spookerton and putt"):TEXT("Play mini golf");
        if (Id==TEXT("marathon")) return TEXT("Run the NYC Marathon");
        if (Id==TEXT("brandy")) return TEXT("Take your seat");
        if (Id==TEXT("picnic")) return TEXT("Talk to Boaty McBoatface");
        if (Id==TEXT("firehouse")) return TEXT("Challenge Doctor Stankman");
        if (Id==TEXT("magic")) return TEXT("Talk to Abracodex");
        if (Id==TEXT("bowery")) return TEXT("Meet Raveesonic at the show");
        if (Id==TEXT("jim")) return TEXT("Talk to Beeteljim");
        if (Id==TEXT("shed")) return TEXT("Talk to Basquiatrix");
        if (Id==TEXT("park")) return TEXT("Meet the marshal");
        if (Id==TEXT("luna")) return TEXT("Explore Luna Park");
        if (Id==TEXT("cyclone")) return TEXT("Board the Cyclone");
        if (Id==TEXT("sideshow")) return TEXT("See Obsidian Absurd");
        return TEXT("Meet the crew");
    }
}

ASnazGameMode::ASnazGameMode()
{
    DefaultPawnClass=ASnazPawn::StaticClass();
    PlayerControllerClass=ASnazController::StaticClass();
    HUDClass=ASnazHUD::StaticClass();
}

void ASnazController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalPlayerController()) return;
    bSmoke=FParse::Param(FCommandLine::Get(),TEXT("SnazSmoke"));
    Benchmark.Enabled=!bSmoke && FParse::Param(FCommandLine::Get(),TEXT("SnazProfile"));
    SnazQuality::Apply(Benchmark.Enabled);
    bTemporarySession=bSmoke || Benchmark.Enabled;
#if PLATFORM_LINUX && !UE_BUILD_SHIPPING
    bTemporarySession|=FParse::Param(FCommandLine::Get(),TEXT("SnazPadTest"));
#endif
#if !UE_BUILD_SHIPPING
    Capture.bStills=FParse::Param(FCommandLine::Get(),TEXT("SnazCapture"));
    Capture.bMovie=FParse::Param(FCommandLine::Get(),TEXT("SnazMovie"));
    if (!bTemporarySession && (Capture.bStills || Capture.bMovie))
    {
        bTemporarySession=true;
        Capture.Scene=0;
    }
#endif
    bShowMouseCursor=true;
    FInputModeGameAndUI Input;
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Input.SetHideCursorDuringCapture(false);
    SetInputMode(Input);
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().SetAllUserFocusToGameViewport();

    Builder=Cast<ASnazPawn>(GetPawn());
    if (!Builder)
    {
        Builder=GetWorld()->SpawnActor<ASnazPawn>();
        if (Builder) Possess(Builder);
    }
    if (!Cast<ASnazHUD>(GetHUD())) ClientSetHUD(ASnazHUD::StaticClass());
    City=GetWorld()->SpawnActor<ASnazCity>();
    if (!Builder || !City || !City->Generate(Builder))
    {
        Toast=TEXT("City assets missing. Run Build.command or Build.bat to prepare Snazzikopia.");
        UE_LOG(LogTemp,Error,TEXT("%s"),*Toast);
        City=nullptr;
        if (bTemporarySession) FPlatformMisc::RequestExit(false);
        return;
    }
    // Purchased materials must be registered before validating saved builds.
    City->AddTickPrerequisiteActor(Builder);
    DateTotal=City->Date.Num();
    Shop.Init(this);
    LoadDate();
    Builder->SetCity(City,!bTemporarySession);
    Street.Init(this);
    Builder->TeleportToSpot(City->FindPlace(TEXT("home"))->Position);
    Builder->SetActorRotation(FRotator(0,135,0));
    Builder->SetOpening(true);
    Builder->bInputEnabled=false;
    SetViewTarget(Builder);
    Refresh();
    bReady=true;
}

void ASnazController::LoadDate()
{
    if (!bTemporarySession && UGameplayStatics::DoesSaveGameExist(SnazTrip::SaveSlot,0))
    {
        if (auto* Saved=Cast<USnazJournal>(UGameplayStatics::LoadGameFromSlot(SnazTrip::SaveSlot,0)))
        {
            for (FName Stamp : Saved->Stamps)
                if (City->FindPlace(Stamp) || City->Attractions.ContainsByPredicate(
                    [Stamp](const FSnazAttraction& A){return A.Id==Stamp;})) Visited.Add(Stamp);
            DateStep=FMath::Clamp(Saved->Step,0,DateTotal);
            bMuted=Saved->bMuted;
            Shop.Restore(Saved->ShopData);
            BestMarathonCentiseconds=FMath::Max(0,Saved->BestMarathonCentiseconds);
            BestGolfStrokes=Saved->BestGolfStrokes>=3?Saved->BestGolfStrokes:0;
        }
    }
    City->Progress=DateStep;
    City->SetMuted(bMuted);
    City->Song(TEXT("music_city"));
}

void ASnazController::SaveDate()
{
    if (bTemporarySession) return;
    auto* Journal=CastChecked<USnazJournal>(UGameplayStatics::CreateSaveGameObject(USnazJournal::StaticClass()));
    Journal->Step=DateStep;
    Journal->ShopData=Shop.Serialize();
    Journal->Stamps=Visited.Array();
    Journal->bMuted=bMuted;
    Journal->BestMarathonCentiseconds=BestMarathonCentiseconds;
    Journal->BestGolfStrokes=BestGolfStrokes;
    if (!UGameplayStatics::SaveGameToSlot(Journal,SnazTrip::SaveSlot,0))
        Notify(TEXT("Couldn't save tonight's itinerary. Check your disk space."));
}

void ASnazController::Notify(const FString& Text)
{
    Toast=Text;
    ToastTime=3.6f;
}

void ASnazController::Stage(FName Id)
{
    if (City->Performing==Id) return;
    City->Performing=Id;
    if (!Id.IsNone())
    {
        const auto* Stop=City->FindPlace(Id);
        Notify(Stop->Name+TEXT("  /  ")+Stop->Act);
        City->Celebrate(Stop->Position);
    }
}

void ASnazController::Refresh()
{
    if (bActivity) return;
    const FVector Feet=Builder->GetActorLocation();
    const FSnazPlace* Closest=nullptr;
    double Dist=1.e12;
    Friends=0;
    for (const auto& P : City->Places)
    {
        if (Visited.Contains(P.Id) && (P.Id==TEXT("bowery") || P.Id==TEXT("magic") || P.Id==TEXT("jim") ||
            P.Id==TEXT("shed") || P.Id==TEXT("picnic") || P.Id==TEXT("firehouse"))) ++Friends;
        const double Range=FVector::Dist2D(Feet,P.Position);
        if (Range<Dist) { Closest=&P; Dist=Range; }
    }
    if (!Closest) return;
    District=Closest->Name;
    if (FMath::Abs(Feet.X+5500.)<=800. && FMath::Abs(Feet.Y+2800.)<=900.)
        District=TEXT("Gymkhana");
    Nearby=(Dist<=300. && Feet.Z<245.)?Closest->Id:NAME_None;
    Prompt=Nearby.IsNone()?FString():SnazTrip::Invitation(Nearby,DateStep);
    NearbyAttraction=INDEX_NONE;
    if (Feet.Y>7800.)
    {
        double RangeToRide=FMath::Min(221.,Dist);
        for (int32 I=0; I<City->Attractions.Num(); ++I)
        {
            const auto& A=City->Attractions[I];
            const double ToEntry=FVector::Dist2D(Feet,A.Position);
            if (Feet.Z<245. && ToEntry<RangeToRide)
            {
                RangeToRide=ToEntry;
                NearbyAttraction=I;
                Nearby=NAME_None;
                District=TEXT("Luna Park");
                Prompt=FString(A.Kind==TEXT("ride")?TEXT("Ride  "):A.Kind==TEXT("game")?TEXT("Play  "):TEXT("Visit  "))+A.Name;
            }
        }
    }
    if (Home.Active() || (Nearby==TEXT("lot") && DateStep==DateTotal)) Prompt.Reset();
    if (DateStep>5 && SnazTrip::CanPet(*this)) Prompt=TEXT("Pet Ada’s head");
    const FString Counter=Shop.Prompt();
    if (!Counter.IsEmpty()) Prompt=Counter;
    if (!Closest->Act.IsEmpty() && Dist<635.) Stage(Closest->Id);
    else Stage(NAME_None);
    if (!City->Performing.IsNone())
        City->Song(FName(*FString::Printf(TEXT("music_%s"),*City->Performing.ToString().ToLower())));
    else if ((Feet.Y>=0. && Feet.X<-3480.) || Feet.Y>7800.) City->Song(TEXT("music_coney"));
    else if ((Closest->Id==TEXT("brandy") || Closest->Id==TEXT("magic") || Closest->Id==TEXT("picnic")) && Dist<680.)
        City->Song(TEXT("music_date"));
    else if ((Closest->Id==TEXT("home") || Closest->Id==TEXT("lot")) && DateStep>=DateTotal-1) City->Song(TEXT("music_finale"));
    else City->Song(TEXT("music_city"));
    bGoal=DateStep<DateTotal;
    if (bGoal)
    {
        Objective=City->Tasks[DateStep];
        Goal=City->FindPlace(City->Date[DateStep])->Position;
        if (DateStep==DateTotal-2)
        {
            const int32 Built=Builder->CountNear(Goal,900.);
            if (Built>=2) Objective=TEXT("Talk to the cats in Tribeca.");
            else if (FVector::Dist2D(Goal,Feet)<=900.)
                Objective=FString::Printf(TEXT("Build by the cats   %d / 2   ·   %s for pieces"),Built,bGamepad?TEXT("Y"):TEXT("Tab"));
            else Objective=TEXT("Back to Tribeca. Build two pieces by the cats.");
        }
    }
    else if (Home.CanJoin(*this) || Home.Active()) Objective=TEXT("Our place in the East Village.");
    else Objective=TEXT("Merry Christmas, Jess. The city is yours.");
}

void ASnazController::Talk(FName Id)
{
    if (Id.IsNone() || !City->FindPlace(Id)) return;
    Conversation=Id;
    FName ScriptId=Id;
    if (Id==TEXT("home") && DateStep==DateTotal-2)
        ScriptId=Builder->CountNear(City->FindPlace(Id)->Position,900.)>=2?TEXT("finale"):TEXT("waiting");
    else if (Id==TEXT("home") && DateStep>0)
        ScriptId=DateStep==DateTotal?TEXT("finale"):TEXT("again");
    if (Id==TEXT("lot"))
    {
        if (DateStep<DateTotal-1) ScriptId=TEXT("lotEarly");
        else if (DateStep==DateTotal) ScriptId=TEXT("lotAgain");
    }
    if (Id==TEXT("golf") && DateStep<8) ScriptId=TEXT("golfEarly");
    if (Id==TEXT("coney") && DateStep<5) ScriptId=TEXT("coneyEarly");
    if (!City->Script.Contains(ScriptId)) return;
    AfterTalk=ScriptId;
    if (ScriptId==TEXT("home") || ScriptId==TEXT("again")) City->Sound(TEXT("cat"));
    if (ScriptId==TEXT("coney")) City->Sound(TEXT("dog"));
    if (ScriptId==TEXT("golf")) City->Sound(TEXT("snake"));
    if (ScriptId==TEXT("finale") || ScriptId==TEXT("lot")) City->Song(TEXT("music_finale"));
    Lines=City->Script.FindChecked(ScriptId);
    Builder->CancelMove();
    City->Talking=Id==TEXT("lot") ? NAME_None : Id;
    bVoice=City->HasSong(SnazTrip::Recording(Id)) && !bMuted;
    Screen=TEXT("Talk");
    LineIndex=0;
    Advance();
}

void ASnazController::Advance()
{
    if (bListening) City->Narrate(NAME_None);
    bListening=false;
    if (LineIndex<Lines.Num())
    {
        Lines[LineIndex++].Split(TEXT("|"),&Speaker,&Line);
        // Let her run up in the wide shot. Cut in on the crooked smile
        // when Snazzica spots the tooth, then return to the two of them.
        City->bAdaPortrait=AfterTalk==TEXT("coney") && LineIndex>=2 && LineIndex<=3;
        bShowCups=AfterTalk==TEXT("finale") && LineIndex>=3 && LineIndex<=6;
        return;
    }
    const FName Id=Conversation;
    City->bAdaPortrait=bShowCups=false;
    City->Narrate(NAME_None);
    City->Talking=NAME_None;
    bVoice=bListening=false;
    if (!Visited.Contains(Id) && Battle.Begin(this,Id)) return;
    FinishEncounter(Id);
}

void ASnazController::FinishEncounter(FName Id)
{
    Screen=TEXT("Play");
    Shop.Reward(FSnazBattle::IsFriend(Id) && !Visited.Contains(Id) ? 20 : 10);
    Visited.Add(Id);
    if (City->Date.IsValidIndex(DateStep) && Id==City->Date[DateStep] && AfterTalk!=TEXT("waiting"))
    {
        City->Progress=++DateStep;
        City->Celebrate(Builder->GetActorLocation());
        City->Sound(TEXT("cheer"));
        if (DateStep==DateTotal-2)
        {
            Builder->Select(TEXT("gift"));
            bEraser=false;
        }
    }
    SaveDate();
    if (AfterTalk==TEXT("waiting")) Screen=TEXT("Catalog");
    if (AfterTalk==TEXT("lot") || AfterTalk==TEXT("lotAgain"))
    {
        Builder->Select(TEXT("brick"));
        bEraser=false;
        Toast.Reset();
        City->Celebrate(Builder->GetActorLocation());
    }
    if (AfterTalk==TEXT("finale"))
    {
        Builder->SetBuilding(false);
        City->Celebrate(Builder->GetActorLocation());
        Notify(TEXT("Two of Cups    /    Two keys to the East Village"));
    }
    if (Id==TEXT("marathon") || Id==TEXT("golf"))
    {
        Stage(NAME_None);
        Prompt.Reset();
        City->Song(Id==TEXT("golf")?TEXT("music_golf"):TEXT("music_marathon"));
        Games.Start(Id,this);
    }
    else if (Id==TEXT("luna")) Screen=TEXT("Park");
    else if (Id==TEXT("cyclone") || Id==TEXT("sideshow")) Park.Start(this,Id);
    Refresh();
}

void ASnazController::UpdateVoice(float Dt)
{
    const bool bPlaying=City->Narrating();
    if (Screen==TEXT("Talk") && bPlaying)
    {
        VoiceTime=bListening?VoiceTime+Dt:0.f;
        if (const auto* Subtitles=City->Captions.Find(Conversation))
        {
            Speaker=TEXT("Rob   /   Original recording");
            for (const auto& Caption : *Subtitles)
            {
                if (Caption.Start>VoiceTime) break;
                Line=Caption.Text;
            }
        }
    }
    else if (Screen==TEXT("Talk") && bListening && Lines.IsValidIndex(LineIndex-1))
    {
        Lines[LineIndex-1].Split(TEXT("|"),&Speaker,&Line);
    }
    bListening=bPlaying;
}

void ASnazController::CompleteActivity(FName Id,const FString& Result)
{
    Visited.Add(Id);
    Shop.Reward(10);
    Notify(Result);
    Refresh();
    SaveDate();
}

void ASnazController::Action(FName Id,int32 Value)
{
    if (!bReady) return;
    if (Id==TEXT("Quit"))
    {
        Builder->SaveIfDirty();
        SaveDate();
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if (Screen==TEXT("Battle"))
    {
        Battle.Action(Id);
        return;
    }
    if (Id==TEXT("SkipIntro") && Screen==TEXT("Title"))
    {
        Builder->IntroTime=SnazIntro::Duration;
        bIntroPlaying=false;
        return;
    }
    if (Street.OnBus())
    {
        if (Id==TEXT("StreetUse") || Id==TEXT("Stop")) Street.Action(TEXT("Stop"),0);
        return;
    }
    if (Id==TEXT("Join"))
    {
        if (Home.Active()) Home.Leave(*this);
        else Home.Join(*this);
        return;
    }
    if (Home.Active() && (Id==TEXT("Bus") || Id==TEXT("Travel") || Id==TEXT("ReplayDate") ||
        Id==TEXT("Shop") || Id==TEXT("ShopTravel") || Id==TEXT("ShopRide") ||
        Id==TEXT("Attraction") || Id==TEXT("Board") || Id==TEXT("Sideshow")))
        Home.Leave(*this);
    if (Home.Active() && Id==TEXT("Talk")) return;
    if (Street.Action(Id,Value) || Shop.Action(Id,Value)) return;
    if (Id==TEXT("Help"))
    {
        ReturnTo=Screen;
        Screen=TEXT("Help");
        return;
    }
    if (Id==TEXT("Sound"))
    {
        bMuted=!bMuted;
        City->SetMuted(bMuted);
        SaveDate();
        return;
    }
    if (Id==TEXT("Close"))
    {
        if (Screen==TEXT("Talk"))
        {
            City->Talking=NAME_None;
            City->Narrate(NAME_None);
            City->bAdaPortrait=bShowCups=bListening=false;
        }
        Screen=Screen==TEXT("Help")?ReturnTo:FName(TEXT("Play"));
        return;
    }
    if (Id==TEXT("ReplayDate"))
    {
        if (DateStep!=DateTotal || bActivity || Screen!=TEXT("Help")) return;
        City->Progress=DateStep=0;
        City->Talking=NAME_None;
        City->bOpening=false;
        Builder->SetOpening(false);
        Builder->SetBuilding(false);
        Builder->TeleportToSpot(City->FindPlace(TEXT("home"))->Position);
        Builder->SetActorRotation(FRotator(0,135,0));
        bEraser=false;
        SaveDate();
        Refresh();
        Talk(TEXT("home"));
        return;
    }
    if (Id==TEXT("Start"))
    {
        bIntroPlaying=false;
        Screen=TEXT("Play");
        City->bOpening=false;
        Builder->SetOpening(false);
        City->Song(TEXT("music_city"));
        if (DateStep==0) Talk(TEXT("home"));
        return;
    }
    if (Id==TEXT("Next")) { Advance(); return; }
    if (Id==TEXT("Voice"))
    {
        if (bVoice)
        {
            City->Narrate(City->Narrating()?NAME_None:Conversation);
            UpdateVoice(0.f);
        }
        return;
    }
    if (Id==TEXT("Encore")) { City->Encore(); return; }
    if (Id==TEXT("Stop")) { if (Park.Active()) Park.Stop(); else Games.Stop(); Refresh(); return; }
    if (Id==TEXT("View")) { Park.View(); return; }
    if (Id==TEXT("Turn")) { if (!Games.IsGolf()) Builder->RotateView(Value); return; }
    if (Id==TEXT("Zoom")) { if (!Games.IsGolf()) Builder->Zoom(Value); return; }
    if (bActivity) return;

    if (Id==TEXT("Map") || Id==TEXT("Catalog") || Id==TEXT("Dex") || Id==TEXT("Park")) Screen=Id;
    else if (Id==TEXT("Attraction") && City->Attractions.IsValidIndex(Value))
        Park.Start(this,City->Attractions[Value].Kind,Value);
    else if (Id==TEXT("Board") || Id==TEXT("Sideshow"))
    {
        const FName Where=Id==TEXT("Board")?FName(TEXT("cyclone")):FName(TEXT("sideshow"));
        Builder->SetBuilding(false);
        Builder->TeleportToSpot(City->FindPlace(Where)->Position);
        Screen=TEXT("Play");
        Refresh();
        Talk(Where);
    }
    else if (Id==TEXT("Rematch") && Screen==TEXT("Dex") && City->Places.IsValidIndex(Value))
    {
        const FName Stop=City->Places[Value].Id;
        if (!Visited.Contains(Stop) || !FSnazBattle::IsFriend(Stop)) return;
        Action(TEXT("Travel"),Value);
        Battle.Begin(this,Stop);
    }
    else if (Id==TEXT("Travel") && City->Places.IsValidIndex(Value))
    {
        Builder->SetBuilding(false);
        Builder->TeleportToSpot(City->Places[Value].Position);
        Screen=TEXT("Play");
        Refresh();
    }
    // Enter still opens Ada's first conversation so the date can move on.
    else if ((Id==TEXT("PetAda") || (Id==TEXT("Talk") && DateStep>5)) && SnazTrip::CanPet(*this))
    {
        Builder->CancelMove();
        City->PetAda();
        Refresh();
    }
    else if (Id==TEXT("Talk"))
    {
        if (NearbyAttraction!=INDEX_NONE) Action(TEXT("Attraction"),NearbyAttraction);
        else Talk(Nearby);
    }
    else if (Id==TEXT("Build"))
    {
        bEraser=false;
        Builder->SetBuilding(!Builder->bBuilding);
    }
    else if (Id==TEXT("Fly")) Builder->ToggleFlight();
    else if (Id==TEXT("Select") && City->Blocks.IsValidIndex(Value))
    {
        Builder->Select(City->Blocks[Value].Id);
        bEraser=false;
        Screen=TEXT("Play");
    }
    else if (Id==TEXT("Rotate")) Builder->RotateBlock();
    else if (Id==TEXT("Erase")) bEraser=!bEraser;
    else if (Id==TEXT("Undo")) Builder->Undo();
    else if (Id==TEXT("Redo")) Builder->Redo();
    else if (Id==TEXT("Save"))
    {
        if (bTemporarySession) Notify(TEXT("Demo session    /    Saving is off"));
        else { Builder->Save(); SaveDate(); }
    }
}

void ASnazController::HandleInput()
{
    auto Press=[this](FKey Key){ return WasInputKeyJustPressed(Key); };
    auto Down=[this](FKey Key){ return IsInputKeyDown(Key); };
    ASnazHUD* Panel=Cast<ASnazHUD>(GetHUD());
    float X=0.f, Y=0.f;
    const bool bCursor=GetMousePosition(X,Y);
    Builder->bOverHUD=!bCursor || !Panel || Panel->BlocksWorld(X,Y);
    const bool bClick=Press(EKeys::LeftMouseButton) && bCursor;
    if (bIntroPlaying && Screen==TEXT("Title"))
    {
        if (bClick || Press(EKeys::Enter) || Press(EKeys::SpaceBar) || Press(EKeys::Escape))
            Action(TEXT("SkipIntro"));
        return;
    }
    if (bClick && Panel && Panel->Click(X,Y)) return;
    if (Street.OnBus())
    {
        if (Press(EKeys::G) || Press(EKeys::Escape) || Press(EKeys::V)) Action(TEXT("Stop"));
        return;
    }
    if (Screen==TEXT("Bus"))
    {
        if (Press(EKeys::Escape) || Press(EKeys::V)) Action(TEXT("Close"));
        const FKey Stops[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        for (int32 I=0; I<8; ++I)
            if (Press(Stops[I])) { Action(TEXT("BusRide"),I); break; }
        return;
    }
    if (Screen==TEXT("Map") && Press(EKeys::V)) { Action(TEXT("Bus")); return; }
    if (Screen==TEXT("Battle"))
    {
        if (Press(EKeys::Escape)) Action(TEXT("Close"));
        else if (Press(EKeys::LeftShift)||Press(EKeys::RightShift)||Press(EKeys::D)) Action(TEXT("BattleDodge"));
        else if (bClick||Press(EKeys::Enter)||Press(EKeys::SpaceBar)) Action(TEXT("BattleHit"));
        return;
    }
    if (Screen==TEXT("Shop"))
    {
        if (Press(EKeys::Escape)||Press(EKeys::T)) Action(TEXT("Close"));
        else if (Press(EKeys::Q)||Press(EKeys::E))
            Action(TEXT("ShopTravel"),(Shop.Station()+(Press(EKeys::E)?1:2))%3);
        else if (Press(EKeys::One)) Action(TEXT("ShopItem"),0);
        else if (Press(EKeys::Two)) Action(TEXT("ShopItem"),1);
        else if (Press(EKeys::Three)) Action(TEXT("ShopItem"),2);
        return;
    }
    if (Press(EKeys::Escape))
    {
        if (Screen==TEXT("Title")) Action(TEXT("Help"));
        else if (Screen!=TEXT("Play")) Action(TEXT("Close"));
        else if (bActivity) Action(TEXT("Stop"));
        else if (Builder->bBuilding) Action(TEXT("Build"));
        else Action(TEXT("Help"));
        return;
    }
    if (Screen==TEXT("Title"))
    {
        if (Press(EKeys::Enter) || Press(EKeys::SpaceBar)) Action(TEXT("Start"));
        else if (Press(EKeys::H)) Action(TEXT("Help"));
        return;
    }
    if (Screen==TEXT("Talk"))
    {
        if (Press(EKeys::Enter) || Press(EKeys::SpaceBar)) Action(TEXT("Next"));
        else if (Press(EKeys::V)) Action(TEXT("Voice"));
        return;
    }
    if (Screen!=TEXT("Play"))
    {
        if ((Screen==TEXT("Park") && Press(EKeys::L)) || (Screen==TEXT("Map") && Press(EKeys::M)) || (Screen==TEXT("Catalog") && Press(EKeys::Tab)) ||
            (Screen==TEXT("Help") && Press(EKeys::H)) || (Screen==TEXT("Dex") && Press(EKeys::J))) Action(TEXT("Close"));
        return;
    }
    if (Press(EKeys::H)) { Action(TEXT("Help")); return; }
    if (Park.Active())
    {
        if (Press(EKeys::C)) Park.View();
        else if ((bClick && !Builder->bOverHUD) || Press(EKeys::SpaceBar)) Park.Click();
        return;
    }
    if (Games.IsGolf())
    {
        if (bClick && !Builder->bOverHUD) Games.Click();
        return;
    }
    if (Press(EKeys::Q)) Action(TEXT("Turn"),-1);
    if (Press(EKeys::E)) Action(TEXT("Turn"),1);
    if (Press(EKeys::MouseScrollUp)) Action(TEXT("Zoom"),1);
    if (Press(EKeys::MouseScrollDown)) Action(TEXT("Zoom"),-1);
    if (!bActivity)
    {
        if (!Builder->bDriving && Press(EKeys::Enter)) { Action(TEXT("Talk")); return; }
        const bool bPetKey=Press(EKeys::P);
        if (!Builder->bDriving && (bPetKey || (bClick && !Builder->bOverHUD)) && SnazTrip::CanPet(*this) &&
            (bPetKey || SnazTrip::OverAda(*this,X,Y)))
        {
            Action(TEXT("PetAda"));
            return;
        }
        if (Press(EKeys::G) && !Builder->bBuilding && !Home.Active()) { Action(TEXT("StreetUse")); return; }
        if (Press(EKeys::V) && !Home.Active()) { Action(TEXT("Bus")); return; }
        if (Press(EKeys::T)) { Action(TEXT("Shop")); return; }
        if (Press(EKeys::K)) { Action(TEXT("ShopRide")); return; }
        if (Press(EKeys::Tab)) { Action(TEXT("Catalog")); return; }
        if (Press(EKeys::M)) { Action(TEXT("Map")); return; }
        if (Press(EKeys::J)) { Action(TEXT("Dex")); return; }
        if (Press(EKeys::L)) { Action(TEXT("Park")); return; }
        if (Press(EKeys::N)) Action(TEXT("Encore"));
        if (Press(EKeys::B)) Action(TEXT("Build"));
        if (Press(EKeys::R)) Action(TEXT("Rotate"));
        if (Press(EKeys::F)) Action(TEXT("Fly"));
        if (Press(EKeys::Z)) Action(Down(EKeys::LeftShift)?TEXT("Redo"):TEXT("Undo"));
        if (Press(EKeys::Y)) Action(TEXT("Redo"));
        const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for (int32 I=0; I<9; ++I) if (Press(Slots[I])) Action(TEXT("Select"),I);
    }
    Builder->bHandbrake=Builder->bDriving && Down(EKeys::SpaceBar);
    Builder->SetMoveInput(FVector2D(Down(EKeys::D)-Down(EKeys::A),Down(EKeys::W)-Down(EKeys::S)),
        Down(EKeys::SpaceBar)-(Down(EKeys::LeftControl)||Down(EKeys::RightControl)),
        Down(EKeys::LeftShift)||Down(EKeys::RightShift));
    if (Press(EKeys::SpaceBar)) Builder->Jump();
    if (Builder->bOverHUD) return;
    if (Builder->bBuilding)
    {
        if (Press(EKeys::RightMouseButton) || (bClick && bEraser)) Builder->Erase();
        else if (bClick) Builder->Place();
    }
    else if (bClick)
    {
        const FVector Spot=Builder->CursorGround();
        const FSnazPlace* P=City->FindPlace(Nearby);
        if (!Builder->bDriving && !bActivity && City->Attractions.IsValidIndex(NearbyAttraction) &&
            FVector::Dist2D(Spot,City->Attractions[NearbyAttraction].Position)<167.)
            Action(TEXT("Attraction"),NearbyAttraction);
        else if (!Builder->bDriving && !bActivity && !Home.Active() && P && FVector::Dist2D(Spot,P->Position)<167.) Talk(Nearby);
        else Builder->MoveTo(Spot);
    }
}

bool ASnazController::RunSmokeCheck()
{
    Shop.Tick(.01f);
    // Exercise the real controller on a temporary, unsaved copy of the city.
    if (!Cast<ASnazHUD>(GetHUD()) || GetPawn()!=Builder || GetViewTarget()!=Builder ||
        !Builder->Camera || !Builder->Camera->IsActive() || City->Blocks.Num()<84 ||
        City->Places.Num()<20 || City->Race.Num()<19 || City->Attractions.Num()!=61 ||
        City->Track.Num()<1000 || City->Arc.Num()!=City->Track.Num()+1 ||
        FMath::Abs(City->Arc.Last()-80467.2)>10. || !City->IsLand(Builder->GetActorLocation()))
        return false;
    for (const TCHAR* Id : {TEXT("bowery"),TEXT("magic"),TEXT("jim"),TEXT("shed"),TEXT("picnic"),TEXT("firehouse")})
        if (!City->HasSong(SnazTrip::Recording(Id))) return false;

    auto Arrive=[&](FName Id)
    {
        const int32 Spot=City->Places.IndexOfByPredicate([Id](const FSnazPlace& Place){return Place.Id==Id;});
        if (Spot==INDEX_NONE) return false;
        Action(TEXT("Travel"),Spot);
        if (Nearby!=Id) return false;
        Action(TEXT("Talk"));
        return Screen==TEXT("Talk") && !Line.IsEmpty();
    };
    auto FinishLines=[&]()
    {
        for (int32 I=0; I<64 && Screen==TEXT("Talk"); ++I) Action(TEXT("Next"));
        if (Screen==TEXT("Battle")) Battle.AutoFinish();
        return Screen!=TEXT("Talk") && Screen!=TEXT("Battle");
    };
    // Leave the live trio clear at the right. Only the menu and paper
    // should accept a click after the cinematic has finished.
    auto* Panel=Cast<ASnazHUD>(GetHUD());
    if (!Panel || Panel->TicketScale<=0.f || !Panel->Artwork(TEXT("TwoTickets.png")) ||
        !Panel->Artwork(TEXT("LoveNote.png"))) return false;
    const auto OnCard=[&](float X,float Y)
    {
        return Panel->TicketOrigin+FVector2D(X,Y)*Panel->TicketScale;
    };
    int32 ViewWidth=0, ViewHeight=0;
    GetViewportSize(ViewWidth,ViewHeight);
    if (Panel->TicketOrigin.X<=0 || Panel->TicketOrigin.Y<=0 ||
        OnCard(1280,720).X>ViewWidth*.55 || OnCard(1280,720).Y>ViewHeight*.84 ||
        Panel->FindControl(ViewWidth*.75f,ViewHeight*.5f)) return false;
    const auto HelpPoint=OnCard(302,481), StartPoint=OnCard(302,407), Invitation=OnCard(1010,536);
    const auto* HelpControl=Panel->FindControl(HelpPoint.X,HelpPoint.Y);
    const auto* StartControl=Panel->FindControl(StartPoint.X,StartPoint.Y);
    if (!HelpControl || HelpControl->Action!=TEXT("Help") || !StartControl ||
        StartControl->Action!=TEXT("Start") || Panel->FindControl(Invitation.X,Invitation.Y)!=StartControl ||
        Panel->FindControl(OnCard(1214,475).X,OnCard(1214,475).Y)!=StartControl ||
        !Panel->Click(Invitation.X,Invitation.Y)) return false;
    if (AfterTalk!=TEXT("home") || !FinishLines() || DateStep!=1) return false;
    if (!Arrive(TEXT("coney")) || AfterTalk!=TEXT("coneyEarly")) return false;
    Action(TEXT("Close"));
    if (!Arrive(TEXT("golf")) || AfterTalk!=TEXT("golfEarly")) return false;
    Action(TEXT("Close"));
    if (!Arrive(TEXT("marathon")) || !FinishLines() || !bActivity) return false;
    Action(TEXT("Stop"));
    for (const TCHAR* Stop : {TEXT("cyclone"),TEXT("sideshow")})
    {
        if (!Arrive(Stop) || !FinishLines() || !Park.Active()) return false;
        Park.Tick(.1f);
        Action(TEXT("View"));
        Park.Tick(.1f);
        Action(TEXT("Stop"));
        if (bActivity || City->bOnRide || City->ShowTime>=0.f || Nearby!=Stop) return false;
    }
    if (!Arrive(TEXT("luna")) || !FinishLines() || Screen!=TEXT("Park")) return false;
    for (int32 Slot : {0,36,51,60})
    {
        Action(TEXT("Attraction"),Slot);
        if (!Park.Active()) return false;
        Park.Tick(.1f);
        Action(TEXT("Stop"));
        if (bActivity || NearbyAttraction!=Slot) return false;
    }

    for (int32 I=1; I<DateTotal-2; ++I)
    {
        const FName Id=City->Date[I];
        if (!Arrive(Id) || AfterTalk!=Id) return false;
        if (Id==TEXT("coney"))
        {
            if (City->bAdaPortrait) return false;
            Action(TEXT("Next"));
            if (!City->bAdaPortrait || Speaker!=TEXT("Snazzica")) return false;
            Action(TEXT("Next"));
            if (!City->bAdaPortrait || Speaker!=TEXT("Ada")) return false;
        }
        if (!FinishLines() || DateStep!=I+1 || City->bAdaPortrait) return false;
        if (Id==TEXT("golf"))
        {
            if (!bActivity || !Games.IsGolf()) return false;
            Action(TEXT("Stop"));
        }
    }
    if (!Arrive(TEXT("home")) || AfterTalk!=TEXT("waiting") || !FinishLines() ||
        Screen!=TEXT("Catalog") || DateStep!=DateTotal-2 || Friends!=6) return false;
    Action(TEXT("Close"));
    FSnazPiece Heart;
    Heart.Id=TEXT("kit_heart");
    Heart.Cell=FIntVector(-4,0,0);
    const auto* Kit=City->FindBlock(Heart.Id);
    if (!Kit || !Builder->PlaceAt(Heart) || Builder->Count!=Kit->Members.Num()) return false;
    if (Builder->PlaceAt(Heart)) return false;
    Builder->Undo();
    if (Builder->Count!=0) return false;
    Builder->Redo();
    if (!Arrive(TEXT("home")) || AfterTalk!=TEXT("finale") || bShowCups) return false;
    Action(TEXT("Next"));
    Action(TEXT("Next"));
    if (!bShowCups || !FinishLines() || bShowCups || DateStep!=DateTotal-1) return false;
    if (!Arrive(TEXT("lot")) || AfterTalk!=TEXT("lot") || !FinishLines() || DateStep!=DateTotal) return false;
    if (!Home.CanJoin(*this) || Builder->CountLot(Home.Min(),Home.Max())!=0) return false;
    // Inject two independent device IDs at the Unreal viewport boundary.
    auto* Pads=USnazViewportClient::Get(this);
    if (!Pads) return false;
    const auto First=FInputDeviceId::CreateFromInternalId(906);
    const auto Second=FInputDeviceId::CreateFromInternalId(907);
    auto Tap=[Pads](FInputDeviceId Device,FKey Key)
    {
        Pads->InputKey(FInputKeyEventArgs(Pads->Viewport,Device,Key,IE_Pressed));
        Pads->InputKey(FInputKeyEventArgs(Pads->Viewport,Device,Key,IE_Released));
    };
    Pads->SetKeyboardHost(false);
    Tap(First,EKeys::Gamepad_FaceButton_Bottom);
    Tap(Second,EKeys::Gamepad_Special_Right);
    const auto Joined=Pads->PollGuest();
    if (!Joined.bJoin || !Joined.bConnected || Joined.Press(EKeys::Gamepad_Special_Right)) return false;
    bGamepad=true;
    Action(TEXT("Join"));
    if (!Home.Active() || !Builder->bBuilding || !bGamepad) return false;
    Home.Tick(*this,.016f,true,&Joined);
    const FVector HostFeet=Builder->GetActorLocation(), GuestFeet=Home.Feet;
    const FVector2D AimBefore=Home.Cursor;
    const FName PieceBefore=Builder->Selected;
    Pads->InputAxis(Pads->Viewport,Second,EKeys::Gamepad_LeftX,.75f,.016f,1,true);
    Pads->InputAxis(Pads->Viewport,Second,EKeys::Gamepad_RightX,-.75f,.016f,1,true);
    Tap(Second,EKeys::Gamepad_FaceButton_Left);
    const auto Moving=Pads->PollGuest();
    Home.Tick(*this,.016f,true,&Moving);
    if (Moving.bJoin || !Moving.bConnected || Home.Feet.Equals(GuestFeet) || Home.Cursor.X>=AimBefore.X ||
        !Builder->GetActorLocation().Equals(HostFeet) || Home.Turn!=1 || PieceBefore!=Builder->Selected ||
        Pads->PollGuest().Press(EKeys::Gamepad_FaceButton_Left)) return false;
    // Player one's brick and Rob's oak share a single undo and save history.
    FSnazPiece Tile;
    Tile.Id=TEXT("brick");
    Tile.Cell=FIntVector(12,38,0);
    if (!Builder->PlaceAt(Tile) || Builder->PlaceAt(Tile)) return false;
    Tile.Id=City->Blocks[Home.Index].Id;
    Tile.Cell=FIntVector(13,38,0);
    if (!Builder->InLot(Tile,Home.Min(),Home.Max()) || !Builder->PlaceAt(Tile,true) ||
        !Builder->GuestErase(Tile.Cell) || Builder->CountLot(Home.Min(),Home.Max())!=1) return false;
    Builder->Undo();
    if (Builder->CountLot(Home.Min(),Home.Max())!=2) return false;
    Builder->Undo();
    Builder->Undo();
    if (Builder->CountLot(Home.Min(),Home.Max())!=0 || Builder->Count!=Kit->Members.Num()) return false;
    Tap(Second,EKeys::Gamepad_Special_Right);
    const auto Departing=Pads->PollGuest();
    Home.Tick(*this,.016f,true,&Departing);
    if (Home.Active() || Pads->PollGuest().bConnected) return false;
    bGamepad=false;
    Pads->SetKeyboardHost(true);
    Tap(First,EKeys::Gamepad_Special_Right);
    if (!Pads->PollGuest().bJoin) return false;
    Pads->ReleaseGuest();
    Pads->SetKeyboardHost(false);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia two-device and keyboard handoff passed"));
    const int32 BeforeRematch=Shop.Credits();
    const int32 Bowery=City->Places.IndexOfByPredicate([](const FSnazPlace& Spot){return Spot.Id==TEXT("bowery");});
    Action(TEXT("Dex"));
    Action(TEXT("Rematch"),Bowery);
    if (Screen!=TEXT("Battle")) return false;
    Battle.AutoFinish();
    if (Screen!=TEXT("Play") || Friends!=6 || DateStep!=DateTotal || Shop.Credits()!=BeforeRematch) return false;
    const int32 PieceCount=Kit->Members.Num();
    const int32 StartingCredits=Shop.Credits();
    for (int32 Station=0;Station<3;++Station)
    {
        Action(TEXT("ShopTravel"),Station);
        if (Screen!=TEXT("Shop") || Shop.Station()!=Station) return false;
        Action(TEXT("ShopItem"),0);
        if (!Shop.Owned(Station,0) || Screen!=TEXT("Play")) return false;
    }
    if (Shop.Credits()!=StartingCredits-60 || !City->FindBlock(TEXT("shop_metro")) ||
        Shop.Outfit()!=0 || Shop.Kart()!=0 || !Shop.IsDriving() || !Builder->bDriving) return false;
    Action(TEXT("ShopRide"));
    if (Shop.IsDriving() || Builder->bDriving || Street.Heat()!=0) return false;

    // A legal kart and a bus are heat-free. Cross two bridges, then use G
    // on a parked car and wait out a single star without touching the saves.
    Builder->TeleportToSpot(Street.BusPosition(0));
    Street.Tick(.016f);
    Action(TEXT("Map"));
    Action(TEXT("Bus"));
    if (Screen!=TEXT("Bus") || Street.BusStop()!=0) return false;
    Action(TEXT("BusRide"),2);
    if (!Street.OnBus() || !Builder->bEnclosed || Builder->bDriving) return false;
    Action(TEXT("Fly"));
    if (Builder->bFlying) return false;
    for (int32 I=0;I<160 && Street.OnBus();++I) Street.Tick(.1f);
    if (Street.OnBus() || Builder->bEnclosed || Street.Heat()!=0 ||
        FVector::Dist2D(Street.BusPosition(2),Builder->GetActorLocation())>100.) return false;
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia M14 passed"));
    Builder->TeleportToSpot(Street.NearestCar());
    Street.Tick(.02f);
    Action(TEXT("StreetUse"));
    if (!Street.Stolen() || !Builder->bDriving || Street.Heat()!=1) return false;
    // Check the same envelope used by the stolen car's collision sweep.
    // An empty lot is safe. A player-built ceiling at 150 cm is too low
    // to get out, even though a hatchback roof would clear it.
    const FVector Bay(1200,3800,0);
    Tile.Id=TEXT("brick");
    Tile.Cell=FIntVector(12,38,3);
    if (!Builder->PetCanStand(Bay) || !Builder->PlaceAt(Tile) || Builder->PetCanStand(Bay)) return false;
    Builder->Undo();
    if (!Builder->PetCanStand(Bay)) return false;
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia driver headroom passed"));
    Action(TEXT("StreetUse"));
    if (Builder->bDriving || Street.Stolen() || Builder->bEnclosed) return false;
    for (int32 I=0;I<60;++I) Street.Tick(.1f);
    if (Street.Heat()!=0 || Shop.Kart()!=0 || Shop.Credits()!=StartingCredits-60 || DateStep!=DateTotal) return false;
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia street car and heat passed"));
    Action(TEXT("Help"));
    Action(TEXT("ReplayDate"));
    return Screen==TEXT("Talk") && DateStep==0 && Builder->Count==PieceCount && Friends==6;
}

void ASnazController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!bReady) return;
    if (bSmoke)
    {
        if (++SmokeFrames==45) Action(TEXT("SkipIntro"));
        if (SmokeFrames==60)
        {
            const bool bOK=RunSmokeCheck();
            if (bOK)
            {
                UE_LOG(LogTemp,Display,TEXT("Snazzikopia startup check passed"));
                FFileHelper::SaveStringToFile(TEXT("passed"),*(FPaths::ProjectSavedDir()/TEXT("SnazSmoke.ok")));
            }
            else UE_LOG(LogTemp,Error,TEXT("Snazzikopia startup check failed"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    bIntroPlaying=Screen==TEXT("Title") && Builder->IntroTime<SnazIntro::Duration;
    Street.Tick(DeltaSeconds);
    Shop.Tick(DeltaSeconds);
    if (Benchmark.Enabled)
    {
        Benchmark.Tick(*this);
        if (Screen==TEXT("Play")) Refresh();
        return;
    }
    TickStreetSound(DeltaSeconds);
    if (!Toast.IsEmpty() && (ToastTime-=DeltaSeconds)<=0.f) Toast.Reset();
    UpdateVoice(DeltaSeconds);
    if (Screen==TEXT("Play")) Refresh();
#if !UE_BUILD_SHIPPING
    if (Capture.Scene!=INDEX_NONE)
    {
        TickCapture(DeltaSeconds);
        Home.Tick(*this,DeltaSeconds,false);
    }
    else
#endif
    {
        auto* Pads=USnazViewportClient::Get(this);
        const auto Guest=Pads ? Pads->PollGuest() : FSnazGuestPad{};
        const bool bWasActive=Home.Active();
        if (Guest.bLost && bWasActive)
        {
            Home.Leave(*this);
            Notify(TEXT("P2 disconnected    /    Press Menu to rejoin"));
        }
        else if (!bWasActive && (Guest.bJoin || WasInputKeyJustPressed(EKeys::U)))
        {
            if (!Street.OnBus() && !Street.Stolen() && Home.CanJoin(*this))
            {
                Action(TEXT("Join"));
                Home.bKeys=!Guest.bJoin;
            }
            if (!Home.Active() && Pads) Pads->ReleaseGuest();
        }
        // Only P1's device and desktop input reach PlayerInput. Both builders
        // get a turn every frame, with P2 resolving against P1's latest edits.
        if (!HandleGamepad(DeltaSeconds)) HandleInput();
        if (bWasActive && Home.Active()) Home.Tick(*this,DeltaSeconds,true,&Guest);
        if (Pads) Pads->SetKeyboardHost(!bGamepad && (Home.CanJoin(*this) || Home.Active()));
    }
    if (Screen==TEXT("Battle"))
    {
#if !UE_BUILD_SHIPPING
        if (Capture.Scene!=INDEX_NONE) Battle.AutoInput();
#endif
        Battle.Tick(DeltaSeconds);
    }
#if PLATFORM_LINUX && !UE_BUILD_SHIPPING
    if (bTemporarySession && FParse::Param(FCommandLine::Get(),TEXT("SnazPadTest")))
    {
        static FSnazPadTest PadTest;
        PadTest.Tick(*this);
    }
#endif
    Builder->bErasePreview=bEraser;
    Builder->bInputEnabled=!Street.OnBus() && Screen==TEXT("Play") && !Games.IsGolf() && !Park.Active();
    if (bActivity && Screen==TEXT("Play"))
    {
        if (Park.Active()) Park.Tick(DeltaSeconds);
        else Games.Tick(DeltaSeconds);
    }
}

void ASnazController::TickStreetSound(float Dt)
{
    const int32 Heat=Street.Heat();
    const bool OnBus=Street.OnBus();
    const bool Driving=Builder->bDriving && !OnBus;
    const bool Sliding=Driving && Builder->Drive.Slip()>.38;
    RevDelay-=Dt;
    SkidDelay-=Dt;
    SirenDelay-=Dt;
    if (OnBus!=bWasOnBus) City->Sound(TEXT("busdoor"));
    if (Driving && !bWasDriving && RevDelay<=0.f)
    {
        City->Sound(TEXT("rev"));
        RevDelay=2.8f;
    }
    if (Sliding && (!bWasSliding || SkidDelay < -2.f) && SkidDelay<=0.f)
    {
        City->Sound(TEXT("skid"));
        SkidDelay=1.8f;
    }
    if (Heat>LastHeat && SirenDelay<=0.f)
    {
        City->Sound(TEXT("siren"));
        SirenDelay=2.4f;
    }
    LastHeat=Heat;
    bWasSliding=Sliding;
    bWasOnBus=OnBus;
    bWasDriving=Driving;
}
