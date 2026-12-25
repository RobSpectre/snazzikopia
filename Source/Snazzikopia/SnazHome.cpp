#include "SnazHome.h"
#include "SnazGrid.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazPartner.h"
#include "Components/SceneComponent.h"
#include "SnazViewportClient.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "SnazShelf.h"

namespace
{
    // What Rob had in his hand when he left. He finds it there next time.
    FName LastPiece;
    bool bLastLetters=false;

    // Rob's half of the keyboard, while he is here.
    //
    // With Num Lock off, Unreal on Linux reports a number pad key as an arrow
    // when it goes down and as the number when it comes up, so the arrow would
    // stay down for ever. The character code still tells the two apart.
    // The letters give him the same keys on a keyboard without a number pad.
    class FRobKeys : public IInputProcessor
    {
    public:
        explicit FRobKeys(ASnazController& Game) : Owner(&Game) {}
        virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>) override {}
        virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event) override
        {
            ASnazController* Game=Owner.Get();
            if (!Game || !Game->Home.Active() || (Game->Screen!=TEXT("Play") && Game->Screen!=TEXT("Catalog"))) return false;
            bool bLetter=false;
            const FKey To=Meant(Event,bLetter);
            if (!To.IsValid()) return false;
            if (!Event.IsRepeat()) Game->Home.bLetters=bLetter;
            Down.Add(Event.GetKey(),To);
            Send(*Game,To,Event.IsRepeat() ? IE_Repeat : IE_Pressed);
            return true;
        }
        virtual bool HandleKeyUpEvent(FSlateApplication&,const FKeyEvent& Event) override
        {
            ASnazController* Game=Owner.Get();
            // The number that comes up may have gone down as an arrow.
            bool bLetter=false;
            FKey To=Meant(Event,bLetter);
            if (const FKey* Known=Down.Find(Event.GetKey())) To=*Known;
            const FKey* Held=To.IsValid() ? Down.FindKey(To) : Down.FindKey(Event.GetKey());
            if (!Game || !Held) return false;
            const FKey Up=Down.FindRef(*Held);
            Down.Remove(FKey(*Held));
            Send(*Game,Up,IE_Released);
            return true;
        }
    private:
        static FKey Meant(const FKeyEvent& Event,bool& bLetter)
        {
            // SDL's codes for the four walking keys of the number pad.
            const FKey Key=Event.GetKey();
            if (Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right)
                switch (Event.GetCharacter())
                {
                case 0x4000005A: return EKeys::NumPadTwo;
                case 0x4000005C: return EKeys::NumPadFour;
                case 0x4000005E: return EKeys::NumPadSix;
                case 0x40000060: return EKeys::NumPadEight;
                default: return FKey();
                }
            static const TPair<FKey,FKey> Letters[]={
                {EKeys::I,EKeys::NumPadEight},{EKeys::K,EKeys::NumPadTwo},{EKeys::J,EKeys::NumPadFour},{EKeys::L,EKeys::NumPadSix},
                {EKeys::O,EKeys::Insert},{EKeys::BackSpace,EKeys::Delete},{EKeys::Semicolon,EKeys::NumPadFive},
                {EKeys::LeftBracket,EKeys::PageUp},{EKeys::RightBracket,EKeys::PageDown},
                {EKeys::Backslash,EKeys::End},{EKeys::Apostrophe,EKeys::Add},{EKeys::Quote,EKeys::Add}};
            for (const auto& Pair : Letters) if (Pair.Key==Key) { bLetter=true; return Pair.Value; }
            return FKey();
        }
        static void Send(ASnazController& Game,const FKey& Key,EInputEvent Event)
        {
            if (auto* View=USnazViewportClient::Get(&Game); View && View->Viewport)
                View->InputKey(FInputKeyEventArgs(View->Viewport,FInputDeviceId::CreateFromInternalId(0),Key,Event));
        }
        TWeakObjectPtr<ASnazController> Owner;
        TMap<FKey,FKey> Down;
    };
}

