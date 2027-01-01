#include "../Game/Yonderwood/Source/Yonderwood/RiverPassage.h"
#include "../Game/Yonderwood/Source/Yonderwood/NearbyQueries.h"
#include <cassert>
#include <iostream>
#include <limits>

namespace
{
using namespace Farm;
using namespace Farm::River;
using Footing::XY;

struct Scene
{
    Nearby::Index Walls;
    double Water = 0., Ceiling = std::numeric_limits<double>::infinity();
    bool Authored = true, Crest = false, Pocket = false;
    double Riser = 0.;
    Footing::Support Ground(XY p) const
    {
        if (Crest) return {1.05 * (1. - p.X * p.X / 9.), 0, 1};
        return {p.X > 0. ? Riser : 0., Riser > 0. && p.X > 0. ? 1 : 0, 1};
    }
    double Depth(XY p) const { return Pocket && std::abs(p.X) > 1. ? 0. : Water; }
    bool Gap(XY) const { return Authored; }
    double Roof(XY) const { return Ceiling; }
    Reject Clear(XY from, XY to) const
    {
        if (std::abs(to.X) > 10.) return Reject::Boundary;
        return Nearby::ClearPath(Walls, from, to, 31.) ? Reject::None : Reject::Wall;
    }
};

Footing::State Start(const Scene& scene, double z = 0., double vz = 0.)
{
    auto feet = Footing::Spawn({-3.,0.}, scene.Ground({-3.,0.}));
    feet.Z = z;
    feet.VZ = vz;
    feet.Airborne = z > 0.;
    return feet;
}

void Refused(const Scene& scene, Footing::State feet, Reject expected, bool permit = true,
             XY to = {3.,0.}, double dt = .01)
{
    const auto before = feet;
    auto result = Advance(feet, to, dt, 630., true, true, permit, scene);
    assert(result.Why == expected && !result.Motion.Accepted && result.Motion.Count == 0);
    assert(feet.At.X == before.At.X && feet.At.Y == before.At.Y && feet.Z == before.Z);
    assert(feet.VZ == before.VZ && feet.Airborne == before.Airborne && feet.Time == before.Time);
    assert(feet.Sequence == before.Sequence && feet.JumpHeld == before.JumpHeld);
}
}

int main()
{
    Scene scene;
    scene.Water = 39.;
    auto feet = Start(scene);
    auto wade = Advance(feet, {3.,0.}, .06, 104., false, false, false, scene);
    assert(wade.Why == Reject::None && !wade.Deep && feet.At.X == 3.);
    scene.Water = 39.001;
    Refused(scene, Start(scene), Reject::Depth); // can't launch from deep water
    scene.Pocket = true;
    feet = Start(scene);
    auto walk = Advance(feet, {3.,0.}, .06, 104., false, false, false, scene);
    assert(walk.Why == Reject::Depth && walk.Deep && feet.At.X == -3.);
    Refused(scene, Start(scene, 50.), Reject::Depth, false);
    scene.Authored = false;
    Refused(scene, Start(scene, 50.), Reject::Outside);
    scene.Authored = true;
    Refused(scene, Start(scene, 39.), Reject::Clearance);
    scene.Water = 50. - .5 * Footing::Gravity * .005 * .005;
    Refused(scene, Start(scene, 50.), Reject::Clearance); // exact surface contact
    scene.Water = 39.001;
    feet = Start(scene, 50.);
    auto flight = Advance(feet, {3.,0.}, .01, 630., false, false, true, scene);
    assert(flight.Why == Reject::None && flight.Deep && feet.Airborne && feet.At.X == 3.);

    scene.Crest = true;
    Refused(scene, Start(scene, 1., -1.), Reject::Landing);
    scene.Water = 0.;
    feet = Start(scene, 1., -1.);
    auto hit = Advance(feet, {3.,0.}, .01, 630., false, false, true, scene);
    assert(hit.Why == Reject::None && !feet.Airborne && hit.Motion.Count == 1);
    const auto& event = hit.Motion.Events[0];
    assert(event.Type == Footing::Kind::Landing && event.At.X > -1. && event.At.X < 0.);
    assert(event.Floor.Z > 0.9 && feet.Floor.Z == 0.);
    scene.Crest = false;

    scene.Riser = 26.;
    Refused(scene, Start(scene), Reject::Support);
    scene.Riser = 5.;
    Refused(scene, Start(scene), Reject::Support); // insufficient lift before the face
    scene.Riser = 0.;
    scene.Ceiling = 2.;
    Refused(scene, Start(scene), Reject::Headroom);
    scene.Ceiling = 50.1; // apex 50.186 at 20 ms, midpoint 50.000 at 40 ms
    Refused(scene, Start(scene, 50., 18.6), Reject::Headroom, true, {-3.,0.}, .08);
    scene.Ceiling = 100.;
    feet = Start(scene);
    auto noJump = Advance(feet, {3.,0.}, .01, 630., true, false, false, scene);
    assert(noJump.Why == Reject::None && !feet.Airborne && feet.JumpHeld);
    auto held = Advance(feet, {-3.,0.}, .01, 630., true, true, true, scene);
    assert(held.Why == Reject::None && !feet.Airborne);
    Refused(scene, feet, Reject::Support, true, {4.01,0.});
    feet.At.X = -9.;
    Refused(scene, feet, Reject::Boundary, true, {-11.,0.});

    assert(scene.Walls.Insert({-.1,30.9,.1,32.}));
    for (double x : {-3.,3.}) assert(scene.Clear({x,0.}, {x,0.}) == Reject::None);
    Refused(scene, Start(scene, 50.), Reject::Wall);
    std::cout << "River passage passed. Walk 39, block 39.001, fly 50 cm. Crest contact x="
              << event.At.X << " z=" << event.Floor.Z << " cm. Swept 31 cm radius blocked graze.\n";
}
