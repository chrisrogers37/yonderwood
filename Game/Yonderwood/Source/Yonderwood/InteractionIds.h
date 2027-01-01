#pragma once

namespace Farm
{
// Rehearsal observations and object audio depend on these numbers.
// Give each new interaction kind a fresh value. Never reuse or renumber one.
// Individual objects have separate instance IDs.
enum class Aim {
    None = 0,
    Shelf = 1,
    Near = 2,
    Far = 3,
    Berries = 4,
    Lake = 5,
    Door = 6,
    Greet = 7,
    Pat = 8,
    Garden = 9,
    Post = 10,
    Barn = 11,
    Pot = 12,
    Table = 13,
    Occupied = 14,
    Hay = 15,
    Blanket = 16,
    Parcel = 17,
    Eat = 18,
    Join = 19,
    Seeds = 20,
    Pantry = 21,
    Crock = 22,
    Potter = 23,
    Fergus = 24,
    Lantern = 25,
    Workbox = 26,
    Lavender = 27,
    Bench = 28,
    Spinner = 29,
    Bell = 30,
    Stone = 31,
    Badge = 32,
    Hollow = 33,
    Rustle = 34,
    Chimes = 35,
    Scales = 36,
    Well = 37,
    Boat = 38,
    Chamomile = 39,
    HerbBench = 40,
    ClimbLoft = 41,
    LeaveLoft = 42,
    Marigold = 43,
    Yarrow = 44,
    Pail = 45,
    DrawWater = 46,
    Trough = 47,
    PailRest = 48,
};

constexpr int InteractionId(Aim Item)
{
    return static_cast<int>(Item);
}

constexpr int ObjectNoiseSeed(Aim Item)
{
    return 8947 + InteractionId(Item);
}
}
