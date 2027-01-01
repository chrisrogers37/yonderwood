#include "PlaceSound.h"
#include "Evening.h"
#include "Glenoran.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Sound/SoundWaveProcedural.h"

namespace Farm::PlaceAudio
{
static void Feed(USoundWaveProcedural& wave, Stream& stream, const Voice& voice,
                 double now, const TArray<uint8>& river)
{
    const int available = wave.GetAvailableAudioByteCount() / sizeof(int16);
    int count = stream.Refill(available, now, voice.Start, voice.Type == Kind::Wheel);
    if (!count) return;
    if (voice.Type == Kind::Wheel)
    {
        int16 samples[Stream::Capacity];
        Farm::WheelSound::Render(samples, count, stream.Next);
        if (stream.Next != stream.Previous)
        {
            // Join the old and corrected stream over 10 ms, without a hard cut.
            constexpr int fade = WheelSound::Rate / 100;
            static_assert(fade < Stream::Capacity - Stream::Low);
            int16 old[fade];
            WheelSound::Render(old, fade, stream.Previous);
            for (int i = 0; i < fade; ++i)
                samples[i] = int16((old[i]*(fade-i) + samples[i]*i)/fade);
        }
        wave.QueueAudio(reinterpret_cast<const uint8*>(samples), count * sizeof(int16));
        stream.Next += count;
    }
    else
    {
        const int length = river.Num() / sizeof(int16);
        while (count > 0)
        {
            const int offset = int(stream.Next % length);
            const int chunk = FMath::Min(count, length-offset);
            wave.QueueAudio(river.GetData()+offset*sizeof(int16), chunk*sizeof(int16));
            stream.Next += chunk;
            count -= chunk;
        }
    }
}
}

void AWalker::PreparePlaceAudio()
{
    using namespace Farm::PlaceAudio;
    LocalSound = MakeShared<Playback>();
    const auto& bank = Farm::Glenoran::Lane().Last();
    const bool bound = LocalSound->Site.Bind({bank.X, Farm::Glenoran::Bank(bank.X), Farm::Glenoran::WaterZ});
    ensure(bound);
}

void AWalker::UpdatePlaceAudio(float Dt, double shoreline, const TArray<uint8>& river)
{
    using namespace Farm::PlaceAudio;
    RiverLevel = 0.;
    const bool talking = Day.SpeechTime > 0. || Day.Choice != Farm::Aim::None;
    const double step = LocalSound->ActiveStep(Day.Time, Dt);
    LocalSound->Update({Position.X, Position.Y, Position.Z + Day.Stance},
                       shoreline, step, Day.Inside ? 0. : Prefs.Volume, talking, RainLevels.PlaceGain);
    for (std::size_t i = 0; i < MaxVoices; ++i)
    {
        const auto& voice = LocalSound->Mix.Slots[i];
        auto* component = PlaceComponents[i].Get();
        if (voice.Stop)
        {
            component->Stop();
            component->SetSound(nullptr);
        }
        if (voice.Id.empty()) continue;
        if (voice.Paused)
        {
            component->SetPaused(true);
            continue;
        }
        if (voice.Start)
        {
            // A stopped procedural wave can still have a pending reset on
            // the mixer thread. The component gets a fresh queue on entry.
            auto* wave = NewObject<USoundWaveProcedural>(component);
            wave->SetSampleRate(Farm::WheelSound::Rate);
            wave->NumChannels = 1;
            wave->Duration = INDEFINITELY_LOOPING_DURATION;
            wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
            component->SetSound(wave);
        }
        auto* wave = CastChecked<USoundWaveProcedural>(component->Sound);
        Farm::PlaceAudio::Feed(*wave, LocalSound->Streams[i], voice, Day.Time, river);
        component->SetVolumeMultiplier(voice.Gain);
        component->SetPaused(false);
        if (voice.Start) component->Play();
        if (voice.Type == Kind::River) RiverLevel = voice.Gain;
    }
}

void AWalker::ObservePlaceAudio(FJsonObject& state) const
{
    using namespace Farm::PlaceAudio;
    int live = 0, playing = 0, queued = 0;
    double wheel = 0.;
    for (int i = 0; i < PlaceComponents.Num(); ++i)
    {
        const auto* component = PlaceComponents[i].Get();
        if (component->IsPlaying()) ++live;
        if (auto* wave = Cast<USoundWaveProcedural>(component->Sound))
            queued += wave->GetAvailableAudioByteCount();
        const auto& voice = LocalSound->Mix.Slots[i];
        if (component->IsPlaying() && component->GetPlayState() != EAudioComponentPlayState::Paused)
        {
            ++playing;
            if (voice.Type == Kind::Wheel) wheel = component->VolumeMultiplier;
        }
    }
    state.SetNumberField(TEXT("place_voices"), live);
    state.SetNumberField(TEXT("place_playing"), playing);
    state.SetNumberField(TEXT("place_queued_bytes"), queued);
    state.SetNumberField(TEXT("place_starts"), LocalSound ? LocalSound->Mix.Starts : 0);
    state.SetNumberField(TEXT("place_stops"), LocalSound ? LocalSound->Mix.Stops : 0);
    state.SetNumberField(TEXT("place_candidates"), LocalSound ? LocalSound->Candidates : 0);
    state.SetNumberField(TEXT("wheel_gain"), wheel);
    state.SetNumberField(TEXT("bend_gain"), RiverLevel);
    state.SetNumberField(TEXT("wheel_distance"), LocalSound ? LocalSound->Site.WheelDistance : 0.);
    state.SetBoolField(TEXT("wheel_screened"), LocalSound && LocalSound->Site.Screened);
}
