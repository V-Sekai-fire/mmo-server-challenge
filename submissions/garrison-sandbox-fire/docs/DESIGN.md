# The fortress and the Port — a war-chronicle, a Countess holds the frontier

One shared 10,000 x 10,000 world, no shards, 20 ticks/s. You are a Countess (or
a
Count) who seizes a frontier fortress and holds it. The
frozen-core mmo is the floor: exact movement, exact USE odds, exact visibility,
exact seeded hotspot. Everything below is original (no shared character names,
no
shared plot beats).

## The two places

- **The fortress = home.** Fixed. Never jumps. (zone, 'home', circle_id) ->
  cell.
  The anchor; the hearth; where the Circle rests.
- **The Port = expansion.** Buildable, outward from the home. Forging a Port at
  a
  chosen advance cell is a SCULPT + USE action. The Port is where the garrison
  musters its folk and forges its dragons. Several Ports can exist around one
  home. The Port is not the fortress; it is an extension of it.
- **The seeded jumps = the Remnant's advance route.** The frozen-core hotspot
  (3,000 units / 60 s) is the Remnant's route, not the home and not the Port. At
  each advance the Remnant probes the garrison along the route.

## The 6 primitives (RISC-V style: minimal, orthogonal, derive the rest)

1. `MOVE <seq> <dx> <dy>` — march 5 units/tick, terrain-slide. Frozen.
2. `USE <seq>` — roll the published odds at the cell. Frozen (re-themed by role
   +
   ability): forges a Port, musters a folk, stokes the Port, cleanses, shapes,
   forges a dragon.
3. `LAYER <seq> <stratum>` — switch stratum. Frozen.
4. `SCULPT <op> <cell> <stratum>` — raise/lower a stratum bit (build a Port,
   raise a
   ridge, dig a ditch). Our extension.
5. `COMMAND <unit_id> <cell>` — move an entity I own (a folk OR a dragon) to a
   cell
   on the line. Our extension.
6. `TRAIN <unit_id> <structure>` — level an entity at a Port (a folk grows
   stronger; a dragon tier goes up). Our extension.

That is the whole war. No separate "fly", no separate "ride", no separate "fly
with a dragon". Everything composes from these 6 frames.

## Marching is derived (not a primitive)

There is no RIDE op. A Countess's cell = the cell of the dragon she owns and is
aboard. The server computes it; the client renders it. Flying is "own a dragon
and be at its cell." The 3D _feel_ (banking, climb, tilt) is client-side (the
dragon's Lottie animation); the server's authority is the dragon's 2D+stratum
cell. No dragon, no flight; a dragon (level 2) is required for the long arcs.

## The 4 strata (frozen-core LAYER)

0 Shore (trade road / town square), 1 Hollow (cellar / mine), 2 Canopy (roof /
watchtowers), 3 Vault (deep vault).

## Roles (5, chosen at the fortress, stored in FDB)

- Logistics (muster more folk)
- Command (wider rally)
- Fighting (stronger cleanse)
- Magic (grant more ground)
- Building (cheaper SCULPT)
  Roles re-theme the USE outcomes and change the character-codec body.
  Frozen-core
  movement/visibility/odds unchanged.

## Permanent ability (each Countess, randomized per role, always helps)

Each Countess gets a permanent ability (grace) at the fortress, randomized from
a
role-filtered pool (always helps the role), stored in FDB, baked into her USE
re-weighting and her character-codec body (a lottie sigil badge). Deterministic
from (player_id, fortress_id, seed).

- Logistics: _Haul_ (more Resource), _Lard_ (a Muster grants an extra folk).
- Command: _Drum_ (wider rally), _Standard_ (folk rally one cell earlier).
- Fighting: _Edge_ (a Cleansing opens two cells), _Vigor_ (folk recover faster).
- Magic: _Shape_ (a SCULPT grants a stratum free), _Veil_ (Remnant advances
  slower).
- Building: _Mason_ (cheaper SCULPT), _Grain_ (SCULPT raises a neighbour cell).

