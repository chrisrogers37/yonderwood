#pragma once

namespace Farm
{
inline constexpr const char* EttaRequest()
{
    return "Take this over the bridge? Right at the jug in the village.";
}

inline constexpr const char* PotterHello(bool HasJar,bool Remembered)
{
    if(HasJar)return "My jar! I'd know those gold diamonds anywhere.";
    if(Remembered)return "Aldren! No jar this time. You came to see me!";
    return "Come closer. See how the clay spins on the wheel?";
}

inline constexpr const char* PotterThanks()
{
    return "Thank you! These flowers are for Etta. Come back for a chat.";
}

inline constexpr const char* EttaThanks()
{
    return "You brought me a little bit of summer. Thank you, love.";
}

inline constexpr const char* PotterLater()
{
    return "Stay and watch if you like. I enjoy the company.";
}
}
