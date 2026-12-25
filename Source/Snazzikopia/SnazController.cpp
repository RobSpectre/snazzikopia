#include "SnazController.h"
#include "SnazBoroughs.h"
#include "SnazCity.h"
#include "SnazGrid.h"
#include "SnazHUD.h"
#include "SnazIntro.h"
#include "SnazPawn.h"
#if __has_include("SnazPaint.h")
#include "SnazPaint.h"
#define SNAZ_PAINT 1
#endif
#if __has_include("SnazShelf.h")
#include "SnazShelf.h"
#define SNAZ_SHELF 1
#endif
#include "SnazSave.h"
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
    // Written after the journal, so a power cut can only spoil one of them.
    const TCHAR* SpareSlot=TEXT("Snazzikopia_Date_Spare");
    FName Recording(FName Stop)
    {
        return FName(*FString::Printf(TEXT("voice_%s"),*Stop.ToString().ToLower()));
    }
    bool CanPet(const ASnazController& Game)
    {
        return Game.Screen==TEXT("Play") && !Game.bActivity && !Game.Builder->bBuilding &&
            Game.City->CanPetAda();
    }
    // Away from Coney she must not come between Snazzica and an invitation.
    // The finished lot has none left. The prompt and its button both ask here.
    bool PetFirst(const ASnazController& Game,FName Nearby,int32 Attraction)
    {
        return Game.DateStep>5 && Attraction==INDEX_NONE && (Nearby.IsNone() || Nearby==TEXT("coney") ||
            (Nearby==TEXT("lot") && Game.DateStep==Game.DateTotal && Game.Evening.HeardHome())) && CanPet(Game);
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
    // The conversation that is only one remark after a fight or a game.
    const FName Epilogue(TEXT("epilogue"));
    // Doctor Stankman's scene ends with "You win". He may only say it once
    // somebody has won, so the scene stops one line short and he says it then.
    bool SavesLastWord(const TArray<FString>& Scene)
    {
        return Scene.Num()>1 && Scene.Last().StartsWith(TEXT("Doctor Stankman|You win"));
    }
    SnazBoroughs::Spot Metres(const FVector& At) { return {At.Y*.01,At.X*-.01}; }
    FVector Centimetres(SnazBoroughs::Spot At,double Z) { return FVector(At.South*-100.,At.East*100.,Z); }
    // Somebody told to find a table walks up to the table. These floors belong
    // to a stop as much as the paving in front of it. Centimetres north and east.
    struct FFloor { const TCHAR* Stop; double South, West, North, East; };
    const FFloor Floors[]={
        {TEXT("brandy"),80.,-1660.,1290.,-560.}, // the whole bar, and the bartender with his table outside
        {TEXT("picnic"),-2140.,-3010.,-1700.,-2590.}, // the blanket, on every side
        {TEXT("magic"),-880.,1090.,-380.,1880.}, // along the pawn shop window
        {TEXT("jim"),420.,430.,820.,1170.},
        {TEXT("firehouse"),-860.,-1810.,-450.,-1190.},
        {TEXT("shed"),2000.,-3150.,2420.,-2050.},
        {TEXT("lot"),950.,2640.,1650.,3560.}}; // both sides of the gate
    // The stop whose floor, or whose host, she is standing at.
    const FSnazPlace* Around(const ASnazController& Game,TConstArrayView<FSnazRig> Rigs,FVector Feet)
    {
        for (const auto& Floor : Floors)
            if (Feet.X>=Floor.South && Feet.X<=Floor.North && Feet.Y>=Floor.West && Feet.Y<=Floor.East &&
                // Once it is theirs, the lot is for building on.
                (FCString::Strcmp(Floor.Stop,TEXT("lot")) || Game.DateStep<Game.DateTotal))
                return Game.City->FindPlace(Floor.Stop);
        for (const auto& Rig : Rigs)
            if (FSnazBattle::IsFriend(Rig.Stop) && FVector::DistSquared2D(Feet,Rig.Anchor)<FMath::Square(260.) && Rig.Anchor.Z<30.)
                return Game.City->FindPlace(Rig.Stop);
        return nullptr;
    }
    FString Invitation(const ASnazController& Game,FName Id)
    {
        const int32 Step=Game.DateStep;
        if (Id==TEXT("lot")) return Step>=11 ? TEXT("Open the East Village gate") : TEXT("Read the note");
        if (Id==TEXT("home"))
            return Step==Game.DateTotal-2 && Game.Builder->CountNear(Game.City->FindPlace(Id)->Position,900.)>=2 ?
                TEXT("Open the last envelope") : TEXT("Talk to Fleur and Molly");
        if (Id==TEXT("coney")) return Step>=5?TEXT("Say hello to Ada"):TEXT("Visit the ticket booth");
        if (Id==TEXT("golf")) return Step>Game.City->Date.Find(Id) ? TEXT("Putt with Spookerton") : Step>=8?TEXT("Meet Spookerton and putt"):TEXT("Play mini golf");
        if (Id==TEXT("marathon")) return TEXT("Run the NYC Marathon");
        if (Id==TEXT("brandy")) return Step>Game.City->Date.Find(Id) ? TEXT("Talk to the bartender") : TEXT("Take your seat");
        if (Id==TEXT("picnic")) return TEXT("Talk to Boaty McBoatface");
        if (Id==TEXT("firehouse")) return Step>Game.City->Date.Find(Id) ? TEXT("Talk to Doctor Stankman") : TEXT("Challenge Doctor Stankman");
        if (Id==TEXT("magic")) return TEXT("Talk to Abracodex");
        if (Id==TEXT("bowery")) return Step>Game.City->Date.Find(Id) ? TEXT("Talk to Raveesonic") : TEXT("Meet Raveesonic at the show");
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
#ifdef SNAZ_PAINT
    SnazPaint::Stock(*City);
#endif
    House.Init(*this);
    Evening.Init(*this);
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
        auto* Saved=Cast<USnazJournal>(UGameplayStatics::LoadGameFromSlot(SnazTrip::SaveSlot,0));
        if (!Saved)
        {
            SnazSave::Keep(SnazTrip::SaveSlot);
            if (UGameplayStatics::DoesSaveGameExist(SnazTrip::SpareSlot,0))
                Saved=Cast<USnazJournal>(UGameplayStatics::LoadGameFromSlot(SnazTrip::SpareSlot,0));
            Notify(Saved ? TEXT("Recovered the itinerary from the spare copy.") : TEXT("Couldn't read the itinerary. The old file has been kept."));
        }
        if (Saved)
        {
            for (FName Stamp : Saved->Stamps)
                if (City->FindPlace(Stamp) || City->Attractions.ContainsByPredicate(
                    [Stamp](const FSnazAttraction& A){return A.Id==Stamp;})) Visited.Add(Stamp);
            DateStep=FMath::Clamp(Saved->Step,0,DateTotal);
            bMuted=Saved->bMuted;
            Shop.Restore(Saved->ShopData);
            BestMarathonCentiseconds=FMath::Max(0,Saved->BestMarathonCentiseconds);
            BestGolfStrokes=Saved->BestGolfStrokes>=3?Saved->BestGolfStrokes:0;
            Taught=Saved->Taught&(RowLesson|CopyLesson|PaintLesson);
            Evening.Load(*Saved);
        }
    }
    City->Progress=DateStep;
    City->SetMuted(bMuted);
    City->Song(TEXT("music_city"));
}

