// History-based visibility (round 3, after Hell Casino): no per-pair visibility state. A viewer surveys every 4th
// tick ((t + v) % 4 == 0). Visible at survey S: within 150 of the viewer at S, or within 155 and visible at the
// previous survey; membership at a past survey is computed from the position history (5 ticks, with each slot's
// generation) and a band list (the members beyond 150 at that survey). Survey ticks send every member's row and
// the enters and leaves; other ticks send rows for members of the last survey within 50 now. A respawn is a new
// generation. Checked on every pair and tick against brute force: no row beyond 155.5; a visible q within 50 gets
// a row; a visible q gets a row at least every 4 ticks; q within 150 for 5 ticks running is visible; q beyond 155
// for 5 ticks running is not. Work: candidates touched, against today's (within 155 every tick plus the vis diff).
// Build: c++ -std=c++20 -O2 -o history_vis tools/sim/history_vis.cpp
// Usage: history_vis <players> <ticks> <plant: 0 none, 1 near check uses 40, 2 no band list> [seed]
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
static uint64_t rs = 7;
static double rnd() { rs ^= rs << 13, rs ^= rs >> 7, rs ^= rs << 17; return (rs >> 11) * (1.0 / 9007199254740992.0); }
int main(int argc, char **argv) {
	const int N = atoi(argv[1]), T = atoi(argv[2]), plant = atoi(argv[3]); if (argc > 4) rs = strtoull(argv[4], 0, 10);
	const double SP = 5, AOI = 150, KEEP = 155, NEAR = plant == 1 ? 40 : 50, NEVER = 155.5;
	const int H = 5;
	std::vector<double> x(N), y(N); std::vector<uint32_t> gen(N, 0);
	std::vector<std::vector<double>> hx(H, std::vector<double>(N)), hy(H, std::vector<double>(N));
	std::vector<std::vector<uint32_t>> hg(H, std::vector<uint32_t>(N));
	auto place = [&](int i) { double r = 140 * std::sqrt(rnd()), a = 6.2831853 * rnd(); x[i] = 1000 + r * std::cos(a), y[i] = 1000 + r * std::sin(a); };
	for (int i = 0; i < N; i++) place(i);
	// per viewer: last survey tick, its position, and its band list (slot, gen) for members beyond 150 at that survey
	std::vector<int> st(N, -100); std::vector<double> sx(N), sy(N); std::vector<std::vector<std::pair<int, uint32_t>>> band(N);
	auto member = [&](int v, int q, int t) -> bool { // q visible at v's last survey (computed, not stored)
		if (st[v] < 0 || t - st[v] >= H) return false;
		int h = st[v] % H;
		if (hg[h][q] != gen[q]) return false; // respawned since: a new player
		double d = std::hypot(hx[h][q] - sx[v], hy[h][q] - sy[v]);
		if (d <= AOI) return true;
		if (plant == 2) return false;
		for (auto &b : band[v]) if (b.first == q && b.second == gen[q]) return true;
		return false;
	};
	// the oracle's per-pair bookkeeping (only to check the rules)
	std::vector<uint8_t> vis_now((size_t)N * N, 0);
	std::vector<int> last_row((size_t)N * N, -1000), in150((size_t)N * N, 0), out155((size_t)N * N, 0);
	std::vector<uint64_t> pg((size_t)N * N, 0); // the (viewer gen, player gen) the oracle's counters belong to
	long long viol[5] = {}, work_new = 0, work_old = 0;
	std::vector<uint8_t> was;
	for (int t = 0; t < T; t++) {
		for (int i = 0; i < N; i++) {
			if (rnd() < 0.001) { place(i); gen[i]++; st[i] = -100; band[i].clear(); continue; } // a new player, a new viewer
			double a = 6.2831853 * rnd(), ux = std::cos(a), uy = std::sin(a), cx = 1000 - x[i], cy = 1000 - y[i], cl = std::hypot(cx, cy);
			if (cl > 60) ux += cx / cl, uy += cy / cl;
			double l = std::hypot(ux, uy); if (l > 0) x[i] += SP * ux / l, y[i] += SP * uy / l;
		}
		int h = t % H; hx[h] = x, hy[h] = y, hg[h] = gen;
		for (int v = 0; v < N; v++) {
			bool survey = (t + v) % 4 == 0;
			std::vector<std::pair<int, uint32_t>> nb;
			if (survey) was.assign(N, 0);
			if (survey) for (int q = 0; q < N; q++) {
				if (q == v) continue;
				was[q] = member(v, q, t);
				// the leave pass: the previous survey's circle over the history positions of that tick
				if (st[v] >= 0 && t - st[v] < H) { int hh = st[v] % H; if (std::hypot(hx[hh][q] - sx[v], hy[hh][q] - sy[v]) <= KEEP) work_new++; }
			}
			for (int q = 0; q < N; q++) {
				if (q == v) continue;
				size_t k = (size_t)v * N + q;
				uint64_t g = ((uint64_t)gen[v] << 32) | gen[q];
				if (pg[k] != g) pg[k] = g, last_row[k] = -1000, in150[k] = out155[k] = 0, vis_now[k] = 0; // new identities
				double d = std::hypot(x[q] - x[v], y[q] - y[v]);
				if (d <= KEEP) work_old++;
				bool row = false;
				if (survey) {
					if (d <= KEEP) work_new++;
					bool now = d <= AOI || (was[q] && d <= KEEP);
					if (now && d > AOI) nb.push_back({q, gen[q]});
					vis_now[k] = now; row = now;
				} else {
					if (d <= 50) work_new++; // the near query
					// a member of the last survey stays visible until the next one (leave within 4)
					bool m = member(v, q, t);
					vis_now[k] = m && !(hg[st[v] % H][q] != gen[q]);
					row = m && d <= NEAR;
				}
				if (row) { last_row[k] = t; if (d > NEVER) viol[0]++; }
				if (vis_now[k] && d <= 50 && !row) viol[1]++;
				if (vis_now[k] && t - last_row[k] > 4 && t > 8) viol[2]++;
				in150[k] = d <= AOI ? in150[k] + 1 : 0;
				out155[k] = d > KEEP ? out155[k] + 1 : 0;
				if (in150[k] > 4 && !vis_now[k]) viol[3]++;
				if (out155[k] > 4 && vis_now[k]) viol[4]++;
			}
			if (survey) st[v] = t, sx[v] = x[v], sy[v] = y[v], band[v] = nb;
		}
	}
	printf("players %d ticks %d plant %d: beyond155.5 %lld near-missed %lld far-gap>4 %lld enter>4 %lld leave>4 %lld | candidates touched (leave pass included) %.3f of today's\n",
	       N, T, plant, viol[0], viol[1], viol[2], viol[3], viol[4], (double)work_new / work_old);
	return (viol[0] + viol[1] + viol[2] + viol[3] + viol[4]) != 0;
}
