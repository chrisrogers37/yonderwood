#include "../Game/Yonderwood/Source/Yonderwood/PortableRecovery.h"
#include <cassert>

using namespace Farm::Portable;

static const PlacesList Home{"fixture.home"};
static const PlacesList Both{"fixture.neighbor", "fixture.home"};

// Give malformed documents a matching checksum to test more than integrity.
static std::string WithCheck(const std::string& body)
{
    return body + "check " + std::to_string(Codec::Checksum(body)) + "\n";
}

static void RejectDamaged(Checkpoint& slot, World& live, const std::string& incoming)
{
    const auto before = Encode(live);
    const auto saved = slot.LastGood();
    assert(!before.empty() && !saved.empty() && before != saved && incoming != saved);
    const auto reject = [&](const std::string& bytes)
    {
        assert(!slot.Restore(bytes, live, {}, Both));
        assert(Encode(live) == before);
        assert(slot.LastGood() == saved);
    };
    for (std::size_t i = 0; i < incoming.size(); ++i)
    {
        reject(incoming.substr(0, i));
        auto damaged = incoming;
        damaged[i] ^= 1;
        reject(damaged);
    }
    reject(incoming + '\0');
    reject(std::string(4096, 'X'));
    auto body = incoming.substr(0, incoming.find("check "));
    auto future = body;
    future.replace(0, 7, "world 3");
    reject(WithCheck(future));
    const auto start = body.find("pail ");
    const auto end = body.find('\n', start) + 1;
    const auto pail = body.substr(start, end - start);
    reject(WithCheck(body.substr(0, start) + body.substr(end)));
    reject(WithCheck(body.substr(0, start) + pail + body.substr(start)));
    reject(WithCheck(body.substr(0, start) + "pail bad / 1\n" + body.substr(end)));
    reject(WithCheck(body.substr(0, body.rfind("area "))));
}

int main()
{
    World farm;
    farm.Visitor = {"fixture.home", 3};
    farm.Bucket = {"fixture.home.pail.0", "", true};
    assert(AddArea(farm, "fixture.home"));
    farm.Areas.at("fixture.home").Rings = 2;
    assert(Advance(farm, 60120));
    Checkpoint slot;
    World live = farm;
    assert(!slot.Restore(slot.LastGood(), live, {}, Home));
    assert(slot.LastGood().empty() && Encode(live) == Encode(farm));

    assert(slot.Record(farm, {}, Home, 1));
    const auto old = slot.LastGood();
    assert(old == Encode(farm, 1));
    live.Bucket.Full = false;
    assert(slot.Restore(slot.LastGood(), live, {}, Home));
    assert(Encode(live) == Encode(farm));
    assert(slot.Restore(slot.LastGood(), live, {}, Both));
    assert(slot.LastGood() == old && live.Areas.size() == 2);
    assert(Cross(live, {}, "fixture.home", "fixture.neighbor"));
    assert(Rest(live, {}, "fixture.neighbor.yard.well"));
    assert(Advance(live, 111600));
    const auto away = Encode(live);
    assert(!away.empty());
    RejectDamaged(slot, live, away);

    for (const Activity busy : {Activity{true,false,false}, Activity{false,true,false},
                                Activity{false,false,true}})
    {
        assert(!slot.Record(live, busy, Both));
        assert(!slot.Restore(old, live, busy, Both));
        assert(!slot.Restore(away, live, busy, Both));
        assert(slot.LastGood() == old && Encode(live) == away);
    }
    assert(!slot.Record(live, {}, Both, 1));
    assert(!slot.Record(live, {}, Both, 3));
    World invalid = live;
    invalid.Areas.at("fixture.home").Next.clear();
    assert(!slot.Record(invalid, {}, Both));
    for (const auto& wrong : {Home, PlacesList{}, PlacesList{"fixture.home", "fixture.home"},
                              PlacesList{"fixture.home", "fixture.elsewhere"}})
    {
        assert(!slot.Record(live, {}, wrong));
        assert(!slot.Restore(away, live, {}, wrong));
        assert(slot.LastGood() == old && Encode(live) == away);
    }

    World recovered;
    assert(slot.Restore(slot.LastGood(), recovered, {}, Both));
    assert(recovered.Visitor.Place == "fixture.home" && recovered.Bucket.Rest.empty());
    assert(slot.Record(live, {}, Both));
    assert(slot.LastGood() == away);
    RejectDamaged(slot, recovered, old);
    const auto migrated = Encode(recovered);
    assert(!slot.Restore(old, recovered, {}, {"fixture.neighbor"}));
    assert(!slot.Restore(old, recovered, {}, {"fixture.home", "fixture.home"}));
    assert(slot.LastGood() == away && Encode(recovered) == migrated);
    assert(slot.Restore(slot.LastGood(), recovered, {}, Both));
    assert(Encode(recovered) == away);
    assert(slot.Restore(old, recovered, {}, Both));
    assert(slot.LastGood() == old);
    assert(slot.Restore(away, recovered, {}, Both));
    assert(slot.LastGood() == away && Encode(recovered) == away);
}
