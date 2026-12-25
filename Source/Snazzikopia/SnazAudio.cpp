#include "SnazCity.h"

#include "Components/AudioComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/SoftObjectPath.h"

namespace SnazMix
{
    constexpr float FadeSeconds = .88f;
    constexpr float Full = .32f;
    constexpr float UnderVoice = .095f;

    float EffectLevel(FName Id)
    {
        if (Id == TEXT("step")) return .16f;
        if (Id == TEXT("select")) return .24f;
        if (Id == TEXT("place") || Id == TEXT("erase")) return .7f;
        if (Id == TEXT("cheer")) return .34f;
        if (Id == TEXT("busdoor")) return .57f;
        if (Id == TEXT("skid")) return .30f;
        if (Id == TEXT("siren")) return .32f;
        if (Id == TEXT("putt")) return .53f;
        if (Id == TEXT("piano")) return .5f;
        // The recording of the curtain is a whisper, twenty decibels under the rest.
        if (Id == TEXT("curtain")) return 2.7f;
        return .44f;
    }
}

bool ASnazCity::HasSong(FName Id) const
{
    return Audio.Contains(Id) || MusicPaths.Contains(Id);
}

void ASnazCity::Sound(FName Id)
{
    Sound(Id, 1.f, 1.f);
}

void ASnazCity::Sound(FName Id, float Tone, float Level, float Skip)
{
    if (bSilent) return;
    if (Id == TEXT("rotate")) Id = TEXT("select");
    if (Id == TEXT("flight")) Id = TEXT("jump");
    USoundBase* Clip = Audio.FindRef(Id).Get();
    if (!Clip) return;

    OneShots.RemoveAll([](const TWeakObjectPtr<UAudioComponent>& Item)
    {
        return !Item.IsValid() || !Item->IsPlaying();
    });
    if (OneShots.Num() >= 12)
    {
        OneShots[0]->Stop();
        OneShots.RemoveAt(0);
    }
    // No two steps sound the same, but a piano stays in tune.
    const float Range = Id == TEXT("step") ? .031f : Id == TEXT("piano") ? 0.f : .012f;
    const float Pitch = Tone * (1.f + FMath::FRandRange(-Range, Range));
    const float Gain = Level * SnazMix::EffectLevel(Id) * (Narrating() ? .55f : 1.f);
    if (auto* Shot = UGameplayStatics::SpawnSound2D(this, Clip, Gain, Pitch, Skip))
        OneShots.Add(Shot);
}

void ASnazCity::Narrate(FName Stop)
{
    if (IsValid(Voice.Get())) Voice->Stop();
    Voice = nullptr;
    if (bSilent || Stop.IsNone()) return;
    const FName Id(*FString::Printf(TEXT("voice_%s"), *Stop.ToString().ToLower()));
    if (USoundBase* Clip = Audio.FindRef(Id).Get())
        Voice = UGameplayStatics::SpawnSound2D(this, Clip, .81f);
}

bool ASnazCity::Narrating() const
{
    return !bSilent && IsValid(Voice.Get()) && Voice->IsPlaying();
}

void ASnazCity::SetMuted(bool bMuted)
{
    bSilent = bMuted;
    if (bMuteApplied == bMuted) return;
    bMuteApplied = bMuted;
    if (bMuted)
    {
        CancelMusicLoad();
        RailSound(-1.f);
        Narrate(NAME_None);
        for (const auto& Shot : OneShots)
            if (Shot.IsValid()) Shot->Stop();
        OneShots.Reset();
        if (IsValid(OutgoingMusic.Get())) OutgoingMusic->Stop();
        OutgoingMusic = nullptr;
        if (IsValid(Music.Get())) Music->SetPaused(true);
    }
    else if (IsValid(Music.Get()))
    {
        if (NowPlaying == RequestedCue) Music->SetPaused(false);
        else
        {
            // The player changed districts while muted. Leave the old song behind.
            Music->Stop();
            Music = nullptr;
            NowPlaying = NAME_None;
            CueDelay = 0.f;
        }
    }
}

FName ASnazCity::TrackFor(FName Cue) const
{
    if (Cue.IsNone()) return NAME_None;
    const FName Other(*(Cue.ToString() + TEXT("_b")));
    const bool bHasA = MusicPaths.Contains(Cue);
    if ((!bHasA || NextSideB.Contains(Cue)) && MusicPaths.Contains(Other))
        return Other;
    return bHasA ? Cue : NAME_None;
}

void ASnazCity::CancelMusicLoad()
{
    if (MusicLoad.IsValid()) MusicLoad->CancelHandle();
    MusicLoad.Reset();
    LoadingTrack = NAME_None;
}

void ASnazCity::Song(FName Id)
{
    if (Id == RequestedCue && !Id.IsNone()) return;
    if (TrackFor(Id).IsNone()) Id = TEXT("music_city");
    if (TrackFor(Id).IsNone()) Id = NAME_None;
    if (Id == RequestedCue) return;

    CancelMusicLoad();
    RequestedCue = Id;
    // Let a short walk across a venue boundary pass without changing songs.
    CueDelay = NowPlaying.IsNone() ? 0.f : Id == TEXT("music_city") ? 1.25f : .28f;
}

