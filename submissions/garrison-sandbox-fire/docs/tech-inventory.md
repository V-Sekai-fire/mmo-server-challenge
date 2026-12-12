# Technology inventory

Every piece of technology Garrison plans to use, where the plan for it is
written, and its state on 2026-12-11. The sources are `docs/DESIGN.md`,
RFD66606-6001 to 6006, `docs/todo.md`, the spikes in `docs/spike/` and the
open spike 6010 (PR #2).

The codec (6002): the source is vsrel ground facts; hard parts come from
solidcraft, soft parts are cages refined by OpenSubdiv; one glTF 2.1 file is
the archive and the shipped asset.

State:

- **In the tree**: built by `build.sh` and run by `run.sh` today.
- **Spike**: code or a document under `docs/spike/`. `build.sh` does not build
  it.
- **Planned**: written in an RFD only. No code.
- **Upstream**: built and tested in its own V-Sekai-fire repository; not in
  this tree.

Validated: ✅ when a check passed on 2026-12-11 for what the row says; blank
when nothing has checked it.

- `tide-bot --mode check`: 25 of 25 in a clean `ubuntu:24.04` container on a
  desk (the FDB layer in `server/`, UDP, FoundationDB 8.0.1).
- mmo-server-challenge PR #9: "Submission conformance check" and "Core tests &
  Tidepool conformance" green in a clean `ubuntu:24.04` container.
- hidama-netphysd PR #102: `vendored-trees`, `netphys-tools` (with
  `resident_proof` on the MuJoCo guest) and `netphysd-seal` green, covering
  hidama-flowrv, hidama-island and hidama-logic-store.
- hidama-logic-language PR #36: CI green.
- Round 1 of the validation frontier (`CHANGELOG.md`): L1 and L3.
- `git subrepo status` and `git subrepo fetch --all` on hidama-netphysd; prek
  on this repository's pull requests.

