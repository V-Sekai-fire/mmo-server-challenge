# Asset inventory

Every asset the game in `docs/DESIGN.md` needs, and the technology that bakes
and draws them, on 2026-12-11. None of it runs on the server, so none of it is
part of the scaling equation in [`tech-inventory.md`](tech-inventory.md). The
sources are `docs/DESIGN.md`, RFD66606-6002 (the codec), 6004 (the theme) and
6006 (the client).

How a model becomes what the player sees: the codec (6002) bakes each model
from vsrel facts into one glTF 2.1 file. Hard parts are solidcraft solids;
soft parts are Catmull-Clark cages refined by OpenSubdiv. The browser client
(6006) draws the models as real 3D in the browser: each glTF 2 / VRM file with
its MToon materials and its skeleton, with no bake to 2D (operator,
2026-12-12). Real 3D means just enough 3D to fool a player who sees a
top-down 2D view: the camera stays in a fixed range of angles, so geometry
that is never seen from that range is cut, and LODs can be coarse. Costs are
cut at asset build time: Manifold CSG cuts what can not be seen, meshoptimizer
builds LOD chains and meshlets (Pipeline technology).

Part kinds:

- **Hard**: an exact solid from the solidcraft guest, bound to one bone.
- **Soft**: a cage refined by OpenSubdiv, skinned so it bends.
- **Lottie**: vector art with no 3D model (materials, badges, HUD, effects).
- **Basis**: raster, compressed with basis_universal (KTX2).

## Pipeline technology: the codec

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| vsrel ground facts | The source a player edits (character, prop), stored as `edb` rows | 6002 | Planned | |
| vsrel codec library | Fixed rules: check the facts, derive the rest, answer the part list | 6002 | Planned | |
| solidcraft (`interactor-solidcraft-guest`, RV64GC) | Hard parts: CAD solids tessellated to triangles | 6002, 6005 | Planned (guest exposes 4 kinds) | |
| glTF 2.1 (Khronos draft, not ratified) | Archive and the bake's input: one node a part, triangles for each; every material is MToon | 6002 | Planned | |
| MToon (`VRMC_materials_mtoon`) | Required for every glTF 2 material (operator, 2026-12-12): lit and shade colours in bands, drawn by the client's MToon shader | operator, 2026-12-12; spike 6011 | Planned (spike 6011 level 1: a colour chart through MToon, lit 0.31 and shade 0.19 dE00) | |
| OpenSubdiv v3.8.0 (CPU `Far`, `Bfr`) | Refines soft-part Catmull-Clark cages at bake time; interpolates skin weights | 6002, 6005 | Planned | |
| Lottie | Vector materials and the ability sigil badge | 6001, 6002 | Planned | |
| basis_universal (KTX2) | Every raster texture | 6002 | Planned | |
| sha256 content ids | Source (canonical facts), library, dist, lottie and bake ids stored in FDB | 6002 | Planned | |
| int64 micrometre positions | Global range in the codec and client | 6002, 6006 | Planned | |

## Pipeline technology: the client's art

