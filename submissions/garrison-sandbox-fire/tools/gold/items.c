// The gold check's feed items, from decoded facts (decode.c), in pieces of
// balanced trees for gold.vsrel's gold_feed (the shape of std/shrubbery.vsrel's
// lex_feed: [#'pair, left, right] over items, so each tabled call stays small).
// Usage: items <facts.txt> <out-dir> <items a piece> [every]
//   every: keep only the pairs whose last tick e, and the records whose tick t, is a multiple of it (default 1,
//   all). A pair's item carries its own five-tick window, so each kept item is judged on all of it.
// Items:
//   [#'vis, e, a, b, ax_e, ay_e, bx_e, by_e, ... ax_e-4, ay_e-4, bx_e-4, by_e-4, s_e, s_e-1, s_e-2, s_e-3]
//      a pair with both own positions at e-4..e and at most 160 apart at e (a
//      superset of what the rule can need: it looks at 155.5 at most); s_k is
//      whether a was sent b's position at tick k.
//   [#'rec, t, o, b, sx, sy, ox, oy, bx, by]
//      a STATE record: o was sent b at (sx, sy); o and b were at (ox, oy), (bx, by).
//   [#'recn, t, o, b, sx, sy, ox, oy, go, bx, by, gb]
//      the same when o's or b's own position at t is missing: the nearest known
//      ones, go and gb ticks away (a player moves at most 5 units a tick).
// The rule itself, which pairs must be seen and how often, is gold.vsrel's.
#define _POSIX_C_SOURCE 200809L // strdup
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t t, a, b; double x, y; } F;
static F *own, *seen;
static size_t nown, nseen, cown, cseen;
static void push(F **v, size_t *n, size_t *c, F f) {
	if (*n == *c) { *c = *c ? *c * 2 : 4096; *v = realloc(*v, *c * sizeof **v); }
	(*v)[(*n)++] = f;
}
static int cmp_tab(const void *p, const void *q) {
	const F *a = p, *b = q;
	if (a->t != b->t) return a->t < b->t ? -1 : 1;
	if (a->a != b->a) return a->a < b->a ? -1 : 1;
	return a->b < b->b ? -1 : a->b > b->b;
}
static const F *find_own(uint32_t t, uint32_t a) {
	size_t lo = 0, hi = nown;
	while (lo < hi) {
		size_t m = (lo + hi) / 2;
		if (own[m].t < t || (own[m].t == t && own[m].a < a)) lo = m + 1; else hi = m;
	}
	return lo < nown && own[lo].t == t && own[lo].a == a ? &own[lo] : NULL;
}
// The known position nearest tick t, at most 4 ticks away (a TICK_END lost on the
// unreliable lane, or the tick of a join); *gap is how many ticks away.
static const F *near_own(uint32_t t, uint32_t a, uint32_t *gap) {
	for (uint32_t g = 0; g <= 4; g++) {
		const F *f = find_own(t, a);
		if (!f && t >= g) f = find_own(t - g, a);
		if (!f) f = find_own(t + g, a);
		if (f) { *gap = g; return f; }
	}
	return NULL;
}
static int was_sent(uint32_t t, uint32_t o, uint32_t b) {
	F k = {t, o, b, 0, 0};
	return bsearch(&k, seen, nseen, sizeof *seen, cmp_tab) != NULL;
}

// Pieces: items are written into a buffer, then each piece as one balanced tree.
static char **items;
static size_t nitems, citems;
static void item(char *s) {
	if (nitems == citems) { citems = citems ? citems * 2 : 4096; items = realloc(items, citems * sizeof *items); }
	items[nitems++] = s;
}
static void tree(FILE *f, size_t lo, size_t hi) {
	if (hi - lo == 1) { fputs(items[lo], f); return; }
	size_t m = lo + (hi - lo) / 2;
	fputs("[#'pair, ", f), tree(f, lo, m), fputs(", ", f), tree(f, m, hi), fputs("]", f);
}