void ASnazController::SaveDate(FName Caught)
{
    if (bTemporarySession) return;
    auto* Journal=CastChecked<USnazJournal>(UGameplayStatics::CreateSaveGameObject(USnazJournal::StaticClass()));
    Journal->Step=DateStep;
    Journal->ShopData=Shop.Serialize();
    Journal->Stamps=Visited.Array();
    if (!Caught.IsNone())
    {
        Journal->Stamps.AddUnique(Caught);
        if (City->Date.IsValidIndex(DateStep) && Caught==City->Date[DateStep]) ++Journal->Step;
    }
    Journal->bMuted=bMuted;
    Journal->BestMarathonCentiseconds=BestMarathonCentiseconds;
    Journal->BestGolfStrokes=BestGolfStrokes;
    Journal->Taught=Taught;
    Evening.Store(*Journal);
    if (!UGameplayStatics::SaveGameToSlot(Journal,SnazTrip::SaveSlot,0))
        Notify(TEXT("Couldn't save tonight's itinerary. Check your disk space."));
    else UGameplayStatics::SaveGameToSlot(Journal,SnazTrip::SpareSlot,0);
}

void ASnazController::Notify(const FString& Text)
{
    Toast=Text;
    ToastTime=3.6f;
    UE_LOG(LogTemp,Verbose,TEXT("Said, note: %s"),*Text);
}

bool ASnazController::Teach(ELesson What,const TCHAR* Keys,const TCHAR* Buttons)
{
    if ((Taught&What) || !Toast.IsEmpty() || Screen!=TEXT("Play") || Evening.Speaking()) return false;
    Taught|=What;
    LessonRest=45.f;
    Notify(bGamepad ? Buttons : Keys);
    ToastTime=6.f;
    return true;
}

// The bar has no room for every trick. They come up when she could use one.
void ASnazController::Lessons(float Dt)
{
    if (bTemporarySession || Taught==(RowLesson|CopyLesson|PaintLesson)) return;
    if (Screen!=TEXT("Play") || !Builder->bBuilding || Home.Active() || Builder->Dragging()) return;
    LessonRest-=Dt;
    if (LessonRest>0.f) return;
    if (Builder->Count>=6 && Builder->bCanErase &&
        Teach(CopyLesson,TEXT("C takes a copy of the piece under the cursor."),TEXT("Click the right stick to copy the piece you point at."))) return;
    if (Builder->Count>=12)
        Teach(PaintLesson,TEXT("There is paint in your handpurse. Tab, then Paint."),TEXT("There is paint in your handpurse. Press Y, then find Paint."));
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
    const auto Here=SnazTrip::Metres(Feet);
    const int32 Island=SnazBoroughs::Island(Here);
    // Manhattan is all neighbourhoods. Anywhere else a stop only lends its
    // name to the ground around it, and the rest is the borough or the bridge.
    const FSnazPlace* Local=nullptr;
    double Reach=Island==SnazBoroughs::Manhattan ? 1.e12 : 1600.;
    for (const auto& P : City->Places)
    {
        const double Range=FVector::Dist2D(Feet,P.Position);
        if (Range<Reach && Island!=SnazBoroughs::Water && SnazBoroughs::Island(SnazTrip::Metres(P.Position))==Island)
        {
            Local=&P;
            Reach=Range;
        }
    }
    District=Local ? Local->Name : FString(SnazBoroughs::Name(Here));
    if (FMath::Abs(Feet.X+5500.)<=800. && FMath::Abs(Feet.Y+2800.)<=900.)
        District=TEXT("Gymkhana");
    Nearby=NAME_None;
    if (Feet.Z<245.)
    {
        const FSnazPlace* Stop=Dist<=300. ? Closest : SnazTrip::Around(*this,City->Rigs,Feet);
        if (Stop) Nearby=Stop->Id;
    }
    Prompt=Nearby.IsNone()?FString():Nearby==Challenged?TEXT("Challenge ")+Challenger:SnazTrip::Invitation(*this,Nearby);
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
    if (SnazTrip::PetFirst(*this,Nearby,NearbyAttraction)) Prompt=TEXT("Pet Ada’s head");
    if (const FString Offer=Evening.Prompt(*this); !Offer.IsEmpty()) Prompt=Offer;
    if (const FString Piece=House.Prompt(*this); !Piece.IsEmpty()) Prompt=Piece;
    const FString Counter=Shop.Prompt();
    if (!Counter.IsEmpty()) Prompt=Counter;
    if (!Closest->Act.IsEmpty() && Dist<635.) Stage(Closest->Id);
    else Stage(NAME_None);
    if (!City->Performing.IsNone())
        City->Song(FName(*FString::Printf(TEXT("music_%s"),*City->Performing.ToString().ToLower())));
    // Her own record player comes before the street, and after a live show.
    else if (const FName Record=House.Record(Feet); !Record.IsNone()) City->Song(Record);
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
        // She is there. Otherwise point at the bridge she has to cross first.
        if (Nearby==City->Date[DateStep]) Goal=Feet;
        else if (!Builder->bFlying)
        {
            // The far end of a bridge is not the stop. On its last steps point on
            // to the stop itself, or the arrow would turn into the star there.
            const FVector Way=SnazTrip::Centimetres(SnazBoroughs::Toward(Here,SnazTrip::Metres(Goal)),Goal.Z);
            if (FVector::Dist2D(Way,Feet)>=200.) Goal=Way;
        }
    }
    else if (Home.CanJoin(*this) || Home.Active()) Objective=TEXT("Our place in the East Village.");
    else Objective=TEXT("Merry Christmas, Jess. The city is yours.");
    if (const FString Aim=Evening.Objective(*this); !Aim.IsEmpty()) Objective=Aim;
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
    if (Builder->bFlying)
    {
        // Nobody holds a conversation two metres off the pavement.
        const FVector Feet=Builder->GetActorLocation();
        Builder->TeleportToSpot(FVector(Feet.X,Feet.Y,0.));
    }
    AfterTalk=ScriptId;
    // She heard him out and then left the fight. He does not start over.
    if (Id==Challenged && ScriptId==Id && Battle.Begin(this,Id)) return;
    if (ScriptId==TEXT("home") || ScriptId==TEXT("again")) City->Sound(TEXT("cat"));
    if (ScriptId==TEXT("coney")) City->Sound(TEXT("dog"));
    if (ScriptId==TEXT("golf")) City->Sound(TEXT("snake"));
    if (ScriptId==TEXT("finale") || ScriptId==TEXT("lot")) City->Song(TEXT("music_finale"));
    Lines=City->Script.FindChecked(ScriptId);
    // A scene cut short ends on Rob, and nobody gets to talk after him. The
    // question that comes with a first visit waits for the last word.
    const bool bShort=SnazTrip::SavesLastWord(Lines), bFirst=City->Date.Find(Id)>=DateStep;
    if (bShort) Lines.Pop();
    Evening.Begin(*this,bShort && bFirst ? NAME_None : ScriptId,Lines);
    Builder->CancelMove();
    City->Talking=Id==TEXT("lot") ? NAME_None : Id;
    bVoice=City->HasSong(SnazTrip::Recording(Id)) && !bMuted;
    Screen=TEXT("Talk");
    LineIndex=0;
    Advance();
}

