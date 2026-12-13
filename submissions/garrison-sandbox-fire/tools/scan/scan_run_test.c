/* scan_run and scan_run2 (server/src/scan_run_gen.c, generated from server/lean/GarrisonScan.lean) against the words Lean
   expects on seeded runs (server/lean/ScanVectors.lean: Trust-Lean's evaluator of the C equals scanSpec on each).
   scan_run_test <vectors> [plant]: plant flips the expected near bit of the first near word, so the run must fail.
   cc -std=c11 -O2 -Wall -Werror -fsanitize=address,undefined -I server/src tools/scan/scan_run_test.c \
      server/src/scan_run_gen.c -o /tmp/scan_run_test */
#include "scan_run_gen.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t *readn(FILE *f, size_t n) {
	uint32_t *p = malloc((n ? n : 1) * sizeof *p);
	for (size_t i = 0; i < n; i++)
		if (fscanf(f, "%" SCNu32, &p[i]) != 1) exit(3);
	return p;
}

int main(int argc, char **argv) {
	if (argc < 2) return 2;
	FILE *f = fopen(argv[1], "r");
	if (!f) return 2;
	int plant = argc > 2, planted = 0;
	unsigned runs = 0, bad = 0, bad2 = 0, words = 0;
	uint32_t vx, vy, a, b, n0;
	size_t len, ns;
	while (fscanf(f, "%" SCNu32 " %" SCNu32 " %" SCNu32 " %" SCNu32 " %" SCNu32 " %zu", &vx, &vy, &a, &b, &n0, &len) == 6) {
		uint32_t *qx = readn(f, len), *qy = readn(f, len), *due = readn(f, len);
		if (fscanf(f, "%zu", &ns) != 1) return 3;
		uint32_t *want = readn(f, ns);
		if (plant && !planted)
			for (size_t i = 0; i < ns; i++)
				if (want[i] & 0x80000000u) { want[i] ^= 0x80000000u, planted = 1; break; }
		uint32_t *out = calloc(n0 + (b - a) + 1, sizeof *out);
		uint32_t m = scan_run(vx, vy, a, b, qx, qy, due, out, n0);
		int ok = m == n0 + ns;
		for (size_t i = 0; ok && i < ns; i++) ok = out[n0 + i] == want[i];
		bad += !ok, runs++, words += (unsigned)ns;
		// scan_run2 stores a word for every candidate (out needs n0 + (b - a)) through tmp (b - a)
		uint32_t *out2 = calloc(n0 + (b - a) + 1, sizeof *out2), *tmp = calloc((b - a) + 1, sizeof *tmp);
		uint32_t m2 = scan_run2(vx, vy, a, b, qx, qy, due, out2, n0, tmp);
		int ok2 = m2 == n0 + ns;
		for (size_t i = 0; ok2 && i < ns; i++) ok2 = out2[n0 + i] == want[i];
		bad2 += !ok2;
		free(qx), free(qy), free(due), free(want), free(out), free(out2), free(tmp);
	}
	printf("scan_run: %u runs, %u words, %u differ from Lean; scan_run2: %u differ%s\n", runs, words, bad, bad2,
	       plant ? " (planted)" : "");
	return plant ? !(bad > 0 && bad2 > 0) : (bad != 0 || bad2 != 0);
}
