#pragma once

#include "BreezeResponse.h"
#include "ClimateCatalog.h"
#include "StormMotion.h"

namespace Farm::Storm
{
// One per active observer. Read the blended channels after committing the
// world endpoint. Only a new outing clears the history, never a place change.
struct Response
{
    Motion History;
    ValleyAir::Frame Air = ValleyAir::Sample(0.);
    BreezeResponse::Wind Breeze = BreezeResponse::Read(Air);
    double WindGain = 1., Rain = 0.;

    void Advance(double seconds, const Climate::Environment& channels)
    {
        WindGain = channels.Wind;
        Rain = channels.Precipitation;
        History.Advance(seconds, WindGain);
        Air = History.At(seconds);
        Breeze = BreezeResponse::Read(Air);
    }
};
}