FString ASnazCity::TrackLabel() const
{
    if (bSilent || NowPlaying.IsNone() || RequestedCue != NowPlaying) return FString();
    const FString* Title = TrackTitles.Find(ActiveTrack);
    if (!Title) return FString();
    return FString(ActiveTrack == NowPlaying ? TEXT("A   /   ") : TEXT("B   /   ")) + *Title;
}

void ASnazCity::Encore()
{
    if (bSilent || Performing.IsNone() || NowPlaying.IsNone() || RequestedCue != NowPlaying) return;
    // TrackFor already points to the alternate take. Keep the first side
    // playing until the companion recording is ready to crossfade.
    NowPlaying = NAME_None;
    CueDelay = 0.f;
}

void ASnazCity::TickAudio(float Dt)
{
    if (bSilent != bMuteApplied) SetMuted(bSilent);
    if (bSilent) return;

    // The gain envelope is independent of each component's crossfade, so a
    // recording can start or end in the middle of a transition.
    MusicHeld = FMath::Max(0.f, MusicHeld - Dt);
    const bool bTalking = Narrating() || MusicHeld > 0.f;
    const float Gain = FMath::FInterpTo(MusicGain, bTalking ? SnazMix::UnderVoice : SnazMix::Full,
        Dt, bTalking ? 15.f : 4.f);
    if (Gain != MusicGain)
    {
        MusicGain = Gain;
        if (IsValid(Music.Get())) Music->SetVolumeMultiplier(Gain);
        if (IsValid(OutgoingMusic.Get())) OutgoingMusic->SetVolumeMultiplier(Gain);
    }
    if (!IsValid(Music.Get())) NowPlaying = NAME_None;
    if (RequestedCue == NowPlaying || (CueDelay -= Dt) > 0.f) return;
    if (RequestedCue.IsNone())
    {
        if (IsValid(Music.Get())) Music->FadeOut(SnazMix::FadeSeconds, 0.f);
        OutgoingMusic = Music;
        Music = nullptr;
        NowPlaying = NAME_None;
        return;
    }

    // Only the active song and the crossfading tail need strong references.
    // Keep playing the old track while the next Sound Wave loads off-thread.
    if (!MusicLoad.IsValid())
    {
        LoadingTrack = TrackFor(RequestedCue);
        const FSoftObjectPath Path(MusicPaths.FindChecked(LoadingTrack));
        MusicLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate());
    }
    if (MusicLoad.IsValid() && !MusicLoad->HasLoadCompleted()) return;
    USoundBase* Clip = MusicLoad.IsValid() ? Cast<USoundBase>(MusicLoad->GetLoadedAsset()) : nullptr;
    if (!Clip)
    {
        // If one file failed to cook, try its companion before falling back to the city.
        UE_LOG(LogTemp, Warning, TEXT("Unavailable music asset %s"), *LoadingTrack.ToString());
        MusicPaths.Remove(LoadingTrack);
        MusicLoad.Reset();
        const FName Retry = RequestedCue;
        RequestedCue = NAME_None;
        Song(Retry);
        return;
    }

    UAudioComponent* Incoming = UGameplayStatics::CreateSound2D(this, Clip, MusicGain, 1.f,
        0.f, nullptr, false, true);
    MusicLoad.Reset();
    if (!Incoming)
    {
        // A headless smoke test or a disconnected audio device can have no mixer.
        CueDelay = 5.f;
        return;
    }
    if (IsValid(OutgoingMusic.Get())) OutgoingMusic->Stop();
    OutgoingMusic = Music;
    if (IsValid(OutgoingMusic.Get())) OutgoingMusic->FadeOut(SnazMix::FadeSeconds, 0.f);
    Music = Incoming;
    Music->FadeIn(SnazMix::FadeSeconds, 1.f);
    NowPlaying = RequestedCue;
    ActiveTrack = LoadingTrack;
    if (LoadingTrack == RequestedCue) NextSideB.Add(RequestedCue);
    else NextSideB.Remove(RequestedCue);
    LoadingTrack = NAME_None;
}

void ASnazCity::EndPlay(const EEndPlayReason::Type Reason)
{
    SetMuted(true);
    if (IsValid(Music.Get())) Music->Stop();
    Music = nullptr;
    Super::EndPlay(Reason);
}

void ASnazCity::RailSound(float Speed)
{
    if (Speed<0.f || bSilent)
    {
        if (IsValid(Chain.Get())) Chain->FadeOut(.28f,0.f);
        if (IsValid(Coasting.Get())) Coasting->FadeOut(.28f,0.f);
        Chain=nullptr;
        Coasting=nullptr;
        return;
    }
    // Crossfade the two recorded mechanisms, independent of the music.
    const float Fast=FMath::Clamp((Speed-4.f)*.13f,0.f,1.f);
    auto Layer=[&](TObjectPtr<UAudioComponent>& Player,FName SoundId,float Gain,float Pitch)
    {
        if (!IsValid(Player.Get()))
        {
            if (USoundBase* Clip=Audio.FindRef(SoundId).Get())
                Player=UGameplayStatics::SpawnSound2D(this,Clip,Gain,Pitch);
        }
        if (IsValid(Player.Get()))
        {
            Player->SetVolumeMultiplier(Gain);
            Player->SetPitchMultiplier(Pitch);
        }
    };
    Layer(Chain,TEXT("lift"),.025f+1.08f*(1.f-Fast),.81f+.38f*Fast);
    Layer(Coasting,TEXT("coast"),.06f+.67f*Fast,.72f+.026f*Speed);
}
