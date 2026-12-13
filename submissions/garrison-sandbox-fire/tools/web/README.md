# The Godot web client: can build.sh afford it? (spike, 2026-12-12)

Stock Godot 4.8 (official release 4.8-stable, 2026-12-10), from the Nix
devshell like the rest of the toolchain (`flake.nix`; nixpkgs carries 4.7), not
the entities-godot fork, which cannot build from source in build.sh's 10
minutes and whose exports would be committed binaries. The flake's `godot` is
the official 63 MB Linux editor pinned by Godot's published SHA-512 (it links
only libc and libm, so setting its interpreter is enough; a wrapper adds
fontconfig). `godotWebTemplate` is a fixed-output derivation that reads the
9.3 MB single-threaded web template out of the 1.3 GB template bundle with HTTP
range requests (`rangezip.py`), so Nix checks the template's own SHA-256
(pinned from a bundle that matched the official SHA-512) and the bundle is
never downloaded. Both are in the v-sekai-fire Cachix cache. `export.sh`
exports `client/` from inside the devshell. `crates/bridge` serves `web/` with
no COOP/COEP headers, so the export is single-threaded.

Three checks, each measured:

1. **Inside build.sh's 10 minutes.** A clean `ubuntu:24.04` container
   (podman): the repo's `install.sh` as root, 23 s (Godot 4.8 and the template
   copied from Cachix, not built), then as a normal user, from
   `/opt/garrison/devshell.sh`, `export.sh` in 6 s: Godot
   4.8.stable.official, 0 error lines, the 9 files of the web build. On the
   Fedora desk a separate `--import` aborted (core dumped) once; the export
   still wrote every file, and the Ubuntu container ran clean.
2. **Runs as the bridge serves it.** `tide-bridge` (the harness's, unchanged)
   serving the export to headless Chromium: HTTP 200, no COOP/COEP headers,
   `crossOriginIsolated` false, `SharedArrayBuffer` undefined; Godot 4.8 starts
   ("single-threaded, no GDExtension support", WebGL 2.0, Compatibility) and
   draws (the frame's pixel deviation 0.117; a blank frame 0.002).
3. **Draws the crowd.** 1,250 moving figures (a `MultiMesh` of low-poly
   capsules, the crowd one player sees at 25,000 players): 60 fps minimum and
   median on the desk's GPU (the frame cap), 6 to 8 fps on software rendering
   (SwiftShader), the floor for a machine without a GPU.

4. **Skinned VRM figures (godot-vrm).** V-Sekai-fire/godot-vrm (release
   2.1.1, MIT) comes from the flake (`godotVrm`, pinned to its commit; its
   tarball ships only `addons/`), and `export.sh` copies its addons into a
   scratch copy of `client/`, with its CC BY sample "Low-Poly Godette" by
   SirRichard94 (`godetteVrm`, fetched on its own at the same commit) as the
   stand-in figure; nothing of either is committed here. In the web build
   Godette's Face and Body draw with MToon
   (`res://addons/Godot-MToon-Shader/mtoon.gdshader`) on the Compatibility
   renderer, and her GodotLogo and Backpack with StandardMaterial3D, as her
   VRM data declares (`VRM/MToon` and `VRM_USE_GLTFSHADER`); the importer's two
   "has no replacement material" errors are cosmetic. 100 skinned Godettes, a
   bone swinging on each every frame: 41 to 47 fps on the desk's GPU at
   1280 x 720 (1,250 static capsules: 60). So skinning is the budget: full
   skinned VRM only near the camera (within 50 units there are about 139 at
   25,000 players), the rest instanced or coarse.

Not measured: the WebSocket transport through the bridge to the server, the download
time of the 32 MB `index.wasm` (the bridge serves it uncompressed), and a
browser other than Chromium.
