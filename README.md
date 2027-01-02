# Yonderwood

A first-person fantasy life sim about the pull of home. My sister and I are building it in the open. **Yonderwood** is our working title.

You start on a cottage step, between a kitchen garden and a road through the woods. There’s a jar you can return to the village potter. You can also leave it where it is, follow the river, or go inside and set two places for supper.

## The Window Above the Kitchen

**`cottage-layout-02` · Unreal Engine 5.9 · tested on Apple silicon**

New here? Start with [Windows editor setup](#windows-editor-setup) or [Mac setup](#run-from-source-on-a-mac). This is the source project. It does not include a Windows executable.

Walk from Etta’s gate to the bridge. Watch the curve of the road and listen for the change from grass to planks. Turn around and head home. You can also go straight inside for supper.

### Find the window above the kitchen

Pass the supper table on the pantry side. A wooden door stands open to the patio. Back inside, walk up to the bedroom window and turn toward the wardrobe.

Climb the kitchen ladder. Find the drawing, the small boots and the wooden sword, then follow the stone chimney up to the roof. The shutters are at the other end of the loft. Face them and press **E** or click to close them. Open them again and watch the linen lift. To climb down, aim at the open hatch. The key follows the centre of your view and a click follows the pointer.

Run `python3 -B Tools/playtest.py cottage_walk` on a matching Mac package to walk both floors, return to supper and compare the rooms in daylight and at dusk.

### Walk between two skies

The optional rehearsal uses the two existing bell yards. At the same hour one yard is overcast and the other is rainy. Turn back on the road and the rain fades with each step. A rejected test restore leaves the current yard alone. Return to the place where you saved the outing to recover both forecasts.

Run `python3 -B Tools/playtest.py climate_crossing` against a matching Mac package. Use [Compare two climate packages on Mac](#compare-two-climate-packages-on-mac) for the current commands. It replaces the two-package example in the frozen notes. See [tuning and validation](Tools/climate-crossing.md#add-a-third-profile) for the percentages and [the timing procedure](Tools/climate-crossing.md#review-a-release-candidate) for twenty return trips. The second yard and the in-memory checkpoint are test tools. The ordinary walk, controls and supper work as before.

Mac play starts at up to 120 frames per second. Lower limits still apply. The editor and fixed-step tests keep their existing timing.

### Listen from the loft

Try the rainy morning below. Step out from under the eaves and listen to the rain in the yard. Walk out of the trees and stop at the bridge. Look downstream for little rings between the rails. Listen for the wheel on the mill path, then head home. Climb the ladder and close the loft shutters. Can you hear the softer taps above you as the sound outside fades?

Run `python3 -B Tools/playtest.py storm_walk` against the matching Mac package. The [surface guide](Tools/weather-response.md) explains how to compare the recorded master with a dry walk, check the same bend at 30 and 60 Hz and add another piece of cloth. Reuse the active observer’s wind history for delayed motion. Keep water depth, wheel phase and current independent.

### Watch the rain from the barn

Start a fresh outing and press **Esc**. Set **World clock** to **0 x**, select **Wait until** and choose **01:00**. Press **Enter** twice on that row, once for each morning. Set **Preview sky** to **12:00** and return to the farm. Walk backwards under the barn roof while looking out at the road. Try the cottage door too. Wait until **05:00** for mist.

The [valley walks](Tools/valley_weather_walk.py) compare four skies from one spot at the same preview hour and check the camera at shelter edges. Run `python3 -B Tools/playtest.py valley_weather_views` and `python3 -B Tools/playtest.py valley_weather_motion` against a matching Mac package. Check the first frame under cover and the view out through the doorway. A count of rain streaks alone cannot show a leak.

Keep weather chances in [climate data](Tools/Climate.md). Read the retained forecast for appearance and use active play time for motion. To move a roof, supply its local spans and a place frame to [RainShelter](Game/Yonderwood/Source/Yonderwood/RainShelter.h). Pass the active buildings to `Nearby` once per view. Reuse the result for drops in that field. Verify both the new cover and the exposed former site in [the shelter test](Tools/test_rain_shelter.cpp). Keep indoor gameplay rules separate.

### The same morning twice

Pause, try a sky preview and switch back to the current time. Wait for morning, then head down the lane. The forecast follows world time even when you skip a night. The preview changes the sun while preserving the forecast.

[Check the forecast](Tools/Forecast.md) at either side of a four-hour boundary and after a test restore. Run `python3 -B Tools/playtest.py forecast_walk` against a fresh Mac package. The trial uses the ordinary clock and the existing test checkpoint.

### From the cottage to Glenoran

The farm and village share one climate. [Edit the climate file](Tools/Climate.md) to try a different mix in the second test yard, then repackage. Run `python3 -B Tools/playtest.py climate_walk` to inspect the settings at the doorstep, the square and both yards. The walk checks the loaded data independently of the visual effects.

### Twenty trips between two wells

The [west road rehearsal](Tools/bend.md) checks what happens to a place when you turn away and come back. Run `python3 -B Tools/playtest.py bend_walk` against a matching Mac package. Look for the flowers beside the sign and the trays under the awning. After twenty trips the full pail still sits across the second well. These two test yards appear only in rehearsal.

### Hearing the mill from the path

Cross the bridge and listen by the blue wheel sign. Follow the dirt path to the mill and watch the boards dip into the water. Step around to the stone wall, then walk back toward the river. Where does the wooden beat disappear? Try the same walk again with the volume at zero.

The [local sound guide](Tools/place-sound.md) shows how a place owns a sound and how to check it leaves the mix. The [walk](Tools/place_sound_walk.py) tests the sign, the wall and twenty quick returns.

### From the kiln to the mill

Start at the potter’s wheel. Look up at the glazed eaves and round window over the pots. At the mill, find the high doors under the hoist and follow the stone base to the wheel. Back away until the lower roof comes into view. Both buildings stay closed.

[Try a different roof pitch](Tools/village-kit.md) without changing movement. The two exteriors share a [local plan format](Game/Yonderwood/Source/Yonderwood/VillagePlans.h). Their roof tiles, braces and signs of wear still come from each builder. The [walk](Tools/village_walk.py) checks the three doorways and both working yards.

### Under the trees

Find the little blue door in the oak. Look up, hold C to crouch and circle the trunk. Head between the pines toward the river and look back at the willows. Try **Preview sky** at noon and 19:00. Does the path stay clear as you walk back under the branches?

This trial covers 24 trees. Each [site](Game/Yonderwood/Source/Yonderwood/CanopyMesh.h) supplies a place, local name, pose, fork and [species profile](Game/Yonderwood/Source/Yonderwood/CanopySpecies.h). Keep the trunk, main branches and coarse leaves in the landscape batches. Only the small sprays fade from 6.5 to 14.5 metres. The existing breeze bends the tips.

Register a site once per landscape. Give new sites unique names. For a replacement, keep the old placement draws separate from appearance. [Test a second place](Tools/test_canopy.cpp) with a rotated frame, extend the [walk](Tools/canopy_walk.py) and check both the underside and the silhouette from the lane. Keep the trunk blocker with the map. A new site needs at most one extra tip component and no player change.

### Five familiar sounds

Ring the yard bell, come back through the cottage door and carry an empty pail to the garden well. Turn the crank in the village and listen to the spoon back at the hearth. Does anything sound different to you?

The [interaction guide](Tools/interaction-ids.md) shows how to give a new action a permanent number so older walks and familiar sounds keep working.

### Back to the same row

Water the first row of radishes and step back after three plants. Walk inside, return and look for the darker soil. Finish the row and wait for morning. Start to pick a radish, then move away before it comes free. Try again and let it lift. Press Q, select the radishes and press Enter to check the basket.

The [garden guide](Tools/garden-bindings.md) explains how to add a row or replace its meshes while keeping the right plant in view.

### Step away from the pot

Bring two kinds of vegetables home. Face the pot and press E. Pick one bunch, pause halfway through the stir, then resume and take a step back. The spoon and sound stop. The vegetables stay in the broth. Use the rest when you come back, then look by the window in the morning for seeds from the first crop.

The [cooking guide](Tools/cooking-action.md) shows how to follow the same stir when adding another motion or sound.

### Reset the clock and keep your pace

Press Escape. Increase Walking pace once, then increase World clock. With the clock selected, press Enter. Your pace should stay at 3.48 m/s as the clock returns to 12×. Try it again by clicking the clock label. Scroll down to Interact key, change it to F and check the shortcut on the left. You can put it back to E before resuming.

Contributors can follow the [pause menu guide](Tools/menu.md) to add a setting. The controls and display use the same 25 rows, with eleven visible at a time.

### Follow the signs to the river

Look for the pail on the well roof in Glenoran. Pass the bread stall and follow the low stone walls. The second post sits on your right as the path bends toward the willows. Restart the evening and try the same walk.

Contributors can now [build scenery](Tools/scenery-builders.md) without including the player header. The wayfinding example takes the valley, the mounting component and the existing material. Both signposts keep their original positions and walking obstacles.

### Ring a bell in each yard

In the [west road rehearsal](Tools/settlement.md), ring the bell near the pail. Walk to the blue cottage and pull the other bell beside the fruit stall. Look for the gold diamond on each bell post. Double back at the boundary, keep the morning and come home. When you restore it, each yard should still remember one pull. The ordinary outing keeps its familiar road and clears on restart.

The [two authors’ recipe](Tools/settlement.md#author-two-sides-independently) shows how the road ends meet, how to turn a yard and where to put the hand contact. The [timing run](Tools/settlement.md#measure-the-packaged-route) compares the host alone and the two yards loaded in either order. It adds distant records up to 100 settlements, with one neighbor visible, and varies nearby detail separately.

### Take a pail across the road

In an ordinary outing, take the barn pail to the farm well. Draw water, set the pail on the low oak stand beside the well, then take it again. You can still go straight in for supper. Restarting or quitting clears the outing.

The [test journey](Tools/portable-world.md) opens a one-yard record after a second yard has been added. Carry the same full pail across, put it on the second rim and ring the bell. Restore the morning with the pail on the stone, then lift it and head home. Each bell keeps its own count. Only the rehearsal has the crossing and in-memory checkpoint.

The [fixture test](Tools/test_portable_fixture.cpp) checks real object identities, rotated approaches and the exact dawn boundary. The [recovery test](Tools/test_portable_recovery.cpp) corrupts the bytes and checks that the last good copy and live state survive. See the [second-yard recipe](Tools/portable-world.md#stage-a-different-second-yard) for the local contacts and test commands.

### Come home in the morning

Fill the can at the well and water the first row. Leave the second dry. Go to Mabel’s bread stall. Use **Wait until** in the pause menu to reach 07:00. Come back and pick the ripe crop. Visit again and look for the bare row. Try leaving it unpicked for three mornings on another outing. The [paired walk](Tools/distant_walk.py) compares those mornings with waiting beside the garden.

### Give a second town the same clock

1. [Register a place](docs/adding-a-place.md). Make a separate garden and resident visit for each town. Call `Places::Join(place.Id, localId)` for every recipient. Register each garden key once with the same [DawnSchedule](Game/Yonderwood/Source/Yonderwood/DawnSchedule.h). Check that `Add` succeeds.
2. Use the outing’s absolute world hour for `AdvanceTo`. Route each event by its instance key and call `ApplyGardenDawn` with that garden and the due second. Equal times run in key order. The schedule covers hours 0 through 876,000 and keeps one name per recipient. Each dawn costs one delivery per registered key.
3. On a distant visit, track departure and return with cumulative active seconds. Give each resident its own `ResidentAbsence` and `ResidentVisit`. Let local sight decide who notices you. Sample the baker’s work from the world hour when visible. Menu waits advance the world without spending active seconds.
4. Compare both registration orders, a pause at dawn and repeated returns in the [two-town test](Tools/test_distant_time.cpp). Its second town exists only in the test. In the ordinary outing the experiment covers one household and Mabel’s loaf.

```sh
clang++ -std=c++17 -O2 Tools/test_distant_time.cpp -o /tmp/yw-distant && /tmp/yw-distant
```

### Ring two bells

The [rehearsal](Tools/nearby_walk.py) places two bell posts beside the water. Approach from behind and the cord stays out of reach. Face the first rope and press **E**. Jog across and click the second while the first is still ringing. Follow the slope down to the shallows, then step onto the wooden deck and come back. We keep these fixtures and any test data out of the ordinary walk.

### Add nearby objects in another town

1. [Register the place](docs/adding-a-place.md). Compose each pose once in centimetres. Give each bell the full `Places::Join(place.Id, object.Id)` key and register `BellTarget(place.Pose, object)` in the same [Queries](Game/Yonderwood/Source/Yonderwood/NearbyQueries.h) object. Use the actual registry, including when a place is rotated.
2. Call `AddScreen` with the world pose and **half** the authored block size. Add the slope, step or deck with `AddPatch` using local bounds, height and gradients. Use distinct region IDs. Keep the handles for removal and check every insertion for failure.
3. Pass the current foreground score to `Pick`. Use the player’s single `FarmObjects` hand for every `Ready` and `Ring`. Advance the hand and queries once each with the same active seconds. Play the voice belonging to the returned key. When removing a bell, cancel its reach and stop its voice. Remove its key, post and any surfaces that went with it.
4. Run the [rotated crossing checks](Tools/test_nearby_queries.cpp) in both registration orders. Compare new paths against a full scan before and after removal. Measure [insertion and lookup](Tools/test_nearby_scale.cpp) separately on an idle machine.

```sh
clang++ -std=c++17 -O2 Tools/test_nearby_queries.cpp -o /tmp/yw-queries && /tmp/yw-queries
clang++ -std=c++17 -O2 Tools/test_nearby_scale.cpp -o /tmp/yw-scale && /tmp/yw-scale
/tmp/yw-scale --timing
```

The index covers 256 cm cells. Each insert or search can touch up to 65,536 cells within ±10¹¹ cm. Place definitions have tighter bounds. A dense group of objects in the same cells still costs more to search. The scale check uses synthetic distant walls and measures CPU time for queries alone.

### Register a place

The [test region](Game/Yonderwood/Source/Yonderwood/PlaceExamples.h) joins two roads at a crossing. The second yard turns 90 degrees. A local bell ID can be used in both yards because its full name includes the place. The [walk](Tools/place_walk.py) checks what happens when a bell moves and when the two yards load in reverse order. The extra yards stay out of ordinary play.

[Add a third place](docs/adding-a-place.md) with one definition and one crossing. Use the existing registry, local coordinate frame and shared hand. Keep the farm’s seed and its named roads unchanged.

### People Who Notice

Follow the road to Glenoran and stand in front of Martin’s wheel. Give him time to look down again. Step back a pace, then return. Now walk six metres away, wait a moment and come back. Can you catch the small nod without talking to him? Try it with or without the jar, then watch Mabel’s hands at the bread counter. **H** hides the prompts.

### A working resident in another town

Give each resident one [ResidentVisit](Game/Yonderwood/Source/Yonderwood/ResidentVisit.h) per outing. Build a [ResidentSight](Game/Yonderwood/Source/Yonderwood/ResidentSight.h) from the stall origin, horizontal facing, neutral eye and opaque local boxes. In centimetres, local X points forward, Y points right and Z points up. Call `Observe` with the visitor’s world eye. Measure each new stall. The wheel and the low bread board allow sight over the top, while the counter posts hide an approach. Moving props and unregistered scenery need their own coverage.

Call `Advance` once per active step. Keep work time independent. A clear approach within 320 cm for 0.15 seconds starts one glance. Stay at least 525 cm away for 0.75 seconds to leave. Re-entering during the three-second cooldown stays quiet. Speech takes priority. Feed `Pose()` to the resident’s existing animation and clear the visit at restart.

[Compare the rotated stalls](Tools/test_resident_routines.cpp) with `clang++ -std=c++17 -Wall -Wextra -Werror Tools/test_resident_routines.cpp -o /tmp/yw-visits && /tmp/yw-visits`. The [recognition walk](Tools/resident_walks.py) checks each turn of the head against the wheel, hands and loaf.

### A World That Reacts

Watch a rose in the garden, then go inside and climb the ladder. Face the loft shutters. Press **E** or click to close them. Wait for the catch and listen as the cloth settles. Open them again. Can you tell which way the shutters are set with your eyes closed? Head out to the barn or pasture and look for the breeze on the water.

### Bringing the breeze to another town

Use [BreezeResponse](Game/Yonderwood/Source/Yonderwood/BreezeResponse.h) to read `ValleyAir::Sample(Day.Time)`. Give each curtain its own hinge fraction and yaw. Keep the top edge pinned and measure drift down the panel. For sound, feed the same gust, local hinge, eye distance in centimetres and room membership to [WindowWind](Game/Yonderwood/Source/Yonderwood/WindowWind.h). Use the existing wind and daytime bird layers. Apply the wind scale to the source just once. The first audible opening is the loft.

Attach ripples to the moving surface. Both current troughs face the same way. For a rotated basin, project drift into its local axes and retest rim clearance at both fill levels. [Compare two orientations](Tools/test_breeze_response.cpp) and [repeat the shutter walk](Tools/world_reacts_walk.py) with the camera, volume and outing time held constant. [Compare the recorded mixes](Tools/window_mix.py) after the catch goes quiet.

### The Ground Beneath Us

Face away from the cottage and walk off the stone step. Try the same path with **R** for a run or hold **Shift** to sprint. Press **Space** as you leave the step. Follow the slope down to the bridge and listen for the change underfoot. Try again with an empty bucket from the barn, then put it back before supper.

The [ground contact guide](Tools/footing_checks.md) explains how to check a new stretch of path, a raised floor or a bridge in another town.

### A World With Weight

Walk a few steps in the barnyard with an empty bucket. Turn, stop and watch the handle. Try again with water, then put the bucket back and lift the folded blanket. Make the same turn. Listen as you set each load down. You can hide the prompts with **H**.

### A Free Hand

Take a bucket from the barn or pasture. Face the garden well to fill it, then look down at the ring on the low oak stand. Press E or click to set it down. Water a garden bed and come back from the other side. Pick up the same bucket and pour it into either trough.

The stand has room for one bucket. Returning a full bucket by hand keeps its water, too. Dawn and restart put both empty buckets back in their yards. The walk and supper are still optional.

Try the bench while walking or crouched. Stop and stand to see “Sit a while”. At the dried lavender, little bird and yard bell, the prompt comes back when the object is ready. Use E or click. A blocked attempt leaves a line of dialogue alone.

Watch Cade’s right hand as he dips the watering can. His thumb rests high across the handle. It sits lower when he lifts a pail. On the loft ladder, both wrists keep their shape as he takes the next rung.

A folded blanket sags between his palms, sways with his steps and settles as he stops.

Scuffed stalls, patched linen and glaze samples tell you who works in Glenoran. The well handle turns in Cade’s hand. Each drop sounds as it hits the pool. A skiff sign and a coil of rope lead to the willows, where the live kingfisher dives.

Cade takes the ladder hand over hand. The shutter leaves move with his reach. The trough rises as the stream lands, and the return cue waits until the bucket is back. Listen for boots on timber and straw. Look for drying bundles, a worn threshold and the herb bench.

Try the ladder beside the crockery shelf. Open and close the shutters, climb down and head out to the barn. Use **E or click** to take a bucket beside either trough. Fill it at the garden well. Both troughs take either bucket. After a pour the bucket stays beside that trough. From the short end Cade sets it alongside the trough. If another bucket is already there, aim at the one you want. Both return to their own yards at dawn. To put a bucket back without pouring, face the spot you took it from and use **E or click** again. The watering can keeps its own supply.

Head into the woods for chamomile, yarrow and marigold. Open the satchel with **Q**. Bring chamomile back to the workbench in the herb shed.

Pause by the lily pads and watch the wind cross the lake. At the mill, follow the faster water past the wheel. When you reach the village, watch the awning and the chimney smoke, then look for a still pocket of water under the willows. Come back at sunset for low mist along the Oran.

You can pick out Claera’s farmhouse by the steep slate roof above the lane. Step under the little porch and look up at the braces. At the village well, compare the bakery gable with the brickwork over the potter’s kiln. On the way home, look for the high-water mark beside the mill wheel.

Look across the pasture from the doorstep. Follow the broken edge of the path into the woods, where tufts of fern give way to fallen leaves. At the willows beyond the village, look up at the ridge. Try the same walk at sunset to see the layers of hills catch the light.

Cross the wooden bridge and climb the road through the trees. Before the village, look for two short runs of fence with green bands on your right. Follow the bend to the open gates. The cow, calf, hay shed and squash patch are an exterior study. Return to the fork and turn right to reach the village well. For a map, set Navigation to Farm sketch in the pause menu, resume with overlays visible and press M.

Walk with WASD or the arrows. R toggles a faster run, and holding Shift sprints while you have stamina. To slow down, open the pause menu and lower **Walking pace**. Press Return on that row to restore 3.28 m/s. Hold C for a precise crouched approach.

## The Living Pasture

Look for the sheep near the oak. Face her with empty hands. **Tap E or click** to stroke her. Watch for her ears to soften as your hand moves through the wool. **Hold E or the left mouse button** to ask her to stay. After 45 seconds of active play or at dawn, whichever comes first, she'll start grazing her way around the area. She only follows again if you hold to invite her. Lead her through the open gate by the barn if you like. Find hay by the gate and a folded blanket on the shelf in the barn. Both are optional.

For a quiet evening, open the cottage door and watch the fingers leave the latch. Face a blue bowl on the shelf by the window. Lift it, walk to the table and set it on the mat. Set a second place and sit down for supper.

For a longer outing, hold E at the lake to fill the watering can. Water a row, then press Esc and N for morning. Pick a crop, open the satchel with Q and take your harvest to the cottage. Hold C a little to the right of the fire, aim at the pot and tap E. Watch the spoon as it clears the rim.

## Talk through a playtest

With access to the project workspace, open the
[playtest feedback skill](.agents/skills/yonderwood-feedback/SKILL.md) in an
assistant that can write to Notion. Try “Start Yonderwood feedback. I’m on
Windows. Take notes quietly while I play.” Share the build if you know it.

You can say “Correct the last one,” “Scratch that,” “Off record,” “Resume”
or “Stop feedback.” At the end, check the session link and any unsaved items.
Keep the notes in the workspace. Only the instructions live here.

## A walk through Glenoran

Cross the farm bridge and stay on the road through the trees. Slow down near the fallen trunk. In the village, walk up to the bread stall and give the baker a moment. Look beside the window, then head past the well and down to the water. Stand beside the little boat and watch the low branch.

The prototype includes growing vegetables, caring for a sheep, packing lunch, preserving berries, visiting a mill and sharing supper. Your choices can carry into another morning in the same outing. Quitting or restarting clears the outing. The village, characters and animation are works in progress.

| Action | Control |
| --- | --- |
| Walk at 3.28 m/s | WASD or arrow keys |
| Toggle a 4.52 m/s run | R |
| Sprint at 6.30 m/s | Hold Shift |
| Look around | Click and drag, then release to free the pointer |
| Use something nearby | Face it and press E, or click it |
| Crouch | Hold C |
| Open the satchel | Q with overlays on |
| Hide or restore overlays | H |
| Pause and open settings | Esc or Tab |

## Windows editor setup

This is the suggested first run for the C++ project on Windows. The Windows build and editor session still need a first playtest.

1. Install Unreal Engine 5.9 and a compatible Visual Studio C++ toolchain, including **Game development with C++** and the Windows SDK. See [Epic’s version and workload guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine).
2. With Git installed, clone the project into a short local path. If you already have a clone, see [Working together](#working-together).

   ```powershell
   git clone https://github.com/chrisrogers37/yonderwood.git
   cd yonderwood
   ```

3. In File Explorer, open `Game\Yonderwood`. Right-click **Yonderwood.uproject** and select **Generate Visual Studio project files**. See [Epic’s project file guide](https://dev.epicgames.com/documentation/unreal-engine/how-to-generate-unreal-engine-project-files-for-your-ide?lang=en-US).
4. Open the generated solution. Select **Development Editor** and **Win64** and build the Yonderwood project. The editor target is `YonderwoodEditor`. See [Compiling game projects](https://dev.epicgames.com/documentation/unreal-engine/compiling-game-projects-in-unreal-engine-using-cplusplus).
5. Open [Yonderwood.uproject](Game/Yonderwood/Yonderwood.uproject) with UE 5.9. Press **Play** in the Evening map. The farm is created at runtime, so the level can look empty in the editor.

The packaging and automated playthrough commands below use macOS. For a Windows build error, include the first error from Build Output, the engine and compiler versions, and the short commit ID in a report. Remove personal paths and account details.

## Working together

Read [the collaboration guide](AGENTS.md) before editing. Pick a role and reserve files for one branch. Use the [character file guide](docs/character-work.md) to find the behavior, art, writing and shared cues for each resident. For example, one person can change when the baker looks up while another adjusts her pose. Agree on the signal first. Integration coordinates shared files and merges each tested batch.

If you want to contribute without running Unreal, a short issue with the action, what you expected and what happened is useful. For edits, start with a clean working tree. With write access, use a branch in this repo. Otherwise, fork it first, clone your fork and use its **Sync fork** control before updating your local copy.

```sh
git switch main
git pull --ff-only
git switch -c verification/cottage
```

Make a small change and test it. Review `git status`, stage only the files you intended to change, commit and run `git push -u origin HEAD`. Open a pull request to `chrisrogers37/yonderwood` on `main` with a short playtest route and the platform you used. Coordinate before editing the same map or Unreal asset. The game code, assets and tuning live under [Game/Yonderwood](Game/Yonderwood).

## Run from source on a Mac

This repository contains the game project and development tools. You’ll need your own copy of Unreal Engine 5.9, full Xcode with the Metal toolchain, Git and Python 3. The Mac build scripts target arm64 and expect Xcode at `/Applications/Xcode.app`. The verified setup used Xcode 26.3. Windows packaging hasn’t been tested.

```sh
git clone https://github.com/chrisrogers37/yonderwood.git
cd yonderwood
python3 -B -m unittest discover -s Tools -p 'test_*.py'
```

The default engine directory is `/Users/Shared/Epic Games/UE_5.9`. If yours is elsewhere, set `UE_ROOT` to the folder containing `Engine`. Open [Yonderwood.uproject](Game/Yonderwood/Yonderwood.uproject) in Unreal to work in the editor. To build and launch a local development package from a fresh clone, run

```sh
python3 -B Tools/build.py
build=$(python3 -B -c 'from Tools.build import version; print(version())')
open "Builds/$build/Mac/Yonderwood.app"
```

For the full test suite, quit the game and run `Tools/game verify --resume`. The runner packages the game if necessary, plays scripted routes and writes results to `Evidence/<build-id>/report.json`. It can take a while. Keep the game closed during timing tests. For a new build after changing game files, choose an unused build ID in [farm.json](Game/Yonderwood/Content/Tuning/farm.json). Each ID gets its own build and test folders.

### Compare two climate packages on Mac

Use this procedure for **climate-crossing-04**. It supersedes “Compare two Mac packages” in the [frozen tuning notes](Tools/climate-crossing.md#add-a-third-profile). That example looks up `game["test"]`, which raises `KeyError` after the first build. The runner exposes `candidate` and the separate playtest command runs the walk. If you already tried the earlier example, keep those files and choose a fresh pair of IDs.

Start in the root of a disposable checkout with the generated farm assets present. Reserve the Mac build slot. The example changes two tuning files in that checkout and creates two new packages. Run the whole block in one shell. Use a new value of `pair` if either ID already exists.

```sh
set -eu
pair=crossing-proof-01
tuning=Game/Yonderwood/Content/Tuning
trial=$(mktemp -d)
for mode in contrast third; do
    test ! -e "Builds/$pair-$mode"
    test ! -e "Evidence/$pair-$mode"
    python3 -B Tools/climate_crossing_data.py "$tuning/climates.json" "$mode" > "$trial/$mode.json"
done
for mode in contrast third; do
    id="$pair-$mode"
    cp "$trial/$mode.json" "$tuning/climates.json"
    python3 -B - "$tuning/farm.json" "$id" <<'PY'
import json, pathlib, sys
path = pathlib.Path(sys.argv[1])
farm = json.loads(path.read_text())
farm["build"] = sys.argv[2]
path.write_text(json.dumps(farm, indent=2) + "\n")
PY
    python3 -B Tools/climate_proof.py record
    PYTHONPATH=Tools python3 -B -c 'import runpy; runpy.run_path("Tools/game")["candidate"]()'
    python3 -B Tools/playtest.py climate_walk
done
python3 -B Tools/climate_crossing_proof.py "Evidence/$pair-contrast"/climate_walk-* \
    --compare "Evidence/$pair-third"/climate_walk-*
```

Look for `Verified third profile and unchanged remaining package inputs`. The comparison opens both staged catalogs, replays the observations and checks that the farm and every other input match after removing the build ID. The neighbor changes from rain to heath. For the full outing, use [the crossing and timing checks](Tools/climate-crossing.md#review-a-release-candidate).

## Where to look in the code

| Start here | What it controls |
| --- | --- |
| [FirstWalk.cpp](Game/Yonderwood/Source/Yonderwood/FirstWalk.cpp) | Movement, interactions and what happens when you approach a place |
| [Arms.cpp](Game/Yonderwood/Source/Yonderwood/Arms.cpp) and [Household.cpp](Game/Yonderwood/Source/Yonderwood/Household.cpp) | Finger poses, latch movement and carrying a bowl |
| [KitchenCooking.cpp](Game/Yonderwood/Source/Yonderwood/KitchenCooking.cpp) and [spoon checks](Tools/spoon_walk.py) | Stirring motion and camera checks |
| [Satchel.h](Game/Yonderwood/Source/Yonderwood/Satchel.h) and [SatchelView.cpp](Game/Yonderwood/Source/Yonderwood/SatchelView.cpp) | Inventory and inspection |
| [Baker.cpp](Game/Yonderwood/Source/Yonderwood/Baker.cpp) and [ResidentVisit.h](Game/Yonderwood/Source/Yonderwood/ResidentVisit.h) | The baker’s hands, glance and response to a return visit |
| [ForestLife.cpp](Game/Yonderwood/Source/Yonderwood/ForestLife.cpp) and [Kingfisher.cpp](Game/Yonderwood/Source/Yonderwood/Kingfisher.cpp) | Birds in the woods and the flight across the river |
| [Garden.h](Game/Yonderwood/Source/Yonderwood/Garden.h) and [Supper.h](Game/Yonderwood/Source/Yonderwood/Supper.h) | Garden cycles and sharing a meal |
| [Scenarios](Tools/scenarios.py) and [game runner](Tools/game) | Repeatable playthroughs, measurements and release checks |

See the [playtest notes](CHANGELOG.md) for what changed and what still needs work.

### Adding a round handle

Give [HandleGrip](Game/Yonderwood/Source/Yonderwood/HandleGrip.h) the centre of the grip and the direction of the shaft in camera space. For a horizontal bar use `Solve(point, axis, side)` with −1 for the left hand or +1 for the right. Pass the result to [OnHandle](Game/Yonderwood/Source/Yonderwood/HandContact.h) with independent finger curl and effort. See the ladder and watering can in [Poses.cpp](Game/Yonderwood/Source/Yonderwood/Poses.cpp). The shared [finger shape](Game/Yonderwood/Source/Yonderwood/HandleFingers.h) fits a 3 cm diameter grip at hand scale. Check the fit before using a different size.

[CarryResponse](Game/Yonderwood/Source/Yonderwood/CarryResponse.h) takes a carrier’s active time, position and heading. For a new prop, give each uninterrupted hold a stable key and tune its load and softness. Apply the offsets once before placing the hands. See [the pail](Game/Yonderwood/Source/Yonderwood/RigidCarry.h) and [the blanket](Game/Yonderwood/Source/Yonderwood/SoftCarry.h). Run the [matched walks](Tools/weight_walks.py) after moving the route to a new yard. Check both palms and the actual shelf surface as the item changes hands.

Keep motion, sound and world position with the object. [BucketMotion](Game/Yonderwood/Source/Yonderwood/BucketMotion.h) controls when the pail touches down and when the hand opens. [PailPlacement](Game/Yonderwood/Source/Yonderwood/PailPlacement.h) remembers where each one rests. For a new tool, check both approaches, contact, a paused turn and release. The [placement walk](Tools/placement_walks.py) checks the displayed pail through the handoff. Its skin test measures finger fit around a nominal handle, while separate checks measure alignment with the actual prop.
