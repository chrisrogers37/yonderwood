#pragma once

#include "ClimateCatalog.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace Farm::Weather
{
// Forecast callers supply a known weather region and a nonnegative absolute period.
// The byte order, mixer and constants are part of the reproducible schedule.
inline constexpr std::uint16_t Draw(std::uint64_t seed, std::string_view regionId, std::int64_t period)
{
    // FNV-1a over the ID bytes, followed by random access into SplitMix64.
    // All products and additions intentionally wrap at 64 bits.
    std::uint64_t region = 14695981039346656037ULL;
    for (char byte : regionId)
        region = (region ^ static_cast<unsigned char>(byte)) * 1099511628211ULL;

    constexpr auto mix = [](std::uint64_t value) {
        value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
        value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
        return value ^ (value >> 31);
    };
    const auto step = static_cast<std::uint64_t>(period) + 1;
    return static_cast<std::uint16_t>(mix(mix(seed ^ region) + step * 0x9e3779b97f4a7c15ULL) % 10000);
}

inline constexpr std::optional<Climate::Event> Select(const std::array<std::uint16_t, 4>& bins,
                                                      std::uint32_t draw)
{
    constexpr std::array<Climate::Event, 4> order{
        Climate::Event::Clear, Climate::Event::Overcast, Climate::Event::Rain, Climate::Event::Mist};
    std::uint32_t total = 0;
    for (auto width : bins) total += width;
    if (total != 10000 || draw >= total) return std::nullopt;

    std::uint32_t end = 0;
    for (unsigned i = 0; i < bins.size(); ++i)
    {
        end += bins[i];
        if (draw < end) return order[i];
    }
    return std::nullopt;
}
}