int main(int argc, char **argv) {
	if (argc != 4 && argc != 5) { fprintf(stderr, "usage: items <facts.txt> <out-dir> <items a piece> [every]\n"); return 2; }
	uint32_t every = argc == 5 ? (uint32_t)atol(argv[4]) : 1;
	if (every == 0) every = 1;
	FILE *fp = fopen(argv[1], "r");
	if (!fp) { perror(argv[1]); return 1; }
	size_t piece = (size_t)atol(argv[3]);
	char kind[8];
	F f;
	while (fscanf(fp, "%7s", kind) == 1) {
		if (!strcmp(kind, "own") && fscanf(fp, "%u %u %lf %lf", &f.t, &f.a, &f.x, &f.y) == 4) f.b = 0, push(&own, &nown, &cown, f);
		else if (!strcmp(kind, "seen") && fscanf(fp, "%u %u %u %lf %lf", &f.t, &f.a, &f.b, &f.x, &f.y) == 5) push(&seen, &nseen, &cseen, f);
		else { fprintf(stderr, "items: bad line after %s\n", kind); return 1; }
	}
	qsort(own, nown, sizeof *own, cmp_tab);
	qsort(seen, nseen, sizeof *seen, cmp_tab);
	long nvis = 0, nrec = 0, nrecn = 0, rec_unknown = 0;
	char buf[1024];
	// pairs: every tick's players, every ordered pair within 160 at e
	for (size_t i = 0; i < nown;) {
		size_t j = i;
		while (j < nown && own[j].t == own[i].t) j++;
		uint32_t e = own[i].t;
		if (e % every != 0) { i = j; continue; }
		for (size_t p = i; p < j; p++)
			for (size_t q = i; q < j; q++) {
				if (p == q) continue;
				const F *A = &own[p], *B = &own[q];
				double dx = A->x - B->x, dy = A->y - B->y;
				if (dx * dx + dy * dy > 160.0 * 160.0 || e < 4) continue;
				const F *a[5], *b[5];
				int ok = 1;
				for (int k = 0; k < 5 && ok; k++) ok = (a[k] = find_own(e - k, A->a)) && (b[k] = find_own(e - k, B->a));
				if (!ok) continue;
				int n = snprintf(buf, sizeof buf, "[#'vis, %u, %u, %u", e, A->a, B->a);
				for (int k = 0; k < 5; k++) n += snprintf(buf + n, sizeof buf - n, ", %.9f, %.9f, %.9f, %.9f", a[k]->x, a[k]->y, b[k]->x, b[k]->y);
				for (int k = 0; k < 4; k++) n += snprintf(buf + n, sizeof buf - n, ", %s", was_sent(e - k, A->a, B->a) ? "true" : "false");
				snprintf(buf + n, sizeof buf - n, "]");
				item(strdup(buf)), nvis++;
			}
		i = j;
	}
	// records: every STATE record, with both players' own positions
	for (size_t i = 0; i < nseen; i++) {
		if (seen[i].t % every != 0) continue;
		const F *S = &seen[i], *O = find_own(S->t, S->a), *B = find_own(S->t, S->b);
		if (!O || !B) {
			uint32_t go, gb;
			O = near_own(S->t, S->a, &go), B = near_own(S->t, S->b, &gb);
			if (!O || !B) { rec_unknown++; continue; }
			snprintf(buf, sizeof buf, "[#'recn, %u, %u, %u, %.9f, %.9f, %.9f, %.9f, %u.0, %.9f, %.9f, %u.0]", S->t, S->a, S->b, S->x, S->y, O->x, O->y, go, B->x, B->y, gb);
			item(strdup(buf)), nrecn++;
			continue;
		}
		snprintf(buf, sizeof buf, "[#'rec, %u, %u, %u, %.9f, %.9f, %.9f, %.9f, %.9f, %.9f]", S->t, S->a, S->b, S->x, S->y, O->x, O->y, B->x, B->y);
		item(strdup(buf)), nrec++;
	}
	size_t np = 0;
	for (size_t lo = 0; lo < nitems; lo += piece, np++) {
		char path[4096];
		snprintf(path, sizeof path, "%s/p%05zu.tree", argv[2], np);
		FILE *o = fopen(path, "w");
		if (!o) { perror(path); return 1; }
		tree(o, lo, lo + piece < nitems ? lo + piece : nitems);
		fputc('\n', o), fclose(o);
	}
	fprintf(stderr, "items: %ld pairs, %ld records, %ld records bounded by a nearby tick, %ld unchecked (no position within 4 ticks), %zu pieces of %zu\n", nvis, nrec, nrecn, rec_unknown, np, piece);
	return 0;
}
