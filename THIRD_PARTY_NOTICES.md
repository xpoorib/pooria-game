# Third-party notices

`pooria-game` vendors pinned, unmodified upstream sources under `third_party/`.
`python3 tools/vendor.py --check` verifies the file hashes recorded in
`third_party/manifest.json`.

| Component | Version | Upstream | License |
| --- | --- | --- | --- |
| POORIA language | 0.1.0 (`b52ee819d0db`) | https://github.com/xpoorib/pooria-language | Same project owner as this repository. The upstream repository currently has no root `LICENSE` file; the vendored files are included as-is. |
| raylib | 6.2 (`02566453880e`) | https://github.com/raysan5/raylib | Zlib-style license — see `third_party/raylib/LICENSE` (bundled GLFW keeps its own `third_party/raylib/src/external/glfw/LICENSE.md`). |
| Box2D | 3.2.0 (`178495ba35`) | https://github.com/erincatto/box2d | MIT — see `third_party/box2d/LICENSE`. |
| Box3D | 0.1.0 (`8441b4a06d`) | https://github.com/erincatto/box3d | MIT — see `third_party/box3d/LICENSE`. |
| ENet | 1.3.18 (`2662c0de09`) | https://github.com/lsalzman/enet | MIT — see `third_party/enet/LICENSE`. |

The subset font embedded in `runtime/fonts/` is derived from Vazirmatn and is
distributed under the SIL Open Font License 1.1; see `runtime/fonts/OFL.txt`.

## Local patches to vendored sources

`third_party/manifest.json` records the hashes below, so `--check` verifies
the patched trees as committed. Upstream tarballs are the pinned commits in
the table above.

### pooria-language (`b52ee819d0db`) — the `.pooria` rename

This repository renamed the language's file format from `.por` to `.pooria`.
Upstream has not made that rename, so the vendored copy carries it as a
patch:

- `lib/*.por` → `lib/*.pooria` (contents unchanged).
- `src/cli.c`, `src/cmd_test.c`, `src/cmd_test.h`, `src/compile.c`,
  `src/fmt.c`: extension literals, help text and the `.pooria` import
  fallback updated to match.
- `tools/embed.py`: the name strip corrected from `fn[:-4]` to `fn[:-7]`
  (the rename left modules registered as e.g. `"Vec2.po"`, which the
  compiler's bare-name lookup never matches — no embedded module could be
  imported). `CMakeLists.txt` builds with this repository's own
  `tools/embed.py` instead, which produces the same output.
- Corrections found while auditing the rename: `src/compile.c` allocated
  `strlen(path) + 5` bytes for a `".pooria"` suffix (needs `+ 8`; heap
  overflow on extensionless path imports), and `src/fmt.c` compared only the
  last 4 filename characters against `".pooria"`, so `por fmt <dir>` found
  no files.

### raylib / ENet — no patches

Restored byte-for-byte to the pinned commits during the same audit (the
rename script had also rewritten stray `por` substrings there, e.g. ENet's
`address.port` field and a miniaudio CoreAudio property name).
