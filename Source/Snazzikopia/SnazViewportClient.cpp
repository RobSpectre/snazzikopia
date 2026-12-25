#include "SnazViewportClient.h"
#include "SnazController.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerInput.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/ICursor.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "KeyState.h"

namespace SnazDevices
{
    // Store fixed-size snapshots, without allocating a key map every tick.
    static const TArray<FKey>& Keys()
    {
        static const TArray<FKey> List = {
            EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY,
            EKeys::Gamepad_RightX, EKeys::Gamepad_RightY,
            EKeys::Gamepad_LeftTriggerAxis, EKeys::Gamepad_RightTriggerAxis,
            EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger,
            EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder,
            EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick,
            EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right,
            EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
            EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down,
            EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right,
            EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right,
            EKeys::Gamepad_Left2D, EKeys::Gamepad_Right2D
        };
        check(List.Num() <= Frame::Capacity);
        return List;
    }
}

bool FSnazGuestPad::Press(const FKey& Key) const
{
    return Frame::Press(SnazDevices::Keys().IndexOfByKey(Key));
}

bool FSnazGuestPad::Held(const FKey& Key) const
{
    return Frame::Held(SnazDevices::Keys().IndexOfByKey(Key));
}

float FSnazGuestPad::Axis(const FKey& Key) const
{
    return Frame::Axis(SnazDevices::Keys().IndexOfByKey(Key));
}

USnazViewportClient* USnazViewportClient::Get(const APlayerController* Player)
{
    const UWorld* Level = Player ? Player->GetWorld() : nullptr;
    return Level ? Cast<USnazViewportClient>(Level->GetGameViewport()) : nullptr;
}

void USnazViewportClient::Init(FWorldContext& WorldContext, UGameInstance* OwningGameInstance,
    bool bCreateNewAudioDevice)
{
    Super::Init(WorldContext, OwningGameInstance, bCreateNewAudioDevice);
    ConnectionHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange()
        .AddUObject(this, &USnazViewportClient::DeviceChanged);
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnUserRegistered().AddUObject(this,&USnazViewportClient::OnNewInputUser);
}

void USnazViewportClient::OnNewInputUser(int32 User)
{
    // The second controller creates a Slate user on its first button press.
    // Focus it immediately, before that same press bubbles up to the viewport.
    if (User>0 && GetWorld() && GetWorld()->IsGameWorld() && Viewport &&
        FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive())
    {
        FSlateApplication::Get().SetUserFocusToGameViewport(User);
    }
}

void USnazViewportClient::BeginDestroy()
{
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnUserRegistered().RemoveAll(this);
    if (ConnectionHandle.IsValid())
        IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(ConnectionHandle);
    Super::BeginDestroy();
}

void USnazViewportClient::ClearHostPad()
{
    // Do not flush keyboard or mouse state if a player moves their controller
    // to the guest seat while their other hand is still steering Snazzica.
    if (!GetWorld() || GetWorld()->bIsTearingDown) return;
    APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (!Player || !Player->PlayerInput) return;
    for (const FKey& Key : SnazDevices::Keys())
        if (FKeyState* State = Player->PlayerInput->GetKeyState(Key)) *State = FKeyState();
}

void USnazViewportClient::DeviceChanged(EInputDeviceConnectionState State, FPlatformUserId,
    FInputDeviceId Device)
{
#if PLATFORM_LINUX
    // The number of a pad that goes means nothing here. See Vanish.
    if (State == EInputDeviceConnectionState::Connected) Devices.Arrive(Device.GetId());
    if (State != EInputDeviceConnectionState::Disconnected) return;
    Devices.Vanish();
    ClearHostPad();
#else
    if (State != EInputDeviceConnectionState::Disconnected) return;
    const bool bWasHost = Devices.Host() == Device.GetId();
    Devices.Disconnect(Device.GetId());
    if (bWasHost) ClearHostPad();
#endif
}

void USnazViewportClient::LostFocus(FViewport* InViewport)
{
    Devices.Focus(false);
    Super::LostFocus(InViewport);
}

void USnazViewportClient::ReceivedFocus(FViewport* InViewport)
{
    Devices.Focus(true);
    Super::ReceivedFocus(InViewport);
}

FSnazGuestPad USnazViewportClient::PollGuest()
{
    return FSnazGuestPad{Devices.Poll()};
}

bool USnazViewportClient::InputKey(const FInputKeyEventArgs& Args)
{
    if (!Args.IsGamepad()) return Super::InputKey(Args);
    if (IgnoreInput()) return true;
    using SnazDevices::Edge;
    const Edge Event = Args.Event == IE_Released ? Edge::Release :
        Args.Event == IE_Pressed || Args.Event == IE_DoubleClick ? Edge::Press : Edge::Repeat;
    const int32 LastHost = Devices.Host();
    UE_LOG(LogTemp,VeryVerbose,TEXT("SnazPad device %d, host %d, key %s event %d"),
        Args.InputDevice.GetId(),LastHost,*Args.Key.ToString(),int32(Args.Event));
    const bool bForward = Devices.Button(Args.InputDevice.GetId(),
        SnazDevices::Keys().IndexOfByKey(Args.Key), Event, Args.Key == EKeys::Gamepad_Special_Right);
    if (LastHost >= 0 && LastHost != Devices.Host()) ClearHostPad();
    if (!bForward) return true;

    // UE ordinarily drops a gamepad mapped to a second platform user if no
    // split-screen player exists. Route only the chosen pad to the sole user.
    FInputKeyEventArgs Local = Args;
    Local.InputDevice = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
    Local.ControllerId = 0;
    Super::InputKey(Local);
    return true;
}

bool USnazViewportClient::HidesCursor() const
{
    // No arrow across the film or over a game played with a controller, not
    // even while the window has yet to get the focus.
    const auto* Game = Cast<ASnazController>(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
    return Game && (Game->bGamepad || (Game->bIntroPlaying && Game->Screen == TEXT("Title")));
}

EMouseCursor::Type USnazViewportClient::GetCursor(FViewport* InViewport, int32 X, int32 Y)
{
    return HidesCursor() ? EMouseCursor::None : Super::GetCursor(InViewport, X, Y);
}

void USnazViewportClient::KeepCursor() const
{
    // On Linux a window with a frame is never asked for its cursor while the
    // mouse just moves or rests, so the game asks when the wrong one shows.
    if (!FSlateApplication::IsInitialized()) return;
    FSlateApplication& Slate = FSlateApplication::Get();
    const TSharedPtr<ICursor> Cursor = Slate.GetPlatformCursor();
    if (Cursor && (Cursor->GetType() == EMouseCursor::None) != HidesCursor()) Slate.OnCursorSet();
}

bool USnazViewportClient::InputAxis(FViewport* InViewport, FInputDeviceId Device, FKey Key,
    float Delta, float DeltaTime, int32 NumSamples, bool bGamepad)
{
    if (!Key.IsGamepadKey())
        return Super::InputAxis(InViewport, Device, Key, Delta, DeltaTime, NumSamples, bGamepad);
    if (IgnoreInput()) return true;
    if (Devices.Analog(Device.GetId(), SnazDevices::Keys().IndexOfByKey(Key), Delta))
        Super::InputAxis(InViewport, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
            Key, Delta, DeltaTime, NumSamples, true);
    return true;
}
