extends MultiMeshInstance3D
# Spike check 3: N figures (a low-poly capsule each) moving every frame, the
# crowd a player sees at 25,000 players (about 1,250 within 150 units). Prints
# the frame rate once a second.
var n := 1250
var pos := PackedVector3Array()
var vel := PackedVector3Array()
var t := 0.0
func _ready() -> void:
	var cap := CapsuleMesh.new()
	cap.radius = 1.5
	cap.height = 6.0
	cap.radial_segments = 8
	cap.rings = 2
	multimesh = MultiMesh.new()
	multimesh.transform_format = MultiMesh.TRANSFORM_3D
	multimesh.use_colors = true
	multimesh.mesh = cap
	multimesh.instance_count = n
	for i in n:
		var a := randf() * TAU
		var r := sqrt(randf()) * 150.0
		pos.append(Vector3(cos(a) * r, 3.0, sin(a) * r))
		vel.append(Vector3(randf_range(-5, 5), 0, randf_range(-5, 5)))
		multimesh.set_instance_color(i, Color.from_hsv(randf(), 0.6, 0.9))
func _process(dt: float) -> void:
	for i in n:
		var p := pos[i] + vel[i] * dt * 20.0
		if p.length() > 150.0:
			vel[i] = -vel[i]
		pos[i] = p
		multimesh.set_instance_transform(i, Transform3D(Basis(), p))
	t += dt
	if t >= 1.0:
		t = 0.0
		print("fps ", Engine.get_frames_per_second(), " figures ", n)
