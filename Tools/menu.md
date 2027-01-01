# Working on the pause menu

Open pause with Escape. Change Walking pace by one step, increase World clock and press Enter on the clock. The pace should stay at 3.48 m/s when the clock returns to 12×. Raise the clock again and click its label. Try a new Interact key, resume and test it. Clicking the last three rows only selects them.

## One row per setting

[PauseMenu.h](../Game/Yonderwood/Source/Yonderwood/PauseMenu.h) defines the order used by controls, the HUD and scripted walks. Each row links a label to a command and one of four modes.

| Mode | Arrow controls | Body click | Enter |
| --- | --- | --- | --- |
| Activate | Hidden | Apply anywhere in the row | Apply |
| AdjustAndApply | Visible | Reset pace or clock, or wait | Same as body |
| Adjust | Visible | Select | Advance one step |
| EnterOnly | Hidden | Select | Confirm |

Keep the existing indices stable. For a new setting, add a command and descriptor together. Give the command a value in `AWalker::OptionsList` and an effect in `AWalker::Options` in [Overlay.cpp](../Game/Yonderwood/Source/Yonderwood/Overlay.cpp). Use the existing clock or gameplay owner for its side effects. Update the independent test expectations and the valid range in `Walk.option`. Recheck all scripted callers before changing a position. The count, scroll bounds, controls and clicks follow the row definition.

Resolve input on press coordinates in the centered 1280×720 design. Navigation precedes a click. A missed click or a click on a protected row consumes simultaneous Enter. Hit bands are 39 units tall, including two units below the highlight. The eleven slots span y=145 through y<574. The morning shortcut closes the menu, while the wait row leaves it open. Remap capture handles Escape before the resume shortcut.

## Repeat the checks

Run `python3 -B -m unittest discover -s Tools -p test_menu_walk.py` and compile `Tools/test_pause_menu.cpp` as C++17 or newer. Use an isolated package for all controller checks. The regular Mac verification includes the menu walk. Never confirm Quit in a player's game.

For additional sizes, run this from the project root with the matching Mac package. Each run gets a new output folder and profile.

```sh
PYTHONPATH=Tools python3 -B - <<'PY'
import time
import build, probe, scenarios
app = probe.app_at(build.ROOT / 'Builds' / build.version())
out = build.ROOT / 'Evidence' / build.version() / f'menu-{time.time_ns()}'
for size in ((1280, 720), (1920, 1080), (1280, 960)):
    for make in (scenarios.menu_walk, scenarios.pointer, scenarios.options):
        walk = make() if make is scenarios.options else make(*size)
        case = out / f'{make.__name__}-{size[0]}x{size[1]}'
        result = probe.run(app, case, walk.text(), walk.validate, seconds=600, viewport=size)
        assert result['result'] == 'pass'
        assert result['frames'] and all(tuple(f['size']) == size for f in result['frames'])
PY
```

Compare the selected row, walking pace, clock rate, active time and key binding with the previous package. Check the rendered text and both ends of the list. Scripted events cannot establish physical trackpad feel.
