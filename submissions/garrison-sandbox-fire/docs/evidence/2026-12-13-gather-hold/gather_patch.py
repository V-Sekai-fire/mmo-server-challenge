import sys
root=sys.argv[1]
p=root+'/server/src/world.cpp'; s=open(p).read()
old='''	uint32_t id = next_id_++;
	double x = 0, y = 0;
	for (int i = 0; i < 64; i++) {'''
new='''	uint32_t id = next_id_++;
	double x = 0, y = 0;
	for (int i = 0; spawn_gather_ && i < 64; i++) { // stress: every player at one gathering point (--spawn-gather)
		x = gather_x_ + (rng_.f64() - 0.5) * 40.0, y = gather_y_ + (rng_.f64() - 0.5) * 40.0;
		if (map_.allowed_at((float)x, (float)y, coast::LAYER_FOOT)) goto placed;
	}
	for (int i = 0; i < 64; i++) {'''
assert s.count(old)==1; s=s.replace(old,new)
old2='''	alive_[slot] = true;
	ids_[slot] = id;'''
assert s.count(old2)==1; s=s.replace(old2,'''placed:
	alive_[slot] = true;
	ids_[slot] = id;''')
open(p,'w').write(s)
h=root+'/server/src/world.hpp'; t=open(h).read()
anchor='	bool send_on_failure_'
i=t.index(anchor)
t=t[:i]+'	bool spawn_gather_ = false; // stress: every player spawns within 20 units of (gather_x_, gather_y_)\n\tdouble gather_x_ = 0, gather_y_ = 0;\n'+t[i:]
open(h,'w').write(t)
m=root+'/server/src/main.cpp'; u=open(m).read()
old3='''	w.plant_split_ = (uint32_t)atoi(arg(argc, argv, "--plant-split", "0")); // tools/gold planted defect'''
assert u.count(old3)==1
u=u.replace(old3,old3+'''
	if (const char *g = arg(argc, argv, "--spawn-gather", nullptr); g && *g) // stress: --spawn-gather X,Y
		w.spawn_gather_ = sscanf(g, "%lf,%lf", &w.gather_x_, &w.gather_y_) == 2;''')
open(m,'w').write(u)
print("patched", root)
