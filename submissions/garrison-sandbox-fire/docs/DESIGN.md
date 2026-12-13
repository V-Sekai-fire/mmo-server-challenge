# The fortress and the Port: a war chronicle, a Countess holds the frontier

One shared 10,000 x 10,000 world, no shards, 20 ticks a second. You are a
Countess (or a Count), summoned across the threshold into a frontier at war, who
seizes a fortress and holds it against a demon lord's host. The frozen core is
the floor and is never bent: exact movement, exact USE odds, exact visibility,
the exact seeded hotspot. Everything Garrison adds rides on its own extension
messages (opcodes `0xA0` to `0xFF`), which the bots ignore.

Genre: portal fantasy, its familiar beats used as they are (the summoned noble,
the frontier fortress, a demon lord's army, dragons, a guild of roles). There is
no single Demon Lord over everything: the rival Countess is a demon lord, one of
many. Original means no names, characters or plot taken from a particular
work.

## Story beats justify the player's mechanics

The story is spent on the players. A beat stays only if it explains something a
player does or meets, or keeps the world feeling alive to them; a mechanic that
players meet gets a beat. The enemy is plain but not absent: it gets a few beats
of its own (below), each one something a player sees happen, none told only in
lore.

| Beat | What it justifies for the player |
| --- | --- |
| Summoned across the threshold | a player joins at any time, anywhere in the one world, with only Shore and Hollow open, and can always reach the front |
| A Countess (or a Count), a noble | she owns units and gives orders (COMMAND), keeps a seat (the fortress) and takes an office (a role) |
| The frontier fortress | the fixed home where the Circle rests and offices are chosen |
| The Port | expansion outward from the home (SCULPT then USE); where folk are mustered and dragons raised |
| A grace, shown as a sigil | the permanent ability, drawn once and always on |
| The offices of the Circle | the 5 roles and what each adds to an outcome |
| Muster, Cleansing, Ember | names for the core's USE outcomes, so a roll reads as an act of war |
| Dragons | TRAIN tiers, and flight: the Canopy unlocked by a tier-2 dragon, same speed, shorter paths |
| Sky lanes and deep vaults | the locked strata, earned by deed (a dragon, a Shrine) |
| A demon lord's host strikes | the hotspot jumps every 60 s; the front moves and the crowd follows it; pressure on Ports and POI |
| She crossed over first, as the players did | the Host uses the players' own primitives, so a player reads her moves as moves she could make |
| Demon lords are many | a war ends and another begins: seasons, each graded |
| Watch towers | the Tower's 10 s warning of the next jump |
| Works fall without upkeep | decay, and Resource hauled to keep a front supplied |

### The enemy's beats (what players see her do)

These keep the illusion of a living world: she acts when no one is watching, and
the world shows it. Each is cheap: a change sent once on an extension message,
or drawn by the client from state it already has.

| Beat | What players see | Cost |
| --- | --- | --- |
| Her banner goes up | when the hotspot jumps, her banner rises at the new cell and her folk march in from the edge of view, not out of nothing | one extension message a jump to viewers in range; the march is the Host's units, already paid |
| She digs in | between jumps, the cell she holds grows her own works (stakes, a ditch), so a front left alone gets harder | her SCULPT on Garrison's overlay, sent on change |
| She leaves scars | a POI or Port she pressed keeps her mark until a Cleansing clears it; a player coming back sees where she has been | one bit a cell on the overlay, sent on change |
| Her folk fall back | cleansed units retreat toward her next cell instead of vanishing | the Host's units moving, already paid |
| Her herald speaks | one proclamation when a war opens and one when it closes, in her voice, naming what she took and what she lost | two text messages a war to every player |
| Other wars burn | fires and smoke at the far edge of the map hint at other demon lords' fronts elsewhere | none: the client draws them from the seed, never from the server |

Revision 2026-12-12: the four mechanics of the first draft that broke the frozen
core are rewritten (USE odds, riding, sculpted terrain, slowing the hotspot; see
"What changed"), the rival force is renamed, and each mechanic carries a
capacity note.

## The two places

- **The fortress = home.** Fixed, never jumps; the anchor where the Circle
  rests.
- **The Port = expansion.** Built outward from the home at a chosen cell (SCULPT
  then USE). The Port is where the garrison musters its folk and raises its
  dragons. Several Ports can stand around one home.
- **The seeded jumps = the Host's advance route.** The core hotspot (an exact
  3,000-unit jump every 60 s) is where the rival Countess's host strikes next.
  The core already makes the crowd chase the hotspot, so defenders rallying to
  the front is the rule itself, not a mechanic bolted on.

