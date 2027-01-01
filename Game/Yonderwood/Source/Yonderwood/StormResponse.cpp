#include "StormResponse.h"
#include "Evening.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

void AWalker::StopRainSound()
{
    if (RainVoice && RainVoice->Sound)
    {
        RainVoice->Stop();
        RainVoice->SetSound(nullptr);
        ++RainStops;
    }
    RainTexture.Reset();
}

void AWalker::UpdateRainSound(bool Paused, double Aperture, double DistanceCm)
{
    if (!RainVoice) return; // -nosound
    RainLevels = Farm::Storm::RainMix(Storm.Rain, RainExposure(), Aperture, DistanceCm,
        Day.Inside && Position.Z >= 340., Prefs.Volume,
        Day.SpeechTime > 0. || Day.Choice != Farm::Aim::None, Paused);
    if (!RainLevels.Live())
    {
        if (RainVoice->Sound) StopRainSound();
        return;
    }
    if (RainLevels.Paused)
    {
        if (RainVoice->Sound) RainVoice->SetPaused(true);
        return;
    }

    // One bed follows the listener through roofs and place boundaries. A
    // stopped queue may still be draining on the mixer thread when we return.
    const bool start = !RainVoice->Sound;
    if (start)
    {
        auto* wave = NewObject<USoundWaveProcedural>(RainVoice);
        wave->SetSampleRate(Farm::Storm::RainPCM::Rate);
        wave->NumChannels = 1;
        wave->Duration = INDEFINITELY_LOOPING_DURATION;
        wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
        RainVoice->SetSound(wave);
        ++RainStarts;
    }
    auto* wave = CastChecked<USoundWaveProcedural>(RainVoice->Sound);
    // Refill below 100 ms. The controller caps one step at 80 ms.
    constexpr int Capacity = Farm::Storm::RainPCM::Rate * 16 / 100;
    const int available = wave->GetAvailableAudioByteCount() / sizeof(int16);
    if (available < Farm::Storm::RainPCM::Rate / 10)
    {
        int16 samples[Capacity];
        const int count = Capacity - available;
        RainTexture.Render(samples, count, RainLevels);
        wave->QueueAudio(reinterpret_cast<const uint8*>(samples), count * sizeof(int16));
    }
    RainVoice->SetVolumeMultiplier(RainLevels.Gain);
    RainVoice->SetPaused(false);
    if (start) RainVoice->Play();
}

void AWalker::ObserveStorm(FJsonObject& State) const
{
    const bool live = RainVoice && RainVoice->Sound;
    auto* wave = live ? Cast<USoundWaveProcedural>(RainVoice->Sound) : nullptr;
    State.SetNumberField(TEXT("storm_wind"), Storm.WindGain);
    State.SetNumberField(TEXT("storm_travel"), Storm.Air.Travel);
    State.SetNumberField(TEXT("storm_trail"), Storm.History.At(Day.Time - 6.4).Travel);
    State.SetNumberField(TEXT("storm_bend_x"), Storm.Breeze.X);
    State.SetNumberField(TEXT("storm_bend_y"), Storm.Breeze.Y);
    State.SetNumberField(TEXT("storm_rain"), Storm.Rain);
    State.SetNumberField(TEXT("storm_impacts"), StormImpacts);
    State.SetNumberField(TEXT("storm_sheltered"), StormSheltered);
    State.SetNumberField(TEXT("storm_sections"), StormSections);
    State.SetNumberField(TEXT("storm_writes"), double(StormSurfaceWrites));
    State.SetBoolField(TEXT("storm_visible"), StormRipples && StormRipples->IsVisible());
    State.SetNumberField(TEXT("storm_water_z"), Farm::Valley::Water(Farm::XY(Position)));
    State.SetNumberField(TEXT("storm_outside"), RainLevels.Outside);
    State.SetNumberField(TEXT("storm_roof"), RainLevels.Roof);
    State.SetNumberField(TEXT("storm_gain"), live && !RainLevels.Paused ? RainVoice->VolumeMultiplier : 0.);
    State.SetNumberField(TEXT("storm_voices"), live ? 1 : 0);
    State.SetNumberField(TEXT("storm_playing"), live && RainVoice->IsPlaying() && RainVoice->GetPlayState() != EAudioComponentPlayState::Paused ? 1 : 0);
    State.SetNumberField(TEXT("storm_starts"), RainStarts);
    State.SetNumberField(TEXT("storm_stops"), RainStops);
    State.SetNumberField(TEXT("storm_queued_bytes"), wave ? wave->GetAvailableAudioByteCount() : 0);
}
