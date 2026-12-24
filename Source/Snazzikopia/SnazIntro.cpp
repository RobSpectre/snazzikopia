#include "SnazIntro.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

namespace SnazIntro
{
    // Match the two pairs of eyes, crane out to the harbor, then land back
    // at the tree. All coordinates use the live Tribeca set in centimetres.
    constexpr float MollyAt = 1.4f;

    static float Ease(float Seconds, float Start, float End)
    {
        const float T = FMath::Clamp((Seconds - Start) / (End - Start), 0.f, 1.f);
        return T * T * (3.f - 2.f * T);
    }

    float Blackout(float Seconds)
    {
        if (Seconds < .34f) return 1.f - Ease(Seconds, 0.f, .34f);
        // Keep the two match cuts clean. Dip briefly to black only when the
        // wide perspective shot changes to the isometric title tableau.
        if (Seconds < HomeAt) return Ease(Seconds, HomeAt-.29f, HomeAt-.045f);
        return 1.f - Ease(Seconds, HomeAt+.045f, HomeAt+.44f);
    }

    void Frame(UCameraComponent& Camera, APlayerController* PC, float Previous, float Now,
               FVector& Focus, float& ViewYaw, float& ViewPitch)
    {
        int32 Width=0, Height=0;
        if (PC) PC->GetViewportSize(Width,Height);
        const float Aspect = Height>0 && Width>0 ? static_cast<float>(Width)/Height : 16.f/9.f;
        const float Wide = FMath::Max(1.f, Aspect * (9.f/16.f));
        const bool bPerspective = Now < HomeAt;
        const auto Lens = bPerspective ? ECameraProjectionMode::Perspective : ECameraProjectionMode::Orthographic;
        const bool bCut = Camera.ProjectionMode != Lens ||
            (Previous < MollyAt && Now >= MollyAt) || (Previous < WalkAt && Now >= WalkAt) ||
            (Previous < CraneAt && Now >= CraneAt);
        if (bCut && PC && PC->PlayerCameraManager)
            PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        Camera.ProjectionMode = Lens;

        float Span, Distance;
        if (Now < WalkAt)
        {
            const bool bMolly = Now >= MollyAt;
            const float T = Ease(Now,bMolly?MollyAt:0.f,bMolly?WalkAt:MollyAt);
            // Opposing sliders put both cats' eyes on the same line while the
            // shop lights, tree and snowman move behind their whiskers.
            Focus = bMolly ? FVector(-594,91,70) : FVector(-594,-198,65);
            ViewYaw = bMolly ? 23.f - 9.f*T : -32.f + 10.f*T;
            ViewPitch = bMolly ? -6.f-3.f*T : -2.f-3.f*T;
            Distance = (bMolly ? 182.f : 227.f) + 14.f*T;
            Span = Distance * Wide;
        }
        else if (Now < CraneAt)
        {
            // Track the walk in one shot. Leave room on the left as the
            // letter opens, with Snazzica and Fleur still in the frame.
            const float Track=Ease(Now,WalkAt,OfferAt);
            const float Read=Ease(Now,TakeAt,ReadAt+.52f);
            ViewYaw=-20.f+5.f*Track;
            ViewPitch=-10.f-2.f*Track;
            const FVector Right=FRotator(0,ViewYaw+90.f,0).Vector();
            Focus=FVector(-600.-20.*Track,-87.+46.*Track+54.*Read,98.+2.*Track);
            Span=(566.f-78.f*Track+259.f*Read)*Wide;
            Focus-=Right*(Span*.237f*Read);
            Distance=500.f-45.f*Track+219.f*Read;
        }
        else if (bPerspective)
        {
            // An exponential dolly keeps the apparent retreat even across a
            // 38:1 change in scale. The arc slips between the lamp and tree.
            const float T = Ease(Now,CraneAt,HomeAt-.24f);
            const float Framing = 483.f * FMath::Pow(18500.f / 483.f,T);
            const float Reach = (Framing-483.f)/(18500.f-483.f);
            const float Swing = FMath::Sin(PI*T);
            Focus = FVector(-600.f + 910.f*Reach, -290.f*Reach - 390.f*FMath::Sin(PI*Reach),
                            96.f + 1880.f*Reach);
            ViewYaw = -15.f - 4.f*T - 16.f*Swing;
            ViewPitch = -13.f - 12.f*T - 5.f*Swing;
            Distance = 1.045f * Framing;
            Span = Framing * Wide;
        }
        else
        {
            const float T = Ease(Now,HomeAt,CameraEnd);
            ViewYaw = -30.f + 2.f*T;
            ViewPitch = -26.f + 8.f*T;
            Span = (910.f - 86.f*T) * Wide;
            // Keep the camera inside the street garlands. Place the three
            // friends to the right of the title regardless of screen width.
            const FVector Right = FRotator(0.f,ViewYaw+90.f,0.f).Vector();
            Focus = FVector(-600,0,113.f-20.f*T) - Right*(Span*(.186f+.066f*T));
            Distance = 426.f;
        }
        if (bPerspective)
            Camera.SetFieldOfView(2.f * FMath::RadiansToDegrees(FMath::Atan(Span/(2.f*Distance))));
        else
            Camera.OrthoWidth = Span;
        const FRotator Angle(ViewPitch,ViewYaw,0.);
        Camera.SetWorldLocationAndRotation(Focus - Angle.Vector()*Distance,Angle);
    }
}
