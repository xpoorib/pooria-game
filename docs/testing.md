# Testing and automation

The runtime can be driven headlessly with environment variables, which is how
CI runs the examples and the test suites without a person at the keyboard.

| Variable | Effect |
| --- | --- |
| `POORIA_GAME_FRAMES` | `Game.running()` ends after this many frames, so games quit gracefully on their own. |
| `POORIA_GAME_FIXED_DT` | Force every frame delta to this many seconds instead of measuring wall-clock time. Values above the game's `Game.max_delta` (default `0.1`) are still clamped. |
| `POORIA_GAME_HIDDEN` | Create the window invisible (`"0"` disables). |
| `POORIA_GAME_SCREENSHOT` | Save a screenshot to this path when a frame-limited run ends. |
| `POORIA_GAME_INPUT` | Scripted input events, by frame number (below). |

`pooria-game doctor` prints the build facts (version, platform, graphics
backend, window backend) and warns when frame-limiting variables are set.

## Determinism

With `POORIA_GAME_FIXED_DT` and `POORIA_GAME_FRAMES` set, a run is
deterministic: the same scripted input produces the same frame deltas, the
same number of `Game.fixed` steps, and (because Box2D runs with a single
worker thread) the same physics. `tests/loop_test.pooria` asserts exactly
this. Without a fixed delta, frame time is measured and clamped to
`max_delta` (default `0.1` s), so runs differ but never take huge steps after
a pause.

## Scripted input

`POORIA_GAME_INPUT` is a comma-separated list of events, each starting with a
frame number (the value `Game.frame_count()` has during that frame):

```text
frame:name:value          set a physical input's value, e.g. 10:right:1
frame:mouse:x:y           move the (simulated) mouse,  e.g. 50:mouse:100:80
frame:touch:id:x:y        touch point down/move,       e.g. 60:touch:0:20:30
frame:lift:id             touch point up,              e.g. 70:lift:0
```

Values are clamped to `0`–`1`. Malformed events are logged as warnings and
skipped. Inside a program, `Input.simulate`, `Input.simulate_mouse` and
`Input.simulate_touch` inject the same events directly (see
[tests/input_test.pooria](../tests/input_test.pooria)).

## Test suites

Plain scripts in [`tests/`](../tests/); each prints `<name> ok` and raises an
assertion error (non-zero exit) on failure:

```sh
pooria-game run tests/modules_test.pooria    # Vec2/Rect/Camera/Particles/Random/Assets — no window needed
pooria-game run tests/physics_test.pooria    # Box2D contacts, sensors, ray casts, joints — no window needed
pooria-game run tests/runtime_test.pooria    # drawing + pixel read-back — needs a display or Xvfb
pooria-game run tests/input_test.pooria      # simulated input, frame by frame — needs a display or Xvfb
POORIA_GAME_FRAMES=60 POORIA_GAME_FIXED_DT=0.016666666666666666 \
  pooria-game run tests/loop_test.pooria     # fixed-step determinism — needs a display or Xvfb
```

`pooria-game test [paths...]` (the upstream POORIA test runner) also works
and reports pass/fail per file. CI (`.github/workflows/ci.yml`) runs all
suites plus 120/180-frame smoke runs of the Pong and Breakout examples on
Linux (Xvfb + Mesa software rendering), and the two headless suites on
Windows and macOS.

## Headless rendering

For machines without a display server there is the EGL null-window build,
which renders through Mesa's software EGL without opening a window:

```sh
cmake -S . -B build -G Ninja -DPG_NULL_WINDOW=ON -DPG_GRAPHICS=ES3
```

The desktop build needs a display or Xvfb with a Mesa/OpenGL driver; if
neither is available `Game.open` raises
`cannot open a window: no display or no OpenGL driver (try 'pooria-game doctor')`.
