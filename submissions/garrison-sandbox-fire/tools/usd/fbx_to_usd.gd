## Converts FBX files to OpenUSD with the USD guest (usd.elf, interactor-usd-guest)
## running in Godot's Sandbox. Needs a double-precision Godot with the Sandbox
## module, because usd.elf is a double-precision guest.
##   godot --headless --path tools/usd -s fbx_to_usd.gd -- <in.fbx|dir> <out dir> <usd.elf> [atlas.png] [pack name]
##
## The FBX import keeps geometric pivots as helper nodes
## (FBXState.allow_geometry_helper_nodes). For each model, <out>/<model>/ gets
##  - meshes/<prim>.usdz: one package a mesh surface, written by usd_write_mesh
##    (points, st, normals, a UsdPreviewSurface with the atlas, credit and
##    licence in customLayerData);
##  - <model>.usda: the node tree with each node's transform, referencing the
##    packages at the mesh nodes.
## <out>/<pack>.usda references every model in a row. Each model is read back
## through the guest (usd_asset, usd_open_asset) and its mesh count, point
## and triangle counts and world transforms are compared with Godot's.
extends SceneTree

const CREDIT := "author=Minions Art\nauthor_url=https://www.patreon.com/minionsart\nlicense=CC-BY-4.0\nlicense_url=https://creativecommons.org/licenses/by/4.0/\n"
var sb: Object
var atlas_name := ""
var atlas_bytes := PackedByteArray()


func _initialize() -> void:
	var a := OS.get_cmdline_user_args()
	if a.size() < 3:
		printerr("usage: -- <in.fbx|dir> <out dir> <usd.elf> [atlas.png] [pack name]")
		quit(2)
		return
	sb = ClassDB.instantiate("Sandbox")
	sb.memory_max = 2048
	sb.allocations_max = 8000000
	sb.references_max = 16384
	sb.execution_timeout = 600000
	sb.program = load(a[2])
	root.add_child(sb)
	if not sb.has_function("usd_write_mesh"):
		printerr("usd.elf did not load (precision?)")
		quit(2)
		return
	sb.vmcall("usd_init")
	if a.size() > 3 and a[3] != "":
		atlas_name = "textures/" + a[3].get_file()
		atlas_bytes = FileAccess.get_file_as_bytes(a[3])
	var pack: String = a[4] if a.size() > 4 else a[0].get_file().get_basename()
	var files: PackedStringArray = [a[0]] if a[0].to_lower().ends_with(".fbx") else _find_fbx(a[0])
	files.sort()
	DirAccess.make_dir_recursive_absolute(a[1])
	var bad := 0
	var models := []
	for f in files:
		var r := _convert(f, a[1])
		print(JSON.stringify(r))
		if not r.get("ok", false):
			bad += 1
		else:
			models.append(r)
	_write_pack(a[1], pack, models)
	print(JSON.stringify({"pack": pack, "models": files.size(), "failed": bad}))
	quit(1 if bad else 0)


func _convert(path: String, out_root: String) -> Dictionary:
	var model := _ident(path.get_file().get_basename())
	var st := FBXState.new()
	st.allow_geometry_helper_nodes = true
	var doc := FBXDocument.new()
	if doc.append_from_file(path, st) != OK:
		return {"model": model, "ok": false, "error": "import"}
	var scene := doc.generate_scene(st) as Node3D
	var dir := out_root.path_join(model)
	DirAccess.make_dir_recursive_absolute(dir.path_join("meshes"))
	var expect := []  # [prim path, points, triangles, world transform]
	var files := {}  # relative path -> bytes, for the read-back
	var body := _node_usda(scene, model, dir, "/" + model, expect, files, 1, true, Transform3D.IDENTITY)
	var usda := '#usda 1.0\n(\n    defaultPrim = "%s"\n    metersPerUnit = 1\n    upAxis = "Y"\n    doc = "Minions Art (https://www.patreon.com/minionsart), CC BY 4.0; converted from FBX by tools/usd/fbx_to_usd.gd"\n)\n\n%s' % [model, body]
	var f := FileAccess.open(dir.path_join(model + ".usda"), FileAccess.WRITE)
	f.store_string(usda)
	f.close()
	files[model + ".usda"] = usda.to_utf8_buffer()
	var check := _read_back(model, files, expect)
	scene.free()
	if expect.is_empty():
		return {"model": model, "ok": false, "error": "no mesh"}
	check["model"] = model
	check["dir"] = dir
	return check


