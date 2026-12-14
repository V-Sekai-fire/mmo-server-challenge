// The tick's worker pool, after interactor-avbd-guest's block-coloured sweep
// (guest/avbd_host.cpp): one generation counter and one arrival counter; every
// core runs its share of the current job, then the caller goes on. Workers
// spin a little, then sleep on the generation (a tick is 50 ms; they must not
// burn the cores the network and FDB threads need between ticks).
#pragma once
#include "buggify.hpp"
#include <algorithm>
#include <chrono>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <pthread.h>
#include <thread>
#include <vector>
#if defined(__x86_64__)
#include <immintrin.h>
#endif

class TickPool {
  public:
	explicit TickPool(int threads) : threads_(threads < 1 ? 1 : threads) {
		for (int t = 1; t < threads_; t++)
			workers_.emplace_back([this, t] {
				char name[16];
				snprintf(name, sizeof name, "tick-%d", t);
				pthread_setname_np(pthread_self(), name); // per-thread CPU in bpftrace/perf
				work(t);
			});
	}
	~TickPool() {
		stop_.store(true);
		gen_.fetch_add(1);
		gen_.notify_all();
		for (auto &w : workers_) w.join();
	}
	int threads() const { return threads_; }
	// fn(lo, hi, thread) over [0, n): every thread claims the next chunk of about n / (16 * threads) elements
	// from a shared counter until none is left, so a thread that finishes early takes more (the hotspot crowd's
	// viewers cost far more than the rest, and an even split waited on the slowest share); returns when every
	// chunk is done. A thread may get several chunks; the split never changes an answer: each element is its
	// own work.
	void parallel_for(size_t n, const std::function<void(size_t, size_t, int)> &fn) {
		if (n == 0) return;
		size_t parts = std::min<size_t>((size_t)threads_, n);
		if (parts <= 1) return fn(0, n, 0);
		n_ = n;
		parts_ = (int)parts;
		grain_ = std::max<size_t>(1, n / ((size_t)threads_ * 16));
		next_.store(0, std::memory_order_relaxed);
		fn_ = &fn;
		arrived_.store(0, std::memory_order_relaxed);
		gen_.fetch_add(1, std::memory_order_acq_rel);
		gen_.notify_all();
		share(0);
		while (arrived_.load(std::memory_order_acquire) != (uint32_t)(threads_ - 1)) pause();
	}

  private:
	int threads_;
	std::vector<std::thread> workers_;
	std::atomic<uint32_t> gen_{0}, arrived_{0};
	std::atomic<bool> stop_{false};
	size_t n_ = 0, grain_ = 1;
	std::atomic<size_t> next_{0};
	int parts_ = 1;
	const std::function<void(size_t, size_t, int)> *fn_ = nullptr;
	static void pause() {
#if defined(__x86_64__)
		_mm_pause();
#endif
	}
	void share(int t) {
		if (t >= parts_) return;
		// BUGGIFY: a worker wakes late, so the others take its items (one thread may run several, another none)
		if (t != 0 && BUGGIFY) std::this_thread::sleep_for(std::chrono::microseconds(300));
		for (size_t lo; (lo = next_.fetch_add(grain_, std::memory_order_relaxed)) < n_;)
			(*fn_)(lo, std::min(n_, lo + grain_), t);
	}
	void work(int t) {
		uint32_t seen = 0;
		for (;;) {
			uint32_t now;
			for (int spin = 0; (now = gen_.load(std::memory_order_acquire)) == seen; spin++) {
				if (stop_.load(std::memory_order_relaxed)) return;
				if (spin < 4096) pause();
				else gen_.wait(seen, std::memory_order_acquire);
			}
			seen = now;
			if (stop_.load(std::memory_order_relaxed)) return;
			share(t);
			arrived_.fetch_add(1, std::memory_order_acq_rel);
		}
	}
};
