# Issue #1: [design] The fortress and the Port — home fixed, expansion outward, POI to hold, cozy flight (co-op garrison, frozen core) (no grimdark, no PVP)

## The Fortress and the Port — a Countess holds the frontier (war-chronicle, frozen core)

The war is over. The demon lord has fallen. The kingdom's armies are marching
home to celebrate — and the frontier fortress is abandoned. The standard is pulled
down. The trade-road junction, the old fortress of the countess's house, is left to
the wind. But the frontier does not go quiet. From the hills, the Remnant comes:
the demon lord's scattered army, still marching, still hungry.

You are a Countess (or a Count; gender-swap identical). You were the one who fought
the great war, and the one they dismissed when the victory was declared (the
broken engagement — the court moved on to the next thing, the next crown-prince,
the next feast). But you saw the Remnant before the court did. You rode to the
frontier. You seized the fortress. You organized an army.

### The two places (keep these apart)

- **The fortress = home.** Fixed. Never jumps. (zone, 'home', circle_id) -> cell.
  The countess's seat. The anchor of the garrison. It stays put; it is the thing
  you hold.
- **The Port = expansion.** Buildable, outward from the home. Forging a Port at a
  chosen cell is a SCULPT + USE action. The Port is where the garrison musters its
  folk and forges its arms. Several Ports can exist around one fortress. The Port
  is not the fortress; it is an extension of it.
- **The seeded jumps = the Remnant's advance.** The frozen-core hotspot (3,000
  units / 60 s) is the Remnant's advance route, not the home and not the Port.
  At each advance the Remnant pushes forward along the route. The home stays; the
  Remnant moves; the Port (expansion) sits at a chosen advance cell the Circle
  claims.

### The 6 primitives (RISC-V style: minimal, orthogonal, derive the rest)

1. MOVE <seq> <dx> <dy> — march 5 units/tick, terrain-slide. Frozen.
2. USE <seq> — roll the published odds at the cell. Frozen (re-themed by role +
   ability). Forges a Port, musters a folk, stokes the Port, cleanses, shapes,
   forges a dragon.
3. LAYER <seq> <stratum> — switch stratum. Frozen.
4. SCULPT <op> <cell> <stratum> — raise/lower a stratum bit. Our extension.
   (Building a Port = SCULPT a chosen advance cell into the Port.)
5. COMMAND <unit_id> <cell> — move an entity I own (a folk OR a dragon) to a cell
   on the line. Our extension.
6. TRAIN <unit_id> <structure> — level an entity at a Port (a folk grows stronger;
   a dragon tier goes up). Our extension.

That is the whole war. No separate "rally", no separate "forge", no separate
"fly". Everything composes from these 6 frames.

### Marching is derived (not a primitive)

There is no RIDE op. A countess's cell = the cell of the dragon she owns and is
aboard. "Riding" is just owning a dragon and being at its cell. The 3D _feel_
(banking, climb, tilt) is client-side (animation math); the server's authority is
the dragon's 2D+stratum cell. No dragon, no flight; a dragon (level 2) is required
for the long marches.

### The 4 strata (frozen-core LAYER)

0 Shore (trade road / town square), 1 Hollow (cellar / mine), 2 Canopy (roof /
watchtowers), 3 Vault (deep vault).

### Roles (5, chosen at the fortress, stored in FDB)

The war has five offices. Each countess takes one at the fortress, stored in FDB:

- **Logistics** (mustering): muster more folk.
- **Command** (the marshal): wider rally.
- **Fighting** (the sword): stronger cleanse.
- **Magic** (the seer): grant more ground.
- **Building** (the stonemason): cheaper SCULPT.
  Roles re-theme the USE outcomes and change the character-codec body. Frozen-core
  movement/visibility/odds unchanged.

### Permanent ability (each Countess, randomized per role, always helps)

