# pooria-game

`pooria-game` is a small 2D game framework for the [POORIA](https://github.com/xpoorib/pooria-language) language. It combines the POORIA language runtime with a native game layer built on **raylib** for windowing/rendering/audio and **Box2D** for 2D physics.

Games are written (and run) directly from `.pooria` files — no project scaffolding is required for small games, and the framework modules are embedded into the `pooria-game` executable so `use Game.`, `use Physics.`, `use UI.` and so on work anywhere.

Current version: see [`VERSION`](VERSION).

## Features

- **Game loop & windowing** — fixed-size logical resolution with `fit`, `pixel`, `stretch`, `expand` and `none` scaling, fixed-step callbacks, timing/FPS helpers.
- **Drawing** — clear colour, rectangles/circles/lines/rotated shapes, textures, sprites, off-screen canvases, gradients and pixel read-back.
- **Text** — built-in font subset covering Latin plus Persian/Arabic, with Arabic joining/shaping, bidi (RTL) ordering, wrapping and measurement. Custom TrueType (`.ttf`) and bitmap (`.fnt`) fonts are supported.
- **Input** — keyboard, mouse, touch and gamepads behind named actions and axes (`Input.bind("jump", "space")`).
- **Audio** — short sound effects (WAV/OGG/MP3/FLAC/QOA), generated tones, streamed music (OGG/MP3/WAV/FLAC/QOA/XM/MOD), per-bus volumes and a positioned-sound listener. Games keep running silently when no audio device exists.
- **Physics** — Box2D rigid bodies in metres (x right, y up, degrees at the POORIA boundary): boxes, circles, capsules, segments and polygons; sensors; distance/rope, hinge, spring and rigid joints; ray casts, overlap queries, contact and sensor events.
- **Gameplay helpers** — camera (follow/zoom/rotate, screen↔world conversion), sprite-sheet animation, tilemaps, particles, vectors/rectangles, seeded random, UI widgets (buttons, sliders, checkboxes, progress bars, text input, dialogs, virtual joystick) and asset loading.
- **Headless/automation support** — environment knobs to run a fixed number of frames, fix the delta time, script input and save a screenshot, plus an EGL null-window build for CI.

## Quick start

### Requirements

- CMake 3.16 or newer
- A C17 compiler: GCC or Clang. (MSVC is not supported — on Windows use MinGW-w64 via MSYS2 UCRT64.)
- Ninja (recommended) and Python 3 (used at build time to embed the POORIA modules)

On Debian/Ubuntu, the packages used by CI are:

```sh
sudo apt-get install -y ninja-build xorg-dev libgl1-mesa-dev libegl1-mesa-dev libgles2-mesa-dev
```

On macOS: install the Xcode Command Line Tools, then `brew install cmake ninja`.

On Windows: use an MSYS2 **UCRT64** shell with `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-cmake`, `mingw-w64-ucrt-x86_64-ninja`, `mingw-w64-ucrt-x86_64-python` and `mingw-w64-ucrt-x86_64-mesa` (the same set `.github/workflows/ci.yml` installs).

### Build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

This produces `build/pooria-game` (`build/pooria-game.exe` on Windows).

### Run the examples

```sh
./build/pooria-game run examples/pong/main.pooria
./build/pooria-game run examples/physics/main.pooria
./build/pooria-game run examples/breakout/main.pooria
```

- **Pong** — 1 or 2 players. Left paddle: `W`/`S`, left stick or touch on the left half. Right paddle: `↑`/`↓`, a second gamepad, or touch on the right half. Press `1` or `2` to start.
- **Physics sandbox** — click/tap to drop the selected shape, `B` for a box, `C` for a ball, `P` to pause, `R` to reset. The on-screen buttons do the same things.
- **Breakout** — a complete little game on the physics engine: a Box2D ball and paddle in a 120 Hz fixed step, contact events breaking bricks, lives/levels/score, generated sound tones and menu/game-over flow. Move with arrows/`A`/`D`, mouse or touch; Space launches.

## Writing a game

Create a `.pooria` file, import the modules you need, open a window, then hand `update`/`draw` callbacks to `Game.run`:

```pooria
use Game.
use Draw.
use Color.
use Input.

let x be 400.0.
let y be 225.0.

function update(dt as Num) as Void
  if Input.down("left") then
    set x to x - 240.0 * dt.
  end
  if Input.down("right") then
    set x to x + 240.0 * dt.
  end
end

function draw() as Void
  Draw.clear(0x10182EFF).
  Draw.rect(x - 16.0, y - 16.0, 32.0, 32.0, Color.RED).
  Draw.text("سلام دنیا — Hello!", 16, 16, 24, Color.WHITE).
end

Game.open("Hello", 800, 450).
Game.run(update, draw).
```

Run it with:

```sh
./build/pooria-game run hello.pooria
```

POORIA syntax notes: statements end with `.`, assignment uses `let`/`set`, functions look like `function f(a as Num) as Void ... end`, and records are declared with `type Name { field as Type }` and built with `Name { field: value }`. See the examples in [`examples/`](examples/) for complete programs.

## Physics in 30 seconds

Physics uses metres with **y growing up** and angles in degrees, while drawing uses screen coordinates (y down). `Game.fixed` gives you a constant step, and `Physics.screen_x/screen_y/screen_angle` convert for drawing:

```pooria
use Game.
use Draw.
use Color.
use Physics.

let world be Physics.earth().
let ground be Physics.body(world, 0.0, -0.5, "static").
Physics.add_box(ground, 16.0, 1.0).
let crate be Physics.body(world, 0.0, 3.0, "dynamic").
Physics.add_box(crate, 1.0, 1.0).

function step(seconds as Num) as Void
  Physics.step(world, seconds).
end

function update(dt as Num) as Void
end

function draw() as Void
  Draw.clear(0x10182EFF).
  Draw.rect_rotated(Physics.screen_x(crate, 50.0, 400.0), Physics.screen_y(crate, 50.0, 360.0),
                    50.0, 50.0, Physics.screen_angle(crate), Color.ORANGE).
end

Game.open("Physics", 800, 450).
Game.fixed(60, step).
Game.run(update, draw).
```

Bodies are `"static"`, `"dynamic"` or `"kinematic"`. Shapes accept friction/restitution and collision filtering options; sensors report overlaps via `Physics.sensor_begins`/`sensor_ends` without pushing bodies. Use `Physics.destroy_body`/`destroy` to clean up, and note that using a destroyed body raises a POORIA error.

## Modules

Framework modules live in [`modules/`](modules/) and are embedded into the executable. The upstream POORIA standard library (`Math`, `Collections`, `Strings`, `JSON`, `Files`, `Time`, `Conversion`, …) is available too.

| Module | Purpose |
| --- | --- |
| `Game` | Window opening, main loop, fixed steps, timing, scaling options |
| `Window` | Size/title, fullscreen, cursor, clipboard, screenshots, pixel read-back |
| `Input` | Keyboard/mouse/touch/gamepad, named actions and axes, touch points |
| `Draw` | Shapes, textures, gradients, text (incl. `Draw.visual` for shaped/RTL text) |
| `Color` | `0xRRGGBBAA` colours, constants, `rgb`/`rgba`/`fade`/`mix`/`hsv` |
| `Texture` | Image loading (PNG/JPG/BMP/TGA/GIF/QOI), generated/pixel-art textures |
| `Sprite` | A texture with position, rotation, scale, origin, source rect and layer |
| `Canvas` | Off-screen render target you can draw onto, then draw/inspect like a texture |
| `Font` | TrueType and bitmap fonts; the built-in font covers Latin + Persian/Arabic |
| `Sound` | Short effects and generated tones |
| `Music` | Long streamed music tracks |
| `Audio` | Master/sound/music volumes and the listener for positioned sounds |
| `Physics` | Box2D worlds, bodies, shapes, joints, queries and events |
| `Camera` | 2D camera: follow, zoom, rotation, screen↔world conversion |
| `Animation` | Sprite-sheet frame animation |
| `Tilemap` | Tile grids drawn from a texture atlas |
| `Particles` | Bursts and continuous emitters of coloured dots |
| `UI` | Buttons, sliders, checkboxes, progress bars, text input, dialogs, virtual joystick |
| `Assets` | Existence checks and text/line loading for files shipped with the game |
| `Vec2` | 2D points/directions: arithmetic, length, rotation, lerp |
| `Rect` | Axis-aligned rectangles: contains/overlaps/intersection/union |
| `Random` | Seeded numbers, choices and shuffling |
| `Log` | Developer logging to the terminal |

Asset paths are resolved relative to the folder of the entry `.pooria` file passed to `run` (for example `Textures/hero.png` next to your `main.pooria`), which is also how exported game packs address their files.

## Examples

| Example | What it shows |
| --- | --- |
| [`examples/pong/`](examples/pong/) | Game loop, input actions, sound tones, scoring/menu states — 1–2 players, keyboard/gamepad/touch |
| [`examples/physics/`](examples/physics/) | Box2D world, fixed-step physics, screen conversion, UI buttons |
| [`examples/breakout/`](examples/breakout/) | Playable Breakout: fixed-step Box2D ball/paddle, contact-event brick breaking, input actions, sound tones, HUD and states |

Each example has a `pooria.json` manifest (name, main file and game metadata).

## Tests and headless runs

Five self-contained suites live in [`tests/`](tests/):

```sh
./build/pooria-game run tests/physics_test.pooria    # Box2D logic — no window needed
./build/pooria-game run tests/modules_test.pooria    # Vec2/Rect/Camera/... — no window needed
./build/pooria-game run tests/runtime_test.pooria    # drawing + pixel read-back — needs a display or Xvfb
./build/pooria-game run tests/input_test.pooria      # simulated input, frame by frame — needs a display or Xvfb
POORIA_GAME_FRAMES=60 POORIA_GAME_FIXED_DT=0.016666666666666666 \
  ./build/pooria-game run tests/loop_test.pooria     # fixed-step determinism — needs a display or Xvfb
```

Each prints `<name> ok` on success and raises an assertion error otherwise. See [`docs/testing.md`](docs/testing.md) for how the automation variables make runs deterministic, and [`docs/limitations.md`](docs/limitations.md) for what the engine deliberately does not do yet (no 3D or networking APIs — Box3D/ENet are vendored but not compiled). `Input` names are listed in [`docs/input.md`](docs/input.md). `pooria-game doctor` prints the build/platform facts. For CI/headless rendering you can configure the null-window EGL build:

```sh
cmake -S . -B build -G Ninja -DPG_NULL_WINDOW=ON -DPG_GRAPHICS=ES3
```

Automation environment variables (honoured by the runtime):

| Variable | Effect |
| --- | --- |
| `POORIA_GAME_FRAMES` | Quit gracefully after N frames |
| `POORIA_GAME_FIXED_DT` | Force a fixed frame delta (seconds) |
| `POORIA_GAME_HIDDEN` | Hide the window |
| `POORIA_GAME_SCREENSHOT` | Save a screenshot to this path when quitting |
| `POORIA_GAME_INPUT` | Scripted input: `frame:name:value,frame:mouse:x:y,frame:touch:id:x:y,frame:lift:id` |

CI (`.github/workflows/ci.yml`) verifies the vendored sources are unmodified, builds with `PG_WERROR=ON`, runs all five test suites on Linux (the windowed ones under Xvfb, plus Pong and scripted-input Breakout smoke runs) and the two headless suites on Windows and macOS. Windowed runs on the Windows/macOS runners are not exercised (no usable GL there) — see [`docs/limitations.md`](docs/limitations.md).

### Build options

| Option | Meaning |
| --- | --- |
| `PG_GRAPHICS` | `AUTO`, `GL33`, `GL21`, `ES3` or `ES2` (default `AUTO`: GL33 on desktop, ES3 on Web/Android) |
| `PG_NULL_WINDOW` | Render through EGL without a window system, for automated tests |
| `PG_WERROR` | Treat warnings in first-party code as errors |
| `PG_SANITIZE` | Build with AddressSanitizer + UndefinedBehaviorSanitizer |

## Project layout

```text
cli/         command-line entry point (wraps the upstream POORIA CLI)
runtime/     native game layer: window/game, input, drawing, text, audio, physics
modules/     POORIA framework modules (embedded into the executable)
examples/    Pong, the physics sandbox and Breakout
docs/        input names, testing/automation, limitations
tests/       modules / physics / runtime / input / loop test suites
tools/       vendoring checks, module embedding helpers, Arabic shaping tables
third_party/ pinned, unmodified upstream sources (see below)
```

## Vendored dependencies

Third-party sources are pinned and kept unmodified under `third_party/`; `python3 tools/vendor.py --check` verifies their hashes. The build currently compiles POORIA, raylib and Box2D from these trees; Box3D and ENet are vendored at pinned commits for upcoming 3D/networking work.

| Component | Version | License |
| --- | --- | --- |
| [pooria-language](https://github.com/xpoorib/pooria-language) | 0.1.0 | Same project owner; no root LICENSE file upstream (see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)) |
| [raylib](https://github.com/raysan5/raylib) | 6.2 | Zlib — see `third_party/raylib/LICENSE` |
| [Box2D](https://github.com/erincatto/box2d) | 3.2.0 | MIT — see `third_party/box2d/LICENSE` |
| [Box3D](https://github.com/erincatto/box3d) | 0.1.0 | MIT — see `third_party/box3d/LICENSE` |
| [ENet](https://github.com/lsalzman/enet) | 1.3.18 | MIT — see `third_party/enet/LICENSE` |

The built-in font is a subset of [Vazirmatn](https://github.com/rastikerdar/vazirmatn) (SIL Open Font License 1.1, see `runtime/fonts/OFL.txt`).

## Status

`pooria-game` 0.1.0 is an early release: the desktop (Linux/macOS/Windows) runtime, the examples and the test suites described above are working, while packaging/export, networking and 3D are planned on top of the vendored ENet/Box3D trees.
