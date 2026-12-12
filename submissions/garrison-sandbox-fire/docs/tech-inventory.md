# Technology inventory

Every piece of technology Garrison plans to use, where the plan for it is
written, and its state on 2026-12-11. The sources are `docs/DESIGN.md`,
RFD66606-6001 to 6006, `docs/todo.md`, the spikes in `docs/spike/` and the
open spike 6010 (PR #2).

The codec (6002): the source is vsrel ground facts; hard parts come from
solidcraft, soft parts are cages refined by OpenSubdiv; one glTF 2.1 file is
the archive and the shipped asset, with `KHR_brep` for exact solids.

State:

- **In the tree**: built by `build.sh` and run by `run.sh` today.
- **Spike**: code or a document under `docs/spike/`. `build.sh` does not build
  it.
- **Planned**: written in an RFD only. No code.
- **Upstream**: built and tested in its own V-Sekai-fire repository; not in
  this tree.

Validated: ✅ when a check passed on 2026-12-11 for what the row says; blank
when nothing has checked it.

- `tide-bot --mode check`: 25 of 25 on a desk (the Tidepool server, UDP, the
  Rust workspace).
- mmo-server-challenge PR #9: "Submission conformance check" and "Core tests &
  Tidepool conformance" green in a clean `ubuntu:24.04` container.
- hidama-netphysd PR #102: `vendored-trees`, `netphys-tools` (with
  `resident_proof` on the MuJoCo guest) and `netphysd-seal` green, covering
  hidama-flowrv, hidama-island and hidama-logic-store.
- hidama-logic-language PR #36: CI green.
- `git subrepo status` and `git subrepo fetch --all` on hidama-netphysd; prek
  on this repository's pull requests.

