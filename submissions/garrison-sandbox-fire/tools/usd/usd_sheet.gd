## Renders OpenUSD models through the USD guest, with a ColorChecker in every
## frame, and scores the chart. No Python: usd.elf opens each model (its .usda
## and the .usdz packages it references) with OpenUSD, Godot rebuilds the meshes
## and textures and draws them with the Compatibility renderer (Godot's WebGL2
## path).
##   godot --path tools/usd --rendering-method gl_compatibility -s usd_sheet.gd -- \
##     <pack dir> <out dir> res://usd.elf [views]
## Views come from Pixal3D's sphere_hammersley_sequence (TencentARC/Pixal3D,
## data_toolkit/utils.py, Apache-2.0) with a fixed offset (0, 0), default 8.
## Writes <out>/<model>_v<k>.png (384 x 256: the model left, the chart right)
## and prints one JSON line a model with its worst chart CIEDE2000 mean and
## max over its views. The first model's first view is also drawn with the
## Filmic tonemapper, the planted lane, which must miss.
extends SceneTree

const W := 384
const H := 256
const CW := 128
var sb: Object
var vp: SubViewport
var patches := []  # [name, Lab D50, sRGB 0..255]


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var a := OS.get_cmdline_user_args()
	sb = ClassDB.instantiate("Sandbox")
	sb.memory_max = 2048
	sb.allocations_max = 8000000
	sb.references_max = 16384
	sb.execution_timeout = 600000
	sb.program = load(a[2])
	root.add_child(sb)
	sb.vmcall("usd_init")
	for line in FileAccess.get_file_as_string("res://colorchecker2005.csv").split("\n").slice(1):
		var f := line.split(",")
		if f.size() >= 8:
			patches.append([f[1], Vector3(float(f[2]), float(f[3]), float(f[4])), Color8(int(f[5]), int(f[6]), int(f[7]))])
	vp = SubViewport.new()
	vp.size = Vector2i(W, H)
	vp.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(vp)
	DirAccess.make_dir_recursive_absolute(a[1])
	var models := PackedStringArray()
	for d in DirAccess.get_directories_at(a[0]):
		if FileAccess.file_exists(a[0].path_join(d).path_join(d + ".usda")):
			models.append(d)
	models.sort()
	var views: int = int(a[3]) if a.size() > 3 else 8
	var first := true
	for m in models:
		var r := await _model(a[0].path_join(m), m, a[1], views, first)
		first = false
		print(JSON.stringify(r))
	quit()


## Pixal3D's low-discrepancy view sequence, as in its data_toolkit/utils.py.
const PRIMES := [2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53]


static func _radical_inverse(base: int, n: int) -> float:
	var val := 0.0
	var inv_base := 1.0 / base
	var inv_base_n := inv_base
	while n > 0:
		var digit := n % base
		val += digit * inv_base_n
		n /= base
		inv_base_n *= inv_base
	return val


## Returns [yaw (phi), pitch (theta)] in radians, Z up as in Pixal3D.
static func _sphere_hammersley_sequence(n: int, num_samples: int, offset := Vector2.ZERO) -> Array:
	var u := float(n) / num_samples
	var v := _radical_inverse(PRIMES[0], n)
	u += offset.x / num_samples
	v += offset.y
	u = 2 * u if u < 0.25 else 2.0 / 3.0 * u + 1.0 / 3.0
	var theta := acos(1 - 2 * u) - PI / 2
	var phi := v * 2 * PI
	return [phi, theta]


