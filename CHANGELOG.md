# Playtest notes

## cottage-layout-01 · The Window Above the Kitchen

1 January 2027 · Climb up from the kitchen and look across the writing desk. Light now reaches the quilt from the opposite gable. Follow the flue to the roof, find the small boots and try the shutters. Turn toward the open hatch to climb down.

The bedroom window is clear all the way to the wardrobe. Slip past the pantry to find the back door propped open to the patio.

## climate-crossing-04 · Two Climates, One World

1 January 2027 · In the road rehearsal, walk from an overcast yard to the striped fruit stall. Look for the rain beside the awning. Turn back and listen as the shower fades. Come home a day later or restore the earlier outing. Both places keep their own weather history.

The two yards can also share a weather region. Use [the current package comparison](README.md#compare-two-climate-packages-on-mac) to try a third profile. It replaces the example in the frozen tuning notes. The regular valley keeps its four-hour chances. The extra yard and restore remain test-only.

On Mac, real-time play starts with a 120 fps ceiling. A lower limit stays in effect. This bounds the frame rate during repeated trips without writing to your saved settings.

## weather-response-03 · One Storm, Many Surfaces

1 January 2027 · Listen to rain on the road, then climb to the loft. As you draw the shutters together, the hiss from outside fades and the lower patter on the roof carries on. Open them again and watch the curtain lift.

The same breeze moves the treetops, cloth and water. Small rings drift across the lake and the stream while the current and mill wheel keep their own pace. Shelter changes what you see and hear without changing the water level, crossings or farm work.

## valley-weather-03 · Weather Over the Valley

1 January 2027 · Watch the ridge cloud over from the farm. Back under the barn roof and look across the yard. The rain keeps falling beyond the eaves. In mist, the far hills fade first and the lane stays in view.

The sky, cloud shade, sunlight, fog and rain follow the [shared forecast](Tools/Forecast.md). A wait until the same hour tomorrow refreshes the light. Rain moves while you walk with the world clock held still and stops when you pause. Farming, water levels, sound, controls and ordinary saves are unchanged.

## weather-schedule-02 · A Forecast That Holds

1 January 2027 · Wait until morning, walk down the lane or return to the same morning in the test outing. At 07:00 on the first morning, the farm and Glenoran agree on clear weather. Previewing a different hour changes the light and leaves the forecast alone.

Each four-hour period gets one draw for the region. When the target changes, the weather settings ease over twenty minutes of world time. This release provides [the schedule and its checks](Tools/Forecast.md). The sky and sound effects are unchanged.

## regional-climate-01 · A Climate for Each Region

1 January 2027 · The cottage and Glenoran share the same climate all the way across the bridge. For each four hours of world time, the valley settings give clear skies a 45% chance, overcast 30%, rain 15% and mist 10%. A condition can repeat. The sky and breeze still look as they did before.

In the [two-package test](Tools/Climate.md), one edit gives the neighboring yard a 100% chance of rain. The home yard keeps its usual chances on the way out and back. The test checks the settings the game loaded. Visible weather changes come later.

## beyond-the-bend-01 · Beyond the Bend

1 January 2027 · In the optional west road rehearsal, ring the bell by the flowers and leave the full pail at the far well. Turn around by the blue door, sprint back and walk the road again. On the twentieth return the pail is still there. Each bell rings only when you pull it.

Flowers and fruit can appear within a step. Back up a little and they stay in view. Keep walking away and the game releases their mesh sections. The two yards and checkpoint are for testing. The ordinary farm walk and supper are unchanged.

[Run the twenty trips](Tools/bend.md) and compare both approaches.

## sound-of-place-04 · The Sound of a Place

1 January 2027 · Cross the bridge and stop at the blue wheel sign. Can you pick out the hollow tap between the bird calls? Follow the path until you see the boards catch the water. Listen from the loading doors and again as you leave for the village bend.

Each board makes its own knock and splash in time with the turning wheel. The beat grows softer behind the stonework and when you greet Fergus. You can still follow the painted sign with the volume at zero. The farm keeps its familiar sounds.

[Try a second source](Tools/place-sound.md) with a local anchor and the same two playback slots.

## village-kit-01 · The Village Builder’s Kit

1 January 2027 · Look for the brick kiln on the way to the potter. Follow the blue-green eaves to the drying shelves, then find the mill by the river. Step back until you can see the tall loading doors and the lower roof beside them. Which building can you pick out first from the path?

Both builders now use local measurements for the roof, timber frame, windows, foundation and places where you can stand. Each keeps its own tiles, weathering and outline. The doors stay closed. You can still reach both work tables and watch the wheel turn.

[Try a steeper roof](Tools/village-kit.md) in the test mill. The example raises the ridge by 25 cm while the wall, axle and walking route stay put. The turned building is confined to the test.

## readable-river-02 · A River You Can Read

1 January 2027 · Face the bridge from the farm. Turn right before the planks and keep the water on your left. Wade between the rows of stones where you can see the gravel. Farther along, hold Shift and W and tap Space on the flat stone just before the water. Try jumping back, then take the bridge home.

The ford is 24 cm deep in the middle. A running jump cleared the 2.90 m channel in both directions at 30, 60 and 120 Hz. You still need solid ground for the landing. A walking jump falls short and leaves you on the approach. The deeper water and the end of the market lane remain closed. The jump height and speed are unchanged.

All 101 Mac checks, recovery, 92 C++ suites and 141 Python tests passed. The bridge still takes you back to the farm with dry feet. There is a faint seam at the edge of the gravel, and a little soil shows through the slabs. Windows and the feel of the jump still need a human playtest.

## living-canopy-02 · The Living Canopy

1 January 2027 · Hold C beneath the hollow oak and look for light between the branches. Walk through the meadow pines and follow the river to a willow. At dusk, turn back and see if you can still pick out the track.

The 24 trial crowns use 39,356 triangles at distance, down from 141,048. The sampled pine costs more on its own, rising from 448 to 1,298 up close. Its lower branches now leave a view of the lane. The original 1,435 blockers and 2,123 route samples matched.

All 100 Mac checks passed, including the installed walk. We compared 96 views at noon and dusk. Recovery, 87 C++ suites and 139 Python tests passed. Try the accessible side of the riverbank. Windows and the feel of the breeze still need a human playtest.

## interaction-ids-01 · Stable Interaction IDs

1 January 2027 · Ring the yard bell, open the cottage door and take the pail to the garden well. Try the village crank and the cooking pot too. The controls and sounds should feel familiar.

All 49 original interactions now keep their numbers even when the list changes order. Walks use names for 279 expectations, including two checks for the wrong action. [Adding an interaction](Tools/interaction-ids.md) explains the one-line declaration, the compatibility tests and why a second bell keeps a separate object identity.

All 99 Mac checks passed, including the installed walk. We compared 12,264 numbers in 4,088 observations with the previous build. Every one matched. Four game recordings covering the five stops matched sample for sample over 22.144 seconds. Listening on speakers and testing Windows remain open. A few frames still took more than 50 ms.

## garden-bindings-01 · Garden Component Lifetimes

1 January 2027 · Water part of a row and come back after a trip inside. The damp patches show where to resume. Start picking and step back before the root lifts. It stays in place. Let it come free and the bunch stays picked.

The [garden](Tools/garden-bindings.md) now keeps 43 mesh references with the player. With all eight beds ripe, one unchanged garden update went from 112 root section reads to zero. The same five walks matched at 136 checkpoints. We compared 57 pairs of pictures and found 295 differing pixels out of 114,739,200. At eight ripe beds the median frame took 9.81 ms before and 9.79 ms after in three alternating runs per build. Four frames took over 50 ms on the new build and one on the old across the three garden intervals. The ranges overlap, so we can’t claim a speedup.

All 99 Mac checks passed, including the installed walk. Recovery, 82 C++ suites and 121 Python tests passed. Occasional stutters remain. Windows and the feel of the pull still need a playtest.

## cooking-action-01 · One Clock for Cooking

1 January 2027 · The pot takes a bunch once, when you confirm it. Pause mid-stir and the spoon and sound wait together. Walk away after resuming and the vegetables stay in the pot. The first crop still determines which seeds appear in the morning.

One [cooking action](Tools/cooking-action.md) now gives the broth, spoon, camera and stirring sound their timing. Recipes and the 2.4-second stir are unchanged. We compared 220 checkpoints on five walks and 519 more at 30, 60 and 120 Hz. Gameplay matched at every checkpoint. Recorded stereo samples matched at each rate.

All 98 Mac checks passed, including a fresh start through the installed shortcut. Recovery, 81 C++ suites and 119 Python tests also passed. Windows and listening on physical speakers still need a playtest.

## menu-contract-01 · One Menu, One Definition

1 January 2027 · The pause menu keeps its layout, keys and click targets. Resetting World clock with Enter or a click leaves your chosen walking pace alone. Clicking Restore defaults, Restart evening or Quit to desktop still selects the row and waits for Enter.

Keyboard, pointer and display now read one [row list](Tools/menu.md). Scripted walks reject out-of-range rows before sending input. We repeated the same nine walks on both builds at 1280×720, 1920×1080 and 1280×960. All 159 checkpoints matched for menu behavior. The controls matched pixel for pixel in 18 pairs of frames.

All 98 Mac checks passed, including the installed launch, alongside recovery, 80 C++ suites and 119 Python tests. The timed farm route had one frame over 50 ms. Windows and physical controls still need a playtest.

## build-boundaries-02 · Unreal Build Boundaries

1 January 2027 · From the well in Glenoran, follow the wooden signs to the river. Restart the evening and walk it again. The signs, ground heights and both 44 cm obstacles matched the previous build exactly. Supper and the outdoor walk stay optional.

The sign builder now works without the player header. Five dependencies moved behind the module’s public interface. Editing the player header no longer recompiles the sign builder. See the [scenery guide](Tools/scenery-builders.md) for the pattern and checks.

All 97 Mac checks passed, including a fresh launch from the installed shortcut. The separate recovery test passed too. The game and editor also compiled with unity builds and precompiled headers disabled. Occasional stutters remain. Windows and physical controls still need a playtest.

## second-settlement-01 · The Second Settlement

1 January 2027 · In a test outing, follow the stones along the west road. Ring the bell by the pail, then walk through to the blue door and ring the bell at the fruit stall. Turn back at the boundary. Each yard keeps its own red marker, even when you revisit the same morning.

Two authors built the yards independently. The rehearsal checks both loading orders and times the route with up to 99 extra places held as data. Only the two yards appear. The test checkpoint clears on restart and the usual walk stays unchanged. [Build another test yard and repeat the checks](Tools/settlement.md).

Tested on Apple silicon. Windows and the feel of the controls still need a playtest.

## portable-world-state-01 · A World That Remembers

1 January 2027 · In a test outing, carry a full pail from the farm to a second well. Put it down, ring the bell and keep that morning. Lift it, try a damaged record, then open the good one. The full pail is back on the stone. Carry it home and each yard still remembers its own bell.

The rehearsal opens a version 1 record in a two-yard world. It rejects a restore while the pail is moving and never repeats a dawn. A normal restart still empties the pails. No player saves are written. [Run the checks](Tools/portable-world.md).

Tested on Apple silicon. Windows and the feel of the handoff with physical controls still need a playtest.

## distant-time-01 · While You’re Away

1 January 2027 · Water the first row, then go to the market. Watch Mabel work the loaf. Wait until seven in the morning and walk back. The watered row is ready. The dry one can wait. Pick once and take another look after a second visit.

Try the same morning beside the garden. We compared one and three mornings in both places. The crop and the loaf reached the same point each time. Mabel can notice a real return without repeating a greeting for every morning you spent away.

Time passes inside the outing. Closing the game does not grow anything. Tested on Apple silicon. Windows and the feel of the return with physical controls still need a playtest.

## nearby-queries-01 · What’s Nearby

Ring the bell at the barn. Try the door beside it, then follow the road across the bridge. A new lookup checks nearby walls as you walk. Movement speeds and the order of the prompts stay the same.

In a separate rehearsal, ring the bell at the red post with E. Jog over and click the other rope. The first bell is still ringing when the second starts. Try each from behind. Walk down the sloping bank, step onto the boards and come home. These two posts only appear in the rehearsal.

On the player and sheep test routes, adding 1,000 distant settlements left the number of nearby walls to check unchanged. The test uses simple obstacles without rendering a town. Tested on Apple silicon. Windows and physical controls still need a playtest.

## place-identity-01 · A Place of Its Own

Walk from Etta’s gate toward the bridge. Follow the bend past the trees, cross the planks and turn back. The farm, the village and the way home should all feel familiar.

We tested that walk with two extra yards in a separate rehearsal. One yard is rotated 90 degrees. Reversing the order of the yards preserves the original paths and obstacles. Each bell remembers its own last ring, even when its cord moves. Both bells need the same free hand. The rehearsal adds no settlements or saves to ordinary play.

The [guide to adding a place](docs/adding-a-place.md) shows how to join another road and check both ends of a crossing. Tested on Apple silicon. Windows and physical input still need a playtest.

## people-notice-01 · People Who Notice

Visit Martin at the pottery. Leave the jar at home if you like. After his first glance, linger beside the wheel, then step back and come close again. He keeps working. Walk well away and come back to catch a small nod, with his hands still on the clay.

Try the same walk at Mabel’s counter. Watch the loaf as she looks up. The posts can hide you from her. A conversation takes priority at the wheel, and you can still read a reply for as long as you need. A new morning keeps the visit. Restarting clears it.

## world-reacts-02 · A World That Reacts

Close the loft shutters and listen as the wind and daytime birdsong fade. Open them again and watch the striped hems lift. The same gust moves the garden flowers and ripples the two troughs. Pause partway through a turn and the breeze waits for you.

Both hands take the shutters. The next action appears when the latch is ready. If only the pointer can reach a shutter, the prompt offers a click. The bedroom shutters still move independently.

## ground-beneath-02 · The Ground Beneath Us

Jump from the cottage step onto the grass. Your feet follow the arc of the jump and you hear one landing, even if you keep holding Space. Stop on the slope, turn around and take the bridge with an empty bucket. The view eases over the stone edges and the footfalls change on timber.

Walk, run and sprint keep their usual pace. At deep water or the riverbank, a running jump still lands on the near side. Use the bridge to cross the creek.

## weight-02 · A World With Weight

Start with an empty bucket at the barn. Turn a corner and stop. Fill the same bucket and take that corner again. The water pulls the handle lower, the pail takes longer to settle and it lands with a deeper sound. You can still pick up the water you set down.

Try that turn with the folded blanket. The middle gives between your hands. Watch the folds press together when you put it back and listen for the soft landing. Walking speed and action times stay the same. Tested on Apple silicon. Windows and how clearly the differences come through to players still need a playtest.

## free-hand-01 · A Free Hand

Leave either bucket on the oak stand beside the garden well. Walk away and come back for it. The bucket keeps its water until you pour, even after a manual return to the yard. The full bucket hangs lower and swings less than the empty one.

The well and stand share the same control but respond to where you aim. A second bucket cannot displace the first. The hand stays on the handle until the bucket lands. Try the same action from the other side with E or a click. Tested on Apple silicon. Windows playtesting remains open.

## prompts-01 · A Prompt You Can Trust

Walk up to the garden bench and hold C. Release C and stand still to sit. Brush the lavender indoors, then try again right away. Spin the little bird and ring the bell by the barn. Try E on one pass and click on the next.

The bench, lavender, bird spinner and yard bell now use one rule for the prompt and the action. If you try to sit while crouching or brush the lavender again too soon, Etta can finish her line. Other objects keep their own rules. Tested on Apple silicon. Windows playtesting remains open.

## human-touch-01 · A Human Touch

Hold E at the lake, water a garden bed and pick up the barn pail. Watch the fingers settle at different heights on the two handles. Climb the ladder beside the blue bowls and look at both wrists on the way back down.

The open hand turns more gradually before the pail lifts. At a steep downward angle some fingers still overlap. The grip follows the handle in the player’s view, with a little freedom in depth during a high pour. Tested on Apple silicon. Windows playtesting remains open.

## setting-down-02 · Setting Down

Take a pail from the barn, fill it at the garden well and pour it into the pasture trough. Look down beside the trough and pick up either pail. Try the same pour from the side or while crouched.

Cade tips the pail, reaches over the rim and sets it down. His thumb lifts first. The same hand model now wraps around the watering can, ladder rungs and well crank.

The pails return to their starting yards at dawn. Distant grips line up from the camera’s viewpoint. Turning away can take the landing out of view. Windows still needs a playtest.

## hand-polish-02 · Hands at Work

Try the pail beside the barn and the one in the pasture. Once the ewe is in her pen, take the folded blanket from its shelf, walk a few steps and stop. In Glenoran, turn the well handle from both sides.

Cade closes his fingers on the wooden handle before the pail leaves the yard. At the well his wrist follows his forearm. A folded blanket sags between his palms, sways with his steps and settles as he stops.

A quick second tap queues the return until Cade has lifted the pail. The blanket stays on the shelf until both hands arrive. The capture tools now support Unreal’s offline game mix for fixed-step clips.

Windows needs a playtest. Distant handles align from the player’s view. The wool bends around two supports. After a pour, the pail still leaves view and returns to its spot by the trough.

## living-village-01 · The Living Village

At the square, try the well from either side. Tip the apple scales, look for test tiles beside Martin’s kiln and follow the skiff sign to the water. Launch the reed boat and watch the thread draw it home.

Scuffed stalls, patched linen and glaze samples tell you who works in Glenoran. The well handle turns in Cade’s hand. Each drop sounds as it hits the pool. A skiff sign and a coil of rope lead to the willows, where the live kingfisher dives.

Windows needs a playtest. The near-side wrist can look sharply bent. Try the new signs from a distance and listen for the drops. The shops remain exteriors.

## living-homestead-02 · The Living Homestead

Climb the ladder beside the blue bowls. Try the shutters, climb down and take the barn bucket to the garden well. Pour into either trough. Once the sheep settles, lift the blanket from the shelf.

Cade takes the ladder hand over hand. The shutter leaves move with his reach. The trough rises as the stream lands, and the return cue waits until the bucket is back. Listen for boots on timber and straw. Look for drying bundles, a worn threshold and the herb bench.

Windows still needs a playtest. Pickup and return are assisted, the shutter reach is approximate and the blanket folds are stiff. Please judge the sound balance in play.

## homestead-02 · The Joined Homestead

Explore the cottage bedrooms, loft and patio. The barn, garden well and woodland herbs from the Windows branch now share the same walk as the latest lighting, river and sheep changes.

Cade grips the wooden handle and supports the bucket as it tips. Return spare water to the bucket's original spot to free your hands for the blanket. Restarting reopens the shutters, and the interaction hint follows your chosen key.

Mac verification covers both water supplies, all thirteen satchel pockets, the route through the pen gate to the barn shelf, the woodland and optional supper. Windows needs a fresh playtest of the integrated changes.

## weather-01 · Light, Water & Weather

Clouds drift over the valley and soften the sunlight. One breeze moves the leaves, awnings, smoke and pollen at different speeds. Look for ripples over the lake shallows, foam in the mill stream and broken bands of willow colour along the Oran. Low mist gathers around water in the cooler hours.

The two stretches of river still have separate paths. Controls, water levels and routes are unchanged. Mac checks compare twelve viewpoints in three lights and check motion through pause, resume and restart. A Windows playtest is still open.

## medieval-02 · A Medieval World

Claera’s farmhouse has a steeper slate roof, a stone chimney and a timber hood over the green door. In Glenoran, look for the bakery’s framed gable, patched plaster near the stalls and fired brick at Martin’s pottery. At Fergus’s mill the stone darkens toward the water wheel. Look up for the timber joints above the hoist.

The changes are exterior details. Routes, visits and supper work as before. A new Mac check captures a dozen viewpoints at noon, sunset and night. The Windows editor still needs a playtest.

## landscape-02 · The Living Landscape

The road from Etta’s gate to Glenoran passes through thicker shade and patches of fern, moss and wildflowers. The edges of the track collect leaves and stones. Look across the willows for wooded slopes and snow caught on the high ledges. The sky warms toward the setting sun.

The route, controls, farm visits and supper are unchanged. A new Mac check compares ten views at noon, sunset and night. Windows still needs an editor playtest.

## claera-03 · The road to Claera’s farm

A pair of painted fence ends marks a turn off the road to Glenoran. Follow the trees to a livestock yard, then walk back out to the well. You can see the turn on the optional sketch too. The buildings are exteriors and the cattle are scenery.

Walking now matches the previous run at 3.28 m/s. Tap R to run at 4.52 m/s or hold Shift to sprint at 6.30 m/s. The sheep can keep up with a run. Try stopping at the herb bench or turning back to check on her.

The Mac playtest covers the route, all three paces and the return home. Windows and physical keyboard feel still need player feedback.

## living-pasture-05 · A gentler touch

Cade settles his open palm on the sheep, strokes along the wool and lets his fingers lift away. She leans in and relaxes her ears. Try turning away early or petting her after tucking her in.

A stay lasts 45 seconds of active play or until the next morning. Then she walks between nearby patches on her own. The menu pauses the timer. You can stroke her while she wanders. Hold Interact when you want her to come with you again.

## living-pasture-01 · The Living Pasture

The stray can spend the morning grazing while you go your own way. Face her and hold Interact to ask her to stay. When you come back, hold again to invite her along. A quick tap still gives her a stroke. The prompt follows your key binding and works with a left click too.

Try walking past her after she settles, then going inside until morning. She should be where you left her. The barn pen still works, and you can skip the whole visit. Starting a new outing resets it.

## people-01 · Working on residents together

A gameplay change and an art change can now use separate files for the baker, Etta, the potter and the miller. Writing has its own files too. Use the [character file guide](docs/character-work.md) for the split and matching playthroughs.

This refactor preserves the existing encounters. On Mac, try returning to the bread counter, visiting the wheel and mill, or stepping aside as Etta walks to supper. Windows still needs an editor playtest.

## farmhands-08 · Back from the fire

When crouching to the right of the hearth, you could see a wooden handle hanging over the flames after Cade’s hand had left the screen. He now lowers his hand and the spoon together. The forearm has a gentler taper at the cuff during the stir.

The replay checks the grip and both ends of the spoon as they leave the picture. Try stirring from a crouch and again standing farther back. The turn over the rim is still fast. Windows needs a first editor playtest.

## farmhands-07 · A Farmer’s Hands

Since the Glenoran walk, the garden, satchel and kitchen have become part of the same outing.

- Gather chamomile, inspect it in the satchel and leave it on the cottage bench.
- Water individual rows and return the next morning to pick a crop. Bring a bunch to the pot or keep it with you.
- Pick what goes into the soup. Set two places and look for a reminder of the meal the following morning.
- Try the watering can, latch, spoon and bowls. Watch the fingers shift at release and look for wear on the tools.

The Mac package passed 64 pre-installation checks and 16 C++ rule tests. Windows still needs an editor playtest. When crouching to the right of the hearth, the hand can leave the frame before the spoon. The withdrawal needs another pass. The latch still releases quickly from inside.

## living-01 · A living Glenoran

We wanted to find out what players notice when they stop moving. The walk from home to the River Oran still works without picking up an errand.

- Small birds feed on the woodland path and scatter on approach. Ferns, mossy roots and shelf fungi mark the bend near the hollow log.
- The baker looks up at a visitor, then returns to her bread. Look for an unsigned sketch near her counter.
- A breeze moves the awnings and pennants. The flour cart sits back from the street so you can see the way to the well.
- The kingfisher dives beside the boat, rests on a rock and returns. Reeds, exposed roots and dragonflies line the banks.
- The well reach follows the turning crank. Crouch beside the boat to try pushing it from the bank.

### Checks on the M4

The installed development build passed 57 checks and 13 C++ rule tests. The automated walks covered the road with and without the jar, visits to the potter and mill, a return to supper, and a fresh start. The thirty-second market watch at 1920 × 1080 recorded a 9.33 ms 95th-percentile frame time and a 14.79 ms maximum.

### Still working on

- A separate 1280 × 720 walk hit two pauses of around 0.8 seconds. The longest frame on an immediate repeat was 59 ms. The cause is still open.
- The fingers look loose on the well crank. The kingfisher can be hard to spot across the water and some shrubs still look angular up close.
- The baker is a silent character study. Trading, new conversations and permanent saves are outside this build.
