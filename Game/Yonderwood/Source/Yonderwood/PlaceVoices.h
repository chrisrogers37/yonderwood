#pragma once

#include "PlaceEmitters.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>

namespace Farm::PlaceAudio
{
struct Voice
{
    std::string Id; // Empty marks a free component. Never retain an emitter's view.
    Kind Type{};
    double Gain = 0., Envelope = 0.;
    bool Start = false, Stop = false, Paused = false;
};

struct Voices
{
    std::array<Voice, MaxVoices> Slots{};
    std::size_t Starts = 0, Stops = 0;

    // Consume edges each update, stopping the old component before a same-slot start.
    void Update(const Selection& heard, double dt, double volume, bool talking)
    {
        const auto count = volume > 0. ? std::min(heard.Count, MaxVoices) : 0;
        const double blend = dt > 0. ? -std::expm1(-dt/.1) : 0.;

        // Retire missing sources first. Changes in signal rank never move a voice.
        for (auto& voice : Slots)
        {
            voice.Start = voice.Stop = false;
            if (voice.Id.empty()) continue;
            bool retained = false;
            for (std::size_t i = 0; i < count; ++i)
            {
                const auto& signal = heard.Signals[i];
                if (signal.Id == voice.Id && signal.Type == voice.Type)
                    retained = true;
            }
            if (!retained)
            {
                voice.Id.clear();
                voice.Gain = voice.Envelope = 0.;
                voice.Paused = false;
                voice.Stop = true;
                ++Stops;
            }
            else voice.Paused = blend == 0.;
        }
        if (blend == 0.) return;

        for (std::size_t i = 0; i < count; ++i)
        {
            const auto& signal = heard.Signals[i];
            if (signal.Id.empty()) continue;
            if (std::any_of(heard.Signals.begin(), heard.Signals.begin()+i,
                    [&](const Signal& prior) { return prior.Id == signal.Id; })) continue;
            auto slot = std::find_if(Slots.begin(), Slots.end(),
                [&](const Voice& voice) { return voice.Id == signal.Id; });
            if (slot == Slots.end())
            {
                slot = std::find_if(Slots.begin(), Slots.end(),
                    [](const Voice& voice) { return voice.Id.empty(); });
                slot->Id = signal.Id;
                slot->Type = signal.Type;
                slot->Start = true;
                ++Starts;
            }
            const double duck = talking && signal.Type == Kind::Wheel ? .35 : 1.;
            slot->Envelope += (signal.Gain*duck - slot->Envelope)*blend;
            slot->Gain = slot->Envelope * std::min(volume, 1.);
        }
    }

    // Preserve cumulative counts so a restart also balances the live voice audit.
    void Reset() { Update({}, 0., 0., false); }
};
}