## One prim a node: an Xform with the node's local transform; a mesh node also
## references its surface packages.
## world is the parent prim's local-to-world transform.
func _node_usda(n: Node, name: String, dir: String, prim: String, expect: Array, files: Dictionary, depth: int, is_root: bool, world: Transform3D) -> String:
	var ind := "    ".repeat(depth - 1)
	var s := ind + 'def Xform "%s"\n%s{\n' % [name, ind]
	if not is_root and n is Node3D:
		var t: Transform3D = (n as Node3D).transform
		world = world * t
		# Planted lane (USD_PLANTED_NO_XFORM): leave the transforms out; the read-back must then fail on any model
		# whose transforms are not all identity.
		if not OS.has_environment("USD_PLANTED_NO_XFORM"):
			s += ind + "    matrix4d xformOp:transform = %s\n" % _matrix(t)
			s += ind + '    uniform token[] xformOpOrder = ["xformOp:transform"]\n'
	if n is MeshInstance3D and (n as MeshInstance3D).mesh:
		var mesh: Mesh = (n as MeshInstance3D).mesh
		for si in mesh.get_surface_count():
			var mname := _ident("%s_%d" % [n.name, si])
			while files.has("meshes/%s.usdz" % mname):
				mname += "_"
			var r := _write_surface(n as MeshInstance3D, si, mname, dir)
			if r.is_empty():
				continue
			files["meshes/%s.usdz" % mname] = r["bytes"]
			s += ind + '    def "Surface%d" (\n%s        prepend references = @./meshes/%s.usdz@\n%s    )\n%s    {\n%s    }\n' % [si, ind, mname, ind, ind, ind]
			expect.append([r["points"], r["triangles"], world])
	var used := {}
	for c in n.get_children():
		var cn := _ident(String(c.name))
		while used.has(cn):
			cn += "_"
		used[cn] = true
		s += "\n" + _node_usda(c, cn, dir, prim + "/" + cn, expect, files, depth + 1, false, world)
	return s + ind + "}\n"


func _write_surface(mi: MeshInstance3D, si: int, mname: String, dir: String) -> Dictionary:
	var arr := mi.mesh.surface_get_arrays(si)
	var v: PackedVector3Array = arr[Mesh.ARRAY_VERTEX]
	if v.is_empty():
		return {}
	var idx: PackedInt32Array = arr[Mesh.ARRAY_INDEX] if arr[Mesh.ARRAY_INDEX] != null else PackedInt32Array()
	if idx.is_empty():
		idx.resize(v.size())
		for i in v.size():
			idx[i] = i
	var uv: PackedVector2Array = arr[Mesh.ARRAY_TEX_UV] if arr[Mesh.ARRAY_TEX_UV] != null else PackedVector2Array()
	var nrm: PackedVector3Array = arr[Mesh.ARRAY_NORMAL] if arr[Mesh.ARRAY_NORMAL] != null else PackedVector3Array()
	var floats := PackedFloat32Array()
	for p in v:
		floats.append_array([p.x, p.y, p.z])
	for t in uv:
		floats.append_array([t.x, 1.0 - t.y])  # USD st: bottom-left origin
	for q in nrm:
		floats.append_array([q.x, q.y, q.z])
	var nf := idx.size() / 3
	var ints := PackedInt32Array()
	ints.resize(nf)
	ints.fill(3)
	for t in nf:
		# Godot's front faces wind clockwise; USD's rightHanded counter-clockwise.
		ints.append_array([idx[3 * t], idx[3 * t + 2], idx[3 * t + 1]])
	var mat := mi.get_active_material(si)
	var mat_name := _ident(mat.resource_name if mat and mat.resource_name != "" else "Atlas")
	var h := "%s\nnp=%d\nnuv=%d\nnnormals=%d\nnrest=0\nnf=%d\nni=%d\nnlabel=0\nmaterial=%s\nmat_roughness=1.0\nmat_metallic=0.0\n" % [mname, v.size(), uv.size() * 2, nrm.size() * 3, nf, nf * 3, mat_name]
	if atlas_name != "":
		sb.vmcall("usd_write_texture", atlas_name, atlas_bytes)
		h += "mat_diffuse_tex=%s\n" % atlas_name
	else:
		var c: Color = mat.albedo_color if mat is BaseMaterial3D else Color(0.8, 0.8, 0.8)
		h += "mat_diffuse=%f,%f,%f\n" % [c.r, c.g, c.b]
	h += CREDIT
	var z = sb.vmcall("usd_write_mesh", floats, ints, h, "")
	if typeof(z) != TYPE_PACKED_BYTE_ARRAY:
		printerr("write failed ", mname, ": ", str(z).left(200))
		return {}
	var f := FileAccess.open(dir.path_join("meshes/%s.usdz" % mname), FileAccess.WRITE)
	f.store_buffer(z)
	f.close()
	return {"bytes": z, "points": v.size(), "triangles": nf}


