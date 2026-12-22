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
