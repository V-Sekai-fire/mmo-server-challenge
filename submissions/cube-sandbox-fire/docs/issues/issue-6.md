# Issue #6: [client] Godot web double-precision + desktop + WebXR (stock template)


## Client (Godot web double-precision + desktop + WebXR)

The client is the stock **Godot 4.8-rc3 web template, precision=double**
(WebGL2, nothreads). It speaks the frozen-core UDP through the challenge
bridge (WebSocket /ws -> UDP -> our server).

### Desktop (P95, browser, no headset)
- WASD to walk; mouse to click cells.
- At the Port cell: a HUD shows the Port's USE roll + the five role options.
- At a Remnant probe cell: right-click cleanses (a USE roll).
- Click a cell to rally your folk (COMMAND).
- The character editor is a small panel: pick head/torso/limbs/accessory, hair
  style, colour, pose; live preview (USDZ -> glTF 2.1 + Godot skin); Save commits
  the character JSON to FDB (the codec).

### WebXR (required, headset browser / Steam Frame)
- immersive-vr session, local-floor reference space.
- Left grip = rally (COMMAND); right grip = forge/cleanse (USE).
- A single controller moves the Countess; the folk follow.

### Range (double precision)
Global positions are int64 micrometres; the client renders at f64 (double
precision) on the Godot double template, so hair-to-solar-system range is exact.
No 3x-fp32 hack. The frozen-core world (10,000 units) uses the frozen-core fp32
wire (bots compute in fp32); double precision widens the client render range and
the codec asset range. Reuse the existing Godot animation math (do not replace it).

### Build
godot-web-template-nothreads (4.8-rc3, **precision=double**) exported to HTML5.
No threads (web template constraint). The bridge proxies WS <-> UDP for the core +
our 0xA0+ extensions.

### Gate
Runs on a WebGL2 browser (Chrome/Edge/Firefox/Safari). Desktop drag + WebXR both
work from the same GDScript (only the input source differs). The character codec
renders identically (glTF 2.1 from FDB). The world renders (terrain tiles + folk
+ the Port). The bridge round-trip works (WS message in -> UDP frame out -> our
core frames back).
