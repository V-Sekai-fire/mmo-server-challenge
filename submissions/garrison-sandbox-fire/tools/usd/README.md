# FBX to OpenUSD with the USD guest (Godot)

`fbx_to_usd.gd` converts FBX files to OpenUSD. It runs in Godot, and the USD
is written by the USD guest (`usd.elf`, V-Sekai-fire/interactor-usd-guest)
in Godot's Sandbox; no Python touches the USD. It is a bake tool, outside
`web/` and the server.

- The FBX import keeps geometric pivots as helper nodes
  (`FBXState.allow_geometry_helper_nodes`).
- Each mesh surface becomes a package, `meshes/<name>.usdz`, written by
  `usd_write_mesh`. It holds the points, `st` with USD's bottom-left origin,
  the normals and a UsdPreviewSurface. With an atlas, the material's diffuse
  texture is the atlas, stored in the package. The author, licence and their
  URLs go into `customLayerData`.
- Each model gets `<model>.usda`: one Xform a Godot node with its local
  transform (`matrix4d xformOp:transform`), referencing the packages at the
  mesh nodes. Front faces are turned from Godot's clockwise order to USD's
  `rightHanded` order.
- `<out>/<pack>.usda` references every model of a pack in a row.

Every model is read back through the guest: its files are streamed in with
`usd_asset`, the root layer is opened with `usd_open_asset`, and each mesh
Godot imported must appear with the same point and triangle counts at the
same world transform. A model that does not is reported with `"ok": false`.

## Run

`usd.elf` is a double-precision guest, so it needs a double-precision Godot
editor with the Sandbox module, for example the gitassembly build with
`scons platform=linuxbsd target=editor precision=double`. Take `usd.elf` from
the interactor-usd-guest release `v20261117-double.1` and put it beside the
script (it is not committed).

```sh
G=godot.linuxbsd.editor.double.x86_64
$G --headless --path tools/usd -s fbx_to_usd.gd -- \
  <in.fbx|dir> <out dir> res://usd.elf [atlas.png] [pack name]
```

Set `USD_PLANTED_NO_XFORM=1` for the planted lane: the transforms are left
out, so every model whose transforms are not all identity must fail its
read-back.

## Measured

On the desk with the double-precision Godot 4.8.beta (e630b680) and the
26 November `usd.elf`, run at `nice 19`:

- Minions Art's ten free packs: 266 FBX models (620 mesh packages) in about
  3 minutes; 266 of 266 read back with matching meshes, sizes and world
  transforms.
- Planted lane on the dungeon pack: 9 of 50 models fail, the ones whose
  pivots give transforms that are not identity; the other 41 have only
  identity transforms and pass, as they should.

## Look at it: `usd_sheet.gd`

`usd_sheet.gd` renders every model of a pack through the guest, with no
Python: `usd.elf` opens the model's `.usda` and its packages with OpenUSD,
and Godot rebuilds the meshes, UVs, normals, transforms and the textures
stored in the packages. The renderer is the Compatibility one, the path of
Godot's WebGL2 export. Each frame (384 x 256) holds the model on the left and
the 24 ColorChecker Classic patches (`colorchecker2005.csv`) on the right as
an unlit sRGB quad. Each patch centre is sampled where Godot projects it and
scored with CIEDE2000 against the patch's Lab D50 value. The first model of a
pack is drawn again with the Filmic tonemapper: that is the planted lane,
and it must miss.

The views come from Pixal3D's `sphere_hammersley_sequence`
(TencentARC/Pixal3D, `data_toolkit/utils.py`, Apache-2.0), 8 a model by
default, with the offset fixed at (0, 0) so a run repeats. Pixal3D's camera
direction (cos yaw cos pitch, sin yaw cos pitch, sin pitch) is Z up and is
turned to Godot's Y up. View 0 looks straight up from below (pitch -90), so
its up vector is swapped for one not parallel to the ray. The sun keeps one
place relative to the camera, so every view is lit alike.

```sh
$G --path tools/usd --rendering-method gl_compatibility -s usd_sheet.gd -- \
  <pack dir> <out dir> res://usd.elf [views]
```

Measured on all ten packs with 8 views: 266 models, 620 meshes and 2,128
frames drawn, none empty. Every frame's chart has a mean of 0.356 and a
maximum of 2.891, which is cyan, a patch outside sRGB. The planted Filmic
lane gives a mean of 8.76.
The output also matched Blender's USD importer by eye.

Not measured: a USD reader built on another implementation than OpenUSD.
