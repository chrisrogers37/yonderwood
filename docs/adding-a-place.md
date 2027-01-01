# Register another test place

This pilot uses local C++ data in [PlaceExamples.h](../Game/Yonderwood/Source/Yonderwood/PlaceExamples.h). Only the opt-in rehearsal mounts it. The real farm still reads its eight traced paths and builds nine named connections, in their original drawing order. Adding a test place never changes the farm seed, its trail manifest or its meadow clearing.

## Place a third yard

Start with a new `Place` and its own data. Add it to a `Region` before loading the registry. IDs are case sensitive. Each dot separates nonempty components made of lowercase ASCII letters, digits and hyphens. A place ID starts with the region ID. Routes and objects have local IDs. Join only at the boundary between those two scopes. Labels, coordinates, array order and filenames are free to change.

The second road ends at −520 cm on the X axis. This example starts there and turns the third yard so its road continues west. All distances are centimeters. Positive Unreal yaw turns +X toward +Y, with Z up. Bell sockets are cord contacts, with local +X pointing toward the visitor.

```cpp
using namespace Farm::Places;
auto data = Example();
data.Places.push_back({
    "fixture.third", {{-520,0,0},180},
    {{"road",{{0,0,0},{520,0,0}}}},
    {{"yard.bell",Kind::Bell,{320,90,118},-90},
     {"yard.well",Kind::DecorativeWell,{210,-150,0},90}}});
data.Crossings.push_back({"fixture.crossing.next",
    {"fixture.neighbor","road",true}, {"fixture.third","road",false}});
Anchor(data, {371,-913,61});
Registry places;
if (!places.Load(data)) return false;
```

Use `true` for a route’s last point and `false` for its first. Each endpoint participates in at most one reciprocal crossing. Check that the two world points meet when the road is continuous. The registry checks references and geometry. It allows crossings to join separated endpoints. A failed load keeps the previous world. Read `Error()` for the reason. After a successful reload, resolve IDs again before using pointers.

`Frame::World` and `Local` convert between place and world. `ObjectPoint` composes the local object yaw with the place yaw. `TerrainZ` samples a supplied local height function. The pilot limits positions to ±1,000,000 cm per axis, including transformed points. Authored yaw is within ±360 degrees. The example uses level ground.

## Use and verify

Bind a validated region to one `Behavior` per outing, constructed with the player’s `FarmObjects` hand. Advance the hand and the behavior once each per active tick. A second bell can ring at 0.9 seconds. The first remains on cooldown until 2.8 seconds. Reloading keeps state for matching IDs and kinds. Only the home garden well fills the held home pail. A decorative well can turn without dispensing water.

Run the five `Tools/test_place_*.cpp` suites with a C++17 compiler, then `python3 -B -m unittest discover -s Tools -p 'test_place_*.py'`. With a matching packaged build, `python3 -B Tools/playtest.py place_walk` replays the gate and bridge with the original host, each yard, and both orders. It compares blocker bounds, trail geometry, walk positions and standability samples along every host trail at intervals of at most 50 cm. Separate fixture starts check the cords. Restart removes the fixtures.

The third-place regression adds one place and one crossing in the test input. It touches **zero shared source files** and adds no per-town branches. A contributor can add the same data to the fixture producer in one file. The linear lookup and whole-region validation suit a small test set. This pilot does not implement streaming, saves, travel between regions or collision for the decorative trial meshes.