bool FSnazHome::CanJoin(const ASnazController& Game) const
{
    if (Active() || !Game.Builder || Game.bActivity || Game.Screen!=TEXT("Play") ||
        Game.DateStep!=Game.DateTotal || Game.Builder->bDriving) return false;
    const FVector Offset=Game.Builder->GetActorLocation()-Center();
    return FMath::Abs(Offset.X)<=1010. && Offset.Y>=-1210. && Offset.Y<=930.;
}

bool FSnazHome::Join(ASnazController& Game)
{
    if (!CanJoin(Game)) return false;
    ASnazPawn& Player=*Game.Builder;
    LT.Held=RT.Held=true;
    Game.Prompt.Reset();
    Player.CancelMove();
    Player.SetLotView(true,Center(),1500.f);
    Player.SetBuilding(true);
    const auto Take=[&](FName Id){return Game.City->Blocks.IndexOfByPredicate([Id](const FSnazBlock& B){return B.Id==Id;});};
    Index=LastPiece.IsNone() ? INDEX_NONE : Take(LastPiece);
    if (Index<0 || !Game.Evening.Unlocked(LastPiece)) Index=FMath::Max(0,Take(TEXT("oak")));
    bLetters=bLastLetters;
    Restock(Game);
    if (FSlateApplication::IsInitialized())
    {
        Relay=MakeShared<FRobKeys>(Game);
        FSlateApplication::Get().RegisterInputPreProcessor(Relay);
    }
    Feet=FVector(840,3270,0);
    // Prefer an open floor when returning to an already furnished house.
    for (int32 I=0; I<225 && Player.LotFloor(Feet)>51.f; ++I)
        Feet=FVector(500.+100.*(I%15),3100.+100.*(I/15),0.);
    for (int32 I=0;I<128;++I)
    {
        const float Z=Player.LotFloor(Feet);
        if (Z<=Feet.Z) break;
        Feet.Z=Z;
    }
    Body=Game.City->Prop({},FVector::ZeroVector);
    TMap<FName,USceneComponent*> Joints;
    TMap<FName,FVector> Pivots;
    Game.City->Assemble(Game.City->Partner,Body.Get(),Joints,Pivots);
    for (const auto& Joint : Joints) Parts.Add(Joint.Key,Joint.Value);
    Body->SetWorldLocationAndRotation(Feet,FRotator(0,-45,0));
    Musing.Start(uint32(GFrameCounter));
    Blink.Start(uint32(GFrameCounter)+7u);
    int32 W=0,H=0;
    Game.GetViewportSize(W,H);
    LastSize={W,H};
    Cursor=FVector2D(W*.57,H*.49);
    Game.City->Celebrate(Feet);
    Game.City->Sound(TEXT("gate"));
    Game.Toast.Reset();
#if PLATFORM_WINDOWS
    // Windows cannot tell the number pad from the arrows with Num Lock off.
    Hint=TEXT("Rob walks on the number pad with Num Lock on, or on I J K L");
    HintTime=5.f;
#endif
    return true;
}

void FSnazHome::Leave(ASnazController& Game)
{
    if (!Active()) return;
    if (auto* Pads=USnazViewportClient::Get(&Game)) Pads->ReleaseGuest();
    if (Relay.IsValid() && FSlateApplication::IsInitialized())
        FSlateApplication::Get().UnregisterInputPreProcessor(Relay);
    if (Game.City->Blocks.IsValidIndex(Index)) LastPiece=Game.City->Blocks[Index].Id;
    bLastLetters=bLetters;
    if (Preview.IsValid()) Game.City->RemoveBlock(Preview.Get());
    for (const auto& Part : Parts)
        if (Part.Value.IsValid() && Part.Value!=Body) Game.City->RemoveBlock(Part.Value.Get());
    Game.City->RemoveBlock(Body.Get());
    *this=FSnazHome();
    Game.Builder->SetLotView(false);
    Game.Builder->SaveIfDirty();
    Game.Pad.bWaitForNeutral=true;
    Game.Pad.LT.Held=Game.Pad.RT.Held=true;
    Game.Notify(TEXT("See you at home, Jess."));
}