func _model(dir: String, model: String, out: String, views: int, plant: bool) -> Dictionary:
	sb.vmcall("usd_asset_clear")
	sb.vmcall("usd_asset", model + ".usda", FileAccess.get_file_as_bytes(dir.path_join(model + ".usda")))
	for f in DirAccess.get_files_at(dir.path_join("meshes")):
		sb.vmcall("usd_asset", "meshes/" + f, FileAccess.get_file_as_bytes(dir.path_join("meshes").path_join(f)))
	sb.vmcall("usd_open_asset", model + ".usda")
	var holder := Node3D.new()
	var n: int = sb.vmcall("usd_mesh_count")
	var mats := {}
	for i in n:
		var info: Dictionary = sb.vmcall("usd_mesh_info", i)
		var pts: PackedFloat32Array = sb.vmcall("usd_mesh_points", i)
		var nrm: PackedFloat32Array = sb.vmcall("usd_mesh_normals", i)
		var st: PackedFloat32Array = sb.vmcall("usd_mesh_uvs", i)
		var idx: PackedInt32Array = sb.vmcall("usd_mesh_indices", i)
		var xf: PackedFloat32Array = sb.vmcall("usd_mesh_transform", i)
		var arr := []
		arr.resize(Mesh.ARRAY_MAX)
		var v := PackedVector3Array()
		for k in pts.size() / 3:
			v.append(Vector3(pts[3 * k], pts[3 * k + 1], pts[3 * k + 2]))
		arr[Mesh.ARRAY_VERTEX] = v
		if nrm.size() == pts.size():
			var nn := PackedVector3Array()
			for k in nrm.size() / 3:
				nn.append(Vector3(nrm[3 * k], nrm[3 * k + 1], nrm[3 * k + 2]))
			arr[Mesh.ARRAY_NORMAL] = nn
		if st.size() == v.size() * 2:
			var uv := PackedVector2Array()
			for k in st.size() / 2:
				uv.append(Vector2(st[2 * k], 1.0 - st[2 * k + 1]))  # USD st origin bottom-left
			arr[Mesh.ARRAY_TEX_UV] = uv
		var gi := PackedInt32Array()
		for t in idx.size() / 3:
			gi.append_array([idx[3 * t], idx[3 * t + 2], idx[3 * t + 1]])  # USD counter-clockwise to Godot clockwise
		arr[Mesh.ARRAY_INDEX] = gi
		var am := ArrayMesh.new()
		am.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
		var mi := MeshInstance3D.new()
		mi.mesh = am
		mi.transform = Transform3D(Basis(Vector3(xf[0], xf[1], xf[2]), Vector3(xf[4], xf[5], xf[6]), Vector3(xf[8], xf[9], xf[10])), Vector3(xf[12], xf[13], xf[14]))
		var mid: int = int(info.get("material", -1))
		if not mats.has(mid):
			mats[mid] = _material(mid)
		mi.material_override = mats[mid]
		holder.add_child(mi)
	sb.vmcall("usd_close")
	var worst_mean := 0.0
	var worst_max := 0.0
	var res := {"model": model, "meshes": n, "views": views}
	for k in views:
		var yp := _sphere_hammersley_sequence(k, views)
		var img: Image = await _shot(holder, false, yp[0], yp[1])
		img.save_png(out.path_join("%s_v%d.png" % [model, k]))
		var s := _score(img)
		worst_mean = maxf(worst_mean, s[0])
		worst_max = maxf(worst_max, s[1])
		if plant and k == 0:
			var pimg: Image = await _shot(holder, true, yp[0], yp[1])
			res["planted_filmic"] = snappedf(_score(pimg)[0], 0.001)
	holder.free()
	res["chart_mean"] = snappedf(worst_mean, 0.001)
	res["chart_max"] = snappedf(worst_max, 0.001)
	return res


func _material(mid: int) -> Material:
	var m := StandardMaterial3D.new()
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	if mid < 0:
		return m
	var d: Dictionary = sb.vmcall("usd_material", mid)
	var c: PackedFloat32Array = d.get("diffuse", PackedFloat32Array([0.8, 0.8, 0.8]))
	var bytes: PackedByteArray = d.get("diffuse_bytes", PackedByteArray())
	if not bytes.is_empty():
		var im := Image.new()
		if im.load_png_from_buffer(bytes) == OK:
			m.albedo_texture = ImageTexture.create_from_image(im)
	else:
		m.albedo_color = Color(c[0], c[1], c[2])
	m.roughness = float(d.get("roughness", 1.0))
	return m


var chart_px := []  # patch centres in pixels


