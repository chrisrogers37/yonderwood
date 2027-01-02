# One Storm, Many Surfaces

The weather sample describes the valley. A roof changes how it feels at a particular spot. An indoor listener can hear the storm through an open shutter while the rain is hitting the river outside.

## One reading per endpoint

`AWalker::Weather` obtains the blended channels from `WeatherChannels()` after the world clock and movement have settled. It passes those channels and the active play time to one `Farm::Storm::Response`. The on-screen sky preview only adjusts light. Climate probabilities, regional identity and transitions belong to the climate data and forecast. Adding a surface requires no new forecast lookup.

| Need | Read | Owner |
| --- | --- | --- |
| Current wind, gust or bend | `Storm.Air` or `Storm.Breeze` | Active observer |
| Trailing motion | `Storm.History.At(Day.Time - delay)` | Same active observer |
| Rain intensity at an uncovered point | `Storm.Rain` | Blended forecast |
| Roof overlap or transmission | `RainShelter::Nearby`, `Covered`, `Exposure` | Local geometry |
| Loft curtain and window sound | Angle of the corresponding hinge | Current shutter |
| Flow, wheel rotation and fill | Existing independent game clocks and surfaces | Water or mill |

The wind history integrates each change in the original analytic distance against the mean of consecutive gains. Multiplying accumulated distance by the latest gain can drag a plume backwards during a lull. A second read at the same play time can update the forecast without moving the path. A new outing resets the history. A camera or region change keeps it.

The history holds 480 endpoints in a fixed array, including the previous 6.4 seconds needed by the chimney. Dense samples retain the first and latest within each 1/24 second and allow an additional discontinuity. Several changes in a single bucket can be interpolated on a delayed read. Before startup the first incoming gain applies. The sky's noise texture retains its own unit-speed motion.

## Add an example

For another pinned fabric, reuse the existing mesh and hinge. Bind its point in world centimetres. On the owner's active update, read the shared wind once and project it onto the free edge. For a fixed outdoor point, compute transmission at mesh creation. For an opening, use its measured local angle. Multiply that transmission into the flexible weights once. Zero at the pin keeps the root stationary. On re-entry use the current reading. Never replay elapsed events.

This costs one binding and a projection per visible example. A delayed cloth uses one bounded lookup, at most nine binary search steps, in the same history. It requires no additional clock, sound source, history, event draw or persisted field. Add a local test with covered and exposed tips, a halfway opening, a fixed pin and two active rates. Preserve the owner's existing retirement distance.

Water contact is presentation only. Shapes return the visible height, local slope and exposure. The impact pass examines at most 361 world cells and writes one reusable section with 128 rings and 3,072 vertices within 780 cm of the camera. Dry or retired contacts leave the section hidden. The stream, bridge and trough fill remain authoritative. The barn and paddock water marks inherit the water parent's vertical position.

The single rain component follows the listener. Its 24 kHz mono queue holds at most 7,680 bytes. Direct rain and softer roof taps share this stream. Distance to the loft shutter affects direct sound. Apply local place transmission before existing voice envelopes, and apply volume and dialogue ducking on the component so they also affect queued sound. The two place voices retain their original distance limits. A pause holds the queue, a mute releases it and the quiet farm has no rain voice.

## Check the result

Run the five `test_storm_*.cpp` suites with the rule runner, including `ClimateImport.cpp` for the combined response test. Run `python3 -B -m unittest discover -s Tools -p 'test_storm*.py'` and the existing air, shutter, place, valley and river checks. The packaged `storm_walk` starts among trees and walks the signed road across the bridge, up the mill path and home to the loft. It also checks fixed views and rapid re-entry.

The walk and both recordings face the loft shutter at `(-82, -2544, 485)` from standing eye height near `(-82, -2650, 515)`, looking at yaw 90° and pitch −16°. The window itself faces 180°, so the cloth moves along local axes opposite world X and Y. Compare both hems with the hinge angle. In rain, closing the shutters should cut the direct hiss while leaving the roof taps audible. Turn back and aim at the hatch to descend.

For extra local verification, pass each walk's `text()` and `validate` to `probe.run` in its own directory. Run `storm_sync(30)` and `storm_sync(60)` with matching fixed rates, then call `compare_rates` on the two directories. Use `storm_mix(True)`, `storm_mix(False)` and `storm_quiet()` with fixed audio. Run `python3 -B Tools/storm_recording.py WET_DIRECTORY DRY_DIRECTORY` and listen to each original stereo recording. Keep unpaced `storm_cost` trials separate and alone. The recorded mix includes other game sounds, so compare matched views and a dry control. Judgment of balance still needs listening.