Each Countess gets a permanent ability (her grace) at the fortress, randomized
from a role-filtered pool (always helps the role), stored in FDB, baked into her
USE re-weighting and her character-codec body (a lottie sigil badge). Deterministic
from (player_id, fortress_id, seed).

- Logistics: _Haul_ (more Resource), _Lard_ (a Muster grants an extra folk).
- Command: _Drum_ (wider rally), _Standard_ (folk rally one cell earlier).
- Fighting: _Edge_ (a Cleansing opens two cells), _Vigor_ (folk recover faster).
- Magic: _Shape_ (a SCULPT grants a stratum free), _Veil_ (Remnant advances
  slower).
- Building: _Mason_ (cheaper SCULPT), _Grain_ (SCULPT raises a neighbour cell).

### The Remnant (visible, unplayable, same 6 primitives)

The Remnant is the demon lord's scattered army — and its commander is another
Countess (the Remnant Countess). She is visible (her avatar + folk rendered from
the same codec) but unplayable (server-side AI, never a player role). She runs the
SAME 6 primitives with a fixed re-weighting AND a fixed permanent ability (always
helps her). She advances along the seeded jump route: at each advance she marches
her folk to the advance cell (COMMAND) and presses the Port there (USE cleanse).
She does not control the home; she presses the expansion. She owns dragons (the
RIDE is derived for her too).

### The war-chronicle loop

1. **Seize the fortress** (home) at the trade-road junction — fixed home row.
2. **Forge the Port** (an expansion) at a chosen advance cell (SCULPT + USE).
3. **Pick your office** at the fortress (role + permanent ability).
4. **Muster folk** at the Port (USE Muster); **rally** them (COMMAND) to the line.
5. **Forge dragons** (TRAIN level): glider, sky-ship, dragon.
6. **Ride** a dragon (derived) to reach a POI or a distant advance cell faster.
7. **Hold the line**: the Remnant advances the jump route and presses the POI;
   rally your folk to cleanse her cells (Cleansing); stoke the Port (Ember) to
   slow her; SCULPT to shape the ground.
8. **Hold the war**: more Ports, more POI held, more folk, faster dragons.

### Points of interest (POI) — things to defend

The frontier is not empty between the fortress and the advance route. **Points of
interest** (POI) are fixed, server-generated cells with a type and a fixed benefit,
scattered across the zone, determined from (zone, seed) — not player input, no
cherry-pick. A POI is a _thing to defend_: while the Circle holds the POI cell
(rallying folk to cleanse and hold it), the Circle gains the POI benefit
passively. If the Remnant presses the POI, the benefit lapses.

- **Shrine** — +1 free Muster every N ticks while held.
- **Forge** — +1 Resource per held tick (feeds the Port).
- **Mill** — +1 TRAIN level every N ticks (folk grow stronger).
- **Well** — +1 free SCULPT (a stratum bit sculpted for free while held).
- **Tower** — Remnant advance range slower within a radius.
  Held POIs render in the client (a shrine, a forge-smoke, a mill-wheel, a well, a
  tower) and grant their benefit while held.

### Why original

No shared character names or beats from the source novel. A Countess seizes a
fortress and holds the frontier against the Remnant. Fortress = home (fixed), Port
= expansion (buildable), seeded jumps = Remnant advance route, POI = things to
defend, dragons gated by TRAIN level. The Countesses are the players (roles +
permanent abilities); the Remnant is a rival AI Countess (visible, unplayable,
presses the expansion). The frozen-core framework is untouched; only the theme,
role+ability re-weighting, and the extensions change.

### Gate

Passes tide-bot --mode check (frozen core, 13,000+ players). The home (fortress)
is fixed; the Remnant advances the seeded jump route; the Port is an expansion;
POI are things to defend; riding is derived (own a dragon = march at its cell);
flight is gated by the vehicle (glider/sky-ship/dragon). No player controls the
Remnant. Reference conformance bots pass unchanged.