## The 6 primitives

1. `MOVE <seq> <dx> <dy>`: march 5 units a tick, sliding on the terrain. Core,
   unchanged.
2. `USE <seq>`: roll the published odds (`data/core.json`). Core, unchanged: the
   outcome and the balance are the core's; Garrison only names them (a Muster, a
   Cleansing, an Ember) and adds effects of its own on top, never changing the
   odds.
3. `LAYER <seq> <stratum>`: switch stratum. Core, unchanged. Strata 2 and 3 are
   locked until earned (below).
4. `SCULPT <op> <cell>`: raise or clear a work on the war map (a rampart, a
   ditch, a Port's footing). Extension. Works live on Garrison's own overlay,
   never on the core terrain map.
5. `COMMAND <unit_id> <cell>`: send a unit I own (a folk or a dragon) to a cell.
   Extension.
6. `TRAIN <unit_id> <structure>`: level a unit at a Port (folk grow stronger; a
   dragon's tier rises). Extension.

## The 4 strata (core LAYER, Garrison's terrain map)

0 Shore (roads, town squares), 1 Hollow (cellars, mines), 2 Canopy (watchtowers,
the sky lanes), 3 Vault (the deep vaults).

The map header is `free 3`: every new player has Shore and Hollow. **Canopy and
Vault are locked**, and the core lets a game unlock a locked layer per player
through one of its own extension messages. Garrison unlocks them by deed:

- **Canopy (flight):** owning a dragon of tier 2 or more unlocks stratum 2.
  Flying is being on the Canopy stratum, whose cells span water, cliffs and
  walls the Shore cannot cross. A flyer moves at the same exact 5 units a tick;
  the gain is the shorter path, not speed.
- **Vault:** holding a Shrine unlocks stratum 3 (the deep roads under the
  fortresses).

The hotspot lands only in free strata (`hotspot` lists Shore or Hollow), so a
newly summoned player can always reach the front.

## Units: folk and dragons

Folk and dragons are units a player owns, simulated by the server on Garrison's
overlay and sent only on extension messages. A player's own avatar never rides
anything: its position is always the core's exact movement. A dragon flies
escort: COMMAND sends it ahead, and it holds the cell it is sent to.

## Roles (5, chosen at the fortress, stored in FDB)

Logistics, Command, Fighting, Magic, Building. A role never changes USE's odds.
It changes what an outcome yields on Garrison's side:

- **Logistics:** a Muster outcome raises one more folk.
- **Command:** COMMAND reaches farther; rallied folk arrive in formation.
- **Fighting:** a Cleansing outcome clears one more cell of the Host's pressure.
- **Magic:** a SCULPT work also wards its cell (the Host's pressure there
  halves).
- **Building:** SCULPT costs less Resource.

## Permanent ability (each Countess, one per role, always helps)

A grace drawn at the fortress from the role's pool, stored in FDB, deterministic
from (player id, fortress id, seed), shown as a sigil on her banner. Like roles,
abilities act on Garrison's own effects, never on the core's odds, movement or
hotspot.

- Logistics: _Haul_ (more Resource from a Forge), _Lard_ (a Muster raises an
  extra folk).
- Command: _Drum_ (wider rally), _Standard_ (folk rally one cell earlier).
- Fighting: _Edge_ (a Cleansing opens two cells), _Vigor_ (folk recover faster).
- Magic: _Shape_ (a SCULPT work comes with a free ward), _Veil_ (the Host's
  pressure on her held cells falls by a quarter).
- Building: _Mason_ (cheaper SCULPT), _Grain_ (a SCULPT work also raises its
  neighbour cell).

## The Host (visible, not playable)

The host of a rival Countess, a demon lord, one of many, with no Demon Lord
above her. Her story is only what players see her do (the enemy's beats above).
She is a server-side AI, never a player role. She uses the same extension
primitives (her own folk and dragons) with a fixed re-weighting of her own
effects and a fixed ability. At each jump of the hotspot she marches her folk to
the new cell (COMMAND) and presses the Ports and POI there with **pressure**: a
per-cell value that rises while she holds a cell and falls under Cleansings and
wards. Pressure is Garrison's own state; the hotspot's path and timing are the
core's and nothing slows or moves them.

## Points of interest (POI): things to defend

Fixed cells from (zone, seed), never chosen by players: Shrine, Forge, Mill,
Well, Tower. While the Circle holds a POI (folk on it, the Host's pressure below
a threshold), it gains the POI's benefit; under the Host's pressure the benefit
lapses.

- **Shrine:** a free Muster every N ticks; unlocks the Vault stratum for its
  holders.
- **Forge:** Resource every held tick (feeds the Port).
- **Mill:** a TRAIN level every N ticks.
- **Well:** a free SCULPT work while held.
- **Tower:** sees the Host coming: its holders get the next advance cell 10 s
  before the jump, on an extension message. (Garrison knows the seeded path;
  telling players early changes nothing the bots check.)

## The loop

1. Be summoned; seize the fortress (home) at the trade-road junction.
2. Forge a Port at a chosen cell (SCULPT then USE).
3. Pick your office at the home (role and ability).
4. Muster folk at the Port (USE); rally them to the front (COMMAND).
5. Raise dragons (TRAIN): glider, sky-ship, dragon; a tier-2 dragon opens the
   Canopy.
6. Fly the sky lanes (Canopy) to a POI or a far Port by the shorter path.
7. Hold the line: the Host strikes along the seeded route and presses Ports and
   POI; Cleansings and wards push its pressure back; SCULPT works shape the
   field.
8. Hold the war: more Ports, more POI held, more folk, higher dragons.

## Beats of the persistent war genre

Persistent war games run by their players share a set of familiar beats: a war
that ends and is graded, player-run logistics, decay and maintenance, map
intelligence and alerts, and a front. Garrison takes the beats, not the usual
structure: such games commonly split their world into many regions with
per-region queues and run separate shards, which this challenge forbids (one
world, no shards). Garrison's pitch is the reverse: the whole war in one world.

| Beat | Garrison's form (within the core rules) |
| --- | --- |
| A war that ends | a war is a season: the Host's last push comes at a known tick; holding N POI then wins; the end grades the Circle by achievements (POI held, Ports standing, folk mustered); a short rest, then a new war |
| Player-run logistics | Resource from Forges, carried by players and folk to Ports (a load is Garrison state on the carrier, moved by ordinary MOVE), spent at Ports on folk, works and dragons; a front far from its Ports starves |
| Decay and maintenance | SCULPT works decay unless a stocked Port is in range; works inside the Host's pressure decay faster; maintained works slowly repair |
| Map intelligence | Towers and watch works scan for the Host every few seconds; a Port or POI under pressure raises an alert to its Circle; the Tower's early warning of the next jump |
| The front | the line between held POI and the Host's pressure is the front; there are no borders to cross, it is one world |
| Sides | the Circle against the AI Host (co-operative); a second player faction is a later option, not this design |

Capacity: these beats are low-rate state (stockpiles, decay timers, scans every
few seconds, alerts on change), sent on extension messages to the players they
concern. None runs during scoring except what the Host does, and none needs a
per-tick broadcast to every player; an alert goes to a Circle's players on
change, rate-limited.

## Scale

Computed from the core rules, data/core.json (hotspot radius 200, a 3,000-unit
jump every 1,200 ticks) and the bots' published play (40% wander, 40% chase the
hotspot, 20% stand and USE; at least half the chasers within 1.5 radii before
each jump).

- The world is 10,000 x 10,000 units, crossed in 100 s (141 s on the diagonal)
  at the core's 100 units a second. A jump is a 30 s run out of every 60 s
  period. One view (radius 150) is 1/1,415 of the world.
- Tidepool's map, which Garrison still ships, lets a new player reach 15% of it
  (land 10.1%, shallows 4.9%); the hotspot lands only in the shallows.
- The crowd sets capacity, and the rules fix its density whatever the map: at
  25,000 players at least 5,000 stand within 300 units of the hotspot, so a
  crowd player sees about 1,250 others (139 within 50) and must be sent about
  108 KB a second (near players every tick, far ones every 4th); the server
  sends about 4.8 Gb/s of the box's 12.5. At 6,000 players these are 300 others
  and 26 KB a second.
- Read as metres, Garrison's world is 100 km^2 with 4,000 m^2 a player at
  25,000, 600 m^2 on Tidepool's free ground. A unit is not a metre (a 100 m/s
  march is not a walk): the honest measure is time, a whole war crossed in
  under two minutes.
- So the war is one battlefield: Ports, POI and fortresses are spaced for runs
  of 10 to 30 s; the world holds about 1,415 views (about 212 on Tidepool's free
  ground), so one POI to about ten views is on the order of 140 POI; and
  Garrison's own map should open more free ground, which spreads the wanderers
  (each sees about 47 others at 25,000 on 15% free ground) but cannot thin the
  crowd.

## Two spaces: the core's and the one we draw

The core decides where a player is (the map and the movement rule) and who sees
whom (straight-line distance, 150 and 155 units); the game may draw anything
(CORE.md). Garrison keeps the two apart:

- **Core space** is the flat 10,000 x 10,000, the only authority: movement,
  terrain, visibility, capacity. A layer is a movement permission per cell, not
  a world of its own: a player in the Vault directly below a crowd is sent every
  one of them, and they are sent him. The client may draw him underground or
  faded; it may not drop him.
- **Drawn space** is what the client shows (the Godot 3D scene through its
  camera): a warp of core space that must stay continuous and one-to-one (no
  tears, no overlaps), so players who see each other are drawn near each other.
  Input goes back through the inverse warp (a drag on the screen becomes a MOVE
  direction; a click becomes a COMMAND cell).

Planned in tiers, by what each is worth before the deadline (capacity first,
then Garrison's own loop, then presentation):

| Tier | What | Cost | When |
| --- | --- | --- | --- |
| 1 | the tilted perspective camera of "The camera (Tier 1)": a Godot Camera3D at a fixed pitch over the 3D scene, following the player; distance fog at the view edge; strata as heights | hours: the camera, the fog and a ground-plane ray for input | after the loop works |
| 1 | names from a position's coarse-to-fine digits (realm, province, district), as labels only | hours | with the client's map |
| 2 | a skew per region (each land its own look), blended over a band of at least 155 units at the seams so no visible pair crosses a jump | days, and art a region | only if Garrison is in the top 5 |
| 3 | a camera per player, each skewing the world around its own player | days: input and clicks mapped per view | only if Garrison is in the top 5 |

Coarse digits name places; they never cut the drawn world into separate places
(a portal look), which would put next-door neighbours in different worlds on the
screen while the core keeps them in each other's view: the split the rules
forbid.

## Capacity: who pays for each mechanic

The leaderboard scores the official 5-minute hold of bots, which send only the
core messages (MOVE, USE, LAYER) and ignore extension messages. "No
special-casing bots": the server runs the same code for everyone, so a
mechanic's cost under scoring is what it costs when no player sends its
extension messages.

| Mechanic | Cost while scored (bots only) | Cost in real play |
| --- | --- | --- |
| Roles, abilities, USE effects | none: bots pick no role | a table lookup per USE |
| Strata locks (Canopy, Vault) | none: bots stay on free strata | one bit a player |
| Folk and dragons | none: bots own none | capped per player (8 folk, 3 dragons); sent to their owner every tick, to other viewers at the far rate (every 4th tick) |
| SCULPT overlay | none | cells change rarely; sent on change, to viewers of the cell |
| The Host and its pressure | **paid during scoring**: it stands on the hotspot, where the crowd is | its units capped (64), sent as one compact frame a tick to viewers within 155 units, at the far rate past 50; counts toward bytes per player (the tie-break) |
| POI | none during scoring unless held | a few bits a POI on change |
| The enemy's beats | **paid during scoring**, small: a banner message a jump and her works and scars on change, all at the hotspot; fall-backs are the Host's own capped units; the herald only if a war opens or closes in the window; far fires cost nothing | the same, plus the herald's two messages a war to every player |

So the one mechanic that costs during scoring is the Host, with its beats. It
must be measured on the paired probe (CHANGELOG round 2) before it ships, and
sized so its frame stays small next to the core frames.

## Art: real 3D

Every unit, building and POI is a glTF 2 / VRM model with MToon materials and a
skeleton, drawn as real 3D by the Godot client (desktop, and the web through
Godot's WebGL2 export), with no bake to 2D (operator, 2026-12-12;
`docs/asset-inventory.md`). Real 3D means just enough 3D for a top-down view:
the camera stays in a fixed range of angles, so geometry never seen from that
range is cut at asset build time and LODs are coarse. Banking and climb are
animation on the client; the server's authority is each unit's cell and stratum.

## The camera (Tier 1)

A tilted perspective camera follows the player at a fixed pitch of about 40 to
45 degrees down with a narrow field of view (about 30 degrees, near
orthographic), to tune, inside the asset inventory's fixed range of angles. Its
frustum matches the rules: the far edge of the screen about 155 to 200 units
ahead, the near edge 60 to 80 behind, so everything on screen is what the server
sends (players within 155 units). Distance fog starts at about 150 units, so
players fade in and out where the rules let them enter and leave the view.
Fortress spires, Ports, POI beacons and the Host's banners stand above the fog
as far landmarks (game data, sent rarely). Strata are heights: the Canopy above,
the Vault below and dimmed. Input goes back through the camera: a click or a
drag is a ray onto the ground plane, giving a MOVE direction or a COMMAND cell
in core space.

## What changed (revision 2026-12-12)

| First draft | Why it broke the core | Now |
| --- | --- | --- |
| Roles and abilities re-weight USE outcomes | USE must roll `data/core.json`'s odds (checked to 5 sigma); the balance is USE's own total | the odds and balance stay the core's; roles and abilities change Garrison's own effects of an outcome |
| Riding: the Countess's cell is her dragon's cell; dragons reach places faster | movement is exact: 5 units a tick in the last MOVE's direction | flight is the locked Canopy stratum, unlocked by a tier-2 dragon; same speed, shorter paths; dragons fly escort as units |
| SCULPT raises and lowers stratum bits of the terrain | the bots load the static map and check terrain and exact movement against it | SCULPT works live on Garrison's overlay and affect only Garrison's effects (pressure, wards, Ports), never MOVE or LAYER |
| Veil and the Tower slow the Remnant's advance | the hotspot path is fixed: an exact 3,000-unit jump every 60 s from the seed | the Host's strength is its pressure; Veil lowers pressure, the Tower warns 10 s early |
| The rival force is the Remnant | the operator dislikes the name | the rival Countess's host, "the Host" (a working name; see below); she is a demon lord, one of many, with no Demon Lord above her |

## Open choices

- **The Host's name.** Working name "the Host". Others in the genre's register:
  the Horde, the Dusk Legion, the Blight, the Fallen Vanguard.
- **The terrain map.** Garrison still ships Tidepool's map (`free 3`, `hotspot
  2`). The strata need a map of their own: Canopy cells over water and walls,
  Vault cells under the fortresses, the hotspot in Shore or Hollow, and the
  core's rule that the crowd can follow every jump (at least 50% of chasers
  within 1.5 radii a second before it).
- **Caps.** 8 folk, 3 dragons, 64 Host units are starting values, to be set by
  the paired probe.

## Gate

Measured: the entry as it is today is Tidepool's server and client, unchanged in
game terms; it passes `tide-bot --mode check` (25 of 25 core checks, 200
players, 120 s) and the gold check (`tools/gold`). None of this design is in the
server yet.

Required when the design lands: with SCULPT, COMMAND, TRAIN, the strata locks,
the Host and the POI in the server, the same check still passes 25 of 25, the
gold check finds no violation, the fault lanes pass, and the paired probe shows
the Host's cost. The home is fixed; the Host strikes along the seeded route; the
Port is an expansion; POI are things to defend; flight is the Canopy stratum,
unlocked by a dragon; no player controls the Host.
