#include "fdb_layer.hpp"
#include <foundationdb/fdb_c_apiversion.g.h>
#define FDB_API_VERSION FDB_LATEST_API_VERSION
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <foundationdb/fdb_c.h>
#include <pthread.h>
#include <thread>
#include <logicstore/StoreTuple.h>

static bool check(fdb_error_t e, const char *what) {
	if (e) fprintf(stderr, "fdb: %s: %s\n", what, fdb_get_error(e));
	return e == 0;
}

// Keys are relstore's FDB string tuples (third_party/hidama-logic-store): each element a 0x02-prefixed, 0x00-escaped
// byte string, so any FDB client reads them. An integer is one element of 8 big-endian bytes, so a numeric range
// (a block, a cell, a Morton range for an AOI) is a contiguous key range.
static void put_str(std::string &k, const char *s) { netphys::store::encodeElement(k, netphys::ByteView(s)); }
static void put_int(std::string &k, int64_t v) {
	char b[8];
	for (int i = 7; i >= 0; i--) b[i] = (char)(uint8_t)((uint64_t)v >> (8 * (7 - i)));
	netphys::store::encodeElement(k, netphys::ByteView(b, 8));
}

// Block until f is ready. The wait itself rarely fails; when it does, say so
// (the future's own error is still read by the caller).
static void wait(FDBFuture *f) { check(fdb_future_block_until_ready(f), "block_until_ready"); }
static void set_timeout(FDBTransaction *tr, int64_t ms) {
	if (fdb_transaction_set_option(tr, FDB_TR_OPTION_TIMEOUT, (const uint8_t *)&ms, 8)) {
	}
}

static void put_int_key(std::string &k, int64_t v) { put_int(k, v); }

std::string tuple_key(const char *kind, int64_t id) {
	std::string k;
	put_str(k, "tidepool");
	put_str(k, kind);
	if (id >= 0) put_int(k, id);
	return k;
}

// ("tidepool", kind, a, b): a two-integer key (a per-process cell guard, for one).
static std::string tuple_key2(const char *kind, int64_t a, int64_t b) {
	std::string k;
	put_str(k, "tidepool");
	put_str(k, kind);
	put_int(k, a);
	put_int(k, b);
	return k;
}

// A block's rows go out in chunks of at most VALUE_CHUNK bytes, under
// ("tidepool", "block", b, chunk): FDB refuses a value over 100,000 bytes, and a
// block holds players/K x 36 bytes (25,000 players at K = 16 is 56 KB; 44,000 is
// past the limit). The block's old chunks are cleared first, in the same
// transaction, so a block that shrinks leaves no stale chunk behind.
constexpr size_t VALUE_CHUNK = 90000;
static void put_int_key(std::string &k, int64_t v);
void BlockTxn::set_block(uint32_t b, std::string packed) {
	std::string lo = tuple_key("block", b), hi = tuple_key("block", (int64_t)b + 1);
	ops_.push_back({true, lo, hi});
	for (size_t off = 0, ch = 0; off < packed.size() || ch == 0; off += VALUE_CHUNK, ch++) {
		std::string k = lo;
		put_int_key(k, (int64_t)ch);
		ops_.push_back({false, std::move(k), packed.substr(off, VALUE_CHUNK)});
	}
}
void BlockTxn::clear_blocks_from(uint32_t b) {
	ops_.push_back({true, tuple_key("block", b), netphys::store::strinc(tuple_key("block"))});
}
void BlockTxn::guard_cells(int proc, uint32_t lo, uint32_t hi) { ranges_.push_back({tuple_key2("cell", proc, lo), tuple_key2("cell", proc, (int64_t)hi + 1)}); }
void BlockTxn::clear_block_range(uint32_t lo, uint32_t hi) { ops_.push_back({true, tuple_key("block", lo), tuple_key("block", hi)}); }
void BlockTxn::set_bar(int proc, uint32_t tick) { ops_.push_back({false, tuple_key("bar", proc), std::string((const char *)&tick, 4)}); }
void BlockTxn::set_prow(uint32_t id, const uint8_t *row40) { ops_.push_back({false, tuple_key("prow", id), std::string((const char *)row40, 40)}); }
void BlockTxn::clear_prow(uint32_t id) { ops_.push_back({true, tuple_key("prow", id), {}}); }
void BlockTxn::set_name(uint32_t id, const std::string &name) { ops_.push_back({false, tuple_key("name", id), name}); }
void BlockTxn::clear_name(uint32_t id) { ops_.push_back({true, tuple_key("name", id), {}}); }
void BlockTxn::set_tick(const uint8_t *row, size_t n) {
	ops_.push_back({false, tuple_key("tick"), std::string((const char *)row, n)});
}

