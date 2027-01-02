# A Forecast That Holds

Two players who reach the same weather region at the same world time get the same forecast when their world seed and climate data match. The farm and Glenoran share the valley forecast. The [road rehearsal](climate-crossing.md) uses two independent regions. The valley keeps its original odds and the neighbor uses the rain control. A preview changes the light without moving the forecast clock.

## Ask once at the world endpoint

Use the [climate file](Climate.md) to map a new place into an existing region. One place binding is enough. For independent draws, add a weather region and bind the place to it. Only add a profile when the settings differ. Update the revision and package each change with a new build ID. A profile change reinterprets that region’s draws without moving the sequence elsewhere.

The player owns one `Farm::Weather::Endpoint`. Update it with a long-lived immutable catalog, the world seed, the current place ID and **absolute world hours**. A rejected change leaves the previous binding and result intact. The endpoint retains the resolved binding until the catalog or place changes. Keep the same catalog alive for the entire binding. Read `AWalker::Forecast()` after the update and before the next change. Motion still uses active seconds. A preview never moves the world clock.

For a dormant region, use `Weather::At(catalog, seed, regionId, worldSeconds)` or `Weather::ForPlace(catalog, seed, placeId, worldSeconds)` in `WeatherForecast.h`. These take **seconds**. Use `Weather::WorldSeconds` to convert hours. No frame count, registration order, active duration or placement random stream participates.

Each 14,400-second valley period includes its first second and excludes the next boundary. Day zero starts at midnight. A fixed 64-bit draw from seed, weather region ID and period selects a target using cumulative bin ends of 4,500, 7,500, 9,000 and 10,000 for clear, overcast, rain and mist. Consecutive periods can agree. The start of a changed period retains the previous controls and eases into the new ones for 1,200 world seconds. The first period and repeated conditions stay settled. One boundary needs one new lookahead. Even a long jump resolves at most three periods.

## Reproduce the example

With `valley-1` and seed 61226 the valley changes from overcast to clear at 20:00. The cloud control is 0.8 on the boundary, 0.475 ten minutes later and 0.15 after twenty minutes. At 07:00 the next day the target is clear whether you walked, waited or restored the test morning.

```sh
c++ -std=c++17 -Wall -Wextra -Werror Tools/test_weather_schedule.cpp Game/Yonderwood/Source/Yonderwood/ClimateImport.cpp -o /tmp/yonderwood-schedule
/tmp/yonderwood-schedule
/tmp/yonderwood-schedule --sample valley.farm 20
/tmp/yonderwood-schedule --catalog fixture.neighbor 16.7 < Game/Yonderwood/Content/Tuning/climates.json
python3 -B -m unittest discover -s Tools -p 'test_weather*.py'
python3 -B -m unittest discover -s Tools -p test_forecast_walk.py
```

The command prints pinned seed, revision, region, profile, period, previous, current, next, blend, cloud, precipitation, mist and wind. The four event IDs run from 0 to 3 in the order above. The other C++ suites cover the clock, draws, transitions and cached endpoint. Run `python3 -B Tools/playtest.py forecast_walk` on the packaged Mac build. Full verification also checks the two-place route in both orders and compares the packaged observations with the independent default data pins. Update those pins deliberately when changing the ordinary package. The test-only second step uses the normal clock with the world rate at zero. It gives players no new control or save slot.
