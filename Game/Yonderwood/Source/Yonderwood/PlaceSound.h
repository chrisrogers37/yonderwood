#pragma once

#include "MillSoundSite.h"
#include "PlaceVoices.h"
#include "WheelSound.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace Farm::PlaceAudio
{
// The mixer owns the read head. Top up a short block only when needed.
// A newly audible wheel joins the moving paddle, including after a mute.
struct Stream
{
    static constexpr int Capacity = 5760; // 240 ms, mono samples
    static constexpr int Low = 3840; // refill before 160 ms remain
    static constexpr int Tolerance = WheelSound::Rate * 75 / 1000;
    std::int64_t Next = 0;
    std::int64_t Previous = 0;

    int Refill(int available, double seconds, bool start, bool timed = true)
    {
        if (available >= Low) return 0;
        const std::int64_t now = std::llround(seconds * WheelSound::Rate);
        // A stalled game thread may starve the queue. Resume at the current
        // phase instead of replaying missed impacts as a burst.
        if (start || !available) Next = now;
        Previous = Next;
        // The game caps long frames. Correct a sustained skew against the
        // queued tail, even if the mixer never quite ran out of samples.
        if (timed && std::abs(Next - now - available) > Tolerance)
            Next = now + available;
        return Capacity - available;
    }
};

struct Playback
{
    Riverside Site;
    Voices Mix;
    std::array<Stream, MaxVoices> Streams{};
    std::size_t Candidates = 0;
    double LastTime = 0.;

    double ActiveStep(double now, double dt)
    {
        // Closing the pause menu can spend a frame without advancing play.
        const double step = now > LastTime ? dt : 0.;
        LastTime = now;
        return step;
    }

    void Update(Places::Vec ear, double shoreline, double dt, double volume, bool talking, double transmission = 1.)
    {
        auto heard = Site.Listen(ear, shoreline);
        for (std::size_t i = 0; i < heard.Count; ++i)
            heard.Signals[i].Gain *= transmission;
        Candidates = heard.Candidates;
        Mix.Update(heard, dt, volume, talking);
    }
};
}