bool FdbLayer::open(const std::string &cluster_file, int buggify_pct) {
	int v = fdb_get_max_api_version();
	if (v > FDB_API_VERSION) v = FDB_API_VERSION;
	if (!check(fdb_select_api_version(v), "select_api_version")) return false;
	if (buggify_pct > 0) {
		// FDB's client buggify: requests fail at random (commit_unknown_result,
		// transaction_too_old, ...), so every error path in the layer runs. For
		// correctness runs only; timing checks do not hold under it. Every
		// section is activated, so each run reaches every client fault site;
		// buggify_pct sets only how often an activated section fires. (At a
		// random activation one run fired nothing and the next stalled.)
		int64_t all = 100, p = buggify_pct;
		check(fdb_network_set_option(FDB_NET_OPTION_CLIENT_BUGGIFY_ENABLE, nullptr, 0), "client_buggify_enable");
		check(fdb_network_set_option(FDB_NET_OPTION_CLIENT_BUGGIFY_SECTION_ACTIVATED_PROBABILITY, (const uint8_t *)&all, 8), "buggify activated");
		check(fdb_network_set_option(FDB_NET_OPTION_CLIENT_BUGGIFY_SECTION_FIRED_PROBABILITY, (const uint8_t *)&p, 8), "buggify fired");
		fprintf(stderr, "fdb: client buggify on, every section activated, %d%% fired\n", buggify_pct);
	}
	if (!check(fdb_setup_network(), "setup_network")) return false;
	std::thread([] {
		pthread_setname_np(pthread_self(), "fdb-net");
		check(fdb_run_network(), "run_network");
	}).detach();
	if (!check(fdb_create_database(cluster_file.empty() ? nullptr : cluster_file.c_str(), &db_), "create_database"))
		return false;
	fprintf(stderr, "fdb: api version %d, cluster file %s\n", v, cluster_file.empty() ? "(default)" : cluster_file.c_str());
	return true;
}

bool FdbLayer::reset() {
	std::string b;
	put_str(b, "tidepool");
	std::string e = netphys::store::strinc(b);
	// FDB's retry loop inside a 10 s timeout, and a fresh transaction when that
	// timeout fires: under buggify a set timeout can fire early, and a retryable
	// error (proxy memory limit) must not stop the server before it starts. Ten
	// timeouts in a row means the cluster is not there.
	for (int attempt = 0; attempt < 10; attempt++) {
		FDBTransaction *tr;
		if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
		int64_t timeout = 10000;
		set_timeout(tr, timeout);
		fdb_error_t last = 0;
		for (;;) {
			fdb_transaction_clear_range(tr, (const uint8_t *)b.data(), (int)b.size(), (const uint8_t *)e.data(), (int)e.size());
			FDBFuture *f = fdb_transaction_commit(tr);
			wait(f);
			fdb_error_t err = fdb_future_get_error(f);
			fdb_future_destroy(f);
			if (!err) break;
			FDBFuture *r = fdb_transaction_on_error(tr, err);
			wait(r);
			last = fdb_future_get_error(r);
			fdb_future_destroy(r);
			if (last) break;
		}
		fdb_transaction_destroy(tr);
		if (!last) return true;
		if (last != 1031) return check(last, "reset");
		fprintf(stderr, "fdb: reset timed out (attempt %d of 10), starting a fresh transaction\n", attempt + 1);
	}
	return check(1031, "reset");
}

