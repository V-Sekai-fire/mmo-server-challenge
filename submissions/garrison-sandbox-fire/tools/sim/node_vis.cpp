// Node-level visibility (round 4, after Hell Casino, on Morton-node AABBs): a viewer surveys every 4th tick (by its
// id) and on arrival; between surveys it sends rows for players within 50. Membership is computed, never stored per
// pair: within 150 at the last survey (history positions and ids), on the band list (150 to 155 at the survey), or
// on the near-enter list. Each survey walks the server's MortonTree and classifies a node by its AABB with the speed
// cap (a pair closes at most 10 units a tick, k ticks since the last survey): inside 150 now and was inside 150 at
// the survey (AABB grown by 5k, no player born since) -> its rows are one bulk run, no per-player test; outside
// 155 now and outside 150 + 5k then -> skipped whole; else per-player. Near ticks: nodes within 50 with no player
// born since the survey -> bulk rows; else per-player. Checked every pair and tick against a model client: rules,
// and the event stream (no double enter, no leave of the unknown, no row for the unknown).
// Build: c++ -std=c++20 -O2 -I server/src -o node_vis tools/sim/node_vis.cpp server/src/morton2d_gen.c
// Usage: node_vis <players> <ticks> <plant: 0, 1 no speed margin, 2 no born check> [seed]
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
extern "C" {
#include "morton2d_gen.h"
}
#include "morton_tree.hpp"
static uint64_t rs = 7;
static double rnd() { rs ^= rs << 13, rs ^= rs >> 7, rs ^= rs << 17; return (rs >> 11) * (1.0 / 9007199254740992.0); }
int main(int argc, char **argv) {
	const int N = atoi(argv[1]), T = atoi(argv[2]), plant = atoi(argv[3]); if (argc > 4) rs = strtoull(argv[4], 0, 10);
	const double SP = 5, AOI = 150, KEEP = 155, NEAR = 50, NEVER = 155.5; const int H = 5;
	std::vector<float> x(N), y(N); std::vector<uint32_t> id(N), born(N, 0); uint32_t next_id = 1;
	auto place = [&](int i) { double r = 140 * std::sqrt(rnd()), a = 6.2831853 * rnd(); x[i] = 1000 + r * std::cos(a), y[i] = 1000 + r * std::sin(a); };
	for (int i = 0; i < N; i++) place(i), id[i] = next_id++;
	std::vector<std::vector<float>> hx(H, std::vector<float>(N)), hy(H, std::vector<float>(N)); std::vector<std::vector<uint32_t>> hid(H, std::vector<uint32_t>(N));
	// per viewer: last survey tick and the id it was for; band and enters: sorted (slot, id)
	std::vector<int> S(N, -100); std::vector<uint32_t> Sid(N, 0);
	std::vector<std::vector<std::pair<int, uint32_t>>> band(N), E(N);
	std::vector<std::pair<int, uint32_t>> gone_all; std::vector<int> gone_t; // (slot, old id) and when
	// the model client per pair (by current ids), and the rule counters
	std::vector<uint8_t> cl((size_t)N * N, 0); std::vector<uint64_t> pg((size_t)N * N, 0);
	std::vector<int> last_row((size_t)N * N, -1000), in150((size_t)N * N, 0), out155((size_t)N * N, 0);
	long long viol[7] = {}, tests = 0, bulk = 0, nodes_seen = 0, main_work = 0, rows = 0;
	std::vector<std::pair<uint32_t, int>> keys(N); std::vector<int> items(N); std::vector<float> px(N), py(N); std::vector<uint32_t> nborn;
	for (int t = 0; t < T; t++) {
		for (int i = 0; i < N; i++) {
			if (rnd() < 0.001) { gone_all.push_back({i, id[i]}); gone_t.push_back(t); place(i); id[i] = next_id++; born[i] = t; continue; }
			double a = 6.2831853 * rnd(), ux = std::cos(a), uy = std::sin(a), cx = 1000 - x[i], cy = 1000 - y[i], cl_ = std::hypot(cx, cy);
			if (cl_ > 60) ux += cx / cl_, uy += cy / cl_;
			double l = std::hypot(ux, uy); if (l > 0) x[i] += SP * ux / l, y[i] += SP * uy / l;
		}
		int h = t % H; hx[h] = x, hy[h] = y, hid[h] = id;
		for (int i = 0; i < N; i++) keys[i] = {morton2d((uint32_t)(x[i] / 25), (uint32_t)(y[i] / 25)), i};
		std::sort(keys.begin(), keys.end());
		for (int j = 0; j < N; j++) items[j] = keys[j].second, px[j] = x[items[j]], py[j] = y[items[j]];
		MortonTree tree; tree.build((uint32_t)N, [&](uint32_t j) { return keys[j].first; }, px.data(), py.data());
		nborn.assign(tree.nodes.size(), 0); // the newest birth tick in a node (bottom-up over the pre-order)
		for (int i = (int)tree.nodes.size() - 1; i >= 0; i--) {
			auto &nd = tree.nodes[i]; uint32_t m = 0;
			if (nd.leaf) for (uint32_t j = nd.offset; j < nd.offset + nd.span; j++) m = std::max(m, born[items[j]]);
			else m = std::max(nborn[i + 1], nborn[tree.nodes[i + 1].skip]);
			nborn[i] = m;
		}
		auto dmaxb = [](const MortonTree::Node &n, double cx, double cy, double g) { double dx = std::max(std::fabs(n.x0 - g - cx), std::fabs(n.x1 + g - cx)), dy = std::max(std::fabs(n.y0 - g - cy), std::fabs(n.y1 + g - cy)); return std::hypot(dx, dy); };
		auto dminb = [](const MortonTree::Node &n, double cx, double cy, double g) { double dx = std::max({n.x0 - g - cx, 0.0, cx - n.x1 - g}), dy = std::max({n.y0 - g - cy, 0.0, cy - n.y1 - g}); return std::hypot(dx, dy); };
		for (int v = 0; v < N; v++) {
			// the server
			std::vector<std::pair<int, bool>> sent; std::vector<std::pair<int, uint32_t>> enters, leaves; // rows (slot, bulk), events
			auto hist_ok = [&](int tt) { return tt >= 0 && t - tt < H && hid[tt % H][v] == id[v]; };
			auto within_at = [&](int tt, int q, uint32_t qid, double r) { if (!hist_ok(tt) || hid[tt % H][q] != qid) return false; int hh = tt % H; return std::hypot(hx[hh][q] - hx[hh][v], hy[hh][q] - hy[hh][v]) <= r; };
			auto inl = [](const std::vector<std::pair<int, uint32_t>> &l, int q, uint32_t qid) { return std::binary_search(l.begin(), l.end(), std::make_pair(q, qid)); };
			const bool fresh = Sid[v] != id[v] || !hist_ok(S[v]);
			if (fresh) band[v].clear(), E[v].clear();
			const int s = S[v]; const int k = fresh ? 0 : t - s;
			auto member = [&](int q, uint32_t qid) { return !fresh && (within_at(s, q, qid, AOI) || inl(band[v], q, qid) || inl(E[v], q, qid)); };
			const double vx = x[v], vy = y[v];
			const double ox = fresh ? 0 : hx[s % H][v], oy = fresh ? 0 : hy[s % H][v];
			const double g = plant == 1 ? 0 : SP * k; // a player moved at most 5k since the survey
			if (fresh || (t + id[v]) % 4 == 0) {
				std::vector<std::pair<int, uint32_t>> nb;
				auto per_player = [&](uint32_t j) {
					int q = items[j]; if (q == v) return; tests++;
					double d = std::hypot(x[q] - vx, y[q] - vy); bool was = member(q, id[q]);
					bool now = d <= AOI || (was && d <= KEEP);
					if (now) { sent.push_back({q, false}); if (!was) enters.push_back({q, id[q]}); if (d > AOI) nb.push_back({q, id[q]}); }
					else if (was) leaves.push_back({q, id[q]});
				};
				for (uint32_t i = 0; i < tree.nodes.size();) {
					const auto &n = tree.nodes[i]; nodes_seen++;
					bool old = fresh || plant == 2 ? true : nborn[i] < (uint32_t)s + 1; // no player born since the survey
					if (fresh) old = false;
					double dnow_max = dmaxb(n, vx, vy, 0), dnow_min = dminb(n, vx, vy, 0);
					double dthen_max = fresh ? 1e9 : dmaxb(n, ox, oy, g), dthen_min = fresh ? 0 : dminb(n, ox, oy, g);
					if (old && dnow_max <= AOI && dthen_max <= AOI) { for (uint32_t j = n.offset; j < n.offset + n.span; j++) if (items[j] != v) sent.push_back({items[j], true}), bulk++; i = n.skip; continue; }
					if (dnow_min > KEEP && (fresh || dthen_min > AOI)) { i = n.skip; continue; } // band members are checked from the band list
					if (n.leaf) { for (uint32_t j = n.offset; j < n.offset + n.span; j++) per_player(j); i = n.skip; continue; }
					i++;
				}
				// band and near enters outside every node walked per player: a member now beyond 155 leaves; and the gone
				for (auto *l : {&band[v], &E[v]})
					for (auto &e : *l) {
						int q = e.first; bool same = id[q] == e.second;
						if (!same) continue; // gone: handled below
						double d = std::hypot(x[q] - vx, y[q] - vy);
						if (d > KEEP) { tests++; if (std::find(leaves.begin(), leaves.end(), e) == leaves.end()) leaves.push_back(e); }
					}
				for (size_t gi = 0; gi < gone_all.size(); gi++) if (!fresh && gone_t[gi] >= s) { auto e = gone_all[gi]; if (within_at(s, e.first, e.second, AOI) || inl(band[v], e.first, e.second) || inl(E[v], e.first, e.second)) leaves.push_back(e); }
				std::sort(nb.begin(), nb.end()); band[v] = nb; E[v].clear(); S[v] = t; Sid[v] = id[v];
			} else {
				for (uint32_t i = 0; i < tree.nodes.size();) {
					const auto &n = tree.nodes[i]; nodes_seen++;
					double dmin = dminb(n, vx, vy, 0), dmax = dmaxb(n, vx, vy, 0);
					if (dmin > NEAR) { i = n.skip; continue; }
					bool old = plant == 2 ? true : nborn[i] < (uint32_t)s + 1;
					// every player within 50 now was within 50 + 10k <= 90 < 150 at the survey: a member, if not born since
					if (old && dmax <= NEAR && !fresh) { for (uint32_t j = n.offset; j < n.offset + n.span; j++) if (items[j] != v) sent.push_back({items[j], true}), bulk++; i = n.skip; continue; }
					if (n.leaf) {
						for (uint32_t j = n.offset; j < n.offset + n.span; j++) {
							int q = items[j]; if (q == v) continue; tests++;
							if (std::hypot(x[q] - vx, y[q] - vy) > NEAR) continue;
							if (!member(q, id[q])) { auto e = std::make_pair(q, id[q]); E[v].insert(std::lower_bound(E[v].begin(), E[v].end(), e), e); enters.push_back(e); }
							sent.push_back({q, false});
						}
						i = n.skip; continue;
					}
					i++;
				}
			}
			// the client: leaves, enters, then rows
			for (auto &e : leaves) { size_t kk = (size_t)v * N + e.first; if (pg[kk] == (((uint64_t)id[v] << 32) | e.second) || id[e.first] != e.second) { if (id[e.first] == e.second) { if (!cl[kk]) viol[5]++; cl[kk] = 0; } } }
			for (auto &e : enters) { size_t kk = (size_t)v * N + e.first; if (cl[kk] && pg[kk] == (((uint64_t)id[v] << 32) | id[e.first])) viol[5]++; }
			for (int q = 0; q < N; q++) { // identities changed: the client forgets the old one (its LEAVE)
				if (q == v) continue; size_t kk = (size_t)v * N + q; uint64_t gg = ((uint64_t)id[v] << 32) | id[q];
				if (pg[kk] != gg) pg[kk] = gg, cl[kk] = 0, last_row[kk] = -1000, in150[kk] = out155[kk] = 0;
			}
			for (auto &e : enters) cl[(size_t)v * N + e.first] = 1;
			for (auto &r : sent) { size_t kk = (size_t)v * N + r.first; if (!cl[kk]) viol[6]++; last_row[kk] = t; rows++; if (std::hypot(x[r.first] - vx, y[r.first] - vy) > NEVER) viol[0]++; }
			for (int q = 0; q < N; q++) {
				if (q == v) continue; size_t kk = (size_t)v * N + q; double d = std::hypot(x[q] - vx, y[q] - vy);
				if (d <= KEEP) main_work += 1;
				if (cl[kk] && d <= NEAR && last_row[kk] != t) viol[1]++;
				if (cl[kk] && t - last_row[kk] > 4 && t > 8) viol[2]++;
				in150[kk] = d <= AOI ? in150[kk] + 1 : 0; out155[kk] = d > KEEP ? out155[kk] + 1 : 0;
				if (in150[kk] > 4 && !cl[kk]) viol[3]++;
				if (out155[kk] > 4 && cl[kk]) viol[4]++;
			}
		}
	}
	printf("players %d ticks %d plant %d: beyond155.5 %lld near-missed %lld far-gap>4 %lld enter>4 %lld leave>4 %lld bad-events %lld row-unknown %lld\n"
	       "  per-player tests %.0f a viewer tick, bulk rows %.0f, node visits %.0f; main's scan %.0f (plus 2 passes over the visible set)\n",
	       N, T, plant, viol[0], viol[1], viol[2], viol[3], viol[4], viol[5], viol[6], tests / (double)N / T, bulk / (double)N / T, nodes_seen / (double)N / T, main_work / (double)N / T);
	return (viol[0] + viol[1] + viol[2] + viol[3] + viol[4] + viol[5] + viol[6]) != 0;
}
