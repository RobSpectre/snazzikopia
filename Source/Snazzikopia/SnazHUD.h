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
    friend struct FSnazShelf;
    friend struct FSnazPadTest;
    friend struct FSnazEvening; // puts a new keepsake on the Recent shelf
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
    // The piece the mouse or the pad is on in the handpurse.
    int32 UnderCursor = INDEX_NONE;
    float UnderSince = 0.f;
    // When each key of the belt was last used, so a new piece takes the
    // place of the one she has not touched for longest. It hops as it lands.
    uint32 BeltUse[9] = {};
    uint32 BeltClock = 0;
    int32 NextKey = 0, Freshest = INDEX_NONE;
    float FreshAt = 0.f;
    // How many pieces Pieces.png has a picture of.
    int32 Pictured = INDEX_NONE;
    // The order to draw a piece's boxes in, worked out once.
    TMap<FName, TArray<uint16>> PaintOrder;
    int32 ParkSection = 0;
    int32 ParkPage = 0;
    int32 HelpPage = 0;
    // The face on a speech tag hops when somebody new starts talking.
    FString Talking;
    float TalkingSince = 0.f;
    float AskedAt = 0.f;
    // The reply the mouse is on, or -2 before the question has been drawn.
    int32 ReplyUnder = -2;
    bool bConfirmReplay = false;
};
