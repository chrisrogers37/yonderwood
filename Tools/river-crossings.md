# Survey a ford and a jumping place

Use the farm stream for the first example. From the bridge follow the east bank toward negative Y. On the straight stretch beyond the tall trees look for a band of gravel under short glints of current. The next pair of flatter stone shelves face one another across dark water. Walk over the gravel and try a sprint jump from a shelf. Return in either direction. The market's river lane ends at its own bank.

| Route | Center in cm | Rehearsal |
| --- | --- | --- |
| valley.stream.ford | −5740, −2960 | Start 450 cm east or west. Cross the light gravel at a walk. The middle is 24 cm deep. |
| valley.stream.gap | −5740, −3440 | Approach from either side, face across and hold sprint. Press jump about 55 cm before the wet lip. Wet span is 290 cm. |
| Between them | −5740, −3200 | Walking remains blocked beyond 39 cm. Pushing into this part of the channel with a jump consumes the unsafe press while still supported. |
| Glenoran | −13850, 3520 | Walk north. The authored lane ends on the near bank at Y 3750. A jump cannot extend it. |
| Bridge | −5344, −1016 | Keep the center line. The bridge still has a continuous timber deck. |

## Contracts

- Sample the same bed for the terrain mesh, water depth and foot support. The rendered triangles are on a 40 cm grid. Check interpolation error when the profile changes. The two travel lanes each have a 120 cm half width. Reach the dry shelves 35–75 cm before the lip for the reference jump at 630 cm/s. Use the current pace, including exhaustion and crouch restrictions.
- RiverSite holds the farm placement. RouteAt qualifies each local name with Places::Join. Preserve trail manifest order and random draws to keep the other routes and foliage stable.
- For another site, supply an immutable scene during flight. Ground returns Footing::Support. Depth is positive down from the surface to that support. Roof is the highest legal foot Z after allowing headroom. Gap authorizes a local overflight only. Clear must check world bounds and the swept footprint with Nearby::ClearPath even over water. The farm example is outdoors with solid walls and open sky. Keep moving obstacles out of this fixed crossing model.
- RiverPassage evaluates a tentative Footing::TryMove. Check the actual hit before committing. A rejected attempt has no effects. RiverLanding previews only a fresh jump. Each launch in the study area, including a stationary or along-bank hop, retains its horizontal velocity and the original launch and gravity. Releasing a key, turning or changing pace cannot extend the arc. A short jump into the channel leaves the player on the supported approach. Back away, climb to the firm ledge or use the ford.
- Subdivide to at most 7 cm and at most 80 ms. The pilot preflights at 120 Hz or finer and bounds each preview at 240 segments. Split at narrower discontinuities when authoring a new reach. Freeze the flight, feet and time together during pause. Reset the traversal alongside SetFooting when replacing a location. Deliver accepted footstep events exactly once. Keep object ownership outside movement.
- The existing opaque stream material covers deep water. Over gravel the exposed terrain carries a wet tint and short animated reflections. The site adds 1,784 net triangles to existing mesh batches without another component. Preserve the shared air input. Recheck the near and far edges at eye height with the overlay hidden.

## Verification

Build the five standalone tests named test_river_*.cpp with the same C++20 flags as Tools/game. Run python3 -B Tools/test_river_walk.py and python3 -B Tools/test_footing_walk.py. Run python3 -B Tools/playtest.py readable_river with a packaged build. The walk begins on one bank, returns over the bridge, checks failed crossings and brings a pail from the barn through both crossings. Check river_route, river_segments, river_reject, river_flight, river_span, river_airtime, river_landing_depth and the existing support, depth and hit fields. Paused frames must preserve the same counts. The first refusal stays visible until the next launch or reset so that the grounded approach cannot hide a rejected jump. Use a fresh attempt for each reason.

A new pair on similar terrain needs a surveyed local profile and route keys, site-specific bank dressing and a route rehearsal. The sweep and flight code take no world coordinates as constants. For different stream widths or grade, verify both takeoff directions on the real bed, the whole diagonal approach, the nearby wall index and the actual render grid. Preserve a wide negative control and the original bridge. No water crossing is inferred from a screenshot.
