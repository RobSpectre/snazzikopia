#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "SnazPadDevices.h"
#include "SnazViewportClient.generated.h"

struct FSnazGuestPad : SnazDevices::Frame
{
    bool Press(const FKey& Key) const;
    bool Held(const FKey& Key) const;
    float Axis(const FKey& Key) const;
};

/** Separate physical pads before Unreal resolves their local player. */
UCLASS()
class SNAZZIKOPIA_API USnazViewportClient : public UGameViewportClient
{
    GENERATED_BODY()

public:
    static USnazViewportClient* Get(const APlayerController* Player);
    FSnazGuestPad PollGuest();
    void ReleaseGuest() { Devices.ReleaseGuest(); }
    void KeepCursor() const;
    void SetKeyboardHost(bool bEnabled) { Devices.SetKeyboardHost(bEnabled); }

    virtual void Init(FWorldContext& WorldContext, UGameInstance* OwningGameInstance,
        bool bCreateNewAudioDevice = true) override;
    virtual void BeginDestroy() override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    using UGameViewportClient::InputAxis;
    virtual bool InputAxis(FViewport* InViewport, FInputDeviceId Device, FKey Key,
        float Delta, float DeltaTime, int32 NumSamples = 1, bool bGamepad = false) override;
    virtual EMouseCursor::Type GetCursor(FViewport* InViewport, int32 X, int32 Y) override;
    virtual void LostFocus(FViewport* InViewport) override;
    virtual void ReceivedFocus(FViewport* InViewport) override;

private:
    bool HidesCursor() const;
    SnazDevices::Router Devices;
    FDelegateHandle ConnectionHandle;
    void DeviceChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId Device);
    void OnNewInputUser(int32 User);
    void ClearHostPad();
};