void FSnazHome::Restock(const ASnazController& Game)
{
    // Kits are for one pair of hands. Pots of paint come along.
    Stock.Reset();
    const auto& Blocks=Game.City->Blocks;
    for (const FString& Name : FSnazShelf::Names(*Game.City))
        for (int32 I=0; I<Blocks.Num(); ++I)
            if (Blocks[I].Category==Name && Blocks[I].Members.IsEmpty() && Game.Evening.Unlocked(Blocks[I].Id)) Stock.Add(I);
}

int32 FSnazHome::Along(int32 Offset) const
{
    const int32 Num=Stock.Num(), Now=Stock.IndexOfByKey(Index);
    if (!Num || (Now<0 && Offset==0)) return Index;
    return Stock[((FMath::Max(0,Now)+Offset)%Num+Num)%Num];
}

void FSnazHome::Browse(const ASnazController& Game,int32 Pieces)
{
    Restock(Game);
    Index=Along(Pieces);
}

void FSnazHome::Jump(const ASnazController& Game,int32 Shelves)
{
    Restock(Game);
    const auto& Blocks=Game.City->Blocks;
    TArray<FString> Names;
    for (const int32 I : Stock) Names.AddUnique(Blocks[I].Category);
    if (Names.IsEmpty()) return;
    const int32 Now=FMath::Max(0,Names.IndexOfByKey(Blocks[Index].Category));
    const FString& Wanted=Names[((Now+Shelves)%Names.Num()+Names.Num())%Names.Num()];
    Index=*Stock.FindByPredicate([&](int32 I){return Blocks[I].Category==Wanted;});
}

bool FSnazHome::Aim(ASnazController& Game)
{
    if (!Active() || !Game.City->Blocks.IsValidIndex(Index)) return false;
    const FName Id=Game.City->Blocks[Index].Id;
    bCanPlace=bCanErase=false;
    const bool bHit=Game.Builder->GuestTarget(Cursor,Id,Turn,Target,Remove,bCanPlace,bCanErase);
    FSnazPiece Piece;
    Piece.Id=Id;
    Piece.Cell=Target;
    Piece.Turn=Turn;
    bCanPlace=bHit && bCanPlace && Game.Builder->InLot(Piece,Min(),Max());
    bCanErase=bHit && bCanErase && Remove.X>=MinX && Remove.X<=MaxX && Remove.Y>=MinY && Remove.Y<=MaxY;
    if ((GhostIndex!=Index || GhostTurn!=Turn) && Preview.IsValid())
    {
        Game.City->RemoveBlock(Preview.Get());
        Preview.Reset();
    }
    if (bCanPlace)
    {
        const FVector Pos(Target.X*100.,Target.Y*100.,Target.Z*50.);
        if (!Preview.IsValid())
        {
            Preview=Game.City->MakeBlock(Id,Pos,Turn,true);
            GhostIndex=Index;
            GhostTurn=Turn;
        }
        else Preview->SetWorldLocation(Pos);
    }
    if (Preview.IsValid()) Preview->SetVisibility(bCanPlace,true);
    return bCanPlace || bCanErase;
}

bool FSnazHome::Edit(ASnazController& Game,bool bErase)
{
    // Resolve again after the other player may have edited this very cell.
    Aim(Game);
    if (!Active() || !Game.City->Blocks.IsValidIndex(Index)) return false;
    FSnazPiece Piece;
    Piece.Cell=Target;
    Piece.Id=Game.City->Blocks[Index].Id;
    Piece.Turn=Turn;
    const bool Done=bErase ? bCanErase && Game.Builder->GuestErase(Remove) :
        bCanPlace && Game.Builder->PlaceAt(Piece,true);
    if (Done)
    {
        Reach=.38f;
        if (!bErase) Musing.Placed();
        const FIntVector Where=bErase?Remove:Target;
        const FVector Look=FVector(Where.X*100.,Where.Y*100.,Feet.Z)-Feet;
        if (!Look.IsNearlyZero()) Body->SetWorldRotation(FRotator(0,Look.Rotation().Yaw+180.,0));
        HintTime=0.f;
        Aim(Game);
    }
    else
    {
        Hint=bErase?TEXT("Aim at one of your blocks"):TEXT("Find a clear spot inside the lot");
        HintTime=1.7f;
    }
    return Done;
}

