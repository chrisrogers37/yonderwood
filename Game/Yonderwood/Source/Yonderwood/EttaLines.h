#pragma once

namespace Farm
{
inline constexpr const char* EttaRequest()
{
    return "Take this over the bridge? Right at the jug in the village.";
}

inline constexpr const char* EttaThanks()
{
    return "You brought me a little bit of summer. Thank you, love.";
}

inline constexpr const char* EttaChamomile()
{
    return "I saw you lay the chamomile out on my bench. Thank you, love.";
}

inline constexpr const char* EttaSeedsHint(){return "She glances at the little bag by the window.";}
inline constexpr const char* EttaJamHint(){return "She saved me a pot of jam in the pantry.";}
inline constexpr const char* EttaLater(){return "Leave it on the step for now.";}

// The low three bits describe the vegetables in the pot, in garden row order.
inline constexpr const char* SupperLine(int Recipe)
{
    constexpr const char* Lines[]={
        "Onion soup. Just the thing.",
        "Oh! Those radishes have a bite.",
        "The turnips are lovely and tender.",
        "Turnips take the edge off a radish.",
        "Look at the gold in those beets!",
        "Red radishes and golden beets!",
        "Beets and turnips. Sweet as can be.",
        "The whole garden in one spoonful!"
    };
    return Lines[Recipe>=0 && Recipe<8?Recipe:0];
}
}
