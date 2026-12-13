// A coarse stage before scan_run2 (round 5 spike, robust residual FSQ as a compiler optimization): a run of Morton-
// sorted players carries its quantized AABB; from the viewer, the box's least and greatest squared distance decide
// the whole run exactly when the box lies inside one band of scan_run's rule (GarrisonScan.decide1): beyond 155 none,
// within 50 every player near and entered, 50 to 150 due players entered, 150 to 155 due players kept. Otherwise
// scan_run2 decides the run. The words must equal scan_run2's on every run; the time is compared on a dense crowd.
// Usage: staged_scan <players> <crowd fraction> <crowd radius> <leaf size> [plant]
#define _POSIX_C_SOURCE 200809L
#include "scan_run_gen.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define KQ 9920u
#define KEEP2 98406400ull
#define NEAR2 10252804ull
#define AOI2 92179201ull
#define NEARBIT 0x80000000u
#define ENTERBIT 0x40000000u
static uint64_t rs = 20261213;
static double rnd(void) { rs = rs * 6364136223846793005ull + 1442695040888963407ull; return (double)(rs >> 11) / 9007199254740992.0; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static uint32_t part(uint32_t v) { v &= 0xffff; v = (v | v << 8) & 0x00ff00ff; v = (v | v << 4) & 0x0f0f0f0f; v = (v | v << 2) & 0x33333333; return (v | v << 1) & 0x55555555; }
typedef struct { uint64_t key; uint32_t i; } K;
static int cmpk(const void *a, const void *b) { uint64_t x = ((const K *)a)->key, y = ((const K *)b)->key; return x < y ? -1 : x > y; }
static uint64_t sq(uint64_t d) { return d * d; }
// least and greatest squared distance from (vx, vy) to [x0, x1] x [y0, y1]
static void box_d2(uint32_t vx, uint32_t vy, uint32_t x0, uint32_t x1, uint32_t y0, uint32_t y1, uint64_t *lo, uint64_t *hi) {
	uint64_t dx0 = vx < x0 ? x0 - vx : vx > x1 ? vx - x1 : 0, dy0 = vy < y0 ? y0 - vy : vy > y1 ? vy - y1 : 0;
	uint64_t dx1 = vx > x0 ? vx - x0 : x0 - vx, dx2 = vx > x1 ? vx - x1 : x1 - vx, dy1 = vy > y0 ? vy - y0 : y0 - vy, dy2 = vy > y1 ? vy - y1 : y1 - vy;
	*lo = sq(dx0) + sq(dy0);
	*hi = sq(dx1 > dx2 ? dx1 : dx2) + sq(dy1 > dy2 ? dy1 : dy2);
}
int main(int argc, char **argv) {
	int P = argc > 1 ? atoi(argv[1]) : 8000, L = argc > 4 ? atoi(argv[4]) : 8, plant = argc > 5;
	double cf = argc > 2 ? atof(argv[2]) : 0.5, cr = argc > 3 ? atof(argv[3]) : 150;
	uint32_t *x = malloc(P * 4), *y = malloc(P * 4), *qx = malloc(P * 4), *qy = malloc(P * 4), *due = malloc(P * 4);
	K *k = malloc(P * sizeof *k);
	for (int i = 0; i < P; i++) {
		double px, py;
		if (rnd() < cf) { double a = rnd() * 6.283185307, r = cr * __builtin_sqrt(rnd()); px = 2000 + r * __builtin_cos(a); py = 2000 + r * __builtin_sin(a); }
		else { px = 1000 + 2000 * rnd(); py = 1000 + 2000 * rnd(); }
		x[i] = (uint32_t)(px * 64); y[i] = (uint32_t)(py * 64);
		k[i].key = (uint64_t)((part(x[i] / 1600) | part(y[i] / 1600) << 1)) << 32 | (uint32_t)i; k[i].i = i;
	}
	qsort(k, P, sizeof *k, cmpk);
	for (int j = 0; j < P; j++) qx[j] = x[k[j].i], qy[j] = y[k[j].i], due[j] = (k[j].i & 3) == 0;
	// leaves of L sorted players with their boxes (the tree's leaves; a query returns at least these)
	int NL = (P + L - 1) / L;
	uint32_t *bx0 = malloc(NL * 4), *bx1 = malloc(NL * 4), *by0 = malloc(NL * 4), *by1 = malloc(NL * 4);
	for (int l = 0; l < NL; l++) {
		bx0[l] = by0[l] = UINT32_MAX; bx1[l] = by1[l] = 0;
		for (int j = l * L; j < (l + 1) * L && j < P; j++) {
			if (qx[j] < bx0[l]) bx0[l] = qx[j];
			if (qx[j] > bx1[l]) bx1[l] = qx[j];
			if (qy[j] < by0[l]) by0[l] = qy[j];
			if (qy[j] > by1[l]) by1[l] = qy[j];
		}
	}
	uint32_t *outA = malloc((size_t)P * 4), *outB = malloc((size_t)P * 4), *tmp = malloc((size_t)P * 4);
	long long wordsA = 0, wordsB = 0, bad = 0, decided = 0, runs = 0;
	double tA = 0, tB = 0;
	for (int pass = 0; pass < 2; pass++)
		for (int v = 0; v < P; v += 1) {
			uint32_t vx = x[v], vy = y[v];
			// candidate leaves: boxes within 155 on each axis (the box query)
			double t0 = now();
			uint32_t nA = 0;
			for (int l = 0; l < NL; l++) {
				if (bx0[l] > vx + KQ || bx1[l] + KQ < vx || by0[l] > vy + KQ || by1[l] + KQ < vy) continue;
				uint32_t a = l * L, b = (uint32_t)((l + 1) * L < P ? (l + 1) * L : P);
				nA = scan_run2(vx, vy, a, b, qx, qy, due, outA, nA, tmp);
			}
			double t1 = now();
			uint32_t nB = 0;
			for (int l = 0; l < NL; l++) {
				if (bx0[l] > vx + KQ || bx1[l] + KQ < vx || by0[l] > vy + KQ || by1[l] + KQ < vy) continue;
				uint32_t a = l * L, b = (uint32_t)((l + 1) * L < P ? (l + 1) * L : P);
				uint64_t lo, hi;
				box_d2(vx, vy, bx0[l], bx1[l], by0[l], by1[l], &lo, &hi);
				if (pass) runs++;
				if (lo > KEEP2) { if (pass) decided++; continue; }
				if (hi <= NEAR2) { if (pass) decided++; for (uint32_t j = a; j < b; j++) outB[nB++] = j | NEARBIT | ENTERBIT; continue; }
				if (lo > NEAR2 && hi <= (plant ? KEEP2 : AOI2)) { if (pass) decided++; for (uint32_t j = a; j < b; j++) if (due[j] == 1) outB[nB++] = j | ENTERBIT; continue; }
				if (lo > AOI2 && hi <= KEEP2) { if (pass) decided++; for (uint32_t j = a; j < b; j++) if (due[j] == 1) outB[nB++] = j; continue; }
				nB = scan_run2(vx, vy, a, b, qx, qy, due, outB, nB, tmp);
			}
			double t2 = now();
			if (pass) { tA += t1 - t0; tB += t2 - t1; wordsA += nA; wordsB += nB; }
			if (pass && (nA != nB || memcmp(outA, outB, nA * 4))) bad++;
		}
	printf("players %d crowd %.0f%% r %.0f leaf %d%s: viewers differing %lld | runs decided by the box %.1f%% | scan_run2 %.1f ms, staged %.1f ms (%.2fx) | words %lld\n",
	       P, cf * 100, cr, L, plant ? " (planted: 150 to 155 entered)" : "", bad, 100.0 * decided / runs, tA * 1e3, tB * 1e3, tA / tB, wordsA);
	return plant ? !(bad > 0) : bad != 0;
}
