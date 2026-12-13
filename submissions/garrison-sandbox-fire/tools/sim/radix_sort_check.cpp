// The server's radix_sort_morton (slices run one after another here) against std::sort: equal output, and time.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>
static void radix(std::vector<uint64_t> &k, std::vector<uint64_t> &tmp, size_t T) {
	const size_t n = k.size(); tmp.resize(n); std::vector<uint32_t> cnt(T * 256);
	uint64_t *src = k.data(), *dst = tmp.data();
	for (int pass = 0; pass < 4; pass++) {
		const int sh = 32 + 8 * pass; std::fill(cnt.begin(), cnt.end(), 0);
		for (size_t t = 0; t < T; t++) { uint32_t *c = &cnt[t * 256]; for (size_t i = n * t / T, e = n * (t + 1) / T; i < e; i++) c[(src[i] >> sh) & 255]++; }
		uint32_t at = 0;
		for (size_t d = 0; d < 256; d++) for (size_t t = 0; t < T; t++) { uint32_t c = cnt[t * 256 + d]; cnt[t * 256 + d] = at; at += c; }
		for (size_t t = 0; t < T; t++) { uint32_t *c = &cnt[t * 256]; for (size_t i = n * t / T, e = n * (t + 1) / T; i < e; i++) dst[c[(src[i] >> sh) & 255]++] = src[i]; }
		std::swap(src, dst);
	}
}
int main() {
	std::mt19937_64 g(7); int bad = 0;
	for (int trial = 0; trial < 200; trial++) {
		size_t n = 1 + g() % 30000; std::vector<uint64_t> k(n);
		uint32_t span = trial % 3 == 0 ? 50 : trial % 3 == 1 ? 5000 : 0xFFFFFFFF; // dense crowds share Morton codes
		for (size_t i = 0; i < n; i++) k[i] = (g() % 10 == 0) ? UINT64_MAX : ((uint64_t)(uint32_t)(g() % span) << 32) | i;
		auto r = k, tmp = k; std::sort(r.begin(), r.end()); radix(k, tmp, 1 + trial % 8);
		bad += k != r;
	}
	printf("radix == std::sort on 200 random cases: %d differ\n", bad);
	size_t n = 8000; std::vector<uint64_t> base(n); for (size_t i = 0; i < n; i++) base[i] = ((uint64_t)(uint32_t)(g() % 4000) << 32) | i;
	double best_s = 1e9, best_r = 1e9;
	for (int rep = 0; rep < 200; rep++) {
		auto a = base, tmp = base;
		auto t0 = std::chrono::steady_clock::now(); std::sort(a.begin(), a.end()); auto t1 = std::chrono::steady_clock::now();
		auto b = base; radix(b, tmp, 8); auto t2 = std::chrono::steady_clock::now();
		best_s = std::min(best_s, std::chrono::duration<double, std::micro>(t1 - t0).count());
		best_r = std::min(best_r, std::chrono::duration<double, std::micro>(t2 - t1).count());
	}
	printf("8,000 keys, one thread: std::sort %.0f us, radix (all 8 slices) %.0f us; radix per slice on 8 threads about %.0f us\n", best_s, best_r, best_r / 8);
}