void FSnazHome::Placed(ASnazController& Game,bool bPartner,FVector Spot)
{
    if (bByJess && bByRob) return;
    if (bPartner) bByRob=true;
    else bByJess=true;
    if (bByJess && bByRob)
    {
        Game.City->Celebrate(Spot);
        Game.City->Sound(TEXT("cheer"));
        Game.Notify(TEXT("Jess & Rob    /    Our first place together"));
    }
}

void FSnazHome::Walk(ASnazController& Game,FVector2D Input,float Dt)
{
    if (!Active()) return;
    if (bSat && (Input.SizeSquared()>.04 || !Game.House.HasSeat(SeatAt))) Stand();
    if (bSat) Input=FVector2D::ZeroVector;
    Lap+=((bSat ? 1.f : 0.f)-Lap)*(1.f-FMath::Exp(-Dt*11.f));
    Clock+=Dt;
    Reach=FMath::Max(0.f,Reach-Dt);
    HintTime=FMath::Max(0.f,HintTime-Dt);
    const FRotator View(0,Game.Builder->Camera->GetComponentRotation().Yaw,0);
    FVector Move=View.RotateVector(FVector(Input.Y,Input.X,0)).GetClampedToMaxSize(1.);
    // How high he would stand there, or far out of reach. A step up needs room
    // for his head, or the ceiling would count as the next floor.
    const auto Step=[&](double X,double Y)
    {
        const float Surface=Game.Builder->LotFloor(FVector(X,Y,Feet.Z));
        return Surface>Feet.Z+.5 && Game.Builder->LotFloor(FVector(X,Y,Surface))>Surface+.5f ? float(SnazGrid::Ceiling) : Surface;
    };
    // Like her, he steps round the corner of a piece instead of stopping at it.
    const auto Turned=SnazStride::Round({Feet.X,Feet.Y},{Move.X,Move.Y},Dt,60.,Detour,[&](double X,double Y)
    {
        return X<485. || X>1915. || Y<3085. || Y>4515. || Step(X,Y)>Feet.Z+51.;
    });
    Move=FVector(Turned.X,Turned.Y,0.);
    const FVector Delta=Move*Dt*360.;
    const FVector Original=Feet;
    // Step onto low stairs, slide beside walls. Recompute ground on every
    // tick, including after another builder erases the floor under our feet.
    for (int32 Axis=0; Axis<2; ++Axis)
    {
        FVector To=Feet;
        To[Axis]+=Delta[Axis];
        To.X=FMath::Clamp(To.X,485.,1915.);
        To.Y=FMath::Clamp(To.Y,3085.,4515.);
        if (Step(To.X,To.Y)<=Feet.Z+51.f) Feet=To;
    }
    const float Floor=Game.Builder->LotFloor(Feet);
    Feet.Z=FMath::Max(double(Floor),Feet.Z-Dt*600.);
    const double Travel=FVector::Dist2D(Feet,Original);
    if (Travel>.01)
    {
        Swing+=Travel*.044;
        const double Was=Body->GetComponentRotation().Yaw;
        const double Corner=FMath::FindDeltaAngleDegrees(Was,Move.Rotation().Yaw+180.);
        Body->SetWorldRotation(FRotator(0,Was+Corner*(1.-FMath::Exp(-Dt*18.)),0));
    }
    // Feet settle over a couple of steps instead of snapping together.
    Paced=GFrameCounter;
    Gait+=((Travel>.01 ? 1.f : 0.f)-Gait)*(1.f-FMath::Exp(-Dt*15.f));
    auto Pose=SnazPartner::Pose(Clock,Swing,Gait,FMath::Sin(Reach*PI/.38f),Lap);
    // Only on his feet, with nothing in hand and nobody in the middle of a talk.
    const bool bIdle=!bSat && Lap<.01f && Travel<=.01 && Input.SizeSquared()<=.04 && Reach<=0.f && (Game.Screen==TEXT("Play") || Game.Screen==TEXT("Catalog"));
    Musing.Step(Dt,bIdle);
    const double Jess=(Game.Builder->GetActorLocation()-Feet).Rotation().Yaw;
    SnazPartner::Idle(Pose,Musing,FMath::FindDeltaAngleDegrees(Body->GetComponentRotation().Yaw+180.,Jess));
    Body->SetWorldLocation(FMath::Lerp(Feet,SeatAt,double(Lap))+FVector(0,0,Pose.Rise));
    if (bSat)
    {
        const double Was=Body->GetComponentRotation().Yaw;
        Body->SetWorldRotation(FRotator(0,Was+FMath::FindDeltaAngleDegrees(Was,SeatYaw+180.)*(1.-FMath::Exp(-Dt*14.)),0));
    }
    const auto Bend=[&](const TCHAR* Id,const FRotator& Angle)
    {
        if (const auto* Node=Parts.Find(FName(Id)); Node && Node->IsValid()) Node->Get()->SetRelativeRotation(Angle);
    };
    Bend(TEXT("head"),Pose.Head);
    Bend(TEXT("armL"),Pose.Arms[0]);
    Bend(TEXT("armR"),Pose.Arms[1]);
    Bend(TEXT("legL"),Pose.Legs[0]);
    Bend(TEXT("legR"),Pose.Legs[1]);
    if (const auto* Lids=Parts.Find(TEXT("lids")); Lids && Lids->IsValid())
        Lids->Get()->SetHiddenInGame(!Blink.Step(Dt,Musing.Weight()>.5 ? Musing.Pose(0.).Smile : 0.));
}

