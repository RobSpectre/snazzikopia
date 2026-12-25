#include "SnazGamepad.h"

#include "SnazController.h"
#include "SnazCity.h"
#include "SnazHUD.h"
#include "SnazPawn.h"
#include "SnazShelf.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"

bool ASnazController::HandleGamepad(float Dt)
{
    auto Press=[this](const FKey& Key) { return WasInputKeyJustPressed(Key); };
    auto Down=[this](const FKey& Key) { return IsInputKeyDown(Key); };
    // Read before Unreal's per-axis dead zones. SnazPad applies a single
    // circular dead zone for sticks and separate hysteresis for triggers.
    auto Axis=[this](const FKey& Key) { return PlayerInput ? PlayerInput->GetRawKeyValue(Key) : 0.f; };
    const auto Left=SnazPad::Shape(Axis(EKeys::Gamepad_LeftX),Axis(EKeys::Gamepad_LeftY));
    // Unreal sends the look stick's Y as screen motion (down positive).
    const auto Right=SnazPad::Shape(Axis(EKeys::Gamepad_RightX),Axis(EKeys::Gamepad_RightY));
    const bool A=Press(EKeys::Gamepad_FaceButton_Bottom);
    const bool B=Press(EKeys::Gamepad_FaceButton_Right);
    const bool X=Press(EKeys::Gamepad_FaceButton_Left);
    const bool Y=Press(EKeys::Gamepad_FaceButton_Top);
    const bool Menu=Press(EKeys::Gamepad_Special_Right);
    const bool ViewButton=Press(EKeys::Gamepad_Special_Left);
    const bool LS=Press(EKeys::Gamepad_LeftThumbstick);
    const bool RS=Press(EKeys::Gamepad_RightThumbstick);
    const bool LB=Press(EKeys::Gamepad_LeftShoulder);
    const bool RB=Press(EKeys::Gamepad_RightShoulder);
    const bool LT=Pad.LT.Update(Axis(EKeys::Gamepad_LeftTriggerAxis),
        Down(EKeys::Gamepad_LeftTrigger),Press(EKeys::Gamepad_LeftTrigger));
    const bool RT=Pad.RT.Update(Axis(EKeys::Gamepad_RightTriggerAxis),
        Down(EKeys::Gamepad_RightTrigger),Press(EKeys::Gamepad_RightTrigger));
    if (Pad.Brush && (!(Pad.Brush<0 ? Pad.LT : Pad.RT).Held || Screen!=TEXT("Play") || !Builder->bBuilding || !bGamepad))
    {
        Pad.Brush=0;
        Builder->BrushHeld(false);
    }
    const bool North=Press(EKeys::Gamepad_DPad_Up);
    const bool South=Press(EKeys::Gamepad_DPad_Down);
    const bool West=Press(EKeys::Gamepad_DPad_Left);
    const bool East=Press(EKeys::Gamepad_DPad_Right);
    const bool Digital=A||B||X||Y||Menu||ViewButton||LS||RS||LB||RB||LT||RT||North||South||East||West;
    const bool Analog=Left.Active() || Right.Active();
    if (!Digital && !Analog) Pad.bWaitForNeutral=false;

    // Switch on intentional input. A parked mouse, a noisy thumbstick, and a
    // trigger already held while backing out of a menu must not steal focus.
    float MX=0.f, MY=0.f;
    const bool HasMouse=GetMousePosition(MX,MY);
    if (bGamepad)
    {
        bool Desktop=HasMouse && Pad.bMouseKnown &&
            (FMath::Abs(MX-Pad.MouseX)>3.f || FMath::Abs(MY-Pad.MouseY)>3.f);
        static const FKey Keys[]={
            EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::MiddleMouseButton,EKeys::MouseScrollUp,EKeys::MouseScrollDown,
            EKeys::G,EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::Q,EKeys::E,EKeys::F,EKeys::B,EKeys::R,
            EKeys::Enter,EKeys::Escape,EKeys::Tab,EKeys::SpaceBar,EKeys::H,EKeys::J,EKeys::K,
            EKeys::L,EKeys::M,EKeys::N,EKeys::P,EKeys::T,EKeys::V,EKeys::Y,EKeys::Z,EKeys::C,
            EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,
            EKeys::Eight,EKeys::Nine,EKeys::LeftShift,EKeys::RightShift,EKeys::LeftControl,EKeys::RightControl
        };
        for (const auto& Key : Keys)
            if (Press(Key)) { Desktop=true; break; }
        if (Desktop && !Digital)
        {
            CurrentMouseCursor=EMouseCursor::Default;
            bGamepad=false;
            Pad.bWaitForNeutral=Analog;
            Pad.Nav={};
            Pad.Focus=INDEX_NONE;
            Builder->bPadCursor=false;
            Builder->SetMoveInput(FVector2D::ZeroVector,0.f,false);
            return false;
        }
        if (HasMouse && !Pad.bMouseKnown)
        {
            Pad.MouseX=MX;
            Pad.MouseY=MY;
        }
        Pad.bMouseKnown=HasMouse;
    }
    else
    {
        if (!Digital && (!Analog || Pad.bWaitForNeutral)) return false;
        bGamepad=true;
        CurrentMouseCursor=EMouseCursor::None;
        Pad.bMouseKnown=HasMouse;
        Pad.MouseX=MX;
        Pad.MouseY=MY;
        bEraser=false;
        if (!bActivity) Builder->CancelMove();
    }

    const bool Golf=Games.IsGolf();
    const bool Aim=Screen==TEXT("Play") && (Golf || Builder->bBuilding);
    Builder->bOverHUD=Screen!=TEXT("Play");
    if (!Aim) Builder->bPadCursor=false;
    const float Step=FMath::Clamp(Dt,0.f,.1f);
    const int PressedDir=North?-2:South?2:West?-1:East?1:0;
    int Heading=PressedDir;
    if (!Heading)
    {
        if (Down(EKeys::Gamepad_DPad_Up)) Heading=-2;
        else if (Down(EKeys::Gamepad_DPad_Down)) Heading=2;
        else if (Down(EKeys::Gamepad_DPad_Left)) Heading=-1;
        else if (Down(EKeys::Gamepad_DPad_Right)) Heading=1;
        else if (FMath::Abs(Left.X)>FMath::Abs(Left.Y) && FMath::Abs(Left.X)>.42) Heading=Left.X<0.?-1:1;
        else if (FMath::Abs(Left.Y)>.42) Heading=Left.Y>0.?-2:2;
    }
    auto ResetFocus=[&]()
    {
        Pad.Focus=INDEX_NONE;
        Pad.Nav.Enter(Heading);
    };
    auto Do=[&](FName Id,int32 Value=0)
    {
        const FName Before=Screen;
        Action(Id,Value);
        if (Screen!=Before)
        {
            ResetFocus();
            Builder->bPadCursor=false;
            Builder->SetMoveInput(FVector2D::ZeroVector,0.f,false);
        }
        return true;
    };
    if (Screen==TEXT("Title") && bIntroPlaying)
    {
        ResetFocus();
        if (A || B || Menu) Do(TEXT("SkipIntro"));
        return true;
    }
    if (Screen==TEXT("Battle"))
    {
        Pad.Focus=INDEX_NONE;
        if (B) Do(TEXT("Close"));
        else if (A) Do(TEXT("BattleHit"));
        else if (X) Do(TEXT("BattleDodge"));
        else if (LB || RB) Do(TEXT("BattleSwap"),RB ? 1 : -1);
        else if (Y) Do(TEXT("BattleAssist"));
        return true;
    }
    if (Screen==TEXT("Talk"))
    {
        Pad.Focus=INDEX_NONE;
        if (Evening.Choosing() && Pad.Nav.Step(Heading,Step,PressedDir!=0))
        {
            Do(TEXT("Choice"),Heading<0 ? -1 : 1);
            return true;
        }
        if (B) Do(TEXT("Close"));
        else if (A) Do(TEXT("Next"));
        else if (X) Do(TEXT("Voice"));
        return true;
    }
    if (Screen!=TEXT("Play"))
    {
        if (B || Menu || (ViewButton && Screen==TEXT("Map")) || (Y && Screen==TEXT("Catalog")))
            return Do(Screen==TEXT("Title") ? TEXT("Help") : TEXT("Close"));
        auto* Panel=Cast<ASnazHUD>(GetHUD());
        if (!Panel || Panel->LastScreen!=Screen) return true;
        const auto& Items=Panel->Controls;
        const int32 Num=Items.Num();
        // Each destination has overlapping land, pin and list targets. Use
        // the last one (the text row), so one D-pad step moves one stop.
        auto Eligible=[&](int32 I)
        {
            if (!Items.IsValidIndex(I) || Items[I].Action.IsNone()) return false;
            const auto& Item=Items[I];
            if (Screen==TEXT("Map") && Item.Action==TEXT("Travel"))
                for (int32 K=I+1; K<Num; ++K)
                    if (Items[K].Action==Item.Action && Items[K].Value==Item.Value) return false;
            return Panel->FindControl(Item.X+Item.Width*.5f,Item.Y+Item.Height*.5f)==&Item;
        };
        if (!Eligible(Pad.Focus))
        {
            Pad.Focus=INDEX_NONE;
            for (int32 I=0; I<Num; ++I)
            {
                if (!Eligible(I)) continue;
                const FName Id=Items[I].Action;
                if (Id==TEXT("Start") || Id==TEXT("CancelReplay") ||
                    (Screen==TEXT("Help") && Id==TEXT("Close")) ||
                    (Screen==TEXT("Map") && Id==TEXT("Travel") && City->Date.IsValidIndex(DateStep)
                     && City->Places.IsValidIndex(Items[I].Value) && City->Places[Items[I].Value].Id==City->Date[DateStep]) ||
                    (Screen==TEXT("Bus") && Id==TEXT("BusRide") && Items[I].Value==(Street.BusStop()+1)%FMath::Max(1,Street.BusCount())) ||
                    (Screen==TEXT("Shop") && Id==TEXT("ShopTravel") && Items[I].Value==Shop.Station()) ||
                    (Screen==TEXT("Catalog") && Id==TEXT("Select")))
                {
                    Pad.Focus=I;
                    break;
                }
                if (Pad.Focus==INDEX_NONE && Id!=TEXT("Close") && Id!=TEXT("Quit")) Pad.Focus=I;
            }
            if (Pad.Focus==INDEX_NONE)
                for (int32 I=0; I<Num; ++I)
                    if (Eligible(I)) { Pad.Focus=I; break; }
        }
        if (Screen==TEXT("Catalog") && (LB || RB || LT || RT))
        {
            // The triggers walk along the shelves and the bumpers turn pages.
            if (LT || RT) FSnazShelf::Step(*this,RT ? 1 : -1);
            else FSnazShelf::Flip(*this,RB ? 1 : -1);
            ResetFocus();
            return true;
        }
        if (Pad.Focus==INDEX_NONE) return true;
        auto Click=[&](int32 I)
        {
            const auto& Item=Items[I];
            const FName Before=Screen;
            Panel->Click(Item.X+Item.Width*.5f,Item.Y+Item.Height*.5f);
            if (Screen!=Before || Item.Action==TEXT("Shelf") || Item.Action==TEXT("Category") || Item.Action==TEXT("ParkPage") ||
                Item.Action==TEXT("AskReplay") || Item.Action==TEXT("CancelReplay"))
            {
                ResetFocus();
            }
        };
        if (A) { Click(Pad.Focus); return true; }
        if (LB || RB)
        {
            const int32 Dir=RB ? 1 : -1;
            if (Screen==TEXT("Help"))
            {
                Panel->HelpPage=RB ? 1 : 0;
                ResetFocus();
                return true;
            }
            if (Screen==TEXT("Dex"))
            {
                Do(TEXT("Choice"),RB ? 1 : -1);
                ResetFocus();
                return true;
            }
            if (Screen==TEXT("Park"))
                for (int32 I=0; I<Num; ++I)
                    if (Items[I].Action==TEXT("ParkPage") && Items[I].Value==Panel->ParkPage+Dir)
                    {
                        Click(I);
                        return true;
                    }
            for (int32 I=1; I<Num; ++I)
            {
                const int32 Next=(Pad.Focus+Dir*I+Num)%Num;
                if (Eligible(Next)) { Pad.Focus=Next; break; }
            }
            return true;
        }
        if (Pad.Nav.Step(Heading,Step,PressedDir!=0))
            Pad.Focus=SnazPad::Neighbor(Items,Num,Pad.Focus,Heading,Eligible);
        return true;
    }
    Pad.Nav={};
    Pad.Focus=INDEX_NONE;
    if (Street.OnBus())
    {
        if (B || LT) return Do(TEXT("Stop"));
        return true;
    }
    if (Menu) return Do(TEXT("Help"));
    if (B && bActivity) return Do(TEXT("Stop"));
    if (Park.Active())
    {
        if (X) Park.View();
        else if (A) Park.Click();
        return true;
    }
    if (Aim)
    {
        int32 W=0,H=0;
        GetViewportSize(W,H);
        if (W<=0 || H<=0) return true;
        const double Scale=FMath::Min(W/1280.,H/720.);
        auto& Cursor=Builder->PadCursor;
        // Over something she built, the right stick picks it up instead.
        const bool bPick=RS && !Golf && Builder->bPadCursor && Builder->bCanErase;
        if (bPick) Builder->Pick();
        if (!Builder->bPadCursor || (RS && !bPick))
            Cursor=FVector2D(W*(Golf?.5:.62),H*.5);
        const bool UseLeft=Golf && !Right.Active();
        const FVector2D Move=UseLeft?FVector2D(Left.X,-Left.Y):FVector2D(Right.X,Right.Y);
        Cursor+=Move*(Scale*Step*(110.+710.*Move.SizeSquared()));
        Cursor.X=FMath::Clamp(Cursor.X,12.*Scale,W-12.*Scale);
        Cursor.Y=FMath::Clamp(Cursor.Y,(Golf?10.:140.)*Scale,H-(Golf?10.:154.)*Scale);
        Builder->bPadCursor=true;
        if (Golf)
        {
            if (A) Games.Click();
            return true;
        }
    }
    if (LB || RB) Do(TEXT("Turn"),RB ? 1 : -1);
    if (!Aim && Right.Y!=0.) Builder->Zoom(static_cast<float>(-Right.Y*4.5*Step));
    if (!bActivity)
    {
        if (ViewButton) return Do(TEXT("Map"));
        if (Y) return Do(TEXT("Catalog"));
        if (X || (B && Builder->bBuilding && !Builder->bFlying)) return Do(TEXT("Build"));
        if (LS) return Do(TEXT("Fly"));
        if (LT && !Home.Active() && !Builder->bBuilding && !Street.Prompt().IsEmpty()) return Do(TEXT("StreetUse"));
        if (A && !Builder->bDriving && !Prompt.IsEmpty() && !Builder->bFlying) return Evening.JustTalked() || Do(TEXT("Talk"));
        if (Builder->bBuilding)
        {
            if (North) Do(TEXT("Rotate"));
            else if (South) Do(TEXT("Save"));
            else if (West) Do(TEXT("Undo"));
            else if (East) Do(TEXT("Redo"));
            else if (LT || RT)
            {
                if (LT) Builder->Erase(); else Builder->Place();
                // Held down it goes on along the wall or over the floor.
                Builder->BrushHeld(true);
                Pad.Brush=LT ? -1 : 1;
            }
        }
        else
        {
            if (North) return Do(TEXT("Park"));
            if (West) return Do(TEXT("Dex"));
            if (East) return Do(TEXT("Shop"));
            if (South) return Do(TEXT("Encore"));
            if (RS) return Do(TEXT("ShopRide"));
        }
    }
    Builder->bHandbrake=Builder->bDriving && Down(EKeys::Gamepad_FaceButton_Bottom);
    const float Rise=Down(EKeys::Gamepad_FaceButton_Bottom)-Down(EKeys::Gamepad_FaceButton_Right);
    Builder->SetMoveInput(FVector2D(Left.X,Left.Y),Rise,!Builder->bBuilding && Pad.RT.Held);
    if (A && !Builder->bFlying) Builder->Jump();
    return true;
}
