extends Node3D
# Spike: N skinned VRM figures (godot-vrm's CC BY "Low-Poly Godette"), each
# with a bone swinging every frame, so skinning really runs. Prints each
# surface's material once, then the frame rate once a second.
@export var n := 100
var skels: Array[Skeleton3D] = []
var bones: Array[int] = []
var t := 0.0
var acc := 0.0
func _ready() -> void:
	var scene: PackedScene = load("res://assets/godette.vrm")
	for i in n:
		var g: Node3D = scene.instantiate()
		g.position = Vector3((i % 10 - 4.5) * 12.0, 0.0, (i / 10 - 4.5) * 12.0)
		g.scale = Vector3.ONE * 6.0
		add_child(g)
		var sk := _find_skeleton(g)
		if sk:
			skels.append(sk)
			var b := sk.find_bone("leftUpperArm")
			if b < 0: b = sk.find_bone("LeftUpperArm")
			bones.append(b)
		if i == 0: _print_materials(g)
	print("figures ", n, " skeletons ", skels.size(), " animated bone ", bones[0] if bones.size() else -1)
func _find_skeleton(n0: Node) -> Skeleton3D:
	if n0 is Skeleton3D: return n0
	for c in n0.get_children():
		var s := _find_skeleton(c)
		if s: return s
	return null
func _print_materials(n0: Node) -> void:
	if n0 is MeshInstance3D:
		var mi := n0 as MeshInstance3D
		for s in mi.mesh.get_surface_count():
			var mat: Material = mi.get_active_material(s)
			var desc: String = mat.get_class() if mat else "none"
			if mat is ShaderMaterial and mat.shader: desc += " " + mat.shader.resource_path
			print("material ", mi.name, " surface ", s, ": ", desc)
	for c in n0.get_children(): _print_materials(c)
func _process(dt: float) -> void:
	t += dt
	for i in skels.size():
		if bones[i] >= 0:
			skels[i].set_bone_pose_rotation(bones[i], Quaternion(Vector3.FORWARD, sin(t * 3.0 + i) * 0.8))
	acc += dt
	if acc >= 1.0:
		acc = 0.0
		print("fps ", Engine.get_frames_per_second(), " skinned ", skels.size())
