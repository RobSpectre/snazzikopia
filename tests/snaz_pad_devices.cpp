// c++ -std=c++17 -Wall -Wextra -pedantic tests/snaz_pad_devices.cpp -o /tmp/snaz-pads && /tmp/snaz-pads
#include "../Source/Snazzikopia/SnazPadDevices.h"
#include "../Source/Snazzikopia/SnazGamepad.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

namespace
{
    using SnazDevices::Edge;
    using SnazDevices::Router;
    enum { Menu, A, Rotate, LeftX, RightY, TriggerAxis, TriggerButton };

    void TwoPads(int Host, int Guest)
    {
        Router Pads;
        // Idle pads can send continuous zeros. A tap on the controller with
        // the higher ID is just as valid as one on controller zero.
        assert(!Pads.Analog(Guest, LeftX, 0.f));
        assert(!Pads.Analog(Guest, RightY, .08f));
        assert(!Pads.Button(Guest, A, Edge::Release));
        assert(!Pads.Button(Guest, A, Edge::Repeat));
        assert(Pads.Host() < 0);
        assert(Pads.Button(Host, A, Edge::Press));
        assert(Pads.Button(Host, A, Edge::Release));
        assert(Pads.Host() == Host && Pads.Guest() < 0);
        assert(!Pads.Button(Guest, A, Edge::Press));
        assert(!Pads.Analog(Guest, LeftX, -1.f));
        assert(!Pads.Poll().bConnected);

        assert(!Pads.Button(Guest, Menu, Edge::Press, true));
        assert(!Pads.Button(Guest, Menu, Edge::Repeat, true));
        const auto Join = Pads.Poll();
        assert(Join.bJoin && Join.bConnected && !Join.Press(Menu) && !Join.Held(A));
        assert(!Pads.Poll().bJoin);
        assert(!Pads.Button(Guest, Menu, Edge::Release, true));
        assert(Pads.Host() == Host && Pads.Guest() == Guest);

        // Feed opposing motion, different tools and simultaneous trigger
        // pulls. Only the host reaches Unreal's normal PlayerInput.
        assert(Pads.Analog(Host, LeftX, .82f));
        assert(!Pads.Analog(Guest, LeftX, -.69f));
        assert(Pads.Analog(Host, RightY, -.5f));
        assert(!Pads.Analog(Guest, RightY, .75f));
        assert(Pads.Analog(Host, TriggerAxis, 1.f));
        assert(!Pads.Analog(Guest, TriggerAxis, .7f));
        assert(!Pads.Button(Guest, Rotate, Edge::Press));
        assert(!Pads.Button(Guest, Rotate, Edge::Release));
        assert(Pads.Button(Host, A, Edge::Press));
        assert(!Pads.Button(97, A, Edge::Press));
        assert(!Pads.Button(97, Menu, Edge::Press, true));
        assert(!Pads.Analog(97, LeftX, 1.f));
        SnazPad::Trigger Trigger;
        const auto Tick = [&]()
        {
            const auto Input = Pads.Poll();
            assert(Input.bConnected && !Input.Press(A) && Input.Axis(LeftX) == -.69f);
            assert(Input.Axis(RightY) == .75f);
            return Trigger.Update(Input.Axis(TriggerAxis), Input.Held(TriggerButton), Input.Press(TriggerButton));
        };
        const auto Tap = Pads.Poll();
        assert(Tap.Press(Rotate) && !Tap.Held(Rotate) && !Tap.Press(Menu));
        assert(!Pads.Poll().Press(Rotate));
        assert(Tick());
        assert(!Pads.Button(Guest, TriggerButton, Edge::Press));
        for (int I=0; I<100; ++I) assert(!Tick());
        assert(!Pads.Button(Guest, TriggerButton, Edge::Release));
        assert(!Pads.Analog(Guest, TriggerAxis, 0.f));
        assert(!Tick() && !Trigger.Held);
        assert(!Pads.Button(Guest, Menu, Edge::Press, true));
        assert(Pads.Poll().Press(Menu));
        Pads.ReleaseGuest();
        assert(!Pads.Poll().bConnected && Pads.Host()==Host);
        assert(Pads.Button(Host, Menu, Edge::Press, true));
        assert(!Pads.Poll().bJoin);
    }