void ASnazController::Advance()
{
    if (Evening.Next(*this,Lines,LineIndex)) return;
    if (bListening) City->Narrate(NAME_None);
    bListening=false;
    if (LineIndex<Lines.Num())
    {
        Lines[LineIndex++].Split(TEXT("|"),&Speaker,&Line);
        City->Say(Speaker,Line);
        // Let her run up in the wide shot. Cut in on the crooked smile
        // when Snazzica spots the tooth, then return to the two of them.
        City->bAdaPortrait=AfterTalk==TEXT("coney") && LineIndex>=2 && LineIndex<=3;
        bShowCups=AfterTalk==TEXT("finale") && LineIndex>=3 && LineIndex<=6;
        return;
    }
    const FName Id=Conversation;
    City->bAdaPortrait=bShowCups=false;
    City->Narrate(NAME_None);
    City->Say(FString(),FString());
    City->Talking=NAME_None;
    bVoice=bListening=false;
    if (AfterTalk==SnazTrip::Epilogue)
    {
        Screen=TEXT("Play");
        Refresh();
        return;
    }
    // Doctor Stankman announces a boss fight every time, so there is one.
    if ((!Visited.Contains(Id) || AfterTalk==TEXT("firehouse")) && Battle.Begin(this,Id))
    {
        Challenged=Id;
        Challenger=Battle.Name();
        return;
    }
    FinishEncounter(Id);
}

bool ASnazController::DueNow(FName Stop) const
{
    return AfterTalk==Stop && City->Date.IsValidIndex(DateStep) && City->Date[DateStep]==Stop;
}

void ASnazController::Aftermath(FName Stop)
{
    const auto* Scene=City->Script.Find(Stop);
    if (AfterTalk!=Stop || !Scene || !SnazTrip::SavesLastWord(*Scene)) return;
    Remark(Stop,Scene->Last());
    if (const auto* Reply=Evening.Replies.Find(Stop); Reply && !Evening.Asked.Contains(Stop))
    {
        Evening.Topic=Stop;
        Evening.AskAt=Lines.Num();
        Lines.Add(Reply->Ask);
    }
}

void ASnazController::Remark(FName Place,const FString& Words)
{
    if (!City->FindPlace(Place) || Words.IsEmpty()) return;
    Conversation=Place;
    AfterTalk=SnazTrip::Epilogue;
    Lines={Words};
    Evening.Begin(*this,NAME_None,Lines);
    Builder->SetBuilding(false);
    Builder->CancelMove();
    City->Talking=Place;
    bVoice=false;
    Screen=TEXT("Talk");
    LineIndex=0;
    Advance();
}

