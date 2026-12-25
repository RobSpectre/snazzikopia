#pragma once

#include "CoreMinimal.h"

#if PLATFORM_LINUX && !UE_BUILD_SHIPPING
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Use the SDL2 API exported by UE 5.5's ApplicationCore. A second copy of
// SDL would own a different event queue and could never test the viewport.
#if __has_include("ThirdParty/SDL2/SDL-gui-backend/include/SDL_gamecontroller.h")
THIRD_PARTY_INCLUDES_START
#include "ThirdParty/SDL2/SDL-gui-backend/include/SDL_gamecontroller.h"
THIRD_PARTY_INCLUDES_END

// Game thread only. Leave a few ordinary UE frames between calls so the
// Linux application, Slate and the viewport all process the same events.
struct FSnazVirtualPads
{
    FSnazVirtualPads() = default;
    FSnazVirtualPads(const FSnazVirtualPads&) = delete;
    FSnazVirtualPads& operator=(const FSnazVirtualPads&) = delete;
    ~FSnazVirtualPads() { Close(); }

    bool Activate()
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("SnazPadTest")) ||
            Sticks[0] || Sticks[1] || Count()!=0) return false; // some keyboards count as joysticks
        return Attach(0) && Attach(1) && (Count()==2 || Fail());
    }

    // Plug one in, or back in after Disconnect. It gets a new number from SDL.
    bool Attach(int32 I)
    {
        if (Sticks[I]) return false;
        const int Index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
        if (Index<0) return Fail();
        Ids[I]=SDL_JoystickGetDeviceInstanceID(Index);
        if (Ids[I]<0)
        {
            SDL_JoystickDetachVirtual(Index);
            return Fail();
        }
        if (!SDL_IsGameController(Index)) return Fail();
        Sticks[I]=SDL_JoystickOpen(Index);
        // Virtual joystick triggers span the entire signed range. SDL
        // maps this to [0,32767] when sending game controller events.
        if (!Sticks[I] || SDL_JoystickSetVirtualAxis(Sticks[I],SDL_CONTROLLER_AXIS_TRIGGERLEFT,SDL_JOYSTICK_AXIS_MIN)<0 ||
            SDL_JoystickSetVirtualAxis(Sticks[I],SDL_CONTROLLER_AXIS_TRIGGERRIGHT,SDL_JOYSTICK_AXIS_MIN)<0)
            return Fail();
        SDL_JoystickUpdate();
        return true;
    }

    int32 Count() const
    {
        int32 Total=0;
        for (int I=0; I<SDL_NumJoysticks(); ++I)
            if (SDL_IsGameController(I)) ++Total;
        return Total;
    }

    // Claim the host before either controller issues a simultaneous move.
    // Poll order is independent of the order in which SDL attached them.
    bool Host(bool bHeld)
    {
        if (!Sticks[0] || SDL_JoystickSetVirtualAxis(Sticks[0],SDL_CONTROLLER_AXIS_LEFTX,bHeld?27000:0)<0)
            return false;
        SDL_JoystickUpdate();
        return true;
    }

    bool Menu(bool bDown) { return GuestButton(SDL_CONTROLLER_BUTTON_START,bDown); }
    bool Tool(bool bDown) { return GuestButton(SDL_CONTROLLER_BUTTON_X,bDown); }
    bool Oppose(bool bHeld) { return Axis(SDL_CONTROLLER_AXIS_LEFTX,bHeld?27000:0,bHeld?-27000:0); }
    bool Aim(bool bHeld) { return Axis(SDL_CONTROLLER_AXIS_RIGHTX,bHeld?27000:0,bHeld?-27000:0); }
    bool Place(bool bHeld)
    {
        const Sint16 Value=bHeld?SDL_JOYSTICK_AXIS_MAX:SDL_JOYSTICK_AXIS_MIN;
        return Axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,Value,Value);
    }

    bool Disconnect(int32 Index)
    {
        if (Index<0 || Index>1 || Ids[Index]<0) return false;
        // Device indices compact when another controller goes away. Resolve
        // our original instance again, and never detach a physical device.
        for (int I=0; I<SDL_NumJoysticks(); ++I)
        {
            if (SDL_JoystickGetDeviceInstanceID(I)!=Ids[Index] || !SDL_JoystickIsVirtual(I)) continue;
            if (Sticks[Index]) SDL_JoystickClose(Sticks[Index]);
            Sticks[Index]=nullptr;
            if (SDL_JoystickDetachVirtual(I)<0) return false;
            Ids[Index]=-1;
            return true;
        }
        return false;
    }

    void Close()
    {
        Disconnect(1);
        Disconnect(0);
    }

private:
    SDL_Joystick* Sticks[2]={nullptr,nullptr};
    SDL_JoystickID Ids[2]={-1,-1};

    bool GuestButton(SDL_GameControllerButton Key,bool bDown)
    {
        if (!Sticks[1] || SDL_JoystickSetVirtualButton(Sticks[1],Key,bDown?1:0)<0) return false;
        SDL_JoystickUpdate();
        return true;
    }

    bool Axis(SDL_GameControllerAxis Key,Sint16 First,Sint16 Second)
    {
        if (!Sticks[0] || !Sticks[1]) return false;
        const int A=SDL_JoystickSetVirtualAxis(Sticks[0],Key,First);
        const int B=SDL_JoystickSetVirtualAxis(Sticks[1],Key,Second);
        SDL_JoystickUpdate();
        return A==0 && B==0;
    }

    bool Fail()
    {
        UE_LOG(LogTemp,Warning,TEXT("SnazPadTest could not attach two virtual controllers: %s"),UTF8_TO_TCHAR(SDL_GetError()));
        Close();
        return false;
    }
};
#else
// Engine distributions without the Linux SDL2 headers still run the game.
struct FSnazVirtualPads
{
    bool Activate() { return false; }
    int32 Count() const { return 0; }
    bool Host(bool) { return false; }
    bool Attach(int32) { return false; }
    bool Menu(bool) { return false; }
    bool Tool(bool) { return false; }
    bool Oppose(bool) { return false; }
    bool Aim(bool) { return false; }
    bool Place(bool) { return false; }
    bool Disconnect(int32) { return false; }
    void Close() {}
};
#endif
#endif
