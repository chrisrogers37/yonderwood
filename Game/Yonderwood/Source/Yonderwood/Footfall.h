#pragma once
#include "Footing.h"

namespace Farm
{
// One player, one footstep channel. Reset with {} alongside Footing::Spawn.
// Feed committed events in sequence, then consume once per active audio tick.
struct Footfall
{
    std::uint64_t Takeoffs = 0, Strides = 0, Landings = 0, Queued = 0;
    int HitMaterial = -1;
    Footing::XY Hit{};
    double HitTime = -1.;

    // Both offsets are in cm, relative to the separately smoothed view base.
    static double Eye(const Footing::State& S) { return .55 * S.Wave(); }
    static double Carry(const Footing::State& S) { return .40 * S.Wave(); }

    // Four alternating earth/stone and timber samples, repeated with a
    // slightly stronger attack level for landings. Apply before PCM clamping.
    static constexpr int BankSize = 8;
    static constexpr int Variant(int Index) { return Index % 4; }
    static constexpr double Gain(int Index) { return Index < 4 ? 1. : 1.12; }

    void Receive(const Footing::Event& E, bool Audible)
    {
        if (!Audible) Pending = -1;
        if (E.Id <= LastId) return;
        LastId = E.Id;
        if (E.Type == Footing::Kind::Takeoff)
        {
            ++Takeoffs;
            return;
        }
        const bool Landing = E.Type == Footing::Kind::Landing;
        if (Landing)
        {
            ++Landings;
            HitMaterial = E.Floor.Material;
            Hit = E.At;
            HitTime = E.Time;
        }
        else ++Strides;

        // A touchdown wins if both contacts reach the mixer in one update.
        if (!Audible || (!Landing && Pending >= 4)) return;
        const int Surface = E.Floor.Material == 1 ? 2 : 0;
        Pending = (Landing ? 4 : 0) + Surface + int((Landing ? Landings : Strides) & 1);
    }

    int Consume(bool Audible)
    {
        const int Index = Audible ? Pending : -1;
        Pending = -1;
        if (Index >= 0) ++Queued;
        return Index;
    }

private:
    std::uint64_t LastId = 0;
    int Pending = -1;
};
} // namespace Farm