## Streams the model's files into the guest, opens the root layer, and compares
## what the guest reads with what Godot imported.
func _read_back(model: String, files: Dictionary, expect: Array) -> Dictionary:
	sb.vmcall("usd_asset_clear")
	for p in files:
		sb.vmcall("usd_asset", p, files[p])
	var opened = sb.vmcall("usd_open_asset", model + ".usda")
	var n: int = sb.vmcall("usd_mesh_count")
	var problems := []
	if n != expect.size():
		problems.append("meshes %d, expected %d (open: %s)" % [n, expect.size(), str(opened).left(120)])
	var got := []
	for i in n:
		var info: Dictionary = sb.vmcall("usd_mesh_info", i)
		var m: PackedFloat32Array = sb.vmcall("usd_mesh_transform", i)
		got.append([int(info.get("points", -1)), int(info.get("triangles", -1)), m, bool(info.get("has_uvs", false))])
	# Match each expected surface to an unused read-back mesh with the same sizes and world transform.
	var used := {}
	for e in expect:
		var hit := -1
		for i in got.size():
			if used.has(i) or got[i][0] != e[0] or got[i][1] != e[1]:
				continue
			if _same(got[i][2], e[2]):
				hit = i
				break
		if hit < 0:
			problems.append("no read-back mesh with %d points, %d triangles at the imported transform" % [e[0], e[1]])
		else:
			used[hit] = true
	sb.vmcall("usd_close")
	return {"ok": problems.is_empty(), "meshes": n, "problems": problems.slice(0, 3)}


## The guest's local-to-world matrix is row-major with row 3 the origin.
func _same(m: PackedFloat32Array, t: Transform3D) -> bool:
	if m.size() != 16:
		return false
	var want := [t.basis.x, t.basis.y, t.basis.z, t.origin]
	var scale := maxf(1.0, t.origin.length())
	for r in 4:
		for c in 3:
			if absf(m[4 * r + c] - want[r][c]) > 1e-4 * scale:
				return false
	return true


func _matrix(t: Transform3D) -> String:
	var rows := [t.basis.x, t.basis.y, t.basis.z, t.origin]
	var parts := []
	for r in 4:
		var w := 1.0 if r == 3 else 0.0
		parts.append("(%s, %s, %s, %s)" % [_num(rows[r].x), _num(rows[r].y), _num(rows[r].z), _num(w)])
	return "( %s )" % ", ".join(parts)


func _num(x: float) -> String:
	return str(x) if absf(x) > 1e-12 else "0"


func _write_pack(out: String, pack: String, models: Array) -> void:
	var p := _ident(pack)
	var s := '#usda 1.0\n(\n    defaultPrim = "%s"\n    metersPerUnit = 1\n    upAxis = "Y"\n    doc = "Minions Art (https://www.patreon.com/minionsart), CC BY 4.0"\n)\n\ndef Xform "%s"\n{\n' % [p, p]
	var x := 0.0
	for m in models:
		s += '    def "%s" (\n        prepend references = @./%s/%s.usda@\n    )\n    {\n        double3 xformOp:translate = (%s, 0, 0)\n        uniform token[] xformOpOrder = ["xformOp:translate"]\n    }\n' % [m["model"], m["model"], m["model"], _num(x)]
		x += 1.0
	var f := FileAccess.open(out.path_join(p + ".usda"), FileAccess.WRITE)
	f.store_string(s + "}\n")
	f.close()


func _ident(s: String) -> String:
	var o := ""
	for ch in s:
		o += ch if (ch >= "a" and ch <= "z") or (ch >= "A" and ch <= "Z") or (ch >= "0" and ch <= "9") or ch == "_" else "_"
	if o == "" or (o[0] >= "0" and o[0] <= "9"):
		o = "_" + o
	return o


func _find_fbx(dir: String) -> PackedStringArray:
	var out := PackedStringArray()
	for d in DirAccess.get_directories_at(dir):
		out.append_array(_find_fbx(dir.path_join(d)))
	for f in DirAccess.get_files_at(dir):
		if f.to_lower().ends_with(".fbx"):
			out.append(dir.path_join(f))
	return out
