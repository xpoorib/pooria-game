# Limitations

What `pooria-game` 0.1.0 does and does not do, stated plainly so the README
never overclaims. When in doubt, the source in `runtime/` and `modules/` is
the truth.

## Graphics: 2D only

- Rendering is **2D**: shapes, textures/sprites, canvases (render targets),
  a 2D camera and text. There is no 3D scene graph, meshes, lighting or
  shaders exposed to games.
- `third_party/box3d` (3D physics) and `third_party/enet` (networking) are
  vendored at pinned commits for future work. They are **not compiled** and
  there is no POORIA API for them yet; nothing in the engine uses them.
- Backends: OpenGL 3.3 or 2.1 on desktop, OpenGL ES 3.0/2.0 for web/Android
  (`PG_GRAPHICS`). No Vulkan/Metal/DirectX backend.
- The built-in font is a subset of Vazirmatn covering Latin and
  Persian/Arabic script (with Arabic joining/shaping and implicit bidi
  reordering; explicit bidi control characters and bracket pairing are not
  implemented). Other scripts (e.g. CJK) need a custom `.ttf` via `Font.load`.
- Launcher/export: games run from `.pooria` sources or `.pbc` bytecode. The
  runtime can read `PGPK` v1 asset packs, but no pack-writing/export tool is
  included yet.

## Platforms

| Platform | Status |
| --- | --- |
| Linux (desktop, GLFW) | Builds and is smoke-tested in CI (Xvfb + Mesa). |
| Windows (MSYS2 UCRT64/MinGW) | Builds in CI and runs the headless suites there. Windowed runs are not exercised on the CI runner: it has no system GL driver, and Mesa's software WGL dies silently (exit 87) during window setup there — a runner environment issue, not an engine fault (the same code renders under Linux/Xvfb+Mesa in CI). MSVC is not supported. |
| macOS (desktop, GLFW) | Builds in CI and runs the headless suites there; a windowed smoke run is not possible on the CI runner (no display/GPU session for NSGL), so windowed coverage comes from Linux (Xvfb) and Windows (Mesa). |
| Web (Emscripten) | Build branch and browser frame loop exist in CMake/runtime; not exercised by CI. |
| Android | Build branch and asset loading exist; not exercised by CI. |

Web/Android should be read as "present in the build system", not as
verified releases.

## Physics

- Box2D 3.2, single worker thread by design: results are deterministic
  across runs for the same fixed steps, at the cost of multi-core physics.
- `Physics.step` accepts deltas in `(0, 0.1]` seconds — pass a fixed step
  from `Game.fixed`. There is no CCD API beyond per-body bullet flags.
- Units are metres (y up, degrees); the game must convert to screen space
  for drawing (`Physics.screen_x/screen_y/screen_angle`).
- Joints exposed: distance (rope/spring/rigid) and revolute (hinge). No
  weld, wheel, pulley, gear or mouse joints.

## Audio

- The device is opened lazily on first use. With no audio device (common in
  CI/containers) the game keeps running silently; sounds and music calls
  become no-ops rather than errors. There is no "device failed" API.
- Sound effects: WAV/OGG/MP3/FLAC/QOA files, or generated tones
  (square/sine/triangle/saw/noise, ≤ 30 s, pitch envelope). Music streams
  OGG/MP3/WAV/FLAC/QOA/XM/MOD.
- Positioning is a simple listener model (distance falloff + stereo pan);
  no HRTF, reverb or occlusion.

## Input and timing

- Up to 4 game pads, 10 simultaneous touches, 256 named actions with 12
  bindings each.
- Frame delta is clamped to `Game.max_delta()` (default `0.1` s) to avoid
  huge steps after a pause; `Game.fixed` additionally caps catch-up work at
  8 steps per frame and drops the remainder, so a stalled game slows down
  instead of spiralling.
- Input names are fixed at build time (`docs/input.md`); there is no
  raw-keycode API for keys outside the table.

## Assets and resources

- Missing assets raise `asset` errors or return `false`/`0` depending on the
  call — check `Assets.exists` for optional files. Dev-mode lookup order is
  `<game dir>/assets/<path>`, then `<game dir>/<path>`, then the path as
  given; `..` escapes are rejected for pack lookups.
- Handles (textures, sounds, fonts, physics bodies…) carry a generation
  counter: using an unloaded handle raises a catchable `handle` error
  instead of touching freed memory. Handles are not garbage-collected —
  call the matching `unload`/`destroy` (shutdown unloads everything).
- POORIA modules are embedded into the executable at build time; changing a
  file in `modules/` requires a rebuild to take effect.

## Building

- Needs CMake ≥ 3.16, Ninja (recommended), Python 3 at build time and a C17
  compiler (GCC/Clang; MSVC unsupported). The desktop build needs OpenGL
  development headers/libraries (and EGL/GLES headers for `PG_NULL_WINDOW`
  or ES builds).
- `third_party/` is pinned and hash-checked by `tools/vendor.py --check`;
  vendored files must not be edited — `tools/embed.py` in this repo exists
  precisely so the upstream embedder did not have to be patched.
