#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SnazHUD.generated.h"

class UTexture2D;

/** A single native Canvas layer. The hit list and the art share the same coordinates. */
UCLASS()
class SNAZZIKOPIA_API ASnazHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
    UTexture2D* Artwork(const FString& Leaf);
    bool Click(float X, float Y);
    bool BlocksWorld(float X, float Y) const;

private:
    friend struct FSnazOverlay;
    friend class ASnazController;

    struct FControl
    {
        float X, Y, Width, Height;
        FName Action;
        int32 Value;

        bool Contains(float PX, float PY) const
        {
            return PX >= X && PX < X + Width && PY >= Y && PY < Y + Height;
        }
    };

    const FControl* FindControl(float X, float Y) const;
    void RememberPiece(int32 Index);
    UPROPERTY(Transient) TObjectPtr<class UFont> RuntimeFont;
    UPROPERTY(Transient) TMap<FString, TObjectPtr<UTexture2D>> ArtworkCache;
    FVector2D TicketOrigin=FVector2D::ZeroVector;
    float TicketScale=0.f;
    TArray<FControl> Controls;
    TArray<int32> RecentPieces;
    FName LastScreen = NAME_None;
    int32 Category = 0;
    int32 Shelf = 0;
    int32 ParkSection = 0;
    int32 ParkPage = 0;
    bool bConfirmReplay = false;
};
