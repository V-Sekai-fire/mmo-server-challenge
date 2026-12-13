# The colour checker for Garrison's client (toon-to-pbr-chart skill; adapted
# from interactor-garment-dress's spike-6011 chart.gd): the 24 ColorChecker
# Classic patches (chart/colorchecker2005.csv), each a 4 x 4 sRGB texture as
# MToon's _MainTex and _ShadeTexture (godot-vrm's mtoon.gdshader), drawn under
# the client's rig (one white sun, no ambient, linear tonemap) on the
# Compatibility renderer the browser uses, read back, and scored in CIEDE2000
# against the patch (lit, sun in front) and the patch times the shade colour in
# linear light (shade, sun behind), by tools/web/chart.py from screenshots.
# Pass: mean at most 2 in both lanes; the planted lanes (textures holding
# linear values) must miss.
# Runs in the web build (WebGL 2): tools/web/export.sh <out> res://chart/chart.tscn,
# then open it in a browser; results go to the console.
extends Node

const SHADE := [200, 180, 210] # the shade colour under test, sRGB, as the garment chart
const W := 600
const H := 400

var patches := []
var light: DirectionalLight3D
var mats := []
var tex_srgb := []
var tex_planted := []

func _ready() -> void:
	var root := get_tree().root
	root.msaa_3d = Viewport.MSAA_DISABLED
	root.screen_space_aa = Viewport.SCREEN_SPACE_AA_DISABLED
	root.use_debanding = false
	patches = preload("res://chart/patches.gd").PATCHES.duplicate(true)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color(0.35, 0.35, 0.35)
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_DISABLED
	env.environment.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
	env.environment.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	add_child(env)
	var cam := Camera3D.new()
	cam.projection = Camera3D.PROJECTION_ORTHOGONAL
	cam.size = 4.0
	cam.position = Vector3(0, 0, 5)
	add_child(cam)
	light = DirectionalLight3D.new()
	light.shadow_enabled = false
	add_child(light)
	var shader: Shader = load("res://addons/Godot-MToon-Shader/mtoon.gdshader")
	var shade := Color8(SHADE[0], SHADE[1], SHADE[2])
	for i in patches.size():
		var s: Array = patches[i].srgb
		var img := Image.create(4, 4, false, Image.FORMAT_RGB8)
		img.fill(Color8(s[0], s[1], s[2]))
		tex_srgb.append(ImageTexture.create_from_image(img))
		var lin := Image.create(4, 4, false, Image.FORMAT_RGB8) # planted: linear values where sRGB is read
		lin.fill(Color(to_lin(s[0] / 255.0), to_lin(s[1] / 255.0), to_lin(s[2] / 255.0)))
		tex_planted.append(ImageTexture.create_from_image(lin))
		var m := ShaderMaterial.new()
		m.shader = shader
		m.set_shader_parameter("_Color", Color.WHITE)
		m.set_shader_parameter("_ShadeColor", shade) # read as sRGB (source_color): the skill's linear_to_srgb rule
		var q := MeshInstance3D.new()
		q.mesh = QuadMesh.new()
		q.mesh.size = Vector2(1, 1)
		q.material_override = m
		q.position = Vector3((i % 6) - 2.5, 1.5 - (i / 6), 0)
		add_child(q)
		mats.append(m)
	run.call_deferred()

## One configuration a page load, from the URL: ?front=1&planted=0&energy=1.2
## (the browser harness, tools/web/chart.py, screenshots and scores it: reading
## the frame back inside the single-threaded web build crashes the engine).
func run() -> void:
	var q := {"front": "1", "planted": "0", "energy": "1.2", "shadek": "1"}
	if OS.has_feature("web"):
		var search := str(JavaScriptBridge.eval("location.search"))
		for kv in search.trim_prefix("?").split("&", false):
			var pr := kv.split("=")
			if pr.size() == 2: q[pr[0]] = pr[1]
	var front: bool = q.front == "1"
	var planted: bool = q.planted == "1"
	light.rotation = Vector3.ZERO if front else Vector3(0, PI, 0) # the light shines along its -Z
	light.light_energy = float(q.energy)
	# the rig's shade correction: MToon's shade colour scaled in linear light
	var shk := float(q.shadek)
	var sh := Color(to_lin(SHADE[0] / 255.0) * shk, to_lin(SHADE[1] / 255.0) * shk, to_lin(SHADE[2] / 255.0) * shk).linear_to_srgb()
	for i in mats.size():
		mats[i].set_shader_parameter("_ShadeColor", sh)
		var t = tex_planted[i] if planted else tex_srgb[i]
		mats[i].set_shader_parameter("_MainTex", t)
		mats[i].set_shader_parameter("_ShadeTexture", t)
	for k in 10:
		await get_tree().process_frame
	print("CHART_READY front=%s planted=%s energy=%s shadek=%s" % [q.front, q.planted, q.energy, q.shadek])

static func to_lin(c: float) -> float:
	return c / 12.92 if c <= 0.04045 else pow((c + 0.055) / 1.055, 2.4)

