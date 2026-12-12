// The world: Tidepool's game (crates/server/src/game.rs) on one thread, its
// rows kept in FoundationDB (fdb_layer.hpp). One tick: handle messages as they
// arrive, simulate, grid, commit the tick's rows, then fan out frames.
#pragma once
#include "core.hpp"
#include "fdb_layer.hpp"
#include "tidepool.hpp"
#include "tick_pool.hpp"
#include "udp.hpp"
#include <array>
#include <optional>
#include <unordered_map>

struct Cast {
	float bx, by;
	uint8_t zone;
	uint16_t species;
	uint32_t wh;
	uint8_t band;
	double difficulty;
	bool frenzy;
	size_t stock_cell;
	uint32_t window_ms;
	uint8_t phase;
	uint32_t nibbles[2];
	uint8_t nib_count, nib_sent;
	uint32_t bite_tick, hook_until, deadline, seed;
	std::optional<rules::FightParams> params;
	uint32_t fight_start;
};

struct Player {
	Session *sess;
	uint64_t cents = 0, use_total = 0;
	uint8_t boat_level = 0;
	std::array<double, NUM_STATS> stats{}, eff{};
	uint32_t boxes_bought[3]{}, since_epic[3]{}, since_leg[3]{};
	bool has_box = false;
	uint8_t box_tier = 0;
	std::array<std::tuple<uint8_t, uint8_t, double>, 3> box_cards{};
	std::vector<std::tuple<uint16_t, uint32_t, uint64_t>> cooler;
	uint32_t dex_mask = 0;
	std::vector<uint32_t> best_wh;
	std::pair<float, float> dir{0, 0};
	std::optional<Cast> cast;
	uint32_t chat_ready = 0;
	std::optional<uint32_t> last_use;
};

struct View {
	std::vector<std::pair<uint32_t, uint32_t>> vis, vis_new;
	Buf out, unrel, events;
};

class World : public NetHandler {
  public:
	// blocks: how many spatial blocks a tick's FDB writes split into (the answer
	// never depends on the core count, only the commit partition does)
	// reach: how far (in 25-unit cells) one player's tick may write; blocks
	// closer than that get different colours. plant: every block also writes one
	// shared row (the planted lane: FDB must refuse same-colour blocks).
	World(uint64_t seed, TerrainMap map, Udp &udp, FdbLayer &fdb, TickPool &pool, int blocks, int reach, bool plant);
	void on_open(Session *s) override;
	bool on_msg(Session *s, const CMsg &m) override;
	void on_close(Session *s) override;
	// One tick after its messages: simulate, grid, commit rows, fan out.
	void step();
	uint32_t tick = 0;
	size_t online = 0;
	double sim_ms = 0, fdb_ms = 0, fan_ms = 0;
	uint64_t bytes = 0;
	int colours = 1, blocks_used = 0;

  private:
	Udp &udp_;
	FdbLayer &fdb_;
	TickPool &pool_;
	int blocks_, reach_;
	int64_t colour_rv_ = -1;
	std::vector<size_t> in_flight_; // the last colour's blocks, committing during build_views
	bool plant_;
	std::vector<uint64_t> bkeys_; // the tick's blocks: players sorted by cell before they move
	std::vector<BlockTxn> txns_;
	std::vector<int> block_colour_;
	std::vector<size_t> block_start_, live_;
	struct Scratch {
		std::vector<uint64_t> stamp;
		uint32_t gen = 0;
		std::vector<uint32_t> sends, enters, chat_from;
		std::vector<std::pair<uint32_t, std::pair<int8_t, int8_t>>> bobs;
		Tx tx;
		uint64_t bytes = 0;
	};
	std::vector<Scratch> scratch_;
	TerrainMap map_;
	SplitMix64 rng_;
	// hot per-slot arrays
	std::vector<bool> alive_;
	std::vector<uint32_t> ids_, next_event_, move_seq_, chat_idx_;
	std::vector<float> xs_, ys_;
	std::vector<uint8_t> states_, prev_states_, boat_lv_, layers_;
	std::vector<std::pair<int8_t, int8_t>> bob_;
	std::vector<std::string> names_;
	std::vector<std::pair<float, float>> dirs_;
	std::vector<std::array<uint8_t, STATE_RECORD>> recs_;
	std::vector<bool> changed_;
	std::vector<std::optional<Player>> players_;
	std::vector<View> views_;
	std::vector<std::array<uint8_t, 32>> rows_; // last row committed to FDB
	std::vector<bool> row_new_;
	std::vector<uint32_t> gone_; // ids to clear in FDB this tick
	std::vector<size_t> free_;
	uint32_t next_id_ = 1;
	std::unordered_map<uint32_t, size_t> conn_slot_;
	std::unordered_map<uint32_t, std::pair<Session *, uint32_t>> pending_;
	// grid
	std::vector<uint32_t> start_, items_, gid_;
	std::vector<uint64_t> keys_;
	std::vector<float> px_, py_;
	std::vector<uint8_t> fl_;
	std::vector<float> stock_;
	HotspotPath big_;
	uint64_t big_k_ = 0;
	struct ZoneFrenzy {
		bool active = false;
		float x = 0, y = 0;
		uint32_t end = 0, next_start = 0;
	} zone_frenzy_[2];
	std::vector<uint32_t> server_best_;
	std::vector<std::string> chats_;
	Buf bcast_, last_world_;
	bool world_dirty_ = true;

	void add_player(Session *s, const std::string &name);
	void remove_player(size_t slot);
	void handle(size_t slot, const CMsg &m);
	void reject(size_t slot, uint8_t opc, uint8_t r);
	template <class F> void fish_event(size_t slot, F f);
	template <class F> void send_wallet(size_t slot, uint8_t kind, F extra);
	void send_wallet(size_t slot, uint8_t kind) {
		send_wallet(slot, kind, [](Buf &) {});
	}
	void feed(uint8_t typ, size_t slot, uint16_t species, uint32_t wh, uint8_t band, uint8_t extra);
	void set_activity(size_t slot, uint8_t act);
	void escape(size_t slot, uint8_t reason);
	void clear_cast(size_t slot);
	void sweep_pending();
	void on_use(size_t slot, uint32_t seq);
	void on_layer(size_t slot, uint8_t layer);
	void update_vessel(size_t slot);
	uint8_t fishing_level(size_t slot) const;
	void on_move(size_t slot, uint32_t seq, float dx, float dy);
	void on_cast(size_t slot, float x, float y);
	bool in_frenzy(uint8_t zone, float x, float y) const;
	void on_hook(size_t slot);
	void on_fight_end(size_t slot, const std::vector<uint16_t> &toggles);
	void record_catch(size_t slot, const Cast &c, bool flagged);
	bool at_town(size_t slot) const;
	std::optional<std::pair<uint16_t, uint64_t>> sell_all(size_t slot);
	void on_sell(size_t slot);
	void on_buy_boat(size_t slot, uint8_t level);
	void on_open_box(size_t slot, uint8_t tier);
	void on_pick(size_t slot, uint8_t index);
	void on_chat(size_t slot, const std::string &text);
	void simulate();
	void colour_blocks();
	void run_block(size_t b);
	void encode_and_grid();
	void commit_start();
	void commit_finish();
	void build_views();
	void send_views();
	void build_view(size_t v, Scratch &sc);
};
