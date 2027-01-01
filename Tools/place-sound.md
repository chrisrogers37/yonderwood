# Local sound on the riverside walk

Follow the waterwheel sign after the bridge. Pause on the path, walk towards the miller, then step right to see the wheel. Listen once more from the stone wall. Back at the house the active place count and the queued place audio should both be zero.

## Adding another source

Use one owner ID and one local ID per sound. Supply the place's frame, an anchor in local centimetres and inner and outer radii. Keep simulation and interaction state independent of the voice. The game registers the wheel and the Glenoran bend in MillSoundSite.h. A third instance using the same sound needs one binding and an approach and removal test. The controller, component pool, clock and seed table stay unchanged.

```cpp
using namespace Farm::PlaceAudio;
Emitters sources;
Farm::Places::Frame site{{10000.,2000.,40.},90.};
bool bound = sources.Bind("fixture.yard",site,{"wheel",Kind::Wheel,{120.,20.,5.},700.,3600.});
Selection selected = sources.Select({9980.,2120.,45.});
sources.Retire("fixture.yard");
```

Check the return from Bind. It rejects invalid identifiers and duplicate qualified names. Selection borrows identity until retirement. Voices copies the chosen names. Let the next update stop missing sources, including while paused. Reuse bindings when a player turns around. Retire is for unloading the owner and scans registered entries. The nearby index visits only the listener's cell during normal updates. Large radii cover more cells at registration.

## Sound and space

Unreal supports inner radii, falloff distances, occlusion traces, filtering and interpolation in its [sound attenuation controls](https://dev.epicgames.com/documentation/unreal-engine/sound-attenuation-in-unreal-engine?lang=en-US). The existing non-spatialized procedural mix uses game-controlled gain. Here, distance, a segment against the authored stone volume, and smoothing share the same inputs as the visible wheel and wall. This avoids a second distance multiplier and needs no collision trace or new attenuation asset. There is no stereo direction or room simulation.

- The wheel starts fading at 18 m and falls silent by 52 m. The west road and east bank cut its reach much shorter. The deck stays silent. A narrow opening carries the softened beat to the fork by the painted sign before the rim is visible. The mill's ground floor and annex use the builder's local dimensions. Measure the part of the ray inside these volumes. A glancing corner softens the beat slightly. At two metres of obstruction the wheel reaches 30% of its open level. The original shoreline function controls the reach at Glenoran.
- One revolution takes 18 active seconds. The 24 boards strike 750 ms apart. A brace adds weight every third board. Catching spray, drops and the load vary with contact number. Re-entry seeks to the current phase. The wheel eases towards 35% of its normal gain during a conversation. Dialogue is presented as existing text.
- Two components serve all local emitters. Each active voice queues up to 5,760 mono 16-bit samples at 24 kHz. Master volume scales the smoothed level. Pause holds the voice. Mute, departure and returning to the doorstep stop playback and detach the queue. The master music settings, stream, footfalls and one-shot interactions have their own controls.

## Reproducing the check

From the project root compile Tools/test_mill_sound_site.cpp with C++17 or later. Run `python3 -B -m unittest discover -s Tools -p test_place_sound_walk.py`. On a packaged candidate the required cases include `place_sound_walk`, `place_sound_mix` and `place_sound_controls`. The first compares matched yard probes, tests the silent route and makes twenty rapid returns. The second records the game's fixed-step master. The third checks residual audio on pause and mute and compares the paddle timing before and after twelve menu cycles.

Run `python3 -B Tools/place_sound_levels.py PATH_TO_MIX_RUN` to inspect the seven matched stops and the painted sign. The master includes every sound present. The river gets louder near the wheel even without the timber, and birds can mask a distant strike. The check looks for repeated peaks around the wood's fundamental pitch and measures timing against the visible spray. Listen to the recording as well. Keep recordings and raw frames local.
