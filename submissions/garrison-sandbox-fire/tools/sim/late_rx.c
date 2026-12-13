// The receive loop under late ticks, simulated (round 3, seed 19): N clients on 16 ports each send one datagram a
// tick; a port's socket buffer holds B datagrams; the server alternates Udp::poll_until(next) and a step of S ms,
// as server/src/main.cpp does (next += 50 ms; a lag over 1 s resets next to now). poll_until sweeps sessions idle
// over 5 s every 50 ms. Mode old: a late poll returns before receiving. Mode new: a late poll drains every socket
// once first. Deterministic: the same arguments give the same output.
// Build: cc -O2 -o late_rx tools/sim/late_rx.c
// Usage: late_rx <old|new> <clients> <buffer per port> <seconds> <step ms> [late step ms] [late every k of 100]
//   the step takes <step ms>, except on <k> ticks of 100 where it takes <late step ms>.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PORTS = 16 };
static const int64_t TICK = 50000, IDLE = 5000000, SWEEP = 50000; // microseconds
typedef struct { int64_t t; int s; } Arr;
static int cmp(const void *a, const void *b) {
	const Arr *x = a, *y = b;
	return x->t < y->t ? -1 : x->t > y->t ? 1 : x->s - y->s;
}
static int n, cap, *qlen, closed_n, *closed;
static int64_t *phase, *last_rx, drained, dropped, age_max, ages[64];
static Arr **q;
// age histogram in 10 ms buckets (the last one open)
static void drain_port(int p, int64_t now) {
	for (int i = 0; i < qlen[p]; i++) {
		Arr a = q[p][i];
		if (closed[a.s]) continue;
		last_rx[a.s] = now, drained++;
		int64_t age = now - a.t;
		if (age > age_max) age_max = age;
		ages[age / 10000 < 63 ? age / 10000 : 63]++;
	}
	qlen[p] = 0;
}
// the arrivals of [a, b): queued in time order, dropped past the buffer (step) or drained on arrival (poll)
static Arr *win;
static void arrivals(int64_t a, int64_t b, int queue) {
	for (int p = 0; p < PORTS; p++) {
		int m = 0;
		for (int s = p; s < n; s += PORTS) {
			if (closed[s]) continue;
			int64_t k = (a - phase[s] + TICK - 1) / TICK;
			if (k < 0) k = 0;
			for (int64_t t = phase[s] + k * TICK; t < b; t += TICK) win[m++] = (Arr){t, s};
		}
		qsort(win, (size_t)m, sizeof *win, cmp);
		for (int i = 0; i < m; i++) {
			if (!queue) { // drained as it arrives
				last_rx[win[i].s] = win[i].t, drained++;
				ages[0]++;
				continue;
			}
			if (qlen[p] < cap) q[p][qlen[p]++] = win[i];
			else dropped++;
		}
	}
}
static void sweep(int64_t now) {
	for (int s = 0; s < n; s++)
		if (!closed[s] && now - last_rx[s] > IDLE) closed[s] = 1, closed_n++;
}
int main(int argc, char **argv) {
	if (argc < 6) { fprintf(stderr, "usage: late_rx <old|new> <clients> <buffer> <seconds> <step ms> [late ms] [late per 100]\n"); return 2; }
	int newer = !strcmp(argv[1], "new");
	n = atoi(argv[2]), cap = atoi(argv[3]);
	int64_t end = (int64_t)atoi(argv[4]) * 1000000, step = (int64_t)(atof(argv[5]) * 1000);
	int64_t late_step = argc > 6 ? (int64_t)(atof(argv[6]) * 1000) : step;
	int late_k = argc > 7 ? atoi(argv[7]) : 0;
	phase = calloc((size_t)n, sizeof *phase), last_rx = calloc((size_t)n, sizeof *last_rx), closed = calloc((size_t)n, sizeof *closed);
	qlen = calloc(PORTS, sizeof *qlen), q = calloc(PORTS, sizeof *q), win = calloc((size_t)n * 64, sizeof *win);
	for (int p = 0; p < PORTS; p++) q[p] = calloc((size_t)cap + 1, sizeof **q);
	uint64_t x = 0x9E3779B97F4A7C15ull;
	for (int s = 0; s < n; s++) x ^= x << 13, x ^= x >> 7, x ^= x << 17, phase[s] = (int64_t)(x % (uint64_t)TICK);
	int64_t t = 0, next = TICK, last_sweep = -SWEEP;
	long ticks = 0, late_ticks = 0;
	while (t < end) {
		for (;;) { // poll_until(next)
			if (t - last_sweep >= SWEEP) last_sweep = t, sweep(t);
			int late = t >= next;
			if (late && !newer) break; // returns before receiving
			for (int p = 0; p < PORTS; p++) drain_port(p, t); // what queued while stepping
			if (late) break;
			int64_t until = next < t + 20000 ? next : t + 20000; // epoll_wait waits at most 20 ms
			arrivals(t, until, 0);
			t = until;
			if (t >= next) break;
		}
		int64_t s = (late_k && (ticks % 100) < late_k) ? late_step : step; // step(): nothing is received
		arrivals(t, t + s, 1);
		t += s, ticks++;
		next += TICK;
		if (t > next) late_ticks++;
		if (t - next > 1000000) next = t;
	}
	int64_t total = drained + dropped, acc = 0, p99 = 0;
	for (int i = 0; i < 64; i++) { acc += ages[i]; if (!p99 && acc >= drained * 99 / 100) p99 = (i + 1) * 10; }
	printf("%s clients %d buffer %d step %.0f ms (late %.0f ms on %d of 100) | ticks %ld late %ld | timed out %d (%.1f%%) | dropped %.1f%% | input age p99 <= %lld ms, max %lld ms\n",
	       argv[1], n, cap, step / 1000.0, late_step / 1000.0, late_k, ticks, late_ticks, closed_n, 100.0 * closed_n / n,
	       total ? 100.0 * dropped / total : 0.0, (long long)p99, (long long)(age_max / 1000));
	return 0;
}
