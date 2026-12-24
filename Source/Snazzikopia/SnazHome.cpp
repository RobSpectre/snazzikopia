#include "SnazHome.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "SnazPartner.h"
#include "Components/SceneComponent.h"
#include "SnazViewportClient.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"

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
    Index=Game.City->Blocks.IndexOfByPredicate([](const FSnazBlock& B){return B.Id==TEXT("oak");});
    if (Index<0) Index=0;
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
    for (const TCHAR* Id : {TEXT("body"),TEXT("head"),TEXT("armL"),TEXT("armR"),TEXT("legL"),TEXT("legR")})
    {
        const FName Joint(Id);
        USceneComponent* Node=Game.City->Prop(SnazPartner::Model(Joint),SnazPartner::Pivot(Joint));
        if (!Body.IsValid()) Body=Node;
        else Node->AttachToComponent(Body.Get(),FAttachmentTransformRules::KeepRelativeTransform);
        Parts.Add(Joint,Node);
    }
    Body->SetWorldLocationAndRotation(Feet,FRotator(0,-45,0));
    int32 W=0,H=0;
    Game.GetViewportSize(W,H);
    LastSize={W,H};
    Cursor=FVector2D(W*.57,H*.49);
    Game.City->Celebrate(Feet);
    Game.City->Sound(TEXT("gate"));
    Game.Toast.Reset();
    return true;
}

void FSnazHome::Leave(ASnazController& Game)
{
    if (!Active()) return;
    if (auto* Pads=USnazViewportClient::Get(&Game)) Pads->ReleaseGuest();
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
    Clock+=Dt;
    Reach=FMath::Max(0.f,Reach-Dt);
    HintTime=FMath::Max(0.f,HintTime-Dt);
    const FRotator View(0,Game.Builder->Camera->GetComponentRotation().Yaw,0);
    const FVector Move=View.RotateVector(FVector(Input.Y,Input.X,0)).GetClampedToMaxSize(1.);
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
        const float Surface=Game.Builder->LotFloor(To);
        if (Surface<=Feet.Z+51.f) Feet=To;
    }
    const float Floor=Game.Builder->LotFloor(Feet);
    Feet.Z=FMath::Max(double(Floor),Feet.Z-Dt*600.);
    const double Travel=FVector::Dist2D(Feet,Original);
    if (Travel>.01)
    {
        Swing+=Travel*.044;
        Body->SetWorldRotation(FRotator(0,Move.Rotation().Yaw+180.,0));
    }
    const float Stride=Travel>.01 ? 30.f*FMath::Sin(Swing) : 0.f;
    Body->SetWorldLocation(Feet+FVector(0,0,1.15*FMath::Sin(Clock*3.2)+FMath::Abs(Stride)*.085));
    auto Pivot=[&](const TCHAR* Id,float Angle)
    {
        if (const auto* Node=Parts.Find(FName(Id)); Node && Node->IsValid())
            Node->Get()->SetRelativeRotation(FRotator(Angle,0,0));
    };
    Pivot(TEXT("armL"),Stride);
    Pivot(TEXT("armR"),-Stride-80.f*FMath::Sin(Reach*PI/.38f));
    Pivot(TEXT("legL"),-Stride);
    Pivot(TEXT("legR"),Stride);
    Pivot(TEXT("head"),2.f*FMath::Sin(Clock*2.1f));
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
    if (Game.Screen!=TEXT("Play"))
    {
        if (Preview.IsValid()) Preview->SetVisibility(false,true);
        return;
    }
    Dt=FMath::Clamp(Dt,0.f,.1f);
    if (!bLive) { Walk(Game,FVector2D::ZeroVector,Dt); Aim(Game); return; }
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
    const auto Left=SnazPad::Shape(Axis(EKeys::Gamepad_LeftX),Axis(EKeys::Gamepad_LeftY));
    const auto Right=SnazPad::Shape(Axis(EKeys::Gamepad_RightX),Axis(EKeys::Gamepad_RightY));
    const bool Add=RT.Update(Axis(EKeys::Gamepad_RightTriggerAxis),Held(EKeys::Gamepad_RightTrigger),Press(EKeys::Gamepad_RightTrigger));
    const bool Erase=LT.Update(Axis(EKeys::Gamepad_LeftTriggerAxis),Held(EKeys::Gamepad_LeftTrigger),Press(EKeys::Gamepad_LeftTrigger));
    const bool Next=Held(EKeys::Gamepad_RightShoulder)||Held(EKeys::PageDown);
    const bool Prev=Held(EKeys::Gamepad_LeftShoulder)||Held(EKeys::PageUp);
    const int32 Cycle=Tools.Step(int32(Next)-int32(Prev),Dt);
    if (Cycle) Index=(Index+Cycle+Game.City->Blocks.Num())%Game.City->Blocks.Num();
    if (Press(EKeys::Gamepad_FaceButton_Left)||Press(EKeys::End)) Turn=(Turn+1)%4;
    if (Press(EKeys::Gamepad_FaceButton_Top)||Press(EKeys::Home))
    {
        const auto Copy=Game.City->Blocks.IndexOfByPredicate([&](const FSnazBlock& B){return B.Id==Game.Builder->Selected;});
        if (Copy>=0) Index=Copy;
    }
    const FVector2D Arrows(Held(EKeys::Right)-Held(EKeys::Left),Held(EKeys::Down)-Held(EKeys::Up));
    if (Left.Active() || Right.Active() || Add || Erase || Next || Prev) bKeys=false;
    if (!Arrows.IsNearlyZero() || Held(EKeys::Insert) || Held(EKeys::Delete) || Held(EKeys::PageUp) || Held(EKeys::PageDown)) bKeys=true;
    Walk(Game,FVector2D(Left.X+Held(EKeys::NumPadSix)-Held(EKeys::NumPadFour),
        Left.Y+Held(EKeys::NumPadEight)-Held(EKeys::NumPadTwo)),Dt);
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
    if (Erase || Press(EKeys::Delete)) Edit(Game,true);
    else if (Add || Press(EKeys::Insert)) Edit(Game,false);
    else Aim(Game);
}
