// Garrison's server: Tidepool's game as a FoundationDB layer on the challenge's
// UDP ports (RFD66606-6003).
//   HOTSPOT_SEED  u64 seed for the core hotspot path (default 1)
//   --port N      first UDP port (default 7000; binds N..N+15)
//   --terrain P   terrain map (default terrain.txt; `none` = the open map)
//   --data DIR    data/core.json and data/game_data.json (default data)
//   --cluster F   FDB cluster file (default: FDB's default cluster file)
//   --t0 T        run.sh's start (epoch seconds): the warm-up's clock
//   --warm-until S, --bind-by S  warm FDB until S s after t0, bind by S s (default 22, 26; --bind-by 0 = none)
//   --audit K     every K ticks, read the blocks back and compare (a lost write shows here)
//   --inject-fail N  gold lane: fail every Nth commit attempt ourselves
//   --no-retry 1  never retry a failed commit
//   --commit-timeout-ms T  a tick's transaction must land within T ms (default 40; 0 = none)
//   --send-on-failure 1  planted lane: send a tick's frames even if its commit failed
//   --plant-dup 1  planted lane: each block's first player written twice at one tick, one byte apart (audit split)
//   --plant-slow N  planted lane: N hash rounds a live player a tick, serial (probe calibration)
//   --plant-split N  planted defect (tools/gold): 1 in N player pairs never see each other
//   --fdb-budget-ms N  RFD66606-6009: ms a tick may block on FDB in all (CPU work not counted)
//   --frames-wait 0  RFD66606-6009: send frames without waiting for or claiming the commit
//   --early-release 1  planted lane: a block drops a crossing player before its destination is confirmed
//   --buggify P   FDB client buggify at P percent (correctness runs only)
//   --threads N   tick cores (default: the cores this process may run on)
//   --blocks K    blocks a tick (default 16): each a core's job and one FDB transaction
//   --reach R     cells a player's tick may write (default 0, Tidepool); sets the colouring
//   --plant-shared-row 1  planted lane: every block writes one row; FDB must refuse
#include "buggify.hpp"
#include "world.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <ctime>
#include <sched.h>
#include <sys/resource.h>
#include <thread>

static const char *arg(int argc, char **argv, const char *name, const char *def) {
	for (int i = 1; i + 1 < argc; i++)
		if (!strcmp(argv[i], name)) return argv[i + 1];
	return def;
}

