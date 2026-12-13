# Client look: a tilt-shift diorama

Target: make the Godot client (`client/`) read like the miniature village in
[KanaWorks_AI's Claude Opus 5.5 x Godot
clip](https://vxtwitter.com/KanaWorks_AI/status/2107826840035635328): the world
as a model on a wooden tray, seen from a fixed tilt, sharp in a band through the
middle and blurred near and far.

## What the reference does

- A tray on a table: the playable area sits in a dark wooden frame on a darker
  table; nothing beyond the tray.
- Warm, low lamplight with soft, deep shadows; no sky in view.
- Tilt-shift depth of field: a sharp horizontal band, strong blur above and
  below it.
- Small, dense set dressing: tiled paddies, earth paths, a river with red arched
  bridges, thatched and tiled houses, pines, cherry blossom, vegetable rows.

## Where the client is now (main f269462)

`main.gd` builds one flat 10,000-unit plane textured from
`data/tidepool_terrain.txt` (400 x 400 cells, nearest filtering: sand, shallows,
bay, offshore), under a light blue background and fog, one sun at -55 degrees,
and a fixed camera 175 up and 195 back at -42 degrees, FOV 30. Figures are
Godette VRM with MToon.

## Plan

1. A preview script that subclasses `main.gd`, builds the world from the terrain
   file without a server, places a few figures, renders and saves a PNG, so
   every step has a before and after image.
2. Light and colour: a warm low sun, warm ambient, a dark background in place of
   the sky, a vignette.
3. The tray: a wooden frame around the map and a table under it, both cheap
   meshes.
4. Tilt-shift: the Compatibility renderer (needed for the web export) has no
   camera depth of field, so a full-screen canvas shader blurs by screen height
   around a focus band.
5. Terrain palette toward the reference (land as grass and fields, water
   darker), still from the same bitmask.

Each step is a commit with its preview image; gameplay, input and the wire
protocol stay as they are.

## Open questions

- Fishing village (Tidepool's sea) in this style, or the world itself turned
  into fields and houses?
- How much set dressing the "just enough 3D" rule allows from the fixed camera
  range.