void ASnazController::FinishEncounter(FName Id)
{
    Screen=TEXT("Play");
    Challenged=NAME_None;
    if (Evening.Finished(*this,AfterTalk)) { Refresh(); return; }
    Shop.Reward(FSnazBattle::IsFriend(Id) && !Visited.Contains(Id) ? 20 : 10);
    Visited.Add(Id);
    if (City->Date.IsValidIndex(DateStep) && Id==City->Date[DateStep] && AfterTalk!=TEXT("waiting"))
    {
        City->Progress=++DateStep;
        City->Celebrate(Builder->GetActorLocation());
        City->Sound(TEXT("cheer"));
    }
    SaveDate();
    if (AfterTalk==TEXT("waiting"))
    {
        // Now she knows what to build and where, so put a piece in her hand.
        Builder->Select(TEXT("gift"));
        bEraser=false;
        Screen=TEXT("Catalog");
    }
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
        // It is Rob's own voice, so nobody on screen mouths along.
        if (!City->Speaking.IsEmpty()) City->Say(FString(),FString());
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
    Evening.Tell(Id);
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
        Battle.Action(Id,Value);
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
    if (Id==TEXT("Talk"))
    {
        // A piece in reach comes first, for both builders, then a pet's own
        // scene, then whoever has always been standing there. With Rob at home
        // nobody talks, but Ada still gets her pat when the prompt offers it.
        if (House.Touch(*this) || (Home.Active() && !SnazTrip::PetFirst(*this,Nearby,NearbyAttraction)) || Evening.Talk(*this,Nearby)) return;
    }
    if (Id==TEXT("Choice")) { Evening.Choose(Value); return; }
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
            City->Say(FString(),FString());
            City->Narrate(NAME_None);
            City->bAdaPortrait=bShowCups=bListening=false;
        }
        const FName Leaving=Screen;
        Screen=Screen==TEXT("Help")?ReturnTo:FName(TEXT("Play"));
        // Reading a list takes her nowhere. She is where she was, tools in hand.
        if (Leaving==TEXT("Shop")) Shop.Leave();
        else if (Leaving==TEXT("Bus")) Street.CloseBus();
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
        Challenged=NAME_None;
        Evening.Reset();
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
    if (Id==TEXT("Stop")) { if (Park.Active()) Park.Stop(); else Games.Leave(); Refresh(); return; }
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
        AfterTalk=NAME_None;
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
    else if ((Id==TEXT("PetAda") && SnazTrip::CanPet(*this)) ||
        (Id==TEXT("Talk") && SnazTrip::PetFirst(*this,Nearby,NearbyAttraction)))
    {
        Builder->CancelMove();
        City->PetAda();
        Refresh();
    }
    else if (Id==TEXT("Talk"))
    {
        if (NearbyAttraction!=INDEX_NONE) Action(TEXT("Attraction"),NearbyAttraction);
        // Nothing on screen offers it, so nothing should happen.
        else if (!Prompt.IsEmpty()) Talk(Nearby);
    }
    else if (Id==TEXT("Build"))
    {
        bEraser=false;
        Builder->SetBuilding(!Builder->bBuilding);
    }
    else if (Id==TEXT("Fly")) Builder->ToggleFlight();
    else if (Id==TEXT("Select") && City->Blocks.IsValidIndex(Value))
    {
        if (const FName Wanted=City->Blocks[Value].Id; !Evening.Unlocked(Wanted))
        {
            Notify(Evening.Hint(Wanted));
            return;
        }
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
        // One pet can be called on the same frame as a strike or a dodge.
        if (Press(EKeys::Q)||Press(EKeys::E)) Action(TEXT("BattleSwap"),Press(EKeys::E)?1:-1);
        const FKey Pets[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        for (int32 I=0; I<4; ++I) if (Press(Pets[I])) Action(TEXT("BattlePet"),I);
        if (Press(EKeys::R)) Action(TEXT("BattleAssist"));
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
#ifdef SNAZ_SHELF
    if (Screen==TEXT("Catalog") && FSnazShelf::Keys(*this)) return;
#endif
    if (Press(EKeys::Escape))
    {
        if (Screen==TEXT("Title")) Action(TEXT("Help"));
        else if (Screen!=TEXT("Play")) Action(TEXT("Close"));
        else if (bActivity) Action(TEXT("Stop"));
        else if (Builder->Dragging()) Builder->DropBrush();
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
        if (Evening.Choosing())
        {
            if (Press(EKeys::One)) { Action(TEXT("Choice"),-2); return; }
            if (Press(EKeys::Two)) { Action(TEXT("Choice"),2); return; }
            if (Press(EKeys::Up)||Press(EKeys::Left)||Press(EKeys::W)||Press(EKeys::A)) Action(TEXT("Choice"),-1);
            else if (Press(EKeys::Down)||Press(EKeys::Right)||Press(EKeys::S)||Press(EKeys::D)) Action(TEXT("Choice"),1);
        }
        if (Press(EKeys::Enter) || Press(EKeys::SpaceBar)) Action(TEXT("Next"));
        else if (Press(EKeys::V)) Action(TEXT("Voice"));
        return;
    }
    if (Screen!=TEXT("Play"))
    {
        if ((Screen==TEXT("Park") && Press(EKeys::L)) || (Screen==TEXT("Map") && Press(EKeys::M)) || (Screen==TEXT("Catalog") && Press(EKeys::Tab)) ||
            (Screen==TEXT("Help") && Press(EKeys::H)) || (Screen==TEXT("Dex") && Press(EKeys::J))) Action(TEXT("Close"));
        else if (Screen==TEXT("Dex") && (Press(EKeys::Left) || Press(EKeys::LeftBracket))) Action(TEXT("Choice"),-1);
        else if (Screen==TEXT("Dex") && (Press(EKeys::Right) || Press(EKeys::RightBracket))) Action(TEXT("Choice"),1);
        else if (Press(EKeys::Enter))
        {
            // Enter presses the bright button, whichever that is.
            if (Screen==TEXT("Help")) Action(Panel && Panel->bConfirmReplay ? TEXT("ReplayDate") : TEXT("Close"));
            else if (Screen==TEXT("Map")) Action(TEXT("Bus"));
            else if (Screen==TEXT("Dex")) Action(TEXT("Close"));
        }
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
        // One press too many on the last page does not start it all over.
        if (!Builder->bDriving && Press(EKeys::Enter)) { if (!Evening.JustTalked()) Action(TEXT("Talk")); return; }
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
        if (Press(EKeys::C) || (Press(EKeys::MiddleMouseButton) && !Builder->bOverHUD)) Builder->Pick();
        const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for (int32 I=0; I<9; ++I)
            if (Press(Slots[I])) Action(TEXT("Select"),FSnazShelf::OnBelt(*this,I));
    }
    Builder->bHandbrake=Builder->bDriving && Down(EKeys::SpaceBar);
    Builder->SetMoveInput(FVector2D(Down(EKeys::D)-Down(EKeys::A),Down(EKeys::W)-Down(EKeys::S)),
        Down(EKeys::SpaceBar)-(Down(EKeys::LeftControl)||Down(EKeys::RightControl)),
        Down(EKeys::LeftShift)||Down(EKeys::RightShift));
    if (Press(EKeys::SpaceBar)) Builder->Jump();
    if (Builder->bOverHUD) return;
    if (Builder->bBuilding)
    {
        // The first piece lands, or goes, at once. Holding on does the rest.
        const bool bRight=Press(EKeys::RightMouseButton);
        if (bRight || bClick)
        {
            if (bRight || bEraser) Builder->Erase();
            else Builder->Place();
            Brush=bRight ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
            Builder->BrushHeld(true);
        }
    }
    else if (bClick)
    {
        if (House.Click(*this)) return;
        const FVector Spot=Builder->CursorGround();
        const FSnazPlace* P=City->FindPlace(Nearby);
        if (!Builder->bDriving && !bActivity && City->Attractions.IsValidIndex(NearbyAttraction) &&
            FVector::Dist2D(Spot,City->Attractions[NearbyAttraction].Position)<167.)
            Action(TEXT("Attraction"),NearbyAttraction);
        else if (!Builder->bDriving && !bActivity && !Home.Active() && P && FVector::Dist2D(Spot,P->Position)<167.)
        {
            if (!Evening.Talk(*this,Nearby)) Talk(Nearby);
        }
        else Builder->MoveTo(Spot);
    }
}

bool ASnazController::RunSmokeCheck()
{
    // Say where, so that whoever broke it need not guess.
    const auto Halt=[](int32 Place)
    {
        UE_LOG(LogTemp,Error,TEXT("Snazzikopia smoke test stopped at SnazController.cpp line %d"),Place);
        return false;
    };
    Shop.Tick(.01f);
    // Exercise the real controller on a temporary, unsaved copy of the city.
    if (!Cast<ASnazHUD>(GetHUD()) || GetPawn()!=Builder || GetViewTarget()!=Builder ||
        !Builder->Camera || !Builder->Camera->IsActive() || City->Blocks.Num()<84 ||
        City->Places.Num()<20 || City->Race.Num()<19 || City->Attractions.Num()!=61 ||
        City->Track.Num()<1000 || City->Arc.Num()!=City->Track.Num()+1 ||
        FMath::Abs(City->Arc.Last()-80467.2)>10. || !City->IsLand(Builder->GetActorLocation()))
        return Halt(__LINE__);
    for (const TCHAR* Id : {TEXT("bowery"),TEXT("magic"),TEXT("jim"),TEXT("shed"),TEXT("picnic"),TEXT("firehouse")})
        if (!City->HasSong(SnazTrip::Recording(Id))) return Halt(__LINE__);
    if (!Builder->KeepsOldBuilds()) return Halt(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia older builds passed"));

    auto Arrive=[&](FName Id)
    {
        const int32 Spot=City->Places.IndexOfByPredicate([Id](const FSnazPlace& Place){return Place.Id==Id;});
        if (Spot==INDEX_NONE) return Halt(__LINE__);
        Action(TEXT("Travel"),Spot);
        if (Nearby!=Id) return Halt(__LINE__);
        Action(TEXT("Talk"));
        return Screen==TEXT("Talk") && !Line.IsEmpty();
    };
    auto FinishLines=[&]()
    {
        for (int32 I=0; I<64 && Screen==TEXT("Talk"); ++I) Action(TEXT("Next"));
        if (Screen==TEXT("Battle"))
        {
            // Nothing moves until she has read the challenge.
            if (!Battle.Hailing() || !*Battle.Challenge()) return Halt(__LINE__);
            Battle.AutoFinish();
        }
        for (int32 I=0; I<64 && Screen==TEXT("Talk"); ++I) Action(TEXT("Next"));
        return Screen!=TEXT("Talk") && Screen!=TEXT("Battle");
    };
    // She goes where the bartender tells her to and is still offered a seat.
    auto Offered=[&](FName Id,FVector Feet)
    {
        Builder->TeleportToSpot(Feet);
        Refresh();
        return Nearby==Id && !Prompt.IsEmpty();
    };
    // Ada speaks for the pets, who keep out of cars, rides, games and co-op.
    auto Alone=[&]()
    {
        for (int32 I=0; I<20; ++I) City->Tick(.05f);
        return City->AdaHead().IsZero();
    };
    // Leave the live trio clear at the right. Only the menu and paper
    // should accept a click after the cinematic has finished.
    auto* Panel=Cast<ASnazHUD>(GetHUD());
    if (!Panel || Panel->TicketScale<=0.f || !Panel->Artwork(TEXT("TwoTickets.png")) ||
        !Panel->Artwork(TEXT("LoveNote.png"))) return Halt(__LINE__);
    const auto OnCard=[&](float X,float Y)
    {
        return Panel->TicketOrigin+FVector2D(X,Y)*Panel->TicketScale;
    };
    int32 ViewWidth=0, ViewHeight=0;
    GetViewportSize(ViewWidth,ViewHeight);
    if (Panel->TicketOrigin.X<=0 || Panel->TicketOrigin.Y<=0 ||
        OnCard(1280,720).X>ViewWidth*.55 || OnCard(1280,720).Y>ViewHeight*.84 ||
        Panel->FindControl(ViewWidth*.75f,ViewHeight*.5f)) return Halt(__LINE__);
    const auto HelpPoint=OnCard(302,481), StartPoint=OnCard(302,407), Invitation=OnCard(1010,536);
    const auto* HelpControl=Panel->FindControl(HelpPoint.X,HelpPoint.Y);
    const auto* StartControl=Panel->FindControl(StartPoint.X,StartPoint.Y);
    if (!HelpControl || HelpControl->Action!=TEXT("Help") || !StartControl ||
        StartControl->Action!=TEXT("Start") || Panel->FindControl(Invitation.X,Invitation.Y)!=StartControl ||
        Panel->FindControl(OnCard(1214,475).X,OnCard(1214,475).Y)!=StartControl ||
        !Panel->Click(Invitation.X,Invitation.Y)) return Halt(__LINE__);
    if (AfterTalk!=TEXT("home") || !FinishLines() || DateStep!=1) return Halt(__LINE__);
    if (!Offered(TEXT("brandy"),FVector(838,-1400,0)) || !Offered(TEXT("brandy"),FVector(700,-1000,0)) || Goal!=Builder->GetActorLocation() ||
        !Offered(TEXT("lot"),FVector(1300,2790,0)) || !Offered(TEXT("lot"),FVector(1300,3300,0))) return Halt(__LINE__);
    // The harbour is wide and the bridge is not where she is looking.
    Builder->TeleportToSpot(City->FindPlace(TEXT("bowery"))->Position);
    Refresh();
    if (District!=City->FindPlace(TEXT("bowery"))->Name) return Halt(__LINE__);
    const auto Stage=SnazTrip::Metres(Builder->GetActorLocation());
    const auto Coney=SnazTrip::Metres(City->FindPlace(TEXT("coney"))->Position);
    if (SnazBoroughs::Island(Stage)==SnazBoroughs::Island(Coney) ||
        SnazBoroughs::Toward(Stage,Coney).South==Coney.South) return Halt(__LINE__);
    if (!Arrive(TEXT("coney")) || AfterTalk!=TEXT("coneyEarly")) return Halt(__LINE__);
    Action(TEXT("Close"));
    if (!Arrive(TEXT("golf")) || AfterTalk!=TEXT("golfEarly")) return Halt(__LINE__);
    Action(TEXT("Close"));
    if (!Arrive(TEXT("marathon")) || !FinishLines() || !bActivity) return Halt(__LINE__);
    Action(TEXT("Stop"));
    // All five boroughs, then a moment to enjoy it that any key can end.
    if (!Arrive(TEXT("marathon")) || !FinishLines()) return Halt(__LINE__);
    Games.AutoFinish();
    if (bActivity || !Games.Partying() || Banner.IsEmpty() || BestMarathonCentiseconds<=0) return Halt(__LINE__);
    Games.TickParty(1.2f,false);
    City->Tick(.05f);
    Games.TickParty(.05f,true);
    if (Games.Partying() || !Banner.IsEmpty() || Toast.IsEmpty()) return Halt(__LINE__);
    for (const TCHAR* Stop : {TEXT("cyclone"),TEXT("sideshow")})
    {
        if (!Arrive(Stop) || !FinishLines() || !Park.Active()) return Halt(__LINE__);
        Park.Tick(.1f);
        Action(TEXT("View"));
        Park.Tick(.1f);
        Action(TEXT("Stop"));
        if (bActivity || City->bOnRide || City->ShowTime>=0.f || Nearby!=Stop) return Halt(__LINE__);
    }
    if (!Arrive(TEXT("luna")) || !FinishLines() || Screen!=TEXT("Park")) return Halt(__LINE__);
    for (int32 Slot : {0,36,51,60})
    {
        Action(TEXT("Attraction"),Slot);
        if (!Park.Active()) return Halt(__LINE__);
        Park.Tick(.1f);
        Action(TEXT("Stop"));
        if (bActivity || NearbyAttraction!=Slot) return Halt(__LINE__);
    }

    for (int32 I=1; I<DateTotal-2; ++I)
    {
        const FName Id=City->Date[I];
        if (!Arrive(Id) || AfterTalk!=Id) return Halt(__LINE__);
        // Nobody says "You win" before the fight.
        if (Id==TEXT("firehouse"))
            for (const FString& Said : Lines) if (Said.Contains(TEXT("You win"))) return Halt(__LINE__);
        if (Id==TEXT("coney"))
        {
            if (City->bAdaPortrait) return Halt(__LINE__);
            Action(TEXT("Next"));
            if (!City->bAdaPortrait || Speaker!=TEXT("Snazzica")) return Halt(__LINE__);
            Action(TEXT("Next"));
            if (!City->bAdaPortrait || Speaker!=TEXT("Ada")) return Halt(__LINE__);
        }
        if (!FinishLines() || DateStep!=I+1 || City->bAdaPortrait) return Halt(__LINE__);
        if (Id==TEXT("firehouse") && (AfterTalk!=SnazTrip::Epilogue || !Lines[0].Contains(TEXT("You win")) ||
            Builder->bBuilding || Prompt!=TEXT("Talk to Doctor Stankman"))) return Halt(__LINE__);
        if (Id==TEXT("golf"))
        {
            if (!bActivity || !Games.IsGolf() || !Alone()) return Halt(__LINE__);
            Games.AutoFinish();
            // Spookerton has one remark about it, and it costs nothing.
            const int32 Purse=Shop.Credits();
            if (bActivity || BestGolfStrokes<3 || Screen!=TEXT("Talk") || AfterTalk!=SnazTrip::Epilogue ||
                !FinishLines() || Shop.Credits()!=Purse || DateStep!=I+1) return Halt(__LINE__);
            UE_LOG(LogTemp,Display,TEXT("Snazzikopia golf passed in %d shots"),BestGolfStrokes);
        }
    }
    if (!Arrive(TEXT("home")) || AfterTalk!=TEXT("waiting") || !FinishLines() ||
        Screen!=TEXT("Catalog") || DateStep!=DateTotal-2 || Friends!=6 || !Builder->bBuilding) return Halt(__LINE__);
    Action(TEXT("Close"));
    // A look at the shops or the bus list leaves her on the spot, hammer in hand.
    const FVector Site=Builder->GetActorLocation();
    for (const TCHAR* Errand : {TEXT("Shop"),TEXT("Bus")})
    {
        Action(Errand);
        if (Screen!=Errand) return Halt(__LINE__);
        Action(TEXT("Close"));
        if (Screen!=TEXT("Play") || !Builder->bBuilding || !Builder->GetActorLocation().Equals(Site,1.)) return Halt(__LINE__);
    }
    FSnazPiece Heart;
    Heart.Id=TEXT("kit_heart");
    Heart.Cell=FIntVector(-4,0,0);
    const auto* Kit=City->FindBlock(Heart.Id);
    if (!Kit || !Builder->PlaceAt(Heart) || Builder->Count!=Kit->Members.Num()) return Halt(__LINE__);
    if (Builder->PlaceAt(Heart)) return Halt(__LINE__);
    Builder->Undo();
    if (Builder->Count!=0) return Halt(__LINE__);
    Builder->Redo();
    if (!Arrive(TEXT("home")) || AfterTalk!=TEXT("finale") || bShowCups) return Halt(__LINE__);
    Action(TEXT("Next"));
    Action(TEXT("Next"));
    if (!bShowCups || !FinishLines() || bShowCups || DateStep!=DateTotal-1) return Halt(__LINE__);
    if (!Arrive(TEXT("lot")) || AfterTalk!=TEXT("lot") || !FinishLines() || DateStep!=DateTotal) return Halt(__LINE__);
    if (!Evening.Smoke(*this))
    {
        UE_LOG(LogTemp,Error,TEXT("Snazzikopia evening failed"));
        return Halt(__LINE__);
    }
    if (!FSnazShelf::Smoke(*this))
    {
        UE_LOG(LogTemp,Error,TEXT("Snazzikopia shelf failed"));
        return Halt(__LINE__);
    }
    if (!House.Smoke(*this))
    {
        UE_LOG(LogTemp,Error,TEXT("Snazzikopia house pieces failed"));
        return Halt(__LINE__);
    }
    if (!Builder->Smoke(*this))
    {
        UE_LOG(LogTemp,Error,TEXT("Snazzikopia brushes failed"));
        return Halt(__LINE__);
    }
    if (!City->SmokeLife()) return Halt(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia evening and house pieces passed"));
    if (!Home.CanJoin(*this) || Builder->CountLot(Home.Min(),Home.Max())!=0) return Halt(__LINE__);
    // Inject two independent device IDs at the Unreal viewport boundary.
    auto* Pads=USnazViewportClient::Get(this);
    if (!Pads) return Halt(__LINE__);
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
    if (!Joined.bJoin || !Joined.bConnected || Joined.Press(EKeys::Gamepad_Special_Right)) return Halt(__LINE__);
    bGamepad=true;
    Action(TEXT("Join"));
    if (!Home.Active() || !Builder->bBuilding || !bGamepad || !Alone()) return Halt(__LINE__);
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
        Pads->PollGuest().Press(EKeys::Gamepad_FaceButton_Left)) return Halt(__LINE__);
    // His B, through the real viewport, switches the lantern beside him. It is
    // not something to undo: one undo takes the lantern away.
    FSnazPiece Lamp;
    Lamp.Id=TEXT("lantern");
    Lamp.Cell=FIntVector(SnazGrid::Snap(Home.Feet.X),SnazGrid::Snap(Home.Feet.Y)+1,0);
    if (!Builder->PlaceAt(Lamp)) return Halt(__LINE__);
    Tap(Second,EKeys::Gamepad_FaceButton_Right);
    const auto Switching=Pads->PollGuest();
    Home.Tick(*this,.016f,true,&Switching);
    const auto* Dark=Builder->PieceAt(Lamp.Cell);
    if (!Dark || Dark->State!=1) return Halt(__LINE__);
    Builder->Undo();
    if (Builder->PieceAt(Lamp.Cell)) return Halt(__LINE__);
    // Player one's brick and Rob's oak share a single undo and save history.
    FSnazPiece Tile;
    Tile.Id=TEXT("brick");
    Tile.Cell=FIntVector(12,38,0);
    if (!Builder->PlaceAt(Tile) || Builder->PlaceAt(Tile)) return Halt(__LINE__);
    Tile.Id=City->Blocks[Home.Index].Id;
    Tile.Cell=FIntVector(13,38,0);
    if (!Builder->InLot(Tile,Home.Min(),Home.Max()) || !Builder->PlaceAt(Tile,true) ||
        !Builder->GuestErase(Tile.Cell) || Builder->CountLot(Home.Min(),Home.Max())!=1) return Halt(__LINE__);
    Builder->Undo();
    if (Builder->CountLot(Home.Min(),Home.Max())!=2) return Halt(__LINE__);
    Builder->Undo();
    Builder->Undo();
    if (Builder->CountLot(Home.Min(),Home.Max())!=0 || Builder->Count!=Kit->Members.Num()) return Halt(__LINE__);
    Tap(Second,EKeys::Gamepad_Special_Right);
    const auto Departing=Pads->PollGuest();
    Home.Tick(*this,.016f,true,&Departing);
    if (Home.Active() || Pads->PollGuest().bConnected) return Halt(__LINE__);
    bGamepad=false;
    Pads->SetKeyboardHost(true);
    Tap(First,EKeys::Gamepad_Special_Right);
    if (!Pads->PollGuest().bJoin) return Halt(__LINE__);
    Pads->ReleaseGuest();
    Pads->SetKeyboardHost(false);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia two-device and keyboard handoff passed"));
    const int32 BeforeRematch=Shop.Credits();
    const int32 Bowery=City->Places.IndexOfByPredicate([](const FSnazPlace& Spot){return Spot.Id==TEXT("bowery");});
    Action(TEXT("Dex"));
    Action(TEXT("Rematch"),Bowery);
    if (Screen!=TEXT("Battle")) return Halt(__LINE__);
    Battle.AutoFinish();
    if (Screen!=TEXT("Play") || Friends!=6 || DateStep!=DateTotal || Shop.Credits()!=BeforeRematch) return Halt(__LINE__);
    const int32 PieceCount=Kit->Members.Num();
    const int32 StartingCredits=Shop.Credits();
    for (int32 Station=0;Station<3;++Station)
    {
        Action(TEXT("ShopTravel"),Station);
        if (Screen!=TEXT("Shop") || Shop.Station()!=Station) return Halt(__LINE__);
        Action(TEXT("ShopItem"),0);
        if (!Shop.Owned(Station,0) || Screen!=TEXT("Play")) return Halt(__LINE__);
    }
    if (Shop.Credits()!=StartingCredits-60 || !City->FindBlock(TEXT("shop_metro")) ||
        Shop.Outfit()!=0 || Shop.Kart()!=0 || !Shop.IsDriving() || !Builder->bDriving) return Halt(__LINE__);
    Action(TEXT("ShopRide"));
    if (Shop.IsDriving() || Builder->bDriving || Street.Heat()!=0) return Halt(__LINE__);

    // A legal kart and a bus are heat-free. Cross two bridges, then use G
    // on a parked car and wait out a single star without touching the saves.
    Builder->TeleportToSpot(Street.BusPosition(0));
    Street.Tick(.016f);
    // Ada only joins on foot. Give her the moment a player would, so the
    // checks below prove that she steps aside and not that she never came.
    if (Alone()) return Halt(__LINE__);
    Action(TEXT("Map"));
    Action(TEXT("Bus"));
    if (Screen!=TEXT("Bus") || Street.BusStop()!=0) return Halt(__LINE__);
    Action(TEXT("BusRide"),2);
    if (!Street.OnBus() || !Builder->bEnclosed || Builder->bDriving || !Alone()) return Halt(__LINE__);
    Action(TEXT("Fly"));
    if (Builder->bFlying) return Halt(__LINE__);
    for (int32 I=0;I<160 && Street.OnBus();++I) Street.Tick(.1f);
    if (Street.OnBus() || Builder->bEnclosed || Street.Heat()!=0 ||
        FVector::Dist2D(Street.BusPosition(2),Builder->GetActorLocation())>100.) return Halt(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia M14 passed"));
    Builder->TeleportToSpot(Street.NearestCar());
    Street.Tick(.02f);
    Action(TEXT("StreetUse"));
    if (!Street.Stolen() || !Builder->bDriving || Street.Heat()!=1 || !Alone()) return Halt(__LINE__);
    // Check the same envelope used by the stolen car's collision sweep.
    // An empty lot is safe. A player-built ceiling at 150 cm is too low
    // to get out, even though a hatchback roof would clear it.
    const FVector Bay(1200,3800,0);
    Tile.Id=TEXT("brick");
    Tile.Cell=FIntVector(12,38,3);
    if (!Builder->PetCanStand(Bay) || !Builder->PlaceAt(Tile) || Builder->PetCanStand(Bay)) return Halt(__LINE__);
    Builder->Undo();
    if (!Builder->PetCanStand(Bay)) return Halt(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia driver headroom passed"));
    Action(TEXT("StreetUse"));
    if (Builder->bDriving || Street.Stolen() || Builder->bEnclosed) return Halt(__LINE__);
    for (int32 I=0;I<60;++I) Street.Tick(.1f);
    if (Street.Heat()!=0 || Shop.Kart()!=0 || Shop.Credits()!=StartingCredits-60 || DateStep!=DateTotal) return Halt(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia street car and heat passed"));
    // Walk from the Bowery to Beetle House with the whole family in tow. Ada
    // keeps up, then comes to sit by her leg and asks for a head scratch.
    auto Stroll=[&](float Seconds)
    {
        for (int32 I=0; I<FMath::RoundToInt(Seconds*30.f); ++I)
        {
            Builder->Tick(1.f/30.f);
            City->Tick(1.f/30.f);
        }
        return FVector::Dist2D(City->AdaHead(),Builder->GetActorLocation());
    };
    Builder->bInputEnabled=true;
    Builder->TeleportToSpot(City->FindPlace(TEXT("bowery"))->Position);
    if (Stroll(1.f)>450.) return Halt(__LINE__);
    Builder->MoveTo(City->FindPlace(TEXT("jim"))->Position);
    if (Stroll(5.f)>600. || Stroll(5.f)>200. || !City->CanPetAda()) return Halt(__LINE__);
    // Nobody is ever in the way. Walk straight over to where she sits.
    const FVector Seat=City->AdaHead();
    Builder->MoveTo(Seat);
    Stroll(1.f);
    if (FVector::Dist2D(Seat,Builder->GetActorLocation())>30.) return Halt(__LINE__);
    // Her own conversation finds her on her mark by the Wonder Wheel.
    if (!Arrive(TEXT("coney"))) return Halt(__LINE__);
    Stroll(1.f);
    if (FVector::Dist2D(City->AdaHead(),City->FindPlace(TEXT("coney"))->Position)>420.) return Halt(__LINE__);
    Action(TEXT("Close"));
    UE_LOG(LogTemp,Display,TEXT("Snazzikopia pets on a walk passed"));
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
    if (const auto* View=USnazViewportClient::Get(this)) View->KeepCursor();
    Street.Tick(DeltaSeconds);
    Shop.Tick(DeltaSeconds);
    if (Benchmark.Enabled)
    {
        Benchmark.Tick(*this);
        if (Screen==TEXT("Play")) Refresh();
        return;
    }
    TickStreetSound(DeltaSeconds);
    // Notes about a save arrive behind the title. Hold them until she can read one.
    const bool bCurtain=Screen==TEXT("Title") || (City && City->bOpening);
    // The news of a win or a score is still there after somebody remarks on it.
    const bool bLater=Screen==TEXT("Talk") && AfterTalk==SnazTrip::Epilogue;
    if (!Toast.IsEmpty() && !bCurtain && !bLater && (ToastTime-=DeltaSeconds)<=0.f) Toast.Reset();
    UpdateVoice(DeltaSeconds);
    House.Tick(*this,DeltaSeconds);
    if (Screen==TEXT("Play")) Refresh();
    Evening.Tick(*this,DeltaSeconds);
    Lessons(DeltaSeconds);
#if !UE_BUILD_SHIPPING
    if (Capture.Scene!=INDEX_NONE)
    {
        TickCapture(DeltaSeconds);
        Home.Tick(*this,DeltaSeconds,false);
    }
    else
#endif
    {
        if (Brush.IsValid() && (!IsInputKeyDown(Brush) || Screen!=TEXT("Play") || !Builder->bBuilding))
        {
            Brush=FKey();
            Builder->BrushHeld(false);
        }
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
        if (Games.Partying()) Games.TickParty(DeltaSeconds,WasInputKeyJustPressed(EKeys::AnyKey));
        else if (!HandleGamepad(DeltaSeconds)) HandleInput();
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
    Builder->bInputEnabled=!Street.OnBus() && Screen==TEXT("Play") && !Games.IsGolf() && !Games.Partying() && !Park.Active();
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