int main(int argc, char **argv) {
	setvbuf(stderr, nullptr, _IOLBF, 0);
	const char *seed_env = getenv("HOTSPOT_SEED");
	uint64_t seed = seed_env ? strtoull(seed_env, nullptr, 10) : 1;
	int port = atoi(arg(argc, argv, "--port", "7000"));
	int nports = atoi(arg(argc, argv, "--ports", "16"));
	int proc = atoi(arg(argc, argv, "--proc", "0"));
	int nproc = atoi(arg(argc, argv, "--nproc", "1"));
	if (nproc < 1) nproc = 1;
	int per = nports / nproc;
	if (per < 1) per = 1;
	int base = port + proc * per;
	int count = (proc >= nproc - 1) ? (nports - proc * per) : per;
	if (count < 1) count = 1;
	std::string data = arg(argc, argv, "--data", "data");
	std::string terrain = arg(argc, argv, "--terrain", "terrain.txt");
	std::string cluster = arg(argc, argv, "--cluster", "");
	rlimit r;
	if (getrlimit(RLIMIT_NOFILE, &r) == 0 && r.rlim_cur < r.rlim_max) r.rlim_cur = r.rlim_max, setrlimit(RLIMIT_NOFILE, &r);
	try {
		load_core(data + "/core.json");
		load_game(data + "/game_data.json");
	} catch (std::exception &e) {
		fprintf(stderr, "data: %s\n", e.what());
		return 1;
	}
	TerrainMap map;
	try {
		map = terrain == "none" ? TerrainMap::open_map() : TerrainMap::load(terrain);
	} catch (std::exception &e) {
		fprintf(stderr, "terrain map: %s\n", e.what());
		return 1;
	}
	FdbLayer fdb;
	int buggify = atoi(arg(argc, argv, "--buggify", "0"));
	buggify::pct = buggify; // the layer's own sections (buggify.hpp), at the same percent as FDB's client buggify
	if (!fdb.open(cluster, buggify)) {
		fprintf(stderr, "fdb: cannot open the cluster\n");
		return 1;
	}
	// One process clears the shared subspace (each run a fresh world at tick 0); the others wait for its ready marker.
	if (proc == 0) {
		if (!fdb.reset()) {
			fprintf(stderr, "fdb: cannot clear the tidepool subspace\n");
			return 1;
		}
		fdb.mark_ready();
	} else if (!fdb.wait_ready(25.0)) {
		fprintf(stderr, "fdb: process %d: proc 0 never signalled ready\n", proc);
		return 1;
	}
	// Warm the fresh cluster before taking players: in its first 10-25 s a new
	// FDB stalls a commit or two for 100-150 ms (seen with the memory engine: snapshot and TLog
	// queue fsync: TLogQueueCommitSlow, CI 2026-12-12), long enough to make USE
	// replies late. Commit a tick-sized load at 20 Hz until at least --warm-until
	// seconds after run.sh started (--t0) and the last 40 commits each took under
	// 20 ms, and never past --bind-by seconds: the rules give 30 s to answer HELLO.
	double t0 = atof(arg(argc, argv, "--t0", "0"));
	double warm_until = atof(arg(argc, argv, "--warm-until", "22")), bind_by = atof(arg(argc, argv, "--bind-by", "26"));
	if (bind_by > 0) {
		timespec now;
		clock_gettime(CLOCK_REALTIME, &now);
		double since = t0 > 0 ? (double)now.tv_sec + (double)now.tv_nsec / 1e9 - t0 : 0;
		auto r = fdb.warm(std::max(0.0, warm_until - since), std::max(0.0, bind_by - since), 40, 20.0);
		fprintf(stderr, "fdb warm-up: started %.1f s after run.sh, %.1f s, %d commits, worst %.1f ms, %s\n", since, r.secs,
		        r.commits, r.worst_ms, r.settled ? "settled" : "not settled (bind-by reached)");
	}
	Udp udp;
	if (!udp.start("0.0.0.0", (uint16_t)base, count)) return 1;
	fprintf(stderr, "garrison server [proc %d/%d] on udp %d-%d | hotspot seed %llu | terrain %s (%d layers, free %X, hotspot %X)\n", proc, nproc, base,
	        base + count - 1, (unsigned long long)seed, terrain.c_str(), map.layers, map.free, map.hot);
	int threads = atoi(arg(argc, argv, "--threads", "0"));
	if (threads <= 0) { // the cores this process may run on (taskset, cgroups), not the machine's
		cpu_set_t set;
		threads = sched_getaffinity(0, sizeof set, &set) == 0 ? CPU_COUNT(&set) : (int)std::thread::hardware_concurrency();
	}
	int blocks = std::min(64, atoi(arg(argc, argv, "--blocks", "16"))); // a block's contacts are a 64-bit mask
	int reach = atoi(arg(argc, argv, "--reach", "0"));
	bool plant = atoi(arg(argc, argv, "--plant-shared-row", "0")) != 0;
	TickPool pool(threads);
	fprintf(stderr, "tick: %d threads, %d blocks, reach %d cells%s\n", pool.threads(), blocks, reach,
	        plant ? ", PLANTED shared row" : "");
	World w(seed, std::move(map), udp, fdb, pool, blocks, reach, plant);
	w.proc_ = proc;
	w.nproc_ = nproc;
	w.audit_ = atoi(arg(argc, argv, "--audit", "0"));
	fdb.inject_every = atoi(arg(argc, argv, "--inject-fail", "0"));
	fdb.no_retry = atoi(arg(argc, argv, "--no-retry", "0")) != 0;
	fdb.commit_timeout_ms = atoi(arg(argc, argv, "--commit-timeout-ms", "40"));
	w.send_on_failure_ = atoi(arg(argc, argv, "--send-on-failure", "0")) != 0;
	w.plant_dup_ = atoi(arg(argc, argv, "--plant-dup", "0")) != 0;
	w.plant_slow_ = (uint32_t)atoi(arg(argc, argv, "--plant-slow", "0"));
	w.plant_split_ = (uint32_t)atoi(arg(argc, argv, "--plant-split", "0")); // tools/gold planted defect
	w.plant_unflushed_ = atoi(arg(argc, argv, "--plant-unflushed", "0")) != 0; // tools/lanes planted defect
	w.world_from_fdb_ = atoi(arg(argc, argv, "--world-from-fdb", "0")) != 0; // step 10a: the world from FDB
	if (const char *ms = arg(argc, argv, "--world-read-ms", nullptr); ms && *ms) fdb.world_read_ms = atoi(ms); // bounded under 40 ms
	if (const char *g = arg(argc, argv, "--spawn-gather", nullptr); g && *g) // stress: --spawn-gather X,Y
		w.spawn_gather_ = sscanf(g, "%lf,%lf", &w.gather_x_, &w.gather_y_) == 2;
	w.frames_wait_ = atoi(arg(argc, argv, "--frames-wait", "1")) != 0;
	w.fdb_rv_chain_ = atoi(arg(argc, argv, "--fdb-rv-chain", "0")) != 0;
	w.history_vis_ = atoi(arg(argc, argv, "--history-vis", "0"));
	if (nproc > 1) w.history_vis_ = 0; // multi-process uses the per-pair visibility path (ghosts as candidates)
	if (w.history_vis_ && w.frames_wait_) { // a refused tick rolls views back, and history mode keeps none to roll
		fprintf(stderr, "--history-vis 1 needs --frames-wait 0\n");
		return 1;
	}
	w.fdb_budget_ms_ = atoi(arg(argc, argv, "--fdb-budget-ms", "0"));
	w.early_release_ = atoi(arg(argc, argv, "--early-release", "0")) != 0;
	if (w.audit_ || fdb.inject_every || fdb.no_retry)
		fprintf(stderr, "fault lanes: audit every %d ticks, inject-fail every %d, no-retry %d\n", w.audit_, fdb.inject_every, (int)fdb.no_retry);
	const int64_t TICK = 50'000'000;
	int64_t next = Udp::now_ns(), last_report = next;
	uint64_t ticks = 0, late = 0;
	double worst = 0;
	for (;;) {
		udp.poll_until(next, w);
		int64_t t0 = Udp::now_ns();
		w.step();
		double took = (double)(Udp::now_ns() - t0) / 1e6;
		worst = std::max(worst, took);
		ticks++;
		next += TICK;
		int64_t now = Udp::now_ns();
		if (now > next) {
			late++;
			if (now - next > 1'000'000'000) next = now;
		}
		if (now - last_report >= 5'000'000'000LL) {
			double secs = (double)(now - last_report) / 1e9, n = (double)std::max<uint64_t>(ticks, 1);
			// records delivered this report, and the share of the bytes sent that are record bytes (13 each)
			static uint64_t last_recs = 0, last_out = 0, last_dg = 0;
			uint64_t recs = udp.stats.state_records.load(), out_b = udp.stats.bytes_out.load(), dg = udp.stats.dgrams_out.load();
			double dg_s = (double)(dg - last_dg) / secs, other_b = dg > last_dg ? ((double)(out_b - last_out) - 13.0 * (double)(recs - last_recs)) / (double)(dg - last_dg) : 0.0;
			last_dg = dg;
			double recs_s = (double)(recs - last_recs) / secs, rec_share = out_b > last_out ? 100.0 * 13.0 * (double)(recs - last_recs) / (double)(out_b - last_out) : 0.0;
			last_recs = recs, last_out = out_b;
			fprintf(stderr,
			        "tick %u | online %zu | avg sim %.2fms fdb %.2fms fanout %.2fms | worst %.2fms | late %llu | out %.1f MB/s records %.0f/s (%.1f%% of bytes) dgrams %.0f/s (%.1f other B each) "
			        "| fdb commits %llu failed %llu rows %llu colour-conflicts %llu retries %llu gave-up %llu timeouts %llu injected %llu audit %llu/%llu bad unread %llu lost %llu stale %llu split %llu skipped %llu unflushed %llu world-read %.2fms miss %llu crossings %llu kept %llu released %llu | blocks %d colours %d | conns +%llu -%llu slow-kicks %llu tx-drops %llu\n",
			        w.tick, w.online, w.sim_ms / n, w.fdb_ms / n, w.fan_ms / n, worst, (unsigned long long)late,
			        (double)w.bytes / secs / 1e6, recs_s, rec_share, dg_s, other_b, (unsigned long long)fdb.commits.load(), (unsigned long long)fdb.failures.load(),
			        (unsigned long long)fdb.rows.load(), (unsigned long long)fdb.colour_conflicts.load(), (unsigned long long)fdb.retries.load(),
			        (unsigned long long)fdb.gave_up.load(), (unsigned long long)fdb.timeouts.load(), (unsigned long long)fdb.injected.load(), (unsigned long long)w.audit_mismatch,
			        (unsigned long long)w.audited, (unsigned long long)w.audit_unread, (unsigned long long)w.audit_lost, (unsigned long long)w.audit_stale, (unsigned long long)w.audit_split, (unsigned long long)w.skipped_ticks, (unsigned long long)w.unflushed, w.world_ms / n, (unsigned long long)w.world_miss, (unsigned long long)w.crossings, (unsigned long long)w.kept, (unsigned long long)w.released, w.blocks_used, w.colours,
			        (unsigned long long)udp.stats.accepted.load(), (unsigned long long)udp.stats.closed.load(),
			        (unsigned long long)udp.stats.slow_kicks.load(), (unsigned long long)udp.stats.tx_drops.load());
			w.sim_ms = w.fdb_ms = w.fan_ms = 0;
			w.bytes = 0;
			ticks = late = 0;
			worst = 0;
			last_report = now;
		}
	}
}
