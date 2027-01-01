# The village builder’s kit

The pottery faces local +Y with a glazed roof and drying loft. The mill faces −Y with slate, a loading hoist and an attached cottage. Measurements in `VillagePlans.h` use centimetres and +Z up. Both builders share roof courses, timber details and foundation seating. Keep the individual finishes in `KilnHouse.cpp` and `Watermill.cpp`.

## Try a steeper mill roof

From the repository root, run the fixture with assertions enabled.

```sh
c++ -std=c++17 -Wall -Wextra -Werror Tools/test_village_kit.cpp -o /tmp/test_village_kit
/tmp/test_village_kit
```

The fixture adds a variant in two declarations, one frame and one roof. It turns the mill 90 degrees on a slope and changes rise per unit of horizontal run from 0.60 to 0.65. The turn stays in the test. The mill still has 38 tiles per row and 25 rows per side, or 1,900 tiles on the main roof.

| Local height in cm | Original | Trial |
| --- | ---: | ---: |
| Ridge | 790 | 815 |
| Wall seat at 500 cm from ridge | 490 | 490 |
| Eave at 550 cm from ridge | 460 | 457.5 |

To preview just the pitch in the game, make two edits in `Game/Yonderwood/Source/Yonderwood/VillagePlans.h`. Rename the existing `MillRoof` declaration to `OriginalMillRoof`. Immediately after its closing brace, add this line.

```cpp
inline constexpr RoofPlan MillRoof = OriginalMillRoof.WithPitch(.65);
```

Both gables and the roof read the same value. Rebuild and check the verge against each gable, the hoist above the loft doors, the axle side and the distant outline. Longer timbers can change the number of cuts in `Hew`, shifting later wear even with the same seed. The tile count alone cannot predict mesh cost. Undo the preview edits before running the original height checks again.

## Limits

The fixture checks ridge endpoints, door approaches with point probes, wall seating and contacts. Verify player clearance and the moving wheel in play. Quarter turns preserve rectangular collision exactly. Other angles enlarge the enclosing boxes. Keep the ridge aligned with a local axis and use positive runs and pitches. Extreme slopes can miss fixed trim. A new building still needs its own openings, finish, footprint, terrain checks and scene registration. The pitch example changes no movement code.

For a wider closed annex door, change the width in `AnnexDoor` from 96 to 116 cm. Its boards, threshold and sill trim follow the jambs. Check the shutters and braces visually. The wall stays solid, so an opening into a room would need a separate design.

## Measure each view

Run `python3 -B Tools/playtest.py village_cost` alone against the current package. This supplemental run samples each frontage for 15 real seconds at 1280 × 720 after warming up. Compare `pottery.json` and `mill.json` with the same route on the previous build. The samples measure the whole view, including residents, water and other scenery. The `VillageKit` log lines count shell and glass triangles and components separately from residents and the moving wheel.
