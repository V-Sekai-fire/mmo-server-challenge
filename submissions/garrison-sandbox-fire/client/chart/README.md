# The web client's colour checker (parked 2026-12-13)

The toon-to-pbr-chart method, run in the web build itself (WebGL 2,
Compatibility renderer, the renderer players get), before more client art: the
24 ColorChecker Classic patches (`patches.gd`, generated from
`colorchecker2005.csv`, from interactor-garment-dress), each a 4 x 4 texture
as godot-vrm's MToon `_MainTex` and `_ShadeTexture`, under the client's rig
(one white sun, no ambient, linear tonemap), scored in CIEDE2000 (pass: mean at
most 2) against the patch (lit, sun in front) and the patch times the shade
colour in linear light (shade, sun behind). Planted lanes (textures holding
linear values) must miss.

Run: export the chart scene (`tools/web/export.sh <out> res://chart/chart.tscn`
in the devshell), serve it with the harness bridge, then
`uvx --with pillow --from playwright python tools/web/chart.py <url>`. The page
draws one configuration from its URL (`?front=&planted=&energy=&shadek=`) and
the harness screenshots it: reading the frame back inside the single-threaded
web build crashed the engine, and so did a `FileAccess` on the CSV (Godot
imports a .csv as translations, so it is not in the export; hence `patches.gd`).

## Measured (`chart.json`, headless Chromium on the desk's GPU)

- Lit: the sun scan's best is energy **1.55** (the skill measured 1.2 for
  desktop MToon: the web renderer differs), mean dE00 **0.50**, max 2.78 (18
  cyan): pass.
- Shade at 1.55: mean **7.55**, max 10.77 (6 bluish green): fail. The shaded
  patches come out 1.48 times too bright in linear luminance (1.38 to 1.55),
  about the sun energy: MToon scales its shade by the light, so one energy
  cannot pass both lanes.
- Planted: lit 19.95, shade 12.56: both miss, as they must.

## Resume

1. Run `chart.py` with the shade correction it now scans (`shadek`: MToon's
   shade colour scaled in linear light, 0.5 to 1.0 at the best energy); the
   chart scene had a parse error (a variable named `k` twice), fixed but not
   rerun.
2. If a `shadek` passes the shade lane with lit still passing, it is the
   client's rig rule (sun 1.55, every MToon `_ShadeColor` scaled by it); put both
   in `client/main.gd` and record the run here.
3. Only then resume the fishing port (branch `port/fishing`), whose fight
   simulation parity is open: 7 of 40 random cases were identical to `sim.js`
   to the last digit; the rest matched outcome, ticks and the RNG state but not
   every printed digit (possibly Godot's `String.num` rounding; compare raw
   doubles before trusting it).