Removed items and open work are task lists under [Work](#work).

Zones of control (AGENTS.md): Garrison controls `web/` and the server. The bots
and the challenge's harness are the challenge's. In the two zones Rust and Node
are blocklisted, except for baking.

Measured: the entry as it is today, Tidepool's server unchanged, passes
`tide-bot --mode check --terrain terrain.txt` 25 of 25 (200 players, 120 s,
`HOTSPOT_SEED=42`, a desk, not the official box). Not measured: anything in
this inventory that is not "In the tree".

## Challenge platform (fixed by the rules)

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| AWS c6in.2xlarge (x86_64) | The official box: ramp and 5-minute hold give the player count | challenge README | Not run yet | |
| Ubuntu 24.04 | Clean box: `install.sh` as root once, `build.sh` (10 min) as a user | challenge README, AGENTS.md | In the tree | ✅ |
| UDP, ports `PORT..PORT+15` | The frozen-core wire; extensions `0xA0`-`0xFF` | challenge `docs/CORE.md` | In the tree | ✅ |
| `tide-bot --mode check` | Conformance gate (25 core checks) | AGENTS.md | In the tree | ✅ |
| GitHub Actions `ci.yml` | "Submission conformance check", pull requests only | AGENTS.md | In the tree | ✅ |

## Server (Tidepool fork)

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| Rust workspace `crates/` (`tide`, `tide-server`, `tide-bridge`, `tide-bot`) | The server, the browser bridge and the bots | README.md | In the tree | ✅ |
| tokio, mio, rayon | Async runtime, UDP polling, parallel tick work | `crates/*/Cargo.toml` | In the tree | ✅ |
| axum (ws) + tower-http | The bridge: WebSocket `/ws` to UDP, static files | `crates/*/Cargo.toml` | In the tree | |
| serde, serde_json | Data files and messages | `crates/*/Cargo.toml` | In the tree | ✅ |
| systemd unit, `tune-linux.sh`, `ops/bench` | Deployment and kernel tuning on the box | `ops/` | In the tree | |
| Six primitives: MOVE, USE, LAYER (frozen); SCULPT, COMMAND, TRAIN (`0xA0`+) | The game's whole instruction set | DESIGN.md, 6001, 6003 | Planned | |
| Remnant AI (server-side, same six primitives) | The rival Countess on the seeded jump route | 6001, 6003, 6004 | Planned | |
| Deterministic role, ability and POI seeds | Same result from `(player_id, fortress_id, seed)` and `(zone, seed)` | 6001, 6003 | Planned | |

## Storage and simulation (FoundationDB path)

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| FoundationDB 8.0.1, stock (`apple/foundationdb`) | Authoritative rows, one strict-serializable transaction a tick at 20 Hz | 6003, 6005 | Planned (Apple's `.deb` from `install.sh`) | |
| FDB C ABI (`fdb_c.h`, `libfdb_c`) | The host's only link to FDB | 6005, 6010 | Spike (6010 is a document) | |
| fdbserver simulation | Deterministic local testing | 6005 | Planned | |
| Rows: home, port, player, unit, terrain, remnant, POI | The world state, keyed `(zone, kind, ...)` | 6003 | Planned | |
| hidama-netphysd (`netphysd`, `libnetphys`) | The server: a FoundationDB layer on the challenge's UDP ports, with a FlowRV guest | 6003, 6005 | Upstream (hidama-netphysd) | |
| hidama-flowrv | Deterministic RV64GC interpreter for guests; `IIoDriver` seam | 6005, 6010 | Upstream (vendored in hidama-netphysd) | ✅ |
| hidama-island | Netphys layer (key inventory) | 6003 | Upstream (vendored in hidama-netphysd) | ✅ |
| hidama-logic-store | NetphysTxn concept, tuple codec, `Sha256.h` | 6003 | Upstream (vendored in hidama-netphysd) | ✅ |
| hidama-logic-language (vsrel/vsirel, KanrenSlang) | Relational logic guest: the codec library (6002); a resident vsirel host over FDB | 6002, 6005, spike 6010 | Upstream (host not written) | ✅ |
| MuJoCo resident guest (`mjc_world_guest.elf`) | The physics guest `netphysd` already serves | spike 6010 | Upstream (hidama-netphysd) | ✅ |
| asmjit (on by default, x86_64) | Native digest gate: bit-identical to the compiled build and not slower | 6005 | Planned | |
| sealNetphysd check | `netphysd` closure has no fdbserver internals | 6005 | Planned | |

## Network transport

Plain UDP, the frozen-core wire: the only transport into the server.

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| UDP, ports `PORT..PORT+15` | The server's only transport: the FDB layer binds them; bots and the bridge connect | 6003, challenge `docs/CORE.md` | In the tree (Tidepool's server) | ✅ |

## Asset codec

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| vsrel ground facts | The source a player edits (character, prop), stored as `edb` rows | 6002 | Planned | |
| vsrel codec library | Fixed rules: check the facts, derive the rest, answer the part list | 6002 | Planned | |
| solidcraft (`interactor-solidcraft-guest`, RV64GC) | Hard parts: exact solids and their triangles | 6002, 6005 | Planned (guest exposes 4 kinds) | |
| glTF 2.1 (Khronos draft, not ratified) | Archive and shipped asset: one node a part, triangles for each | 6002 | Planned | |
| `KHR_brep` (proposal, KhronosGroup/glTF#2763) | Exact solids of hard parts beside their triangles | 6002 | Planned | |
| OpenSubdiv v3.8.0 (CPU `Far`, `Bfr`) | Refines soft-part Catmull-Clark cages at bake time; interpolates skin weights | 6002, 6005 | Planned | |
| Lottie | Vector materials and the ability sigil badge | 6001, 6002 | Planned | |
| basis_universal (KTX2) | Every raster texture | 6002 | Planned | |
| sha256 content ids | Source (canonical facts), library, dist, lottie and bake ids stored in FDB | 6002 | Planned | |
| int64 micrometre positions | Global range in the codec and client | 6002, 6006 | Planned | |

## Client

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| Plain JS canvas client (`web/`) | Tidepool's browser client | `web/` | In the tree | |
| `crates/bridge` (WebSocket `/ws` to UDP), hosted by the challenge | The challenge's browser path: serves `web/`, proxies WebSocket frames to the FDB layer's UDP | 6006, challenge README | In the tree (Tidepool) | |
| Animated Lottie art | Every piece of 2D art: units, vehicles, the Remnant, buildings, POI, sigils, HUD | 6006 | Planned | |
| ThorVG webcanvas (MIT, WebAssembly) | Draws the Lottie art; a frame cache blits each (animation, frame) once drawn | 6006 | Planned (hidama-logic-language's diagrams page uses it) | |
| vsrel runtime in the page (Lean, slangc C++, Emscripten) | Picks each unit's animation and frame from its state and the tick | 6006 | Planned | |
| Emscripten | Builds the vsrel runtime to WebAssembly in `build.sh` | 6006 | Planned | |
| Vehicle Lottie animations | Client-side bank, climb and glide for flight, chosen from the 2D heading | 6003, 6004, 6006 | Planned (`todo.md`: restore flight sim) | |

## Contracts, build and docs

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| AsyncAPI 3.1 | The wire contract | spike 6007, `todo.md` | Spike (only `package.json` with js-yaml) | |
| Nix flakes, FlakeHub, nixpkgs | Hermetic builds of the FDB path | 6005 | Planned | |
| CMake, Ninja | Builds `netphysd` and the tools | 6005 | Upstream (hidama-netphysd) | |
| git subrepo | Vendors the hidama trees and this entry | AGENTS.md | In use | ✅ |
| prek, markdownlint-cli2 | Markdown gate on this repository | `prek.toml` | In use | ✅ |
| RFD serials under PEN 66606 (`urn:oid:1.3.6.1.4.1.66606.1.6`) | Document numbers 6NNN | `docs/rfd/SERIALS.md` | In use | |

## Work

### Removed from the plan

- [x] Remove the Godot web client (4.8 web template, precision=double) and
  Godot desktop: the browser client is plain JS with animated Lottie art
  (6006).
- [x] Remove spike 6008 (`docs/spike/6008-fdb-demo`) from this tree: archived
  at tag `archive/webtransport-quic`.
- [x] Remove OpenUSD (usd.elf) from the codec: one glTF 2.1 file is the
  archive and the shipped asset (6002, 6005).

### Archived for salvage

Archived until further notice; kept so their parts can be salvaged.

- [ ] WebTransport and QUIC in the FoundationDB stack: hidama-wt (picoquic,
  picotls) and fz_quic.
- [ ] Spike 6008, the hidama-netphysd FDB demo over WebTransport, with its
  browser client (the `cube-engine.wasm` engine, WebMCP, an XR stand-in): tag
  `archive/webtransport-quic`.

### Open work

- [ ] Replace Tidepool's Rust server (`tide-server`, tokio, mio, rayon, serde)
  with the FoundationDB layer (6003): Rust is blocklisted in the server.
- [ ] Keep Node out of `web/` at run time: ThorVG's webcanvas and the vsrel
  WebAssembly are baked by `build.sh`; the page runs them without Node.
- [ ] Respike the FDB layer demo on plain UDP: the server as a FoundationDB
  layer on the challenge's ports, without WebTransport or QUIC.

### Conflicts to settle

- [ ] FDB version: 6005 uses 8.0.1. Spike 6010 measured
  7.4.10 (system) and 7.3.82 (fork) on this desk, not 8.0.1.
- [ ] FDB on the box: `build.sh` has 10 minutes and the box starts clean. A
  source build of FDB 8.0.1 does not fit; `install.sh` must install a prebuilt
  FDB, and the rules allow no prebuilt binaries in the folder. Check this
  against the rules.
- [ ] Per-tick FDB commit at 20 Hz on the player path: measure commit latency
  against the 50 ms tick.
- [ ] glTF 2.1 is a draft and `KHR_brep` a proposal; both can change before
  the 2026-12-26 deadline.
- [ ] The codec (6002) bakes glTF 2.1 meshes and the browser client draws
  animated Lottie: decide how a character's facts become its Lottie art, and
  what, if anything, draws the glTF.
- [ ] WebXR: decide whether the browser client needs a headset mode.