static void conflict(FDBTransaction *tr, const std::string &b, const std::string &e, FDBConflictRangeType type) {
	if (fdb_transaction_add_conflict_range(tr, (const uint8_t *)b.data(), (int)b.size(), (const uint8_t *)e.data(), (int)e.size(),
	                                       type)) {
	}
}

static void apply_ops(FDBTransaction *tr, const BlockTxn &bt, const std::vector<BlockTxn::Op> &ops,
                      const std::vector<std::pair<std::string, std::string>> &ranges) {
	(void)bt;
	// Conflict ranges go in before any write: FDB's read-your-writes layer drops
	// a read conflict on a key the transaction has already written (measured:
	// written first, staggered commits at one read version all succeed;
	// conflict first, all but one get 1020).
	for (auto &r : ranges) {
		conflict(tr, r.first, r.second, FDB_CONFLICT_RANGE_TYPE_READ);
		conflict(tr, r.first, r.second, FDB_CONFLICT_RANGE_TYPE_WRITE);
	}
	for (auto &o : ops) conflict(tr, o.key, o.clear && !o.val.empty() ? o.val : o.key + '\0', FDB_CONFLICT_RANGE_TYPE_READ);
	for (auto &o : ops) {
		const uint8_t *k = (const uint8_t *)o.key.data();
		int kn = (int)o.key.size();
		if (o.clear && !o.val.empty()) fdb_transaction_clear_range(tr, k, kn, (const uint8_t *)o.val.data(), (int)o.val.size());
		else if (o.clear) fdb_transaction_clear(tr, k, kn);
		else fdb_transaction_set(tr, k, kn, (const uint8_t *)o.val.data(), (int)o.val.size());
	}
}

FdbLayer::Warm FdbLayer::warm(double min_s, double max_s, int streak, double max_ms) {
	using clk = std::chrono::steady_clock;
	auto t0 = clk::now();
	auto secs = [&] { return std::chrono::duration<double>(clk::now() - t0).count(); };
	Warm w{0, 0, 0, false};
	int good = 0;
	std::string val(32, '\0');
	for (int tick = 0;; tick++) {
		if (secs() >= max_s) break;
		if (secs() >= min_s && good >= streak) {
			w.settled = true;
			break;
		}
		BlockTxn b;
		for (int i = 0; i < 256; i++) b.ops_.push_back({false, tuple_key("warm", i), val});
		auto a = clk::now();
		start(b, -1);
		finish(b);
		double ms = std::chrono::duration<double, std::milli>(clk::now() - a).count();
		w.worst_ms = std::max(w.worst_ms, ms);
		w.commits++;
		good = ms < max_ms ? good + 1 : 0;
		auto next = t0 + std::chrono::milliseconds(50 * (tick + 1));
		std::this_thread::sleep_until(next);
	}
	w.secs = secs();
	BlockTxn b;
	for (int i = 0; i < 256; i++) b.ops_.push_back({true, tuple_key("warm", i), {}});
	start(b, -1);
	finish(b);
	commits = 0, rows = 0;
	return w;
}

static int64_t mono_ns() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

bool FdbLayer::timed_wait(FDBFuture *f) {
	if (wait_left_ns < 0) {
		wait(f);
		return true;
	}
	if (fdb_future_is_ready(f)) return true;
	int64_t t0 = mono_ns(), end = t0 + wait_left_ns;
	bool ready = true;
	while (!fdb_future_is_ready(f)) {
		if (mono_ns() >= end) {
			ready = false;
			break;
		}
		std::this_thread::sleep_for(std::chrono::microseconds(20));
	}
	wait_left_ns = std::max<int64_t>(0, wait_left_ns - (mono_ns() - t0));
	return ready;
}

int64_t FdbLayer::read_version() {
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return -1;
	set_timeout(tr, 1000);
	FDBFuture *f = fdb_transaction_get_read_version(tr);
	// Past the gate the colour's blocks take their own read versions (-1):
	// FDB still checks every write against them.
	bool late = !timed_wait(f);
	if (late) fdb_transaction_cancel(tr);
	wait(f);
	int64_t v = -1;
	if (late) timeouts++;
	else if (!check(fdb_future_get_int64(f, &v), "get_read_version")) v = -1;
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
	return v;
}

