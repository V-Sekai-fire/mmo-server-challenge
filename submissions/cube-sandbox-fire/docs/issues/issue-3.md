# Issue #3: [server] Per-tick FDB commit of the 6 primitives + fortress/port/probe/POI rows + RIDE/flight rule (fixed wire, orthogonal meaning)


## Per-tick FDB commit of the 6 primitives (RISC-V: minimal ISA, derived behavior)

Each primitive is a fixed frame on the frozen-core wire with orthogonal meaning.
The server implements each as a FDB row update (content-addressed, atomic,
strict-serializable). Per tick (20 Hz / 50 ms) the server:
1. gathers committed ops from the UDP reliable lane (per zone), validates them;
2. applies each op as a FDB row update in ONE strict-serializable transaction;
3. commits;
4. reads the FDB rows back;
5. broadcasts STATE/LEAVE/INFO/HOTSPOT/RESULT/REJECT/TICK_END to visible clients.
The FDB row is the authoritative state; the next tick reads from it.

### The ISA (6 primitives, orthogonal, fixed)
The whole game is 6 fixed frames. No separate "fly", no separate "level",
no separate "ride". Everything composes from these.

Core (frozen, unchanged):
1. MOVE <seq> <dx> <dy> — walk 5 units/tick, terrain-slide.
2. USE <seq> — roll the published odds at the cell. Re-themed by role +
   permanent ability. Row: (zone, player_id, 'use', tick) -> (outcome, reward,
   balance).
3. LAYER <seq> <stratum> — switch stratum. Free/locked check -> REJECT 16/17.

Ours (extensions, 0xA0+):
4. SCULPT <op> <cell> <stratum> — raise/lower a stratum bit (build/reinforce,
   dig, forge a Port). Row: (zone, 'terrain', cell, stratum, tick) -> 0/1.
5. COMMAND <unit_id> <cell> — move an entity I own (a folk OR a vehicle) to a
   cell. Row: (zone, 'unit', unit_id, tick) -> (cell, owner_id, level).
6. TRAIN <unit_id> <structure> — level an entity at a Port (a folk gets stronger;
   a vehicle tier goes up). Row: (zone, 'unit', unit_id, tick) -> (cell,
   owner_id, level).

### Derived (not in the ISA)
- **Riding is derived.** There is no RIDE op. A player's cell = the cell of the
  vehicle they own that they are at. The server computes it, not the client:
  player position = cell of (vehicle unit with owner_id = player_id). Flying is
  "own a vehicle, you are at it." The 3D arc (banking/climb/tilt) is client-side
  (animation math); the server's authority is the 2D+stratum cell.
- **The Remnant is derived, not extra.** The Remnant is a Countess (a "player"
  row, server-driven) that runs the SAME 6 primitives with a fixed re-weighting
  + a fixed permanent ability. No separate enemy op. She RIDEs (derived) her
  dragons, SCULPTs, COMMANDs, USEs — the same 6 frames.
- **POI benefit is derived.** A POI cell's benefit applies if the POI cell is
  held (at least K owned units rallied there within the last N ticks). No POI op;
  it's a property of the unit rows + the POI row.

### Rows
- **Home (fortress)**: (zone, 'home', circle_id) -> (cell, established_tick).
  Fixed; never jumps.
- **Port (expansion)**: (zone, 'port', cell) -> {level, established_tick,
  circle_id}. One per expanded jump cell; an expansion of the home.
- **Player**: (zone, player_id) -> {role, ability_id, x, y, stratum, balance}.
- **Entity (unit, walker or vehicle)**: (zone, 'unit', unit_id) -> {cell,
  owner_id, level, type: 'folk'|'vehicle'}. A vehicle moves at its flight speed
  (see below); a player's cell = the cell of their owned vehicle (derived).
- **Terrain**: (zone, 'terrain', cell, stratum) -> 0/1. Validated by the frozen-
  core map.rs.
- **Remnant**: (zone, 'remnant') -> {advance_idx, probe_tick}. Server-driven;
  runs the 6 primitives with fixed re-weighting + ability.
