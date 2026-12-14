// The layer's BUGGIFY: FoundationDB's idea applied to our own code. --buggify P turns on FDB's client buggify
// (fdb_layer.cpp: requests fail at random) and these sections, each firing at P percent where it is evaluated. A
// section perturbs timing or scheduling only, never an answer, so a correct layer passes the lanes with it on and a
// layer that leans on a lucky schedule fails them (the flush-by-thread bug of 2026-12-13 hid behind one).
#pragma once
#include <atomic>
#include <cstdint>

namespace buggify {
inline std::atomic<int> pct{0}; // 0: off (the scoring box never sets --buggify)
inline bool fire() {
	int p = pct.load(std::memory_order_relaxed);
	if (p <= 0) return false;
	thread_local uint64_t s = 0x9E3779B97F4A7C15ull ^ (uint64_t)(uintptr_t)&s; // xorshift64, one stream a thread
	s ^= s << 13, s ^= s >> 7, s ^= s << 17;
	return (int)(s % 100) < p;
}
} // namespace buggify

#define BUGGIFY (buggify::fire())