func _shot(node: Node3D, planted: bool, yaw: float, pitch: float) -> Image:
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color(0.35, 0.35, 0.38)
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color(0.5, 0.5, 0.55)
	env.environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC if planted else Environment.TONE_MAPPER_LINEAR
	vp.add_child(env)
	vp.add_child(node)
	var sun := DirectionalLight3D.new()
	var box := AABB()
	var first := true
	for mi in node.get_children():
		var bb: AABB = mi.transform * mi.get_aabb()
		box = bb if first else box.merge(bb)
		first = false
	var cam := Camera3D.new()
	cam.keep_aspect = Camera3D.KEEP_HEIGHT
	cam.fov = 35
	var c := box.get_center()
	var r := maxf(box.size.length() * 0.5, 1e-4)
	cam.near = r * 0.01
	cam.far = r * 50
	# The model in the left 256 px: shift the frame right by half the chart strip.
	cam.h_offset = 0.0
	vp.add_child(cam)
	# Pixal3D's camera direction (cos yaw cos pitch, sin yaw cos pitch, sin pitch), Z up, turned to Godot's Y up.
	var dir := Vector3(cos(yaw) * cos(pitch), sin(pitch), -sin(yaw) * cos(pitch))
	var up := Vector3.UP if absf(dir.dot(Vector3.UP)) < 0.99 else Vector3.BACK
	cam.look_at_from_position(c + dir * r / sin(deg_to_rad(17.5)), c, up)
	# The sun keeps one place relative to the camera, so every view is lit alike.
	sun.basis = cam.global_transform.basis * Basis.from_euler(Vector3(deg_to_rad(-35), deg_to_rad(30), 0))
	vp.add_child(sun)
	var right := cam.global_transform.basis.x
	var half_w_world := (r / sin(deg_to_rad(17.5))) * tan(deg_to_rad(17.5)) * float(W) / H
	cam.global_position += right * half_w_world * (float(CW) / W)
	# The chart: an unlit sRGB quad filling the right CW px, placed with project_position.
	var d := cam.near * 4
	var top := (H - CW * 4.0 / 6.0) / 2.0
	var p00 := cam.project_position(Vector2(W - CW, top), d)
	var p10 := cam.project_position(Vector2(W, top), d)
	var p01 := cam.project_position(Vector2(W - CW, top + CW * 4.0 / 6.0), d)
	var chart := MeshInstance3D.new()
	var q := ArrayMesh.new()
	var arr := []
	arr.resize(Mesh.ARRAY_MAX)
	var p11 := p10 + (p01 - p00)
	arr[Mesh.ARRAY_VERTEX] = PackedVector3Array([p00, p10, p11, p00, p11, p01])
	arr[Mesh.ARRAY_TEX_UV] = PackedVector2Array([Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 0), Vector2(1, 1), Vector2(0, 1)])
	q.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
	chart.mesh = q
	var cm := StandardMaterial3D.new()
	cm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	cm.cull_mode = BaseMaterial3D.CULL_DISABLED
	cm.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	cm.albedo_texture = _chart_texture()
	chart.material_override = cm
	vp.add_child(chart)
	# Sample where Godot projects each patch centre, not where it was meant to go.
	chart_px.clear()
	for k in 24:
		var u := (k % 6 + 0.5) / 6.0
		var w := (k / 6 + 0.5) / 4.0
		var pc := p00 + (p10 - p00) * u + (p01 - p00) * w
		var sp := cam.unproject_position(pc)
		chart_px.append(Vector2i(clampi(int(sp.x), 0, W - 1), clampi(int(sp.y), 0, H - 1)))
	if OS.has_environment("SHEET_DEBUG"):
		print("corners ", cam.unproject_position(p00), " ", cam.unproject_position(p10), " ", cam.unproject_position(p01), " vp ", vp.size, " cam vp ", cam.get_viewport().get_visible_rect())
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	var img := vp.get_texture().get_image()
	img.convert(Image.FORMAT_RGBA8)
	for n in [env, sun, cam, chart]:
		vp.remove_child(n)
		n.free()
	vp.remove_child(node)
	return img


func _chart_texture() -> Texture2D:
	var im := Image.create(96, 64, false, Image.FORMAT_RGB8)
	for y in 64:
		for x in 96:
			im.set_pixel(x, y, patches[(y / 16) * 6 + x / 16][2])
	return ImageTexture.create_from_image(im)