## The Remnant (visible, unplayable, same 6 primitives)

The Remnant is the demon lord's scattered army, and its head is another Countess
(rival AI). She is visible (her avatar + folk rendered from the same codec) but
unplayable (server-side AI, never a player role). She runs the SAME 6 primitives
(with her own dragons — riding is derived for her too) with a fixed re-weighting
AND a fixed permanent ability (always helps her). She advances along the seeded
jump route: at each advance she marches her folk to the advance cell (COMMAND)
and presses the Port there (USE cleanse). She does not control the home; she
presses the expansion.

## The loop

1. **Seize the fortress** (home) at the trade-road junction — fixed home row.
2. **Forge the Port** (an expansion) at a chosen advance cell (SCULPT + USE).
3. **Pick your office** at the home (role + permanent ability).
4. **Muster folk** at the Port (USE Muster); **rally** them (COMMAND) to the
   line.
5. **Forge dragons** (TRAIN level): glider, sky-ship, dragon.
6. **Ride** a dragon (derived) to reach a POI or a distant advance cell faster.
7. **Hold the line**: the Remnant advances the jump route and presses the POI;
   rally your folk to cleanse her cells (Cleansing); stoke the Port (Ember) to
   slow her; SCULPT to shape the ground.
8. **Hold the war**: more Ports, more POI held, more folk, faster dragons.

## Points of interest (POI) — things to defend

POI are fixed, server-generated cells (Shrine, Forge, Mill, Well, Tower) with a
fixed benefit, scattered across the zone, determined from (zone, seed) — not
player input, no cherry-pick. A POI is a thing to defend: while the Circle holds
the POI cell (rallying folk to cleanse and hold it), the Circle gains the POI
benefit passively. If the Remnant presses the POI the Circle neglects, the
benefit lapses.

- **Shrine** — +1 free Muster every N ticks while held.
- **Forge** — +1 Resource per held tick (feeds the Port).
- **Mill** — +1 TRAIN level every N ticks (folk grow stronger).
- **Well** — +1 free SCULPT (a stratum bit sculpted for free while held).
- **Tower** — Remnant advance range slower within a radius.

## Art: animated Lottie

The browser client is top-down 2D, and every piece of its art is an animated
Lottie: the Countess and her folk, the dragons, the Remnant and her folk, the
fortress, the Port, the five POI, the ability sigils and the HUD (6006). ThorVG
draws them; vsrel relations pick each unit's animation and frame from its state
(walk, use, fly, bank, idle), so the same state shows the same frame on every
client.

## Why original

No shared character names or beats from the source novel. A Countess seizes the
fortress and holds the frontier against the Remnant. Fortress = home (fixed),
Port
= expansion (buildable), seeded jumps = Remnant advance route, POI = things to
defend, dragons gated by TRAIN level. The Countesses are the players (roles +
permanent abilities); the Remnant is a rival AI Countess (visible, unplayable,
advances the expansion). The frozen-core framework is untouched; only the theme,
role+ability re-weighting, and the extensions change.

## Gate

Measured: the entry as it is today, which is Tidepool's server unchanged,
passes `tide-bot --mode check` with `--terrain terrain.txt`: 25 of 25 core
checks, 200 players for 120 s, `HOTSPOT_SEED=42`, tick jitter p99 2 ms
(2026-12-11, a desk, not the official box). None of the Garrison design below
is in the server yet, so that result says nothing about it.

Not measured: a player count. `--mode check` runs 200 players; a count comes
only from the official ramp and 5-minute hold on the c6in.2xlarge.

Required when the design lands: with SCULPT, COMMAND, TRAIN, the Remnant and
the POI in the server, the same check still passes 25 of 25, and the reference
bots pass unchanged. The home (fortress) is fixed; the Remnant advances the
seeded jump route; the Port is an expansion; POI are things to defend; riding
is derived (own a dragon = march at its cell); flight is gated by the vehicle
(glider/sky-ship/dragon). No player controls the Remnant.