void FSnazHome::Tick(ASnazController& Game,float Dt,bool bLive,const FSnazGuestPad* Guest)
{
    if (!Active()) return;
    const FVector Offset=Game.Builder->GetActorLocation()-Center();
    if (FMath::Abs(Offset.X)>1150. || Offset.Y < -1350. || Offset.Y>1100. || Game.bActivity || Game.Builder->bDriving)
    {
        Leave(Game);
        return;
    }
    // The handpurse takes her half of the screen. He carries on in his.
    const bool bShelf=Game.Screen==TEXT("Catalog");
    if (Game.Screen!=TEXT("Play") && !bShelf)
    {
        if (Preview.IsValid()) Preview->SetVisibility(false,true);
        // Rob finishes his step and waits instead of freezing under the menu.
        Walk(Game,FVector2D::ZeroVector,FMath::Clamp(Dt,0.f,.1f));
        return;
    }
    Dt=FMath::Clamp(Dt,0.f,.1f);
    if (!bLive)
    {
        if (Paced!=GFrameCounter) Walk(Game,FVector2D::ZeroVector,Dt);
        Aim(Game);
        return;
    }
    // The host's pad lives in PlayerInput. Never read it for a guest action.
    auto Press=[&](const FKey& Key){return Key.IsGamepadKey() ? Guest && Guest->Press(Key) : Game.WasInputKeyJustPressed(Key);};
    auto Held=[&](const FKey& Key){return Key.IsGamepadKey() ? Guest && Guest->Held(Key) : Game.IsInputKeyDown(Key);};
    auto Axis=[&](const FKey& Key){return Guest ? Guest->Axis(Key) : 0.f;};
    if (Guest && Guest->bJoin)
    {
        LT.Held=RT.Held=true;
        bKeys=false;
    }
    if (Press(EKeys::Gamepad_Special_Right) || Press(EKeys::U)) { Leave(Game); return; }
    // The number pad says the same as the six keys above the arrows, with
    // Num Lock on or off.
    const auto Either=[&](const FKey& A,const FKey& B){return Held(A)||Held(B);};
    const auto Tap=[&](const FKey& A,const FKey& B){return Press(A)||Press(B);};
    const auto Left=SnazPad::Shape(Axis(EKeys::Gamepad_LeftX),Axis(EKeys::Gamepad_LeftY));
    const auto Right=SnazPad::Shape(Axis(EKeys::Gamepad_RightX),Axis(EKeys::Gamepad_RightY));
    const bool Add=RT.Update(Axis(EKeys::Gamepad_RightTriggerAxis),Held(EKeys::Gamepad_RightTrigger),Press(EKeys::Gamepad_RightTrigger));
    const bool Erase=LT.Update(Axis(EKeys::Gamepad_LeftTriggerAxis),Held(EKeys::Gamepad_LeftTrigger),Press(EKeys::Gamepad_LeftTrigger));
    const bool Next=Held(EKeys::Gamepad_RightShoulder)||Either(EKeys::PageDown,EKeys::NumPadThree);
    const bool Prev=Held(EKeys::Gamepad_LeftShoulder)||Either(EKeys::PageUp,EKeys::NumPadNine);
    const int32 Cycle=Tools.Step(int32(Next)-int32(Prev),Dt);
    if (Cycle) Browse(Game,Cycle);
    // The D-pad jumps to the first piece of the next shelf, or the one before.
    if (const int32 Way=int32(Press(EKeys::Gamepad_DPad_Right)||Press(EKeys::Add))-int32(Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::Subtract)))
    {
        Jump(Game,Way);
        bKeys=Press(EKeys::Add)||Press(EKeys::Subtract);
    }
    // Before Aim, so that he uses the piece he saw under the cursor.
    if (Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::NumPadFive))
    {
        bKeys=Press(EKeys::NumPadFive);
        if (Game.House.Touch(Game,true)) Reach=.38f;
        else
        {
            Hint=TEXT("Nothing to use here");
            HintTime=1.7f;
        }
    }
    if (Press(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::End,EKeys::NumPadOne)) Turn=(Turn+1)%4;
    if (Press(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::Home,EKeys::NumPadSeven))
    {
        const auto Copy=Game.City->Blocks.IndexOfByPredicate([&](const FSnazBlock& B){return B.Id==Game.Builder->Selected;});
        if (Copy>=0) Index=Copy;
    }
    const FVector2D Arrows(Held(EKeys::Right)-Held(EKeys::Left),Held(EKeys::Down)-Held(EKeys::Up));
    if (Left.Active() || Right.Active() || Add || Erase || Next || Prev) bKeys=false;
    const FVector2D Steps(Held(EKeys::NumPadSix)-Held(EKeys::NumPadFour),Held(EKeys::NumPadEight)-Held(EKeys::NumPadTwo));
    if (!Arrows.IsNearlyZero() || !Steps.IsNearlyZero() || Either(EKeys::Insert,EKeys::NumPadZero) || Either(EKeys::Delete,EKeys::Decimal) ||
        Either(EKeys::PageUp,EKeys::NumPadNine) || Either(EKeys::PageDown,EKeys::NumPadThree)) bKeys=true;
    Walk(Game,FVector2D(Left.X,Left.Y)+Steps,Dt);
    int32 W=0,H=0;
    Game.GetViewportSize(W,H);
    if (W<10 || H<10) return;
    if (LastSize!=FIntPoint(W,H) || Press(EKeys::Gamepad_RightThumbstick))
    {
        Cursor=FVector2D(W*.5,H*.48);
        LastSize={W,H};
    }
    const float Speed=Held(EKeys::Gamepad_FaceButton_Bottom) ? .15f : .50f;
    Cursor+=(FVector2D(Right.X,Right.Y)+Arrows)*(Speed*H*Dt);
    const double Scale=FMath::Min(W/1280.,H/720.);
    Cursor.X=FMath::Clamp(Cursor.X,16.*Scale,W-16.*Scale);
    // Keep guest edits above the shared inventory, even at maximum zoom.
    Cursor.Y=FMath::Clamp(Cursor.Y,16.*Scale,H-(Game.Builder->bBuilding?164.:16.)*Scale);
    // Her open handpurse covers the left half, and with it whatever he would hit there.
    if (bShelf) Cursor.X=FMath::Max(Cursor.X,W*.5+16.*Scale);
    if (Erase || Tap(EKeys::Delete,EKeys::Decimal)) Edit(Game,true);
    else if (Add || Tap(EKeys::Insert,EKeys::NumPadZero)) Edit(Game,false);
    else Aim(Game);
}
