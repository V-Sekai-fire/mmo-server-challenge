# Issue #4: [theme] The Countess and Her Folk — home fixed, Port as expansion, seeded jumps as Remnant probe route (co-op garrison, frozen core)

## The Countess and Her Folk — war chronicle, home fixed, Port as expansion (frozen core, original)

The war is over, and the frontier is still bleeding. The Countess has seized the
fortress, and now she must hold it. Her people — the folk of the town, the smiths,
the farmers, the clerks, the one soldier who would not go home — are the garrison.
She does not command an army of demons. She commands her folk. And against her
stands the Remnant: the demon lord's scattered army, its own Countess at the head,
marching along the hill line.

The Countess is the protagonist (a player), not a demon. She is a noblewoman who
acts. The Remnant is the enemy — another Countess, the demon lord's hand, who
presses the frontier. The two are mirrors: the same 6 primitives, the same
frozen-core world, only the beats differ.

### Home and expansion (the split that matters)

- **The fortress is home.** Fixed. The Countess's seat. Does not jump. The home
  row in FDB is the anchor; it stays put.
- **The Port is an expansion.** The Countess expands OUT from the home: forging a
  Port at a chosen advance cell is a SCULPT + USE action. The Port is where the
  garrison musters folk and forges dragons. Several Ports can exist around the
  home. The Port is not the fortress; it is an extension of it.
- **The seeded advances are the Remnant's route.** The frozen-core hotspot
  (3,000 units / 60 s) is the Remnant's advance route, not the home and not the
  Port. At each advance the Remnant pushes the garrison's expansion. The home
  stays; the Remnant moves.

### Each Countess has a permanent ability

On choosing her office at the fortress, the server grants the Countess a permanent
ability (her grace). Randomized, drawn from a role-filtered pool (only abilities
that help her role; never neutral, never hostile). Stored in FDB as a per-player
row, baked into her USE re-weighting (always helps her role) and into her
character-codec body (a small lottie sigil badge). Permanent, role-matched,
deterministic from (player_id, fortress_id, seed) so bots and double-runs agree.

### The Remnant (visible, unplayable, same 6 primitives)

The Remnant is the demon lord's army, and its head is another Countess. She is
visible (her avatar + folk rendered from the same codec) but unplayable (server-
side AI, never a player role). She runs the SAME 6 primitives (MOVE, USE, LAYER,
SCULPT, COMMAND, TRAIN) with a fixed re-weighting AND a fixed permanent ability
(always helps her). She advances along the seeded jump route and, owning dragons,
rides them (riding is derived: a player's cell = the cell of the vehicle they
own) to reach the Port faster. No player controls the Remnant.

### The loop (the war chronicle)

1. Establish the fortress (home) at the trade-road junction — fixed home row.
2. Forge the Port (an expansion) at a chosen advance cell (SCULPT + USE).
3. Pick your office at the home (role + permanent ability).
4. Muster folk at the Port (USE Muster); rally them (COMMAND) to the line.
5. Forge dragons (TRAIN level): glider, sky-ship, dragon.
6. Ride a dragon (derived) to reach a POI or a distant advance cell faster.
7. Hold the line: the Remnant advances the jump route and presses the POI; rally
   your folk to cleanse her cells (Cleansing); stoke the Port (Ember) to slow her;
   SCULPT to shape the ground.
8. Hold the war: more Ports, more POI held, more folk, faster dragons.

### Flight sim (gated by the right vehicles / dragons)

Flying is opt-in and gated by owning the right vehicle. Forge a vehicle at the
Port (TRAIN level): glider (cheap one-cell hop), sky-ship (carries the crew),
dragon (fast flyer). A vehicle is a unit (type='vehicle', level L). Riding is
derived: the rider's cell = the vehicle's cell; the vehicle moves along the
Canopy stratum (2) at its flight speed; the rider steers the arc. The 3D _feel_
(banking, climb, tilt) is client-side (animation math, reused from the existing
Godot math). You can't just pick up and fly — you need the vehicle, and a dragon
for the long arcs.

### Points of interest (POI) — things to defend

POI are fixed, server-generated cells (Shrine, Forge, Mill, Well, Tower) with a
fixed benefit, scattered across the zone (determined from seed, not player
input). While the garrison holds the POI cell (rallying folk to cleanse and hold
it), the garrison gains the POI benefit passively: free Mustering at the Shrine,
extra Resource at the Forge, faster folk at the Mill, a free SCULPT at the Well,
a slower Remnant at the Tower. If the Remnant presses the POI the garrison
neglects, the benefit lapses. Holding the POI is part of the garrison beat.

### Framework (frozen-core, bot-checked, unchanged)

- One shared 10,000 x 10,000 world, 20 ticks/s, exact movement (5 units/tick +
  terrain slide), exact USE odds, exact visibility (150/155), seeded hotspot
  (3,000 units / 60 s). Reference conformance bots pass unchanged.
- 4 standable strata (frozen-core LAYER): 0 Shore, 1 Hollow, 2 Canopy, 3 Vault.
- SCULPT (dig/raise a stratum bit) = frozen-core terrain + our extension; the
  Remnant reclaims strata the garrison neglects; frozen-core movement/visibility/
  odds unchanged.

### Why original

No shared character names or beats from the source novel. A war chronicle: a
Countess seizes the frontier fortress and holds it against the Remnant, rallying
her folk, forging dragons, defending the POI. Fortress = home (fixed), Port =
expansion (buildable), seeded jumps = Remnant advance route, POI = things to
defend, dragons gated by TRAIN level. The Countesses are the players (roles +
permanent abilities); the Remnant is a rival AI Countess (visible, unplayable,
presses the expansion); the folk are villagers you command. The frozen-core
framework stands; only the theme and the extensions change.

### Gate

Passes tide-bot --mode check (frozen core, 13,000+ players). Only the office and its five extensions change — the permanent-ability (grace), the Remnant AI (server-side, not player), the vehicle/RIDE-derived flight rule, the POI mechanic, and the themed codec/odds change. Reference conformance bots pass unchanged.
