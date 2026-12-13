extends Node3D
## Phase 1 of the port of Tidepool's browser client (web/app.js) to Godot 4.8:
## the core contract only (walk, see others, the hotspot, the crab trap, boats).
## Fishing (0xA0+ extensions) is phase 2. Core x, y map to Godot x, z.

const HELLO := 1
const MOVE := 2
const USE := 3
const LAYER := 4
const WELCOME := 0x81
const STATE := 0x82
const LEAVE := 0x83
const INFO := 0x84
const RESULT := 0x85
const HOTSPOT := 0x86
const TICK_END := 0x87
const REJECT := 0x88
const TRAP := ["a hermit crab", "a blue crab", "a stone crab", "a lobster", "a sunken coin purse", "a pirate's doubloon"]
const FIG_SCALE := 6.0

var net: Node
var host := "127.0.0.1:8097"
var figure: PackedScene
var cam: Camera3D
var hud: Label
var toast_text := ""
var toast_until := 0.0
var hot: MeshInstance3D

var my_id := 0
var my_tick := 0
var my_layer := 0
var me: Node3D
var me_target := Vector3.ZERO
var ents := {} # id -> {node, target, name}
var dir := Vector2.ZERO
var move_seq := 0
var use_seq := 0
var layer_seq := 0

func _ready() -> void:
	if OS.has_feature("web"):
		host = str(JavaScriptBridge.eval("location.host"))
	figure = load("res://assets/godette.vrm")
	_world()
	_load_map()
	me = _new_figure("you")
	net = Node.new()
	net.set_script(load("res://net.gd"))
	add_child(net)
	net.opened.connect(func(): var b = net.payload(); net.put_str(b, "Countess"); net.send(HELLO, b))
	net.closed.connect(func(): _toast("Lost the connection. Reload to rejoin.", 600.0))
	net.frame.connect(_on_frame)
	net.open("ws://%s/ws" % host)

func _world() -> void:
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color(0.62, 0.8, 0.95)
	env.environment.fog_enabled = true
	env.environment.fog_light_color = Color(0.62, 0.8, 0.95)
	env.environment.fog_density = 0.004
	add_child(env)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-55.0, 25.0, 0.0)
	add_child(sun)
	cam = Camera3D.new()
	cam.fov = 30.0
	cam.far = 2000.0
	cam.rotation_degrees = Vector3(-42.0, 0.0, 0.0)
	add_child(cam)
	hot = MeshInstance3D.new()
	var ring := TorusMesh.new()
	ring.inner_radius = 0.96
	ring.outer_radius = 1.0
	var hm := StandardMaterial3D.new()
	hm.albedo_color = Color(1.0, 0.55, 0.2)
	hm.emission_enabled = true
	hm.emission = Color(1.0, 0.45, 0.1)
	ring.material = hm
	hot.mesh = ring
	hot.visible = false
	add_child(hot)
	var layer := CanvasLayer.new()
	hud = Label.new()
	hud.position = Vector2(12, 8)
	hud.add_theme_color_override("font_color", Color.WHITE)
	hud.add_theme_color_override("font_outline_color", Color(0.05, 0.1, 0.2))
	hud.add_theme_constant_override("outline_size", 6)
	layer.add_child(hud)
	add_child(layer)

## The core terrain map, served by the bridge at /data: a 400 x 400 grid of
## 25-unit cells, each a hex bitmask of the layers allowed there.
func _load_map() -> void:
	var req := HTTPRequest.new()
	add_child(req)
	req.request_completed.connect(func(_res, code, _h, body):
		if code == 200: _build_ground(body.get_string_from_utf8()))
	req.request("http://%s/data/tidepool_terrain.txt" % host)

func _build_ground(text: String) -> void:
	var rows: Array[String] = []
	for line in text.split("\n"):
		if line.length() == 400: rows.append(line)
	var img := Image.create(400, 400, false, Image.FORMAT_RGB8)
	for y in rows.size():
		for x in 400:
			var m := ("0x" + rows[y][x]).hex_to_int()
			var c := Color(0.18, 0.2, 0.22)
			if m & 1: c = Color(0.86, 0.8, 0.6) # on foot: land
			elif m & 2: c = Color(0.45, 0.78, 0.82) # skiff: shallows
			elif m & 4: c = Color(0.25, 0.55, 0.75) # bay boat
			elif m & 8: c = Color(0.1, 0.3, 0.55) # offshore boat
			img.set_pixel(x, y, c)
	var tex := ImageTexture.create_from_image(img)
	var mat := StandardMaterial3D.new()
	mat.albedo_texture = tex
	mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	var plane := PlaneMesh.new()
	plane.size = Vector2(10000.0, 10000.0)
	plane.material = mat
	var ground := MeshInstance3D.new()
	ground.mesh = plane
	ground.position = Vector3(5000.0, 0.0, 5000.0)
	add_child(ground)

