// The 8 probe seeds of a level, one per crowd situation (CHANGELOG round 2).
// A seed only draws the hotspot path, and every period jumps exactly 3,000
// units, so the crowd packs equally tightly on every seed (docs/CORE.md); what
// a seed changes is where the crowd stands against the spatial structure's
// boundaries. The terrain keeps the hotspot on the coast (x 1,000 to 1,550),
// so situations differ by the Morton split lines the crowd (radius 155) meets.
// Uses the server's own path (core.cpp's HotspotPath, terrain redraws included).
// Build: c++ -std=c++20 -O2 -I server/src tools/frontier/seeds.cpp server/src/core.cpp
// Usage (from the entry): seeds <first period> [seeds to scan]
//   L5a (2,000 players) judges periods 1-2: seeds 1; L5b (4,000) periods 3-4: seeds 3.
#include "core.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

static double near(double v, std::initializer_list<double> ls) {
	double d = 1e9;
	for (double l : ls) d = std::min(d, std::fabs(v - l));
	return d;
}

int main(int argc, char **argv) {
	if (argc < 2) { fprintf(stderr, "usage: seeds <first period> [seeds to scan]\n"); return 2; }
	int k0 = atoi(argv[1]), scan = argc > 2 ? atoi(argv[2]) : 2000;
	load_core("data/core.json");
	TerrainMap m = TerrainMap::load("terrain.txt");
	const double R = 155;
	const char *name[9] = {"", "on the top Morton split y=5000", "the jump crosses y=5000 in the window",
	                       "on a second-level split y=2500/7500", "on a third-level split y=1250+2500k",
	                       "on the x=1250 split", "at the world's y edge",
	                       "interior: 400+ from every split", "x=1250 and a y split cross in the crowd"};
	int pick[9] = {0};
	double at[9][4];
	for (int s = 1; s <= scan; s++) {
		HotspotPath h((uint64_t)s, m);
		h.seek((uint64_t)k0, m);
		double x0 = h.x, y0 = h.y;
		h.advance(m);
		double x1 = h.x, y1 = h.y, ys[2] = {y0, y1}, xs[2] = {x0, x1};
		auto any = [&](auto f) { return f(xs[0], ys[0]) || f(xs[1], ys[1]); };
		auto all = [&](auto f) { return f(xs[0], ys[0]) && f(xs[1], ys[1]); };
		bool xs_ = any([&](double x, double) { return std::fabs(x - 1250) < R; });
		auto ysplit = [&](double, double y) { return near(y, {5000, 2500, 7500, 1250, 3750, 6250, 8750}) < R; };
		int c = 0;
		if (xs_ && any(ysplit)) c = 8;
		else if (any([&](double, double y) { return std::fabs(y - 5000) < R; })) c = 1;
		else if ((y0 - 5000) * (y1 - 5000) < 0) c = 2;
		else if (any([&](double, double y) { return y < 500 + R || y > 9500 - R; })) c = 6;
		else if (any([&](double, double y) { return near(y, {2500, 7500}) < R; })) c = 3;
		else if (any([&](double, double y) { return near(y, {1250, 3750, 6250, 8750}) < R; })) c = 4;
		else if (xs_) c = 5;
		else if (all([&](double, double y) { return near(y, {5000, 2500, 7500, 1250, 3750, 6250, 8750}) >= 400; })) c = 7;
		if (c && !pick[c]) pick[c] = s, at[c][0] = x0, at[c][1] = y0, at[c][2] = x1, at[c][3] = y1;
	}
	printf("periods %d-%d:", k0, k0 + 1);
	for (int c = 1; c <= 8; c++) printf(" %d", pick[c]);
	printf("\n");
	for (int c = 1; c <= 8; c++)
		printf("  class %d seed %4d  %-42s %.0f,%.0f -> %.0f,%.0f\n", c, pick[c], name[c], at[c][0], at[c][1], at[c][2], at[c][3]);
}
