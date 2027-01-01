# Extending a stir

A pot selection takes effect immediately. Walking away stops the stroke and its sound. The crop stays in the pot and the first crop still determines the morning packet. Settled vegetables keep their rotation across interruptions and new additions. Only a fresh outing starts from zero.

## Use the existing action

1. Call `Cooking.Start(Plot, Memory, pick)` once on confirmation. Picks 0–2 take a single bunch and 3 takes all. Only a successful start closes the picker and launches the sound. Keep the pot interaction guard before the general interaction cancel.
2. Pass the current active frame step to `Cooking.Advance` once. Skip it while paused. Resolve movement, jumping, leaving and looking away before that step. The broth uses the age at its start and the entire step, even on the last frame. The camera reads remaining time after interaction and eases back independently.
3. Call `Cooking.Cancel()` on interruption or dawn. Keep the existing memory and garden transitions. The action has no persistent save data.
4. For another visual cue, read the action by const reference. Check `Active()` and sample `CookingAction::StrokeTime(action.Elapsed())` against the desired authored beat. The spoon appears strictly between 0.71 and 2.39 seconds. A duplicate bunch has a bit in both `Mask()` and `Prior()`, so the original pieces keep floating as the new ones fall.
5. Size the pot cue with `CookingAction::Duration` and convert sample time with the same `StrokeTime` helper. Keep playback state local to the shared voice. Its buffer can advance on a different frame from the interaction. Muting consumes that cue. Check voice ownership before stopping it, since another object can already be using the channel.

The authored stroke lasts 2.4 seconds. Changing its speed also changes the sampled waveform, including pitch. Any such change needs its own listening and pose review. Broth integration is frame dependent. Compare identical step sequences.

## Check a change

From the source root on a Mac, compile and run the rule checks in a fresh directory.

```sh
out=$(mktemp -d)
xcrun clang++ -std=c++17 -Wall -Wextra -Werror Tools/test_cooking_action.cpp -o "$out/cooking"
"$out/cooking"
```

The packaged checks are `kitchen_choices`, `living_kitchen` and `spoon_angles`. Compare the one-bunch and picker starts, paused state, active repeat, first crop on the next morning, spoon exit and camera recovery. Check `cook_time`, `broth_turn`, `cook_voice` and `object_audio` separately.