func _new_figure(label: String) -> Node3D:
	var n: Node3D = figure.instantiate()
	n.scale = Vector3.ONE * FIG_SCALE
	add_child(n)
	var l := Label3D.new()
	l.text = label
	l.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	l.position = Vector3(0.0, 2.1, 0.0)
	l.pixel_size = 0.004
	l.outline_size = 8
	n.add_child(l)
	return n

func _toast(t: String, secs := 4.0) -> void:
	toast_text = t
	toast_until = Time.get_ticks_msec() / 1000.0 + secs

func _on_frame(op: int, r: StreamPeerBuffer) -> void:
	match op:
		WELCOME:
			my_id = r.get_u32()
			my_tick = r.get_u32()
			me_target = Vector3(r.get_float(), 0.0, r.get_float())
			me.position = me_target
			var nm: String = net.get_str(r)
			me.get_child(me.get_child_count() - 1).text = nm
			_toast("On the air as %s. WASD to walk, T for the crab trap, E for a boat." % nm, 8.0)
			print("welcome id ", my_id, " at ", me_target)
		STATE:
			r.get_u32()
			var n := r.get_u16()
			for i in n:
				var id := r.get_u32()
				var p := Vector3(r.get_float(), 0.0, r.get_float())
				r.get_u8()
				if not ents.has(id):
					ents[id] = {"node": _new_figure(""), "target": p}
					ents[id].node.position = p
				ents[id].target = p
		LEAVE:
			r.get_u32()
			for i in r.get_u16():
				var id := r.get_u32()
				if ents.has(id):
					ents[id].node.queue_free()
					ents.erase(id)
		INFO:
			var id := r.get_u32()
			var nm: String = net.get_str(r)
			if not ents.has(id):
				ents[id] = {"node": _new_figure(nm), "target": Vector3.ZERO}
				ents[id].node.visible = false
			var nd: Node3D = ents[id].node
			nd.get_child(nd.get_child_count() - 1).text = nm
		RESULT:
			r.get_u32()
			var outcome := r.get_u16()
			_toast("Crab trap: %s!" % (TRAP[outcome] if outcome < TRAP.size() else "something"))
		HOTSPOT:
			r.get_u32()
			var hx := r.get_float()
			var hy := r.get_float()
			var rad := r.get_float()
			hot.position = Vector3(hx, 0.5, hy)
			hot.scale = Vector3(rad, 6.0, rad)
			hot.visible = true
		TICK_END:
			my_tick = r.get_u32()
			r.get_u32()
			me_target = Vector3(r.get_float(), 0.0, r.get_float())
			r.get_u8()
			if r.get_position() < r.get_size():
				my_layer = r.get_u8()
		REJECT:
			var rop := r.get_u8()
			var reason := r.get_u8()
			_toast("Not allowed (op %d, reason %d)" % [rop, reason])

func _unhandled_input(e: InputEvent) -> void:
	if e is InputEventKey and e.pressed and not e.echo and my_id:
		if e.keycode == KEY_T:
			use_seq += 1
			var b = net.payload(); b.put_u32(use_seq); net.send(USE, b)
		elif e.keycode == KEY_E:
			layer_seq += 1
			var b = net.payload(); b.put_u32(layer_seq); b.put_u8(0 if my_layer != 0 else 1); net.send(LAYER, b)

func _process(dt: float) -> void:
	if my_id:
		var d := Vector2(
			float(Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT)) - float(Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT)),
			float(Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN)) - float(Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP)))
		if d != dir:
			dir = d
			move_seq += 1
			var b = net.payload(); b.put_u32(move_seq); b.put_float(d.x); b.put_float(d.y); net.send(MOVE, b)
	var k := 1.0 - exp(-dt * 12.0)
	_step_figure(me, me_target, k)
	for id in ents:
		var e: Dictionary = ents[id]
		if e.target != Vector3.ZERO:
			e.node.visible = true
			_step_figure(e.node, e.target, k)
	# the tilted camera: about 42 degrees down, the screen's far edge ~155 ahead
	cam.position = me.position + Vector3(0.0, 175.0, 195.0)
	var now := Time.get_ticks_msec() / 1000.0
	if my_id and int(now) != int(now - dt):
		print("status tick ", my_tick, " in view ", ents.size(), " layer ", my_layer, " me ", me.position.round())
	hud.text = "Garrison (port of Tidepool's client, phase 1) | id %d | tick %d | layer %d | in view %d\n%s" % [
		my_id, my_tick, my_layer, ents.size(), toast_text if now < toast_until else ""]

func _step_figure(n: Node3D, target: Vector3, k: float) -> void:
	var to := target - n.position
	if to.length() > 60.0:
		n.position = target
	else:
		n.position += to * k
	if Vector2(to.x, to.z).length() > 0.05:
		n.rotation.y = atan2(to.x, to.z)