- **POI**: (zone, 'poi', cell, type) -> {benefit_id, established_tick,
  held_by: circle_id|null}.

### Flight form (decided: 2D-steer, 3D-glide, Canopy authority)
- Flight lives on **stratum 2 (Canopy)**. A vehicle is a unit with
  type='vehicle', level L (0 glider, 1 sky-ship, 2 dragon), stratum 2.
- **Riding is derived.** No RIDE op. A player's cell = the cell of the vehicle
  they own and are riding. "Flying" = owning a vehicle and being at its cell.
- **Steering is 2D.** The rider issues MOVE (frozen-core) to set the vehicle's
  heading on the Canopy stratum; the vehicle advances f(L) units/tick along its
  heading: f(0)=5 (glider), f(1)=10 (ship), f(2)=15 (dragon). The vehicle's
  (x,y,2) is its authority; no 3D position state.
- **3D attitude is client-side, deterministic.** Bank, climb, glide are pure
  functions of the vehicle's 2D heading trajectory + level, computed by the
  client (reuse the existing Godot animation math). The server never stores a 3D
  attitude; the same 2D path + level always gives the same 3D arc (bit-identical
  presentation across runs/clients).
- No 3D pitch/yaw input, no free-fly, no dogfighting. You steer on the map; the
  dragon glides in 3D. Cozy, low-complexity, frozen-core compatible.
### Permanent ability (per-player, role-matched, always helps)
A permanent ability (grace) is granted at the fortress on role selection,
randomized from a role-filtered pool (never neutral/hostile), deterministic from
(player_id, fortress_id, seed), stored in the player row (ability_id). It bakes
into the USE re-weighting (always helps the role) and into the character-codec
body (a lottie sigil badge). Permanent (never lost).

### Role re-weighting (server-side, deterministic)
Each player's role (fortress row) + her permanent ability (fortress row) re-theme
the five USE outcomes (Resource, Muster, Ember, Cleansing, Shape) and change the
character-codec body. The frozen-core odds table stands; the role+ability changes
only which named outcome maps to which weight and what the outcome affects.
Deterministic from (zone, tick, player_id, role, ability_id, seed) so bots and
double-runs agree.

### The Remnant (server-side AI, same 6 primitives)
The Remnant runs the same 6 primitives (MOVE, USE, LAYER, SCULPT, COMMAND,
TRAIN) with a fixed re-weighting AND a fixed permanent ability (always helps her).
She rides (derived) her dragons to reach the Port faster. She probes along the
seeded jump route (3,000 units / 60 s): at each jump she marches her folk to the
jump cell (COMMAND) and cleanses/presses the Port there. Her advance is
deterministic from (zone, tick, jump_index, seed), derived from the FDB state,
not player input. Not a player role; the player sees her (rendered avatar + folk)
but does not control her.

### POI rows (server-generated, fixed per zone)
POI: (zone, 'poi', cell, type) -> {benefit_id, established_tick, held_by:
circle_id|null}. A POI is a fixed cell with a type (Shrine, Forge, Mill, Well,
Tower) and a fixed benefit, determined from (zone, seed) — not player input. While
the POI cell is held (at least K owned units rallied there within the last N ticks,
cleansed by the Circle), the benefit applies passively per tick: Shrine +1 free
Muster every N ticks; Forge +1 Resource per held tick; Mill +1 TRAIN level every
N ticks; Well +1 free SCULPT per held tick; Tower Remnant probes slower within a
radius. Folded into the tick commit. The POI cell is not the home or the Port.

### Gate
Per tick: gather committed ops -> validate (frozen-core rules 1-3; our rules 4-6)
-> apply each as a FDB row update in ONE strict-serializable transaction -> commit
-> read FDB rows -> broadcast frames. The home is fixed. Riding is derived (no RIDE
op). The Remnant runs the same 6 primitives (fixed re-weighting + ability + cadence).
No player controls the Remnant.
