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

static bool check(fdb_error_t e, const char *what) {
	if (e) fprintf(stderr, "fdb: %s: %s\n", what, fdb_get_error(e));
	return e == 0;
}

static void put_str(std::string &k, const char *s) {
	k += '\x02';
	k += s;
	k += '\0';
}

static void put_int(std::string &k, int64_t v) {
	// the tuple layer's positive integer: 0x14 + byte count, big-endian
	uint8_t b[8];
	int n = 0;
	for (uint64_t u = (uint64_t)v; u; u >>= 8) b[n++] = (uint8_t)u;
	k += (char)(0x14 + n);
	for (int i = n - 1; i >= 0; i--) k += (char)b[i];
}

static void wait(FDBFuture *f) {
	if (fdb_future_block_until_ready(f)) {
	}
}
static void set_timeout(FDBTransaction *tr, int64_t ms) {
	if (fdb_transaction_set_option(tr, FDB_TR_OPTION_TIMEOUT, (const uint8_t *)&ms, 8)) {
	}
}

std::string tuple_key(const char *kind, int64_t id) {
	std::string k;
	put_str(k, "tidepool");
	put_str(k, kind);
	if (id >= 0) put_int(k, id);
	return k;
}

void BlockTxn::set_block(uint32_t b, std::string packed) { ops_.push_back({false, tuple_key("block", b), std::move(packed)}); }
void BlockTxn::clear_blocks_from(uint32_t b) {
	std::string end = tuple_key("block");
	end += '\xff';
	ops_.push_back({true, tuple_key("block", b), end});
}
void BlockTxn::guard_cells(uint32_t lo, uint32_t hi) { ranges_.push_back({tuple_key("cell", lo), tuple_key("cell", (int64_t)hi + 1)}); }
void BlockTxn::set_name(uint32_t id, const std::string &name) { ops_.push_back({false, tuple_key("name", id), name}); }
void BlockTxn::clear_name(uint32_t id) { ops_.push_back({true, tuple_key("name", id), {}}); }
void BlockTxn::set_tick(const uint8_t *row, size_t n) {
	ops_.push_back({false, tuple_key("tick"), std::string((const char *)row, n)});
}

bool FdbLayer::open(const std::string &cluster_file) {
	int v = fdb_get_max_api_version();
	if (v > FDB_API_VERSION) v = FDB_API_VERSION;
	if (!check(fdb_select_api_version(v), "select_api_version")) return false;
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
	std::string e = b + '\xff';
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return false;
	int64_t timeout = 10000;
	set_timeout(tr, timeout);
	fdb_transaction_clear_range(tr, (const uint8_t *)b.data(), (int)b.size(), (const uint8_t *)e.data(), (int)e.size());
	FDBFuture *f = fdb_transaction_commit(tr);
	wait(f);
	bool ok = check(fdb_future_get_error(f), "reset");
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
	return ok;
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

int64_t FdbLayer::read_version() {
	FDBTransaction *tr;
	if (!check(fdb_database_create_transaction(db_, &tr), "create_transaction")) return -1;
	set_timeout(tr, 1000);
	FDBFuture *f = fdb_transaction_get_read_version(tr);
	wait(f);
	int64_t v = -1;
	if (!check(fdb_future_get_int64(f, &v), "get_read_version")) v = -1;
	fdb_future_destroy(f);
	fdb_transaction_destroy(tr);
	return v;
}

void FdbLayer::start(BlockTxn &b, int64_t rv) {
	if (!b.tr_) {
		if (!check(fdb_database_create_transaction(db_, &b.tr_), "create_transaction")) return;
		int64_t timeout = 1000;
		set_timeout(b.tr_, timeout);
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
		wait(b.f_);
		fdb_error_t e = fdb_future_get_error(b.f_);
		fdb_future_destroy(b.f_);
		b.f_ = nullptr;
		if (!e) {
			ok = true;
			break;
		}
		if (e == 1020) colour_conflicts++; // not_committed: two blocks of one colour shared a row
		if (++b.attempts_ >= 5) {
			check(e, "commit");
			break;
		}
		FDBFuture *r = fdb_transaction_on_error(b.tr_, e);
		wait(r);
		fdb_error_t e2 = fdb_future_get_error(r);
		fdb_future_destroy(r);
		if (e2) {
			check(e2, "commit");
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
