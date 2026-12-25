#pragma once

#include <cmath>
#include <cstdint>

// Per-viewport routing. Only the host's events reach Unreal's shared
// PlayerInput. A guest snapshot is read once per frame by the home builder.
namespace SnazDevices
{
    enum class Edge { Press, Repeat, Release };

    struct Frame
    {
        static constexpr int Capacity = 32;
        bool bConnected = false;
        bool bJoin = false;
        bool bLost = false;
        std::uint32_t Pressed = 0;
        std::uint32_t Down = 0;
        float Values[Capacity] = {};

        static std::uint32_t Bit(int Slot)
        {
            return Slot >= 0 && Slot < Capacity ? std::uint32_t(1) << Slot : 0;
        }
        bool Press(int Slot) const { return (Pressed & Bit(Slot)) != 0; }
        bool Held(int Slot) const { return (Down & Bit(Slot)) != 0; }
        float Axis(int Slot) const { return Bit(Slot) ? Values[Slot] : 0.f; }
    };

    class Router
    {
    public:
        int Host() const { return Primary; }
        int Guest() const { return Second; }
        void SetKeyboardHost(bool Enabled) { KeyboardHost = Enabled; }

        // True means forward to the local player. The first deliberate input
        // chooses the host, regardless of how USB slots were enumerated.
        bool Button(int Device, int Slot, Edge Event, bool IsMenu = false)
        {
            Heard(Device);
            if (Device < 0 || !Focused) return false;
            const bool Fresh = Event == Edge::Press;
            if (Device == Second)
            {
                const auto Mask = Frame::Bit(Slot);
                if (Event == Edge::Release) Pending.Down &= ~Mask;
                else if (Fresh && !(Pending.Down & Mask))
                {
                    Pending.Down |= Mask;
                    Pending.Pressed |= Mask;
                }
                return false;
            }
            if (Fresh && IsMenu && Second < 0 &&
                (KeyboardHost || (Primary >= 0 && Device != Primary)))
            {
                if (Device == Primary) Primary = -1;
                Second = Device;
                Pending = {};
                Pending.bJoin = true;
                Pending.bConnected = true;
                // Swallow the joining Menu edge, including repeats before
                // release. The following deliberate press can leave the lot.
                Pending.Down = Frame::Bit(Slot);
                return false;
            }
            if (Fresh && Device == Retired) Retired = -1;
            if (Primary < 0 && Fresh) Primary = Device;
            return Device == Primary;
        }

        bool Analog(int Device, int Slot, float Value)
        {
            Heard(Device);
            if (Device < 0 || !Focused || !std::isfinite(Value)) return false;
            if (Device == Second)
            {
                if (Frame::Bit(Slot)) Pending.Values[Slot] = Value;
                return false;
            }
            if (Device == Retired && (ActiveAxes & Frame::Bit(Slot)))
            {
                if (std::abs(Value) <= .16f) ActiveAxes &= ~Frame::Bit(Slot);
                return false;
            }
            if (Primary < 0 && std::abs(Value) > .16f) Primary = Device;
            return Device == Primary;
        }

        Frame Poll()
        {
            const Frame Result = Pending;
            // SDL sends sticks only on changes. Keep their last positions
            // and held buttons while consuming each tap exactly once.
            Pending.Pressed = 0;
            Pending.bJoin = Pending.bLost = false;
            return Result;
        }

        void ReleaseGuest()
        {
            if (Second >= 0)
            {
                // A held trigger or stick must not take over the keyboard
                // player's cursor the instant their partner leaves.
                Retired = Second;
                ActiveAxes = 0;
                for (int I=0; I<Frame::Capacity; ++I)
                    if (std::abs(Pending.Values[I]) > .16f) ActiveAxes |= Frame::Bit(I);
            }
            Second = -1;
            Doubt = false;
            Pending = {};
        }

        void Disconnect(int Device)
        {
            if (Device < 0) return;
            if (Primary == Device) Primary = -1;
            if (Second == Device)
            {
                ReleaseGuest();
                Pending.bLost = true;
            }
            if (Retired == Device) Retired = -1;
        }

        // Unreal on Linux numbers a pad by its slot when it arrives and by
        // SDL's own count when it goes, so all it says is that one is gone.
        // With both in, whichever speaks next is the one that is still here.
        void Vanish()
        {
            if (Primary >= 0 && Second >= 0 && !Doubt)
            {
                Doubt = true;
                Pending.Down = Pending.Pressed = 0;
                for (float& Value : Pending.Values) Value = 0.f;
                return;
            }
            const int Host = Doubt || Second < 0 ? Primary : -1;
            Doubt = false;
            Disconnect(Second);
            Disconnect(Host);
        }

        // A pad that comes back takes the slot that was left empty.
        void Arrive(int Device)
        {
            if (Device == Primary || Device == Second) Doubt = false;
        }

        void Focus(bool Enabled)
        {
            Focused = Enabled;
            if (Enabled) return;
            if (Pending.bJoin) ReleaseGuest();
            const bool Lost = Pending.bLost;
            Pending = {};
            Pending.bConnected = Second >= 0;
            Pending.bLost = Lost;
        }

    private:
        void Heard(int Device)
        {
            if (!Doubt || Device < 0 || (Device != Primary && Device != Second)) return;
            Doubt = false;
            Disconnect(Device == Primary ? Second : Primary);
        }

        int Primary = -1;
        int Second = -1;
        int Retired = -1;
        std::uint32_t ActiveAxes = 0;
        bool KeyboardHost = false;
        bool Focused = true;
        bool Doubt = false;
        Frame Pending;
    };
}
