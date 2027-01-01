#pragma once
#include <cstdint>
#include <string_view>

namespace Farm::Canopy
{
// The same place-local tree keeps its appearance when moved or rebuilt.
// FNV-1a over the qualified ID bytes. This seed is never an identity.
constexpr std::uint32_t DetailSeed(std::string_view QualifiedId)
{
    std::uint32_t Seed=2166136261u;
    for(unsigned char Byte:QualifiedId)Seed=(Seed^Byte)*16777619u;
    return Seed;
}

// Replace only the old branch and leaf draws on the layout stream. Call
// once per replaced crown after the original trunk and roots. Future
// changes to foliage density belong on a separate DetailSeed stream.
template<class Stream>
void AdvancePine(Stream& Layout)
{
    // Seven tiers of seventeen samples, including the unmeshed first
    // sample. Each drew radius, vertical jitter and shade.
    for(int I=0;I<7*17*3;++I)(void)Layout.FRand();
}

template<class Stream>
void AdvanceBroadleaf(Stream& Layout,bool Oak)
{
    // VRand rejects points outside the unit sphere. Replay it in order
    // on the caller's stream or every subsequent blocker can move.
    for(int Branch=0;Branch<(Oak?13:6);++Branch){
        for(int I=0;I<3;++I)(void)Layout.FRand(); // reach, rise, colour
        for(int Twig=0;Twig<(Oak?32:5);++Twig){
            (void)Layout.VRand();
            (void)Layout.FRand();
            if(Oak)for(int Leaf=0;Leaf<10;++Leaf){
                (void)Layout.VRand(); // offset
                (void)Layout.VRand(); // stem
                (void)Layout.VRand(); // side
                (void)Layout.FRand();
            }
        }
    }
}

template<class Stream>
void AdvanceWillow(Stream& Layout)
{
    // Seven limbs, eight buds per limb, five hanging fans per bud.
    // Verges and shingle continue on this stream.
    constexpr int PerBud=2+5*4;
    constexpr int PerLimb=3+8*PerBud;
    for(int I=0;I<7*PerLimb;++I)(void)Layout.FRand();
}
}
