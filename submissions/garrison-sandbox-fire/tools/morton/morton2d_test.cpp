// The 2D Morton gates and the radix-tree AABB query (server/src/morton_tree.hpp), each with a planted defect.
// Gates, after contract-spatial-oracle's Shared/Types.lean (morton_roundtrips, morton_is_a_bijection,
// morton_prefix_is_the_octree_cell), exhaustive on a 16x16 grid as native_decide is: the prefix of a code at every
// depth is its quadtree cell, so a cell is one code interval (hidama-fdb's code_in_prefix, in 2D).
// The query, against brute force on clustered random worlds: every player within R of a viewer is in a run the
// query returns. The Morton functions are the ones generated from Lean (server/src/morton2d_gen.c). Build:
//   cc -std=c11 -O2 -c server/src/morton2d_gen.c -o /tmp/m.o && c++ -std=c++20 -O2 -I server/src tools/morton/morton2d_test.cpp /tmp/m.o -o /tmp/morton2d_test
#include "morton_tree.hpp"
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
#include <vector>

static int gates(bool planted) {
	auto enc = [&](uint32_t x, uint32_t y) { return planted ? (morton2d(x, 0) | morton2d(y, 0)) : morton2d(x, y); }; // planted: y not shifted
	int roundtrip = 0, dup = 0, prefix = 0;
	std::set<uint32_t> seen;
	for (uint32_t y = 0; y < 16; y++)
		for (uint32_t x = 0; x < 16; x++) {
			uint32_t m = enc(x, y), rx, ry;
			morton2d_inverse(m, rx, ry);
			if (rx != x || ry != y) roundtrip++;
			if (!seen.insert(m).second) dup++;
			for (uint32_t s = 1; s <= 4; s++) { // the cell of side 2^s holding (x, y) has the code's top bits
				uint32_t origin = enc((x >> s) << s, (y >> s) << s);
				if ((m >> (2 * s)) != (origin >> (2 * s))) prefix++;
			}
		}
	printf("%s gates: roundtrip defects %d, duplicate codes %d, prefix-is-cell defects %d\n", planted ? "planted" : "clean", roundtrip, dup, prefix);
	return roundtrip + dup + prefix;
}

static int tree(bool planted, uint64_t seed) {
	std::mt19937_64 g(seed);
	const float CELL = 25.0f, R = 155.0f;
	std::vector<std::pair<float, float>> pts;
	std::uniform_real_distribution<float> u(0.0f, 10000.0f), n(-200.0f, 200.0f);
	for (int i = 0; i < 4000; i++) pts.push_back({u(g), u(g)});
	float hx = u(g), hy = u(g); // a crowd, as at the hotspot
	for (int i = 0; i < 4000; i++) pts.push_back({std::clamp(hx + n(g), 0.0f, 9999.0f), std::clamp(hy + n(g), 0.0f, 9999.0f)});
	std::vector<std::pair<uint32_t, uint32_t>> key;
	for (uint32_t i = 0; i < pts.size(); i++) key.push_back({morton2d((uint32_t)(pts[i].first / CELL), (uint32_t)(pts[i].second / CELL)), i});
	std::sort(key.begin(), key.end());
	std::vector<float> x(key.size()), y(key.size());
	for (size_t j = 0; j < key.size(); j++) x[j] = pts[key[j].second].first, y[j] = pts[key[j].second].second;
	MortonTree t;
	t.build((uint32_t)key.size(), [&](uint32_t j) { return key[j].first; }, x.data(), y.data());
	long missed = 0, read = 0, within = 0, runs = 0;
	for (int v = 0; v < 2000; v++) {
		size_t vi = (size_t)(g() % key.size());
		float vx = x[vi], vy = y[vi];
		std::vector<char> got(key.size(), 0);
		auto emit = [&](uint32_t a, uint32_t b) { runs++; for (uint32_t k = a; k < b; k++) got[k] = 1, read++; };
		if (planted) t.query(vx + R, vy - R, vx - R, vy + R, emit); // planted: the box's x bounds swapped
		else t.query(vx - R, vy - R, vx + R, vy + R, emit);
		for (size_t k = 0; k < key.size(); k++) {
			float dx = x[k] - vx, dy = y[k] - vy;
			if (dx * dx + dy * dy <= R * R) {
				within++;
				if (!got[k]) missed++;
			}
		}
	}
	printf("%s tree (seed %llu): %zu nodes; players within R %ld, missed %ld; read %ld (x%.2f of within), runs a viewer %.1f\n", planted ? "planted" : "clean", (unsigned long long)seed,
	       t.nodes.size(), within, missed, read, within ? (double)read / within : 0.0, runs / 2000.0);
	return (int)missed;
}

int main() {
	int bad = 0;
	bad += gates(false) != 0;
	bad += gates(true) == 0; // the planted encoding must fail a gate
	for (uint64_t s = 1; s <= 8; s++) bad += tree(false, s) != 0;
	bad += tree(true, 1) == 0; // the planted query must miss players
	puts(bad ? "MORTON2D FAIL" : "MORTON2D PASS");
	return bad != 0;
}