Removed items and open work are task lists under [Work](#work).

The art the game needs, model by model, is in
[`art-inventory.md`](art-inventory.md).

Zones of control (AGENTS.md): Garrison controls `web/` and the server. The bots
and the challenge's harness are the challenge's. In the two zones Rust and Node
are blocklisted, except for baking.

Measured (2026-12-11): the entry as it is today, the FDB layer in `server/`,
passes `tide-bot --mode check --terrain terrain.txt` 25 of 25 (200 players,
120 s, `HOTSPOT_SEED=42`) in a clean `ubuntu:24.04` container on a desk after
`install.sh` (30 s) and `build.sh` (16 s), with `run.sh` pinned to 8 cores:
tick jitter p95 8 ms, p99 10 ms; input latency p95 51 ms; FDB 3.4 ms a tick
over 16 blocks; 0 colour conflicts. The planted lane (every block also writes
one shared row) got 8,115 commits refused by FDB. Not measured: more than 200
players, the official box, and anything in this inventory that is not "In the
tree".

## Locked minimum (Gall's law)

"A complex system that works is invariably found to have evolved from a
simple system that worked" (John Gall, *Systemantics*, 1975). The minimum is
the entry that works today. It is locked: nothing in it changes except by a
step below, and only while the check still passes.

The minimum, locked on 2026-12-11:

- Tidepool's server (`crates/`, Rust), unchanged, on UDP `PORT..PORT+15`.
- The plain JS canvas client in `web/`, through the challenge's bridge.
- `install.sh`, `build.sh` and `run.sh` on a clean Ubuntu 24.04.
- The check: `tide-bot --mode check` passes 25 of 25 (200 players).

Rules for growing it:

- One step at a time. A step changes one row of this inventory.
- A step lands only if the check still passes 25 of 25 on a clean Ubuntu
  24.04 build after it. A step that fails is reverted, not patched forward.
- Nothing Planned enters `build.sh` until it is the current step. Spikes and
  validation rounds may measure a Planned row; they do not add it.
- Tuning waits for the piece it tunes: L2 above 1,000 players (round 2
  candidates in `CHANGELOG.md`) runs after the FoundationDB layer serves the
  check.

Steps, in order:

- [x] 1. `install.sh` installs FoundationDB 8.0.1 (through the Nix devshell,
  from Apple's release packages).
- [x] 2. The FoundationDB layer answers the frozen core on the UDP ports in
  place of `tide-server`, with Tidepool's game and no more. It landed as this
  tree's `server/` (C++), not hidama-netphysd; steps 1 and 2 landed together,
  because the layer cannot run without the install.
- [ ] 3. Then the planned rows, one a step, in an order written here before
  each starts.

## Targets: top 5 of Most Players

The score is the highest player count that passes the 5-minute hold on the
official `c6in.2xlarge` (8 vCPU, 12.5 Gbps); ties break on the hold's tick p99,
then on fewer bytes per player per second. The top 5 go to the fun round.

Upstream's official scores, read on 2026-12-12 (read-only; each PR's latest
benchmark comment):

| Rank | PR | Entry (stack) | Hold score | Hold tick p99 | Bytes/player/s |
| --- | --- | --- | --- | --- | --- |
| 1 | #3 | Hell Casino (Nelua) | 22,000 | 23 ms | 62,775 (NIC allowance exceeded) |
| 2 | #8 | DOORBUSTER (Rust) | 20,000 | 34 ms | 56,221 |
| 3 | #6 | Ghost Town (Valk) | 16,000 (older run; latest no score) | | |
| 4 | #4 | Starfall Arena | 15,000 | 83 ms | 45,937 |
| 5 | #5 | Starfall Meadow | 14,000 | 21 ms | 49,034 |
| 6 | #7, #9 | Snow Man's Land; ABYSS (C) | 13,000 | 17 ms; 26 ms | 43,044; 44,742 |
| 8 | #11 | Million-Pound Fish | 9,000 | 32 ms | 47,232 |

Scores move fast: Hell Casino went from 5,000 to 22,000 between runs. The
minimum targets for Garrison, written before any run that measures them:

- [ ] **T0 seamless**: the bots see one seamless world (the rules: no
  shards; players next to each other always see each other), with physics on.
  This is absolute: no score counts without it. AVBD's multiple-world
  (multi-island) code is broken for this in the cube test today, so physics
  runs as one world until that is fixed.
- [ ] **T1 score**: a 5-minute hold of at least 20,000 players (today's #2;
  the cutoff for #5 is 14,000 and rising), 22,000 to keep a margin.
- [ ] **T2 bytes**: at most 55,000 bytes per player per second at the hold
  count. 12.5 Gbps is 1.56 GB/s; Hell Casino exceeded the NIC allowance at
  23,000 x 66.5 KB = 1.53 GB/s. At 55 KB, 22,000 players use 1.21 GB/s (78%).
- [ ] **T3 tick**: hold tick p99 at most 40 ms (the rule is 100 ms; the
  leaders hold 23 to 34 ms, and p99 breaks ties).
- [ ] **T4 cores**: the game layer, the physics layer and `fdbserver` share
  the 8 vCPUs; the whole tick's work at most 25 ms p99 (half the tick) at the
  T1 count.
- [ ] **T5 FDB**: one tick's commits at the T1 count at most 10 ms p99. Round
  1 L2: one commit of every player row passed at 1,000 players and failed at
  5,000, so the rows must be batched per block, not one key a player.

Measured toward the targets (round 2, frontier learning: levels start small
and grow only when a level passes 8 of 8 seeds):

- L1, the game layer alone (8 cores, `--threads 4`, `ssd-rocksdb-v1`), tide-bot
  hold of 200 players for 60 s: seeds 1 to 3 pass, tick p99 12 to 13 ms,
  1,963 bytes/player/s (seeds 4 to 8 running). Desk, not the official box.
- L2, the physics layer's first step: the AVBD guest (`cube.elf`,
  interactor-avbd-guest) on FlowRV, 16 cubes all awake, one core: 76,447 guest
  instructions a tick, 1.20 ms mean (8% of a 64 Hz tick), 11.3 ms worst.
- L1 with the commit overlapped (views built while the tick's last commits are
  in flight): the minimal valid check (200 players, 65 s, seed 1) passes, tick
  p99 12 ms; bpftrace, 10 s: tick 2 to 4 ms, the commit wait left after the
  overlap 1 to 2 ms (2 to 4 ms before), views 32 to 64 us.
- Not measured: anything above 200 players, the two layers together, the
  official box.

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
| `server/` (C++20, one binary) | The server: Tidepool's game, the UDP transport (epoll, `recvmmsg`, `sendmmsg` with UDP GSO), the FDB layer | RFD66606-6003 | In the tree | ✅ |
| Coloured-block tick (after interactor-avbd-guest's block-coloured sweep) | Fixed K blocks of players in cell order, coloured greedily over the rows a tick may write; every core runs one colour's blocks; the answer depends on K, never on the core count | `server/src/world.cpp`, `tick_pool.hpp` | In the tree | ✅ |
| Rust workspace `crates/` (`tide`, `tide-bridge`, `tide-bot`) | The challenge's harness: the bots and the browser bridge | README.md | In the tree | ✅ |
| axum (ws) + tower-http | The bridge: WebSocket `/ws` to UDP, static files | `crates/*/Cargo.toml` | In the tree | |
| systemd unit, `tune-linux.sh`, `ops/bench` | Deployment and kernel tuning on the box | `ops/` | In the tree | |
| Six primitives: MOVE, USE, LAYER (frozen); SCULPT, COMMAND, TRAIN (`0xA0`+) | The game's whole instruction set | DESIGN.md, 6001, 6003 | Planned | |
| Remnant AI (server-side, same six primitives) | The rival Countess on the seeded jump route | 6001, 6003, 6004 | Planned | |
| Deterministic role, ability and POI seeds | Same result from `(player_id, fortress_id, seed)` and `(zone, seed)` | 6001, 6003 | Planned | |

## Storage and simulation (FoundationDB path)

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| FoundationDB 8.0.1, stock (`apple/foundationdb`): Apple's release `.deb`s, unpacked by `flake.nix` | `run.sh` starts the run's own `fdbserver` (`ssd-rocksdb-v1` engine, one process) as the user | 6005, round 1 L1 | In the tree | ✅ |
| One FDB transaction a block, blocks of one colour at one read version | The tick's changed rows; frames go out after the last commit. Every written key is also a read-conflict range, added before the writes, so two blocks of one colour that share a row conflict | 6003, round 1 L2 | In the tree (200 players; not measured above) | ✅ |
| FDB C ABI (`fdb_c.h`, `libfdb_c`) | The host's only link to FDB, at the library's own maximum API version (800) | 6005, 6010, round 1 L3 | In the tree | ✅ |
| fdbserver simulation | Deterministic local testing | 6005 | Planned | |
| Rows: home, port, player, unit, terrain, remnant, POI | The world state, keyed `(zone, kind, ...)` | 6003 | Planned | |
| hidama-netphysd (`netphysd`, `libnetphys`) | The server: a FoundationDB layer on the challenge's UDP ports, with a FlowRV guest | 6003, 6005 | Upstream (hidama-netphysd) | |
| hidama-flowrv | Deterministic RV64GC interpreter for guests; `IIoDriver` seam | 6005, 6010 | Upstream (vendored in hidama-netphysd) | ✅ |
| hidama-island | Netphys layer (key inventory) | 6003 | Upstream (vendored in hidama-netphysd) | ✅ |
| hidama-logic-store | NetphysTxn concept, tuple codec, `Sha256.h` | 6003 | Upstream (vendored in hidama-netphysd) | ✅ |
| hidama-logic-language (vsrel/vsirel, KanrenSlang) | Relational logic guest: the codec library (6002); a resident vsirel host over FDB | 6002, 6005, spike 6010 | Upstream (host not written) | ✅ |
| MuJoCo resident guest (`mjc_world_guest.elf`) | The physics guest `netphysd` already serves | spike 6010 | Upstream (hidama-netphysd) | ✅ |
| AVBD physics built native (interactor-avbd-guest's native host, not the FlowRV guest) | The physics layer's solver on the box: compiled C++ and Lean, no interpreter and no JIT | operator, 2026-12-11 | Planned | |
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
| solidcraft (`interactor-solidcraft-guest`, RV64GC) | Hard parts: CAD solids tessellated to triangles | 6002, 6005 | Planned (guest exposes 4 kinds) | |
| glTF 2.1 (Khronos draft, not ratified) | Archive and shipped asset: one node a part, triangles for each | 6002 | Planned | |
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
| Nix flakes, nixpkgs (`flake.nix`, `flake.lock`) | The devshell `install.sh` realises (Determinate installer, `--init none`): g++ and FoundationDB 8.0.1 | 6005 | In the tree | ✅ |
| Cachix | The flake's binary cache (replaces FlakeHub, operator 2026-12-11) | 6005 | Planned | |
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

- [x] Remove asmjit (vetoed, operator 2026-12-11): AVBD is built native
  instead of JIT-compiling the FlowRV guest.

### Archived for salvage

Archived until further notice; kept so their parts can be salvaged.

- [ ] WebTransport and QUIC in the FoundationDB stack: hidama-wt (picoquic,
  picotls) and fz_quic.
- [ ] Spike 6008, the hidama-netphysd FDB demo over WebTransport, with its
  browser client (the `cube-engine.wasm` engine, WebMCP, an XR stand-in): tag
  `archive/webtransport-quic`.

### Open work

- [x] Replace Tidepool's Rust server (`tide-server`, tokio, mio, rayon, serde)
  with the FoundationDB layer (6003): Rust is blocklisted in the server.
- [ ] Keep Node out of `web/` at run time: ThorVG's webcanvas and the vsrel
  WebAssembly are baked by `build.sh`; the page runs them without Node.
- [x] Respike the FDB layer demo on plain UDP: the server as a FoundationDB
  layer on the challenge's ports, without WebTransport or QUIC.
- [ ] Measure the coloured-block tick above 200 players on 8 cores (the K and
  core sweep of interactor-avbd-guest's `spike/coloured-cores`), on a quiet
  desk, then the official box.

### Conflicts to settle

- [x] FDB version: 8.0.1 pairs with its own `libfdb_c` at API 800 (round 1
  L3); a host selects the library's maximum.
- [x] FDB on the box: `install.sh` installs Apple's official 8.0.1 `.deb`
  (the rules allow "apt, official tarballs"); nothing prebuilt is committed
  (round 1 L1).
- [x] Per-tick FDB commit at 20 Hz: measured (round 1 L2).
- [ ] One commit of every player row a tick passes at 1,000 players and fails
  at 5,000 (p99 33 to 37 ms): raise the limit (round 2 candidates in
  `CHANGELOG.md`).
- [ ] glTF 2.1 is a draft; it can change before the 2026-12-26 deadline.
- [ ] The codec (6002) bakes glTF 2.1 meshes and the browser client draws
  animated Lottie: decide how a character's facts become its Lottie art, and
  what, if anything, draws the glTF.
- [ ] WebXR: decide whether the browser client needs a headset mode.