func _score(img: Image) -> Array:
	var total := 0.0
	var mx := 0.0
	for k in 24:
		var c := img.get_pixelv(chart_px[k])
		var de := _de2000(patches[k][1], _lab(c))
		total += de
		mx = maxf(mx, de)
	return [total / 24.0, mx]


func _lab(c: Color) -> Vector3:
	var lin := func(v: float) -> float: return v / 12.92 if v <= 0.04045 else pow((v + 0.055) / 1.055, 2.4)
	var r: float = lin.call(c.r)
	var g: float = lin.call(c.g)
	var b: float = lin.call(c.b)
	var X := 0.4124564 * r + 0.3575761 * g + 0.1804375 * b
	var Y := 0.2126729 * r + 0.7151522 * g + 0.072175 * b
	var Z := 0.0193339 * r + 0.119192 * g + 0.9503041 * b
	var x := 1.0478112 * X + 0.0228866 * Y - 0.050127 * Z
	var y := 0.0295424 * X + 0.9904844 * Y - 0.0170491 * Z
	var z := -0.0092345 * X + 0.0150436 * Y + 0.7521316 * Z
	var f := func(t: float) -> float: return pow(t, 1.0 / 3.0) if t > 216.0 / 24389.0 else (24389.0 / 27.0 * t + 16.0) / 116.0
	var fx: float = f.call(x / 0.96422)
	var fy: float = f.call(y)
	var fz: float = f.call(z / 0.82521)
	return Vector3(116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz))


## CIEDE2000 (Sharma, Wu, Dalal 2005), kL = kC = kH = 1.
func _de2000(l1: Vector3, l2: Vector3) -> float:
	var C1 := Vector2(l1.y, l1.z).length()
	var C2 := Vector2(l2.y, l2.z).length()
	var Cb := (C1 + C2) / 2.0
	var G := 0.5 * (1.0 - sqrt(pow(Cb, 7) / (pow(Cb, 7) + pow(25.0, 7))))
	var ap1 := (1.0 + G) * l1.y
	var ap2 := (1.0 + G) * l2.y
	var Cp1 := Vector2(ap1, l1.z).length()
	var Cp2 := Vector2(ap2, l2.z).length()
	var hp1 := 0.0 if (ap1 == 0 and l1.z == 0) else fposmod(rad_to_deg(atan2(l1.z, ap1)), 360.0)
	var hp2 := 0.0 if (ap2 == 0 and l2.z == 0) else fposmod(rad_to_deg(atan2(l2.z, ap2)), 360.0)
	var dL := l2.x - l1.x
	var dC := Cp2 - Cp1
	var dh := 0.0
	if Cp1 * Cp2 != 0:
		dh = hp2 - hp1
		if dh > 180:
			dh -= 360
		elif dh < -180:
			dh += 360
	var dH := 2.0 * sqrt(Cp1 * Cp2) * sin(deg_to_rad(dh / 2.0))
	var Lb := (l1.x + l2.x) / 2.0
	var Cbp := (Cp1 + Cp2) / 2.0
	var hb := hp1 + hp2
	if Cp1 * Cp2 != 0:
		if absf(hp1 - hp2) <= 180:
			hb /= 2.0
		else:
			hb = (hb + 360.0) / 2.0 if hb < 360 else (hb - 360.0) / 2.0
	var T := 1 - 0.17 * cos(deg_to_rad(hb - 30)) + 0.24 * cos(deg_to_rad(2 * hb)) + 0.32 * cos(deg_to_rad(3 * hb + 6)) - 0.2 * cos(deg_to_rad(4 * hb - 63))
	var dT := 30 * exp(-pow((hb - 275) / 25.0, 2))
	var Rc := 2 * sqrt(pow(Cbp, 7) / (pow(Cbp, 7) + pow(25.0, 7)))
	var Sl := 1 + 0.015 * pow(Lb - 50, 2) / sqrt(20 + pow(Lb - 50, 2))
	var Sc := 1 + 0.045 * Cbp
	var Sh := 1 + 0.015 * Cbp * T
	var Rt := -sin(deg_to_rad(2 * dT)) * Rc
	return sqrt(pow(dL / Sl, 2) + pow(dC / Sc, 2) + pow(dH / Sh, 2) + Rt * (dC / Sc) * (dH / Sh))