void FdbLayer::start(BlockTxn &b, int64_t rv) {
	if (!b.tr_) {
		if (!check(fdb_database_create_transaction(db_, &b.tr_), "create_transaction")) return;
		set_timeout(b.tr_, commit_timeout_ms);
		b.attempts_ = 0;
		if (rv >= 0) fdb_transaction_set_read_version(b.tr_, rv);
	}
	apply_ops(b.tr_, b, b.ops_, b.ranges_);
	b.f_ = fdb_transaction_commit(b.tr_);
}

bool FdbLayer::finish(BlockTxn &b) {
	if (!b.tr_) {
		failures++;
		b.ops_.clear();
		return false;
	}
	bool ok = false;
	for (;;) {
		if (!timed_wait(b.f_)) fdb_transaction_cancel(b.tr_); // past the gate: abandon it (1025)
		wait(b.f_);
		fdb_error_t e = fdb_future_get_error(b.f_);
		fdb_future_destroy(b.f_);
		b.f_ = nullptr;
		if (!e && inject_every > 0 && (++attempts_seen_ % (uint64_t)inject_every) == 0) {
			e = 1020; // gold lane: as if FDB had refused the commit (the rows were written; the retry writes them again)
			injected++;
		}
		if (!e) {
			ok = true;
			int64_t cv = -1;
			if (!fdb_transaction_get_committed_version(b.tr_, &cv) && cv > committed_max) {
				committed_max = cv;
				committed_at_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
			}
			break;
		}
		if (e == 1031 || e == 1025) { // timed out, or cancelled at the tick's gate: no retry
			timeouts++;
			gave_up++;
			break;
		}
		if (e == 1020) colour_conflicts++;
		// FDB's retry loop, capped (5 attempts, inside commit_timeout_ms) so a
		// tick never waits on FDB past its budget. --no-retry gives up at once.
		if (no_retry || ++b.attempts_ >= 5) {
			if (!no_retry) check(e, "commit");
			gave_up++;
			break;
		}
		retries++;
		FDBFuture *r = fdb_transaction_on_error(b.tr_, e);
		if (!timed_wait(r)) fdb_transaction_cancel(b.tr_);
		wait(r);
		fdb_error_t e2 = fdb_future_get_error(r);
		fdb_future_destroy(r);
		if (e2) {
			check(e2, "commit");
			gave_up++;
			break;
		}
		apply_ops(b.tr_, b, b.ops_, b.ranges_);
		b.f_ = fdb_transaction_commit(b.tr_);
	}
	fdb_transaction_destroy(b.tr_);
	b.tr_ = nullptr;
	rows += b.ops_.size();
	b.ops_.clear();
	b.ranges_.clear();
	commits++;
	if (!ok) failures++;
	return ok;
}

bool FdbLayer::read_block(uint32_t b, std::string &out) {
	// Retried through on_error like any FDB reader: under buggify the read
	// itself fails (proxy memory limit, timeouts), and an unread block must
	// not count as a mismatch. false: still unreadable after the retries.
	std::string lo = tuple_key("block", b), hi = tuple_key("block", (int64_t)b + 1);
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
	set_timeout(tr, 5000);
	bool ok = false;
	for (int attempt = 0; attempt < 20; attempt++) {
		out.clear();
		std::string beg = lo;
		fdb_error_t e = 0;
		for (int more = 1, iter = 1; more && !e;) {
			FDBFuture *f = fdb_transaction_get_range(tr, (const uint8_t *)beg.data(), (int)beg.size(), 0, 1, (const uint8_t *)hi.data(),
			                                         (int)hi.size(), 0, 1, 0, 0, FDB_STREAMING_MODE_WANT_ALL, iter++, 0, 0);
			wait(f);
			const FDBKeyValue *kv;
			int n = 0;
			e = fdb_future_get_keyvalue_array(f, &kv, &n, &more);
			if (!e) {
				for (int i = 0; i < n; i++) out.append((const char *)kv[i].value, kv[i].value_length);
				if (n > 0) beg.assign((const char *)kv[n - 1].key, kv[n - 1].key_length), beg += '\0';
			}
			fdb_future_destroy(f);
		}
		if (!e) {
			ok = true;
			break;
		}
		FDBFuture *r = fdb_transaction_on_error(tr, e);
		wait(r);
		fdb_error_t e2 = fdb_future_get_error(r);
		fdb_future_destroy(r);
		if (e2) break;
	}
	fdb_transaction_destroy(tr);
	return ok;
}