| Technology | Role | Source | State | Validated |
| --- | --- | --- | --- | --- |
| hidama-logic-language (vsrel/vsirel, KanrenSlang) | Relational logic guest: the codec library (6002); a resident vsirel host over FDB | 6002, 6005, spike 6010 | Upstream (host not written) | ✅ |
| Animated Lottie art | The flat art only: sigils, HUD, effects (units, vehicles and buildings are 3D) | 6006 | Planned | |
| ThorVG webcanvas (MIT, WebAssembly) | Draws the flat Lottie art (sigils, HUD, effects) | 6006 | Planned (hidama-logic-language's diagrams page uses it) | |
| vsrel runtime in the page (Lean, slangc C++, Emscripten) | Picks each unit's animation and frame from its state and the tick | 6006 | Planned | |
| Emscripten | Builds the vsrel runtime to WebAssembly in `build.sh` | 6006 | Planned | |
| Vehicle flight animation | Client-side bank, climb and glide of the 3D vehicle, chosen from the 2D heading | 6003, 6004, 6006 | Planned (`todo.md`: restore flight sim) | |
| Real 3D client (WebGL2; the renderer is open) | Draws each glTF 2 / VRM model at runtime with its MToon materials and skeleton; nothing is baked to 2D | operator, 2026-12-12 | Planned | |
| Manifold CSG (manifold3d) | Build time: intersect, taken against the fixed camera's range of views, decides what can be seen (soles and undersides, a body inside its clothes, a part inside a part); subtract cuts the rest away | operator, 2026-12-12 | Planned | |
| meshoptimizer LOD | Build time: a simplified LOD chain for each mesh (`meshopt_simplify`, as Godot's import generates LODs); the client picks a LOD by screen-space error; a model too small to read can be a flat billboard | operator, 2026-12-12 | Planned | |
| meshoptimizer meshlets | Build time: small clusters of triangles for per-cluster culling and cluster LOD; WebGL2 culls clusters on the CPU, WebGPU could on the GPU | operator, 2026-12-12 | Planned | |

## Pipeline decisions to settle

- [ ] glTF 2.1 is a draft; it can change before the 2026-12-26 deadline.
- [x] How the codec's glTF reaches the player: the browser client draws it as
  real 3D; nothing is baked to 2D (operator, 2026-12-12).
- [ ] WebXR: decide whether the browser client needs a headset mode.

## The locked minimum has no 3D art

Tidepool's client in `web/` draws its fish and boats as flat vector shapes on
a canvas (`web/app.js`, `web/fish.js`). This is the art of the locked minimum
(`tech-inventory.md`, Gall's law), and it stays until a step replaces it.

Art joins the same way as code: one asset at a time, with the step that needs
it. A first version of an asset is a flat Lottie placeholder, so a feature can
land before the codec exists. The codec then replaces one placeholder at a
time, and the check must pass after each change.

## The body: ANNY-SOMA-X fitted to the style

The four human models (the Countess, folk, the Remnant and her folk) share one
body: ANNY with the SOMA-X rig, fitted to Minions Art's style and skinned.

- **ANNY** (naver/anny): the parametric human. The code is Apache-2.0 and the
  `mpfb2` data is CC0. Its phenotype parameters (gender, age, muscle, weight,
  height) set the proportions of each body.
- **SOMA-X** (nvidia/soma-x, Apache-2.0): a 110-joint template rig with twist
  joints, and a corrective-blendshape model. Its SMPL files are not used. The
  assets come from the V-Sekai-fire/interactor-soma-x release.
- **Fitted to the style**: the ANNY mesh is remade as a low-poly
  Catmull-Clark cage. It has quad rows at her poly budget, her proportions,
  and strip UVs on a small texture, as in her models (spike 6011). The cage is
  the soft part that the codec (6002) refines with OpenSubdiv.
- **Skinning**: the cage gets the SOMA-X skin weights, transferred from the
  ANNY mesh. OpenSubdiv interpolates the weights when it refines the cage, so
  elbows, knees and the twist joints bend smoothly. Hard parts (armour,
  props, her remade models) are each bound to one bone.
- Garments (the dress of spike 6011) fit onto this body.

Checks, written before the run:

- [ ] The cage is within the poly budget of her character models, and each
  vertex's weights sum to 1.
- [ ] Posed on the SOMA-X rig, the refined body follows the ANNY body posed
  the same way. The error is measured at the mesh vertices, not on the
  skeleton.
- [ ] Planted lane: each vertex bound rigidly to its nearest bone must miss at
  the elbows, knees and shoulders.

## Characters

| Asset | Used for | Parts | Variants | States | Validated |
| --- | --- | --- | --- | --- | --- |
| The Countess (or Count) | The player | Soft: the ANNY-SOMA-X body, face, hair; hard: armour, props; Lottie: sigil badge | Countess or Count; 5 roles (the role changes the body); 10 abilities (the badge) | idle, walk, use, ride (aboard a vehicle) | |
| Folk | The garrison's people, mustered at a Port, rallied by COMMAND | Soft: the ANNY-SOMA-X body; hard: tools | TRAIN level (folk grow stronger) | idle, walk, use (cleanse, hold) | |
| The Remnant | The rival AI Countess on the seeded jump route | As the Countess, from the same codec | One: fixed role and fixed ability | idle, walk, use (press), ride | |
| Remnant folk | Her army: they march to the advance cell and press | As folk | One | idle, walk, use (press) | |

## Vehicles

A vehicle is a unit forged at a Port by TRAIN. Riding is derived: the rider is
drawn at the vehicle's cell. Bank, climb and glide are the vehicle's Lottie
animation, chosen from the 2D heading.

| Asset | Used for | Parts | Variants | States | Validated |
| --- | --- | --- | --- | --- | --- |
| Glider | A cheap one-cell hop | Hard: frame; soft: sail | TRAIN tier | idle, fly, bank, glide | |
| Sky-ship | Carries the crew | Hard: hull, mast; soft: sails | TRAIN tier | idle, fly, bank, climb, glide | |
| Dragon (level 2) | The fast flyer for the long arcs | Soft: hide, wings (skinned); hard: saddle | TRAIN tier; the player's or the Remnant's | idle, fly, bank, climb, glide | |

## Places

| Asset | Used for | Parts | Variants | States | Validated |
| --- | --- | --- | --- | --- | --- |
| The fortress | Home: fixed, never jumps; where the Circle rests | Hard: walls, towers, gate | One a Circle | idle | |
| The Port | Expansion: forged at an advance cell by SCULPT and USE | Hard: stones; Lottie: the glow material | Several around one home | forging, idle, stoked (Ember), pressed | |
| Shrine | POI: a free Muster every N ticks while held | Hard | One | held, neglected, pressed | |
| Forge | POI: +1 Resource a held tick | Hard | One | held, neglected, pressed | |
| Mill | POI: +1 TRAIN level every N ticks | Hard | One | held, neglected, pressed | |
| Well | POI: a free SCULPT while held | Hard | One | held, neglected, pressed | |
| Tower | POI: the Remnant advances slower in a radius | Hard | One | held, neglected, pressed | |

## Ground

| Asset | Used for | Parts | Variants | States | Validated |
| --- | --- | --- | --- | --- | --- |
| Terrain tiles | The 10,000 x 10,000 world | Basis: raster tiles | 4 strata: Shore, Hollow, Canopy, Vault | as sculpted | |
| Sculpted ground | SCULPT: raise a ridge, dig a ditch, build a Port | Basis: tile edges | Raised, lowered | as sculpted | |

## Not 3D (Lottie only)

| Asset | Used for | Variants | Validated |
| --- | --- | --- | --- |
| Ability sigils | The permanent ability's badge | 10: Haul, Lard, Drum, Standard, Edge, Vigor, Shape, Veil, Mason, Grain | |
| USE outcomes | Forge a Port, muster, stoke, cleanse, shape, forge a dragon | Re-themed by role (5) | |
| The Remnant's route | The seeded jump route and its advance cell | One | |
| HUD | Role, ability, Resource, held POI | One | |

## Sources: Minions Art's free asset packs

Minions Art (Joyce, <https://www.patreon.com/minionsart>) publishes low-poly
asset packs for free. Her Patreon About text, read on 2026-12-11, says:

> The Tutorials are under Creative Commons - Attribution 4.0 International.
> Astro Kat related content is not under this license. You can use the
> Patron-only Tutorial Files in your games and projects, all I ask is that you
> do not re-sell these files.

Her tutorial index (<https://minionsart.github.io/tutorials/>, type
`asset-pack`) lists the free packs among the tutorials. No pack's zip has a
licence file. The Food pack was checked.

| Pack | Date | Contents | Could supply | Link |
| --- | --- | --- | --- | --- |
| Dungeon Asset Pack (modular) | 2024-06 | Modular dungeon pieces | Fortress walls, Port stones, the Vault stratum | <https://www.patreon.com/posts/106367673> |
| RPG Themed Asset Pack | 2022-04 | 31 RPG props | Folk tools, the Countess's props, the Forge | <https://www.patreon.com/posts/65777619> |
| Halloween Asset Pack | 2021-10 | Skulls, gravestones, candles, weapons, lanterns, spellbook | The Remnant and her folk, the Shrine | <https://www.patreon.com/posts/57933348> |
| Free Asset Pack - Halloween 2 | 2023-10 | More low-poly Halloween models | The Remnant and her folk | <https://www.patreon.com/posts/91590914> |
| Free Nature Assets | 2019-09 | A handful of low-poly nature models | Shore and Canopy dressing | <https://www.patreon.com/posts/29930637> |
| Free Asset Pack - Fall Nature | 2026-09 | 40+ trees, pinecones, mushrooms, leaves, pumpkins | Canopy and Hollow dressing | <https://www.patreon.com/minionsart/posts/168285387> |
| Free Asset Pack - Food Themed Items | 2026-04 | 35+ food items and cutlery | The Mill, Resource icons | <https://www.patreon.com/posts/157185551> |
| Potions/Poisons Asset Pack | 2021-06 | 10 free potions | Magic role props, USE outcomes | <https://www.patreon.com/posts/52073394> |
| Free models from B-day Stream | 2020-05 | 29 small low-poly models | Props | <https://www.patreon.com/posts/36587566> |
| Fish (free models pack) | 2017-12 | Fish from components | Tidepool's fish (the locked minimum) | <https://www.patreon.com/posts/15886388> |

Decided by the operator on 2026-12-11: yes to her free packs, under CC BY 4.0
with credit. Her models are references. Each one is remade in SolidCraft,
from vsrel facts through the codec (6002); her FBX files are not imported.

Rules for using them:

- Credit "Minions Art" with a link for every pack used. CC BY 4.0 requires
  it, and it costs nothing under the Patron-only terms.
- Commit no pack files to this repository. Her files are references for a
  remake and are kept outside the tree.
- A remake follows spike 6011: a SolidCraft script for the parts, our own UVs
  and textures, and a score against her model's renders under the colour
  checker rule.
- Use nothing related to Astro Kat. That includes the "Astro Kat: Character
  Design" free models.

## Remakes in SolidCraft

One remake at a time, simplest first (Gall's law). Each remake lands only when
its score passes, and it replaces a flat Lottie placeholder only when the step
that needs it is current.

- [ ] Dungeon: one wall piece, for the fortress. This is a hard part: boxes,
  extrudes and a bevel.
- [ ] The ANNY-SOMA-X body fitted to the style, with skinning (the body
  section above).
- [ ] Dungeon: the other pieces the fortress and the Port need.
- [ ] RPG: the folk's tools and the Countess's props.
- [ ] Halloween 1 and 2: the Remnant's props, and the Shrine.
- [ ] Nature and Fall Nature: dressing for the strata.
- [ ] Food and Potions: the Mill, Resource icons and Magic-role props.

## Counts

- 3D models: 14. These are the Countess, folk, the Remnant, Remnant folk, the
  glider, the sky-ship, the dragon, the fortress, the Port and the 5 POI.
- Variants of the models: 2 forms and 5 roles for the Countess, TRAIN levels
  for folk, and TRAIN tiers for each vehicle.
- Lottie-only art: 10 sigils, the USE outcomes (role-themed), the route and
  the HUD.
- Animations: one Lottie for each state of each model, times the number of
  headings. The number of headings is not decided.

## Open questions

- [x] Whether the glTF reaches the client: yes, as real 3D (operator,
  2026-12-12).
- [ ] The renderer: our own WebGL2 (glTF loader, skinning, MToon shader, LOD
  and meshlet culling) or three.js with three-vrm (recorded as not used on
  2026-12-11).
- [x] How many headings each animation has: none to choose; real 3D draws
  any heading.
- [ ] Whether a TRAIN level or tier changes the model or only its badge.
- [ ] Whether Count and Countess are one body set by facts or two.
- [ ] How the Remnant looks different from a player: palette, model or both.
- [x] Her free packs are used under CC BY 4.0 with credit (the operator's
  yes, 2026-12-11).
- [x] A pack model is a reference that is remade in SolidCraft, not a third
  part kind. The codec keeps two kinds, hard and soft.
- [ ] Spike 6011 (PR #8) remakes a garment in SolidCraft. It is the first test
  of the hard and soft parts path, for example for the Countess's dress.

Not measured: everything in this file. No asset above exists yet.
