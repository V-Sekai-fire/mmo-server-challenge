# Foundry — a shared 2D/2.5D build-and-collect MMO

P95 game. You open a browser tab (no install). You walk a world full of players
(bots + humans). The world is a 400×400 grid (25-unit cells) with up to **4
vertical layers** (0=ground, 1=rooftop, 2=platform, 3=sky). The **hotspot** is
a forge that jumps 3000 units every 60 s — everyone crowds it. At the forge you
**forge** a permanent prop, **customize** your character, and **reshape** the
world's terrain. Everything you make is visible to every other player, in the
same shared world, on the same tick counter.

## The three codecs (character / prop / world)

`USD` (https://github.com/V-Sekai-fire/repository-openusd) is the interchange
format for everything a player makes — the canonical *codec*:

- **Character** — a parametric body: head (box/sphere), torso (box), two arms
  (cylinder), two legs (cylinder), + an accessory solid (box/cyl/sphere/torus).
  Encoded as a small JSON "parametric" payload in the client, built server-side
  with the **solidcraft CAD guest** (box/cyl/sphere/torus tessellation) into a
  USDZ the Godot client loads as a skinnable, animatable mesh.
- **Prop** — the same 4-primitive parametric solid (kind + scale + color),
  forged at the hotspot by USE. Server runs `SolidCraft.solid_*` (the solidcraft
  guest) → tessellates → emits USD/USDZ. Committed to FDB as a world asset
  (content-addressed). It becomes a *persistent* object in the shared world
  (a "decor" entity the client renders at its grid cell + layer).
- **World** — the terrain map (400×400 hex bitmask of standable layers) is
  the shared codec for the world itself. A player at a cell may USE to **dig**
  or **raise** a layer bit in that cell (a "sculpt" extension), changing where
  everyone can stand. The map is validated (connected, ≤20% blocked, no dead
  zones) by the frozen `map.rs` validator; a sculpt that breaks validity is
  REJECT'd.

The codec is the whole point: one format (USD) + one small JSON parametric
description lets the *server* (solidcraft guest + FDB) and the *client* (Godot
web template) agree on what a character / prop / world looks like, without
either owning a full 3D model pipeline.

## The engine (Gall's law — start from the working thing)

We **fork** `arjaythedev/mmo-server-challenge` and build on Tidepool, the
proven reference (it passes the conformance bots at 13,000 players). Tidepool
already is the "working simple system":
- Rust server speaking the frozen **UDP core** (HELLO/CHALLENGE/CONNECT/ACCEPT/DATA/BYE;
  reliable + unreliable lanes; `STATE`, `TICK_END`, `INFO`, `LEAVE`, `HOTSPOT`,
  `WELCOME`, `RESULT`, `REJECT`, plus 0xA0–0xFF extensions).
- Exact 2D movement (5 units/tick, terrain-wall sliding) — the bots check every
  step bit-for-bit, so our physics must *at least* match the frozen rule;
  the 4 layers are exactly the frozen `LAYER` / `terrain` contract.
- Seeded **hotspot** (splitmix64, 3000-unit jumps, 200-unit radius) — the
  forge location.
- Server-decided **USE** with published odds + RESULT — the forging outcome.

What we *replace* vs. Tidepool (the "growing" part, Gall's law):
- **Physics**: Tidepool's deterministic 2D movement (no contacts) is kept
  (it *is* the core contract — we don't need real contacts for 2D walking).
  For the **forge** we do real 3D solid generation via the solidcraft CAD guest
  (server-side, RV64GC, on a FDB island zone). This is the "character/prop"
  codec in action.
- **Server storage**: Tidepool is in-memory. We swap in the **FoundationDB**
  referee (V-Sekai-fire's fork, FDB 8.0.1) so the forge output + world map +
  player characters are durable and cross-machine shared, and the world's
  "state" is a FDB commit (content-addressed guest ELF + per-tick op log).
  FDB 8.0.1 is the *stock* release (apple/foundationdb 8.0.1), packaged in a
  flake — not a full rewrite; we only need `libfdb_c` + the `netphys` core.
- **Client**: Tidepool's web client is vanilla JS (Canvas). We replace it with
  the **stock Godot 4.8 web template** (WebGL2, nothreads-double), desktop +
  **WebXR** (grab/throw = forge). We reuse the Babylon.js cube-sandbox design
  system (the 3 Chibifire token schemes, the 4×4 grid, grab/throw + Enter VR)
  and the hair→solar-system range scheme (int64 micrometres global, local
  fp32 window).
- **asmjit** is an **x86_64-only optional perf gate** for the server's native
  (non-FDB) reference; the RV64 guest is always the static FlowRV ELF (never
  JIT'd).

## Server (the referee)

`netphys-d` (V-Sekai-fire's netphysd) is *already* the referee over FDB: it
- reads the content-addressed guest ELF from FDB (`beginResidentWorld`),
- steps one tick at a time (`stepWorldTick`), folding committed ops + world
  state into one strict-serializable commit,
- owns the resident FlowRV guest + the UDP/WebTransport edge (fz_quic).

We *reuse* that (it's the working simple system). What we build on top is
the **Foundry game**:
1. A `GameServer` that owns the core (UDP) and the netphysd resident world,
   plus the FDB island lease (one zone = one forge island).
2. A `ForgeStep`: each tick, gather committed forge ops (USE at the hotspot),
   run the solidcraft guest (per-zone), get the new prop USD + its AABB,
   commit (props, map, op-log) to FDB.
3. A `CharacterCodec`: on WELCOME (first tick) a client's character parametric
   payload is committed to FDB as a per-player USDZ (content-addressed),
   broadcast via an INFO extension.
4. The `web/` client (Godot): speaks the core over the bridge's `/ws`;
   renders its own character + the forge props (USDZ assets pulled from FDB,
   cached); supports desktop + WebXR.

## Flakes (V-Sekai-fire style, as-is + custom layers)

```
inputs:
  nixpkgs          (same as netphysd)
  foundationdb     github:V-Sekai-fire/datasource-foundationdb/<8.0.1-pin>  # FDB 8.0.1 as-is
  openusd          github:V-Sekai-fire/repository-openusd/<pin>              # USD codec
  solidcraft       github:V-Sekai-fire/interactor-solidcraft-guest/<pin>    # CAD guest
  godot            github:godotengine/godot/4.8-rc3                         # stock web template (WebGL2)
  asmjit           nixpkgs.asmjit                                           # optional x86_64 perf gate
outputs:
  packages:
    libfdb_c        (stock 8.0.1 libfdb_c)
    fdbserver       (stock 8.0.1 fdbserver, -r simulation for local runs)
    netphysd        (the referee: FlowRV + FDB + fz_quic, as-is)
    solidcraft-guest(RV64GC static ELF, the CAD guest)
    game-server     (Foundry: core UDP + netphysd + FDB islands + forge)
    godot-web       (Godot web template build: our client HTML5)
    asmjit-native   (optional: x86_64 JIT step, perf-gate only)
```

`install.sh` / `build.sh` / `run.sh` (the challenge contract) pin all four inputs
by git rev + FDB hash; no prebuilt binaries; 10-min build budget.

## Determinism + conformance

- The frozen core is *never* changed: movement, visibility, USE cooldown, RESULT
  odds, REJECT reasons, HOTSPOT path, TICK_END ordering. We pass the conformance
  bots (13k) *by construction* — our game adds only extensions (0xA0–0xFF).
- Forge/character USD are **content-addressed** (SHA-256) and committed to FDB
  as the *asset* relation; two servers loading the same commit produce
  byte-identical world state (the sub-island morton zones are just the spatial
  partition).
- asmjit (x86_64 only) must produce a *bit-identical* digest as the compiled
  native step (same FDB commit order). If it doesn't, it's the gate to fix.

## Phases (commit per gate)
1. Fork + flake + build (FDB 8.0.1 + netphysd + Godot web + openusd + solidcraft).
2. The **server core**: reuse Tidepool's UDP core, swap the in-memory state for
   FDB (one forge island per zone), add the HOTSPOT forge step.
3. The **solidcraft forge**: USE at the hotspot → run the RV64GC CAD guest →
   tessellate → emit USD/USDZ → commit + broadcast a DECO (prop) to clients.
4. The **character codec**: parametric character JSON → solidcraft guest → USDZ,
   committed per player on WELCOME; broadcast via INFO extension.
5. The **world sculpt**: dig/raise a layer bit in a cell (USE + extension);
   validated by the frozen `map.rs`; re-broadcast the changed cell.
6. The **Godot client**: core over the bridge's `/ws`; desktop + WebXR; render
   the own character + forge props (USDZ) + the sculpted map; the 3-scheme
   design system + hair→solar-system range.
7. **Conformance gate**: pass `tide-bot --mode check` (the frozen core) on the
   new server with our extensions. Then ramp: 100 → 5000 players, 5-min hold.
8. **Fun round** (top-5 vote): make it *fun* — a forge that players actually
   queue for, characters you can't stop showing off, a world that visibly
   accumulates everyone's sculpts.

## Why this is the p95
- No skill gate (you don't have to be good at anything to make a thing).
- Shared, persistent, social: your prop and your character are *out there* where
  everyone can see them; the hotspot is a crowd, not a queue.
- Browser-only (WebGL2), 60Hz, sub-100 KB/s per player (Tidepool does it at 57
  KB/player/s at 13k; we're lighter because the core is the same and we only
  add small USD assets on demand).
