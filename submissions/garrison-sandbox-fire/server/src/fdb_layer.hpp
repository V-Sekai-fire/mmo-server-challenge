// The FoundationDB layer (RFD66606-6003): the world's rows live in FDB under the
// tuple subspace ("tidepool"). A tick is a set of block transactions: each block
// of players (a contiguous run of the spatial grid) sets its changed rows in its
// own strict-serializable transaction, built and committed on its own core.
// Blocks of one colour commit at the same time; every key a block writes is
// also a read-conflict range, so if two blocks of one colour ever touch the
// same row FDB refuses one of them (not_committed): the colouring is checked by
// FDB itself. Colours commit one after another; the tick's frames go out only
// after every block has committed.
#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

struct FDB_database;
struct FDB_transaction;
struct FDB_future;

class FdbLayer;

class BlockTxn {
  public:
	// A block's rows: one value, ("tidepool", "block", b) = n x (u32 id, 32-byte row).
	void set_block(uint32_t b, std::string packed);
	// Clear the block keys from b on (blocks no longer cut this tick).
	void clear_blocks_from(uint32_t b);
	// The block owns cells [lo, hi]: one read and one write conflict range over
	// ("tidepool", "cell", lo..hi), so two blocks of one colour that share a
	// cell conflict, and FDB refuses the later one.
	void guard_cells(uint32_t lo, uint32_t hi);
	void set_name(uint32_t id, const std::string &name);
	void clear_name(uint32_t id);
	void set_tick(const uint8_t *row, size_t n);
	bool empty() const { return ops_.empty() && ranges_.empty(); }
	size_t size() const { return ops_.size(); }
	void clear() { ops_.clear(), ranges_.clear(); }

	struct Op {
		bool clear; // with a non-empty val: clear the range [key, val)
		std::string key, val;
	};

  private:
	friend class FdbLayer;
	std::vector<Op> ops_;
	std::vector<std::pair<std::string, std::string>> ranges_; // read+write conflict ranges
	FDB_transaction *tr_ = nullptr;
	FDB_future *f_ = nullptr;
	int attempts_ = 0;
};

class FdbLayer {
  public:
	// Selects the library's own maximum API version, starts the network thread
	// and opens the cluster file ("" = the default cluster file).
	bool open(const std::string &cluster_file, int buggify_pct = 0);
	// Clear the subspace: each run starts a fresh world at tick 0.
	bool reset();
	// Commit a tick-sized load (256 rows) every 50 ms until min_s have passed and
	// the last `streak` commits each took under max_ms, or until max_s; then
	// clear it. A fresh cluster's one-off stalls happen here, not in play.
	struct Warm {
		double secs, worst_ms;
		int commits;
		bool settled;
	};
	Warm warm(double min_s, double max_s, int streak, double max_ms);
	// The snapshot a colour's blocks all read: one read version for the colour
	// (taken after the previous colour committed). With it, two blocks of one
	// colour that write the same row always conflict, whatever their timing.
	int64_t read_version();
	// Commit a block at read version rv (callable from the worker that built the
	// block); finish waits for it, retrying on a retryable error.
	void start(BlockTxn &b, int64_t rv);
	bool finish(BlockTxn &b); // false: given up after retries
	std::atomic<uint64_t> commits{0}, failures{0}, rows{0}, colour_conflicts{0};
	// Fault lanes. retries: errors FDB returned that were retried; gave_up:
	// commits abandoned after their retries (their rows are lost); timeouts:
	// commits that missed commit_timeout_ms (also counted in gave_up, never
	// in retries). A timed-out commit can still land, so the block's next
	// commit may conflict once (1020) per timeout.
	std::atomic<uint64_t> retries{0}, gave_up{0}, injected{0}, timeouts{0};
	int inject_every = 0; // gold lane: fail every Nth commit attempt ourselves (1020)
	bool no_retry = false; // never retry a failed commit
	int64_t commit_timeout_ms = 40; // a tick's transaction (retries included) must land inside this
	// RFD66606-6009 latency gate: how long the tick may still block on FDB
	// (ns). Only blocking counts, not the tick's CPU work. A wait that would
	// pass it cancels its transaction (counted in timeouts and gave_up); the
	// block's next commit is the next viable entry. Negative: no gate.
	int64_t wait_left_ns = -1;
	// The highest version this layer's commits landed at, and when (steady clock ns): a valid read version for the
	// next commits (they read nothing another writer wrote after it), with no read-version round trip.
	int64_t committed_max = -1, committed_at_ns = 0;
	bool timed_wait(struct FDB_future *f); // false: the gate is spent and f is not ready
	// Read a block's rows back (all its chunks, in order) at a fresh read
	// version. false: FDB would not answer, even after retries.
	bool read_block(uint32_t b, std::string &out);
	// Read every block's rows back (the whole world) at a fresh read version. false: FDB would not answer.
	int64_t world_read_ms = 10; // step 10a: a one-shot read bounded well under the 40 ms a tick may block; over it, the read fails (a miss), never eating more than its budget
	bool read_world(std::string &out);

  private:
	FDB_database *db_ = nullptr;
	uint64_t attempts_seen_ = 0;
};

// The tuple encoding of ("tidepool", kind, id) and ("tidepool", kind).
std::string tuple_key(const char *kind, int64_t id = -1);
