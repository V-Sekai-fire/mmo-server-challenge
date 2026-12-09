# Issue #2: [codec] glTF 2.1 distribution + OpenUSD internal (subd/quad) + lottie vector + basis bakes

## Codec (one contract): glTF 2.1 for distribution, OpenUSD for subd/quad, lottie for vector, basis for raster

One contract governs every asset a player makes or sees. Source is parametric JSON,
OpenUSD is the internal working format (it is where subdivision and quads live),
glTF 2.1 is what ships, basis is the universal raster, lottie stays vector.

### Why OpenUSD internal and glTF 2.1 for distribution
glTF 2.1 has no first-class subdivision surface or quad-grid primitive, and baking
subd/quad topology into glTF 2.1 is painful (no subd, no quad-grid semantics, only
static meshes). OpenUSD is native to subdivision surfaces and quad grids, so the
parametric bodies + subd/quad tessellation + skinning live in USD, then we export
the final tessellated geometry to glTF 2.1 for distribution. USDZ is never
delivered; only glTF 2.1 ships.

### Pipeline (source -> USD -> glTF 2.1)
1. **Source (parametric JSON)** — a character (head, torso, arms, legs, accessory,
   hair style, colour, pose) or a prop (kind in {box,cyl,sphere,torus}, scale,
   colour). Content-addressed: sha256(JSON) -> source id.
2. **Intermediate (OpenUSD, internal only)** — the solidcraft CAD guest tessellates
   the parametric body into a world body (positions/normals/indices); the openusd
   guest folds the bodies into one USDZ (skinned rig). **This is where subdivision
   and quads happen** — OpenUSD native subd/quad topology, not glTF 2.1.
3. **Distribution (glTF 2.1)** — the USDZ exports to glTF 2.1 (meshes, textures,
   materials, nodes). glTF 2.1 carries the final tessellated mesh + basis textures
   + the parametric source JSON as a sidecar/extension. **No USDZ ships.**

### Materials = lottie (vector, preserved)
A material is a lottie animation (vector shapes, stroke/fill, no raster). It
describes the live skin of a part — hair, eyewear, inlay, the Port's glow — as
parametric lottie JSON. We preserve the vector art: it stays lottie and renders
live on the client. Lottie JSON is content-addressed (sha256 -> source id).

### Textures = basis_universal (raster, universal)
Every raster texture — terrain tiles, portraits, backgrounds, the baked mesh
textures from the glTF 2.1 export — compresses with basis_universal (KTX2/Basis).
A raster texture is a basis pack (ktx2) + a small sidecar (mip cap, sRGB flag).
Basis packs are content-addressed: sha256(basis bytes) -> asset id. FDB stores the
basis pack + sha256. **Everything raster ships as basis.**

### Content addressing
- sha256(parametric source JSON) -> source id.
- sha256(glTF 2.1 asset + basis bakes) -> dist id.
- sha256(lottie JSON) -> lottie id.
- sha256(basis bake) -> bake id.
FDB stores source id, dist id, lottie id, bake id, and the links. The client
loads the glTF 2.1 asset (distribution) plus the lottie JSON (vector material).
Same source -> same USDZ -> same glTF 2.1 + same basis bakes + same lottie ->
identical render.

### Range
Global positions are int64 micrometres. The client renders at double precision
(Godot web double template), so hair-to-solar-system range is exact. No rounding
bookkeeping. The frozen-core world (10,000 units) uses the frozen-core fp32 wire
(bots compute in fp32); double precision widens the client render range and the
codec asset range.

### Character
A character JSON builds the OpenUSD intermediate (USDZ) via solidcraft + openusd;
the USDZ exports to glTF 2.1 for distribution; raster textures bake to basis;
live skins are lottie. Same character JSON -> identical glTF 2.1 + identical
basis bakes + identical lottie -> identical render.

### Prop
A prop JSON builds the OpenUSD intermediate (USDZ) via solidcraft + openusd;
exports to glTF 2.1; raster bakes to basis. Content-addressed. A prop is world
state (FDB row per zone/cell/stratum).

### Gate
1. lottie JSON -> sha256 -> source id (vector preserved).
2. parametric JSON -> solidcraft + openusd (USDZ, subd/quad in USD) -> glTF 2.1
   -> basis bakes.
3. Two players, same source JSON -> same glTF 2.1 + same basis bakes + same
   lottie -> identical render.
4. A hair-scale value and a solar-system-scale value render identically in the
   double-precision client.
5. No USDZ ships; the shipped asset is glTF 2.1; the raster is basis. Subd/quad
   live in USD (internal), not in glTF 2.1.