bool FdbLayer::read_world( std::string &out) {
	// Retried through on_error like any FDB reader: under buggify the read
	// itself fails (proxy memory limit, timeouts), and an unread block must
	// not count as a mismatch. false: still unreadable after the retries.
	std::string lo = tuple_key("block"), hi = netphys::store::strinc(lo); // the whole block subspace
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
	set_timeout(tr, world_read_ms); // bounded: under the 40 ms tick, so a slow read fails instead of eating it
	bool ok = false;
	for (int attempt = 0; attempt < 1; attempt++) { // one shot: a read that misses its budget is a miss, not a retry that eats more ticks
		out.clear();
		std::string beg = lo;
		fdb_error_t e = 0;
		for (int more = 1, iter = 1; more && !e;) {
			FDBFuture *f = fdb_transaction_get_range(tr, (const uint8_t *)beg.data(), (int)beg.size(), 0, 1, (const uint8_t *)hi.data(),
			                                         (int)hi.size(), 0, 1, 0, 0, FDB_STREAMING_MODE_WANT_ALL, iter++, 0, 0);
			wait(f);
			const FDBKeyValue *kv;
			int n = 0;
			e = fdb_future_get_keyvalue_array(f, &kv, &n, &more);
			if (!e) {
				for (int i = 0; i < n; i++) out.append((const char *)kv[i].value, kv[i].value_length);
				if (n > 0) beg.assign((const char *)kv[n - 1].key, kv[n - 1].key_length), beg += '\0';
			}
			fdb_future_destroy(f);
		}
		if (!e) {
			ok = true;
			break;
		}
		FDBFuture *r = fdb_transaction_on_error(tr, e);
		wait(r);
		fdb_error_t e2 = fdb_future_get_error(r);
		fdb_future_destroy(r);
		if (e2) break;
	}
	fdb_transaction_destroy(tr);
	return ok;
}

uint32_t FdbLayer::read_bar_min(const char *kind, int nproc) {
	// One transaction at a fresh read version, one get per process's barrier marker; the minimum is the tick every
	// process has reached. A missing marker (a process not yet at this tick) reads 0, so the minimum gates on it.
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return 0;
	set_timeout(tr, 1000);
	uint32_t mn = UINT32_MAX;
	for (int p = 0; p < nproc; p++) {
		std::string k = tuple_key(kind, p);
		FDBFuture *f = fdb_transaction_get(tr, (const uint8_t *)k.data(), (int)k.size(), 0);
		wait(f);
		fdb_bool_t present = 0;
		const uint8_t *val = nullptr;
		int len = 0;
		uint32_t v = 0;
		if (!fdb_future_get_value(f, &present, &val, &len) && present && len >= 4) std::memcpy(&v, val, 4);
		fdb_future_destroy(f);
		mn = std::min(mn, v);
	}
	fdb_transaction_destroy(tr);
	return mn == UINT32_MAX ? 0 : mn;
}

void FdbLayer::mark_ready() {
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return;
	set_timeout(tr, 5000);
	std::string k = tuple_key("ready");
	uint8_t one = 1;
	fdb_transaction_set(tr, (const uint8_t *)k.data(), (int)k.size(), &one, 1);
	FDBFuture *f = fdb_transaction_commit(tr);
	wait(f);
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
}

