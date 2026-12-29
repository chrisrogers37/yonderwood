#include "../Game/Yonderwood/Source/Yonderwood/Errand.h"
#include <cassert>

static void CheckFresh(const Farm::Errand& trip)
{
    assert(trip.Available() && !trip.HasJar() && !trip.Returned());
    assert(!trip.Flowers() && !trip.Home() && !trip.Remembered());
}

int main()
{
    Farm::Errand trip;
    CheckFresh(trip);
    for(int day=0;day<3;++day)
    {
        assert(!trip.Visit() && !trip.Visit());
        assert(!trip.Give() && !trip.Arrange());
        trip.Leave();
        trip.Dawn();
        CheckFresh(trip);
    }

    // A pass through the yard doesn't count. Talking again without leaving
    // or waiting beside the wheel overnight is still the same visit.
    assert(!trip.Familiar());
    trip.Visit();
    trip.Chat();
    trip.Dawn();
    trip.Chat();
    assert(!trip.Familiar());
    trip.Leave();
    assert(!trip.Visit() && trip.Familiar());
    CheckFresh(trip);
    trip.Leave();
    trip.Dawn();
    assert(trip.Familiar());

    assert(trip.Take() && !trip.Take() && !trip.Arrange());
    assert(!trip.Visit() && !trip.Visit());
    trip.Leave(); // Decline the exchange.
    for(int day=0;day<30;++day)trip.Dawn();
    assert(!trip.Available() && trip.HasJar() && !trip.Returned());
    assert(!trip.Flowers() && !trip.Home() && !trip.Remembered());

    auto direct=trip;
    assert(!trip.Visit() && trip.Give() && !trip.Give());
    assert(!trip.Available() && !trip.HasJar() && trip.Returned());
    assert(trip.Flowers() && !trip.Home() && !trip.Take());
    trip.Dawn();
    assert(!trip.Visit() && !trip.Remembered());
    trip.Leave();
    trip.Leave();
    for(int day=0;day<30;++day)trip.Dawn();
    assert(trip.Flowers() && !trip.Remembered());
    assert(trip.Visit() && !trip.Visit() && trip.Remembered());
    trip.Leave();
    assert(trip.Arrange() && !trip.Arrange());
    for(int day=0;day<3;++day)
    {
        trip.Dawn();
        assert(trip.Remembered() && trip.Visit() && !trip.Visit());
        assert(!trip.Take() && !trip.Give() && !trip.Arrange());
        assert(!trip.Available() && !trip.HasJar() && trip.Returned());
        assert(!trip.Flowers() && trip.Home());
        trip.Leave();
    }

    // An exchange before the first proximity update is still the same visit.
    assert(direct.Give() && !direct.Visit() && !direct.Remembered());
    direct.Leave();
    assert(direct.Arrange() && !direct.Remembered());
    assert(direct.Visit() && direct.Remembered() && direct.Home());
    direct={};
    CheckFresh(direct);
    assert(!direct.Familiar());
    assert(!direct.Visit() && direct.Take());
}
