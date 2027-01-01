#include "../Game/Yonderwood/Source/Yonderwood/PlaceBehavior.h"
#include <cassert>
#include <limits>
#include <utility>

int main()
{
    using namespace Farm::Places;
    const Instance Bell{"yard.bell", Kind::Bell};
    Region Data{"fixture", {
        {"fixture.home", {}, {}, {Bell, {"yard.well", Kind::GardenWell}, {"pail.0", Kind::Pail}}},
        {"fixture.neighbor", {{1000,2000,40},90}, {}, {Bell, {"yard.well", Kind::DecorativeWell},
                                                       {"pail.0", Kind::Pail}}}
    }, {}};
    const std::string A = "fixture.home.yard.bell", B = "fixture.neighbor.yard.bell";
    const std::string FarmWell = "fixture.home.yard.well", TownWell = "fixture.neighbor.yard.well";
    const std::string Pail = "fixture.home.pail.0", Other = "fixture.neighbor.pail.0";
    Farm::FarmObjects Hand;
    Behavior Outing(Hand);
    auto Tick=[&](double Dt){
        if (std::isfinite(Dt) && Dt>0) Hand.Advance(Dt);
        Outing.Advance(Dt);
    };
    assert(!Outing.Use(A) && Outing.BellAge(A) == -1);
    assert(Outing.Bind(Data));
    assert(!Outing.Use("yard.bell") && !Outing.Use(Pail) && !Outing.Use(FarmWell));
    assert(Outing.BellAge(TownWell) == -1 && !Outing.Full(A));
    assert(!Outing.Use(A, true) && !Outing.Use(TownWell, true));
    assert(Hand.Use(Farm::Aim::Spinner) && !Outing.Use(A));
    Tick(.9);
    assert(Outing.Use(A) && !Outing.Use(A) && !Outing.Use(B));
    assert(Hand.BellAge==10 && Hand.Gesture==0 && !Hand.Use(Farm::Aim::Bell));
    assert(!Outing.Use(TownWell) && !Outing.Draw(FarmWell, Pail));

    Data.Places[0].Objects[0].At = {120,20,5};
    std::swap(Data.Places[0].Objects[0], Data.Places[0].Objects[2]);
    std::swap(Data.Places[0], Data.Places[1]);
    Tick(.45);
    assert(Outing.Bind(Data));
    Tick(0);
    Tick(-1);
    Tick(std::numeric_limits<double>::infinity());
    Tick(std::numeric_limits<double>::quiet_NaN());
    assert(Outing.BellAge(A) == .45 && Outing.BellAge(B) == 10);
    assert(!Outing.Use(B) && !Outing.Use(TownWell));
    Tick(.45);
    assert(Outing.Use(B) && !Outing.Use(TownWell));
    Tick(.9);
    assert(!Outing.Use(A) && Outing.Use(TownWell));
    Tick(.9);
    assert(!Outing.Use(A) && !Outing.Use(B));
    Tick(.1);
    assert(Outing.Use(A) && !Outing.Use(B));
    Tick(.9);
    assert(Outing.Use(B) && !Outing.Draw(FarmWell, Pail));
    Tick(.9);
    assert(!Outing.Use(TownWell));
    assert(!Outing.Draw(TownWell, Other) && !Outing.Draw(FarmWell, Other));
    assert(!Outing.Draw("missing", Pail) && !Outing.Draw(FarmWell, ""));
    assert(!Outing.Draw(A, Pail) && !Outing.Draw(FarmWell, A));
    assert(!Outing.Full(Pail) && !Outing.Full(Other));
    assert(Outing.Draw(FarmWell, Pail) && !Outing.Draw(FarmWell, Pail));
    assert(Outing.Bind(Data) && Outing.Full(Pail) && !Outing.Full(Other));
    Tick(2);
    assert(!Outing.Draw(FarmWell, Pail) && Outing.Use(TownWell));
    assert(!Outing.Use(A));

    for (int Hz : {30, 60, 120})
    {
        Farm::FarmObjects Player;
        Behavior Fixed(Player);
        assert(Fixed.Bind(Data) && Fixed.Use(A));
        for (int Tick = 1; Tick <= Hz * 28 / 10; ++Tick)
        {
            Player.Advance(1.0 / Hz);
            Fixed.Advance(1.0 / Hz);
            if (Tick <= Hz * 9 / 10)
                assert(Fixed.Use(B) == (Tick == Hz * 9 / 10));
            assert(Fixed.Use(A) == (Tick == Hz * 28 / 10));
        }
    }

    // A freshly started outing owns a fresh player and an empty registry.
    Hand = {};
    assert(Outing.Bind({"fixture",{}, {}}));
    assert(Outing.Bind(Data) && !Outing.Full(Pail));
    assert(Outing.Draw(FarmWell, Pail) && !Outing.Use(A));
    Tick(.90);
    assert(!Outing.Use(A) && !Outing.Use(TownWell));
    Tick(.04);
    assert(Outing.Use(B));
    Data.Places.pop_back();
    assert(Outing.Bind(Data));
    assert(!Outing.Use(A) && Outing.BellAge(A) == -1 && Outing.BellAge(B) == 0);
    Data.Places[0].Objects[0].Type = Kind::DecorativeWell;
    assert(Outing.Bind(Data));
    assert(Outing.BellAge(B) == -1 && !Outing.Use(B));
    Tick(.9);
    assert(Outing.Use(B) && !Outing.Draw(B, Other));
}
