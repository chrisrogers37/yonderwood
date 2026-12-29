#pragma once

namespace Farm
{
inline constexpr const char* PotterHello(bool HasJar,bool Remembered,bool Familiar=false,bool Chamomile=false)
{
    if(HasJar)return "My jar! I'd know those gold diamonds anywhere.";
    if(Remembered)return "Cade! No jar this time. You came to see me!";
    if(Chamomile)return "Is that chamomile, Cade? I can smell it over the wet clay.";
    if(Familiar)return "Back again, Cade? I'm glad of the company.";
    return "Come closer. See how the clay spins on the wheel?";
}

inline constexpr const char* PotterThanks()
{
    return "Thank you! These flowers are for Etta. Come back for a chat.";
}

inline constexpr const char* PotterLater()
{
    return "Stay and watch if you like. I enjoy the company.";
}
}