bool FdbLayer::wait_ready(double secs) {
	auto t0 = std::chrono::steady_clock::now();
	std::string k = tuple_key("ready");
	for (;;) {
		FDBTransaction *tr;
		if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
		set_timeout(tr, 1000);
		FDBFuture *f = fdb_transaction_get(tr, (const uint8_t *)k.data(), (int)k.size(), 0);
		wait(f);
		fdb_bool_t present = 0;
		const uint8_t *val = nullptr;
		int len = 0;
		bool ok = fdb_future_get_value(f, &present, &val, &len) == 0 && present;
		fdb_future_destroy(f);
		fdb_transaction_destroy(tr);
		if (ok) return true;
		if (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > secs) return false;
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
}

void FdbLayer::set_read_bar(int proc, uint32_t tick) {
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return;
	set_timeout(tr, 1000);
	std::string k = tuple_key("rbar", proc);
	fdb_transaction_set(tr, (const uint8_t *)k.data(), (int)k.size(), (const uint8_t *)&tick, 4);
	FDBFuture *f = fdb_transaction_commit(tr);
	wait(f);
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
}

bool FdbLayer::read_prows(std::string &out) {
	std::string lo = tuple_key("prow"), hi = netphys::store::strinc(lo); // the whole per-player row subspace
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
	set_timeout(tr, 5000);
	bool ok = false;
	for (int attempt = 0; attempt < 20; attempt++) {
		out.clear();
		std::string beg = lo;
		fdb_error_t e = 0;
		for (int more = 1, iter = 1; more && !e;) {
			FDBFuture *f = fdb_transaction_get_range(tr, (const uint8_t *)beg.data(), (int)beg.size(), 0, 1, (const uint8_t *)hi.data(),
			                                         (int)hi.size(), 0, 1, 0, 0, FDB_STREAMING_MODE_WANT_ALL, iter++, 0, 0);
			wait(f);
			const FDBKeyValue *kv;
			int n = 0;
			e = fdb_future_get_keyvalue_array(f, &kv, &n, &more);
			if (!e) {
				for (int i = 0; i < n; i++) out.append((const char *)kv[i].value, kv[i].value_length);
				if (n > 0) beg.assign((const char *)kv[n - 1].key, kv[n - 1].key_length), beg += '\0';
			}
			fdb_future_destroy(f);
		}
		if (!e) { ok = true; break; }
		FDBFuture *r = fdb_transaction_on_error(tr, e);
		wait(r);
		fdb_error_t e2 = fdb_future_get_error(r);
		fdb_future_destroy(r);
		if (e2) break;
	}
	fdb_transaction_destroy(tr);
	return ok;
}

bool FdbLayer::commit_prows(int proc, uint32_t tick, const std::vector<std::pair<uint32_t, const uint8_t *>> &rows,
                            const std::vector<uint32_t> &gone) {
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
	set_timeout(tr, 5000);
	std::string bk = tuple_key("bar", proc);
	for (;;) { // FDB's own retry loop, ungated: the barrier marker and rows must land every tick
		for (auto &[id, row] : rows) {
			std::string k = tuple_key("prow", id);
			fdb_transaction_set(tr, (const uint8_t *)k.data(), (int)k.size(), row, 40);
		}
		for (uint32_t id : gone) {
			std::string k = tuple_key("prow", id);
			fdb_transaction_clear(tr, (const uint8_t *)k.data(), (int)k.size());
		}
		fdb_transaction_set(tr, (const uint8_t *)bk.data(), (int)bk.size(), (const uint8_t *)&tick, 4);
		FDBFuture *f = fdb_transaction_commit(tr);
		wait(f);
		fdb_error_t e = fdb_future_get_error(f);
		fdb_future_destroy(f);
		if (!e) {
			int64_t cv = -1;
			if (!fdb_transaction_get_committed_version(tr, &cv) && cv > committed_max) {
				committed_max = cv;
				committed_at_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
			}
			fdb_transaction_destroy(tr);
			commits++;
			this->rows += rows.size();
			return true;
		}
		FDBFuture *r = fdb_transaction_on_error(tr, e);
		wait(r);
		fdb_error_t e2 = fdb_future_get_error(r);
		fdb_future_destroy(r);
		if (e2) {
			check(e2, "commit_prows");
			fdb_transaction_destroy(tr);
			failures++;
			return false;
		}
	}
}
