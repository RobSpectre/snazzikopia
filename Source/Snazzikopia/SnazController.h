#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "SnazActivities.h"
#include "SnazPark.h"
#include "GameFramework/SaveGame.h"
#include "SnazBattle.h"
#include "SnazShop.h"
#include "SnazStreet.h"
#include "SnazPerformance.h"
#include "SnazGamepad.h"
#include "SnazHome.h"
#include "SnazHouse.h"
#include "SnazEvening.h"
#include "SnazController.generated.h"

class ASnazCity;
class ASnazPawn;

UCLASS()
class SNAZZIKOPIA_API ASnazGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASnazGameMode();
};

UCLASS()
class SNAZZIKOPIA_API ASnazController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
#if !UE_BUILD_SHIPPING
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
#endif
    void Action(FName Id, int32 Value=0);
    void CompleteActivity(FName Id, const FString& Result);
    void Notify(const FString& Text);
    // A trick of the trade, told once in her life and never over something else.
    enum ELesson { RowLesson=1, CopyLesson=2, PaintLesson=4 };
    bool Teach(ELesson What, const TCHAR* Keys, const TCHAR* Buttons);
    int32 Taught = 0;
    void FinishEncounter(FName Id);
    // Whether winning this encounter is what moves the date along.
    bool DueNow(FName Stop) const;
    // What a rival still has to say once the fight is won.
    void Aftermath(FName Stop);
    // One line from whoever stands at Place, after a game. It changes nothing.
    void Remark(FName Place, const FString& Words);
    // Caught is a friend won a moment ago, whose party is still going on.
    void SaveDate(FName Caught=NAME_None);
    friend class FSnazShop;
    FSnazShop Shop;
    friend class FSnazStreet;
    FSnazStreet Street;
    FSnazBattle Battle;
    FSnazGamepad Pad;
    FSnazHome Home;
    friend struct FSnazHouse;
    FSnazHouse House;
    friend struct FSnazEvening;
    FSnazEvening Evening;
    friend class ASnazPawn; // the camera asks whose conversation it is
    bool bGamepad=false;
    bool bIntroPlaying=true;
    bool bTemporaryPreview() const { return bTemporarySession; }
    bool HandleGamepad(float Dt);
    UPROPERTY(Transient)
    ASnazCity* City = nullptr;
    UPROPERTY(Transient)
    ASnazPawn* Builder = nullptr;

    FName Screen = TEXT("Title");
    FString Speaker, Line, Prompt, Objective, Activity, Toast, District;
    int32 Page = 0, Friends = 0, DateStep = 0, DateTotal = 0;
    int32 BestMarathonCentiseconds = 0, BestGolfStrokes = 0;
    TSet<FName> Visited;
    FVector Goal = FVector::ZeroVector;
    bool bGoal = false, bActivity = false, bEraser = false;
    bool bVoice = false, bListening = false, bMuted = false;
    bool bCanChangeView = false;
    bool bShowCups = false;
    // Drawn large across the screen, with nothing else on it. See Banner() in SnazBattleHUD.inl.
    FString Banner, BannerNote;
    FSnazActivities Games;
private:
    FSnazPark Park;
    int32 NearbyAttraction=INDEX_NONE;
    // The mouse button that placed or erased a piece, for as long as it is held.
    FKey Brush;
    FName Nearby, Conversation, ReturnTo, AfterTalk;
    // The friend whose fight she left after hearing the whole scene.
    FName Challenged;
    FString Challenger;
    void TickStreetSound(float Dt);
    float RevDelay=0.f, SkidDelay=0.f, SirenDelay=0.f;
    bool bWasOnBus=false, bWasDriving=false, bWasSliding=false;
    int32 LastHeat=0;
    int32 SmokeFrames=0;
    bool bSmoke=false;
    FSnazBenchmark Benchmark;
    // Remains true after automated input hands control back to the player.
    bool bTemporarySession=false;
#if !UE_BUILD_SHIPPING
    struct FGameplayCapture
    {
        int32 Scene=INDEX_NONE;
        FString Directory, Still, Pending;
        float Settle=0.f;
        double Deadline=0.;
        bool bMovie=false, bStills=false;
        int32 Warmup=20, Frame=0, FramesLeft=0;
        bool bClockChanged=false, bWasFixed=false;
        double PreviousStep=0.;
    } Capture;
    void TickCapture(float Dt);
    void EndCapture(const TCHAR* Reason);
    void RestoreCaptureClock();
#endif
    float ToastTime = 0.f;
    float VoiceTime = 0.f;
    bool bReady = false;
    int32 LineIndex = 0;
    TArray<FString> Lines;
    void Talk(FName Id);
    void Advance();
    void UpdateVoice(float Dt);
    void Lessons(float Dt);
    float LessonRest = 45.f;
    void Refresh();
    void LoadDate();
    void Stage(FName Id);
    bool RunSmokeCheck();
    void HandleInput();
};

UCLASS()
class SNAZZIKOPIA_API USnazJournal : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    TArray<FName> Stamps;
    UPROPERTY(SaveGame)
    FString ShopData;
    UPROPERTY(SaveGame)
    int32 Step = 0;
    UPROPERTY(SaveGame)
    bool bMuted = false;

    // Zero is an unfinished event, including in journals predating records.
    UPROPERTY(SaveGame)
    int32 BestMarathonCentiseconds = 0;
    UPROPERTY(SaveGame)
    int32 BestGolfStrokes = 0;

    // The evening's own progress, one bit each. See SnazEvening.h.
    UPROPERTY(SaveGame)
    int32 Baubles = 0;
    UPROPERTY(SaveGame)
    int32 Favors = 0;
    UPROPERTY(SaveGame)
    int32 Keepsakes = 0;
    UPROPERTY(SaveGame)
    int32 HouseList = 0;
    UPROPERTY(SaveGame)
    int32 GateNotes = 0;
    // The eight wishes the pets have for her house. An older journal has none.
    UPROPERTY(SaveGame)
    int32 HouseRules = 0;
    // The building tricks she has been told, one bit each.
    UPROPERTY(SaveGame)
    int32 Taught = 0;
};