    void KeyboardHost()
    {
        Router Pads;
        Pads.SetKeyboardHost(true);
        assert(!Pads.Button(3, Menu, Edge::Press, true));
        assert(Pads.Poll().bJoin && Pads.Host() < 0);
        assert(!Pads.Analog(3, TriggerAxis, 1.f));
        Pads.ReleaseGuest();
        // Do not place a piece with a guest squeeze carried over from co-op.
        assert(!Pads.Analog(3, TriggerAxis, .8f));
        assert(!Pads.Analog(3, TriggerAxis, 0.f));
        assert(Pads.Host() < 0);
        assert(Pads.Analog(3, LeftX, .8f));
        assert(Pads.Host() == 3);
        // Return this same pad to P2 after P1 switches to mouse and keyboard.
        Pads.SetKeyboardHost(false);
        assert(Pads.Button(3, Menu, Edge::Press, true));
        assert(Pads.Button(3, Menu, Edge::Release, true));
        Pads.SetKeyboardHost(true);
        assert(!Pads.Button(3, Menu, Edge::Press, true));
        assert(Pads.Host() < 0 && Pads.Guest() == 3 && Pads.Poll().bJoin);
        assert(Pads.Button(8, A, Edge::Press));
        assert(!Pads.Poll().Press(A));
    }

    void UnplugAndFocus()
    {
        Router Pads;
        assert(Pads.Button(12, A, Edge::Press));
        assert(!Pads.Button(0, Menu, Edge::Press, true));
        assert(Pads.Poll().bJoin);
        assert(!Pads.Analog(0, LeftX, -.6f));
        assert(!Pads.Button(0, Rotate, Edge::Press));
        Pads.Focus(false);
        assert(!Pads.Button(12, A, Edge::Press));
        assert(!Pads.Analog(0, RightY, -.9f));
        Pads.Focus(true);
        const auto Back = Pads.Poll();
        assert(Back.bConnected && !Back.bJoin && !Back.bLost);
        assert(!Back.Press(Rotate) && !Back.Held(Rotate));
        assert(Back.Axis(LeftX)==0.f && Back.Axis(RightY)==0.f);
        Pads.Disconnect(12);
        assert(!Pads.Button(0, Rotate, Edge::Press));
        assert(Pads.Host() < 0 && Pads.Poll().Press(Rotate));
        assert(Pads.Button(25, A, Edge::Press));
        assert(Pads.Host()==25);
        Pads.Disconnect(0);
        const auto Out = Pads.Poll();
        assert(Out.bLost && !Out.bConnected && !Out.Held(Rotate));
        assert(!Pads.Poll().bLost);
        assert(!Pads.Button(0, Menu, Edge::Press, true));
        Pads.Focus(false);
        Pads.Focus(true);
        assert(!Pads.Poll().bJoin && Pads.Guest() < 0);
    }
}

namespace
{
    // One of two goes, and nobody can say which until somebody moves.
    void OneOfTwo()
    {
        const auto Both = [](Router& Pads)
        {
            assert(Pads.Button(0, A, Edge::Press));
            assert(!Pads.Button(1, Menu, Edge::Press, true));
            assert(Pads.Poll().bJoin);
            assert(!Pads.Analog(1, LeftX, .9f));
        };
        // Hers. He keeps building, and any pad of hers takes over again.
        Router Hers;
        Both(Hers);
        Hers.Vanish();
        const auto Still = Hers.Poll();
        assert(Still.bConnected && !Still.bLost && Still.Axis(LeftX) == 0.f);
        assert(!Hers.Analog(1, LeftX, .4f));
        assert(Hers.Host() < 0 && Hers.Guest() == 1 && !Hers.Poll().bLost);
        assert(Hers.Button(0, A, Edge::Press) && Hers.Host() == 0 && Hers.Guest() == 1);
        // His. The first thing she does says so.
        Router His;
        Both(His);
        His.Vanish();
        assert(His.Analog(0, LeftX, .02f));
        assert(His.Host() == 0 && His.Guest() < 0 && His.Poll().bLost);
        // Back before anybody moved, and both of them carry on.
        for (int Slot : {0, 1})
        {
            Router Back;
            Both(Back);
            Back.Vanish();
            Back.Arrive(Slot);
            assert(Back.Analog(0, LeftX, .5f) && !Back.Analog(1, LeftX, .5f));
            assert(Back.Host() == 0 && Back.Guest() == 1 && !Back.Poll().bLost);
        }
        // Both.
        Router None;
        Both(None);
        None.Vanish();
        None.Vanish();
        assert(None.Host() < 0 && None.Guest() < 0 && None.Poll().bLost);
        // Only one of them had a pad to lose.
        Router Keys;
        Keys.SetKeyboardHost(true);
        assert(!Keys.Button(0, Menu, Edge::Press, true) && Keys.Poll().bJoin);
        Keys.Vanish();
        assert(Keys.Guest() < 0 && Keys.Poll().bLost);
        Router Alone;
        assert(Alone.Button(0, A, Edge::Press));
        Alone.Vanish();
        assert(Alone.Host() < 0 && !Alone.Poll().bLost);
        Alone.Vanish();
    }
}

int main()
{
    OneOfTwo();
    TwoPads(11, 0);
    TwoPads(0, 11);
    KeyboardHost();
    UnplugAndFocus();
    std::puts("Two-pad routing, simultaneous edits, keyboard handoff, focus and disconnect checks passed.");
}
