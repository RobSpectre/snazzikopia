#pragma once

#include "CoreMinimal.h"

class UCameraComponent;
class APlayerController;

namespace SnazIntro
{
    // Every cue follows the same clock, including the walking paws, the
    // release from Fleur's mouth and the lift of Snazzica's left hand.
    inline constexpr float WalkAt = 2.8f;
    inline constexpr float ArriveAt = 5.6f;
    inline constexpr float OfferAt = 6.1f;
    inline constexpr float TakeAt = 6.6f;
    inline constexpr float ReadAt = 6.95f;
    inline constexpr float CraneAt = 12.8f;
    inline constexpr float DeliveryTime = CraneAt - WalkAt;
    inline constexpr float HomeAt = CraneAt + 3.85f;

    // Give the live trio a clear beat after the final camera move. Skip
    // advances this same clock to the settled, interactive invitation.
    inline constexpr float CameraEnd = HomeAt + 2.35f;
    inline constexpr float TitleAt = CameraEnd + .24f;
    inline constexpr float PopTime = .56f;
    inline constexpr float Duration = TitleAt + PopTime;

    // Sample the same clock for the HUD and camera, including when skipping.
    float Blackout(float Seconds);
    void Frame(UCameraComponent& Camera, APlayerController* PC, float Previous, float Now,
               FVector& Focus, float& ViewYaw, float& ViewPitch);
}
