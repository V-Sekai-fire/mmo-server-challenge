# The player tick: an inventory of ways to make it cheaper

Goal: Garrison's (GA's) player tick 5x more efficient, measured as server CPU
per STATE record delivered (per player-tick flatters a sparse world; see the
fixed point). Baseline: CI's ramp on main at 8,000 players costs 18.4 ms sim and
28.7 ms fanout per tick on 2 threads (about 5.9 µs a player-tick); the desk's
BPF profile at 5,048 players, 236 ns a record.

## The path to the fixed point

**5x a record delivered is inside what a leader has shown; 5x a player-tick
is not, and is the wrong unit.** Iterating the path below to its fixed point
gives about 2.5x of GA's CPU on the box (4.1 µs a player-tick). The rest of
the 5x is HC's structure, not more waste removed: records in spatial order,
one pass, spans copied into the packet (#1, #2).

| A record delivered | GA | HC | Gap |
| --- | --: | --: | --: |
| AOI walk and emit | 85 ns | 2.2 ns | 39x |
| All of the tick | 236 ns | 14.4 ns | 16x |

A player-tick carries about 50 STATE records for GA at 5,048 players and
about 444 for HC at 21,500, so per player-tick GA looks only 1.9x behind
(11.9 µs against 6.38). GA's 236 ns is the desk's, loopback included: an
upper bound until #23.

The path, in the order it is done, is also the iteration: apply a step,
re-rank GA's buckets, pull in what the rule picks next (a leader's technique
first; an off-path row comes back when a profile shows its bucket on top),
until nothing more is picked. One step at a time, each judged by
`profile_hold.sh` before and after on the same CPU set. Every row is legal
under the rules and AWS policy. GA's CPU after is cumulative, on the desk's
shares (100% = 3,708 samples of [one BPF profile](tick-profile.md), 5,048
players, loopback included); step 9 needs the owner's approval (a c6in).
Everything else is in [the off-path inventory](tick-inventory-off-path.md).
Each step is pre-registered as a frontier level in
[the tick levels](tick-frontier.md).

| Step | Done | # | Way | Where it cuts | Est. gain | Cost | GA's CPU after | Gain |
| --: | --- | --: | ----- | --------------- | ----------- | ------ | --: | --: |
| 1 | [ ] | 23 | Profile over a wire, not loopback: the bots in a network namespace on a USB NIC (RTL8156, 2.5 Gbit/s), the server on `enp6s0` (igc, 2.5 Gbit/s), through the router. Takes the bots' receive out of GA's `sendmmsg`; no NIC here or (as far as is known) on ENA offloads UDP segmentation. Up to about 15,000 players a NIC | measurement | rebases the fixed point | small | - | - |
| 2 | [ ] | 12 | `TickPool`: block (condvar or spin-then-park), not spin and `sched_yield` (all three leaders) | pool 13.4% of GA's | 4x on it | small | 89.5% | 1.12x |
| 3 | [ ] | 2 | Write records straight into the datagram buffer (no `view.unrel` then `Packer` copy) | emit + send_tick | 1.3x on those | medium | - | - |
| 3 | [ ] | 3 | No heap allocation per reliable frame (`RelOut` `Buf` copies, `make_shared` broadcast chunks): one arena a tick | send_tick | 1.5x on it | medium | 78.6% | 1.27x |
| 4 | [ ] | 1 | ~~Shared per-cell STATE blocks~~ (Hell Casino measured tile grouping slower: 36-38 ms against 34.25). Instead, **direct row gather** (all three leaders): per-cell occupied bounds, 32-wide SIMD circle masks at edge cells, enter/leave from bit diffs of the mask now against 4 ticks ago, spans copied into the packet | AOI walk + emit (35.9% of GA's) | 3-4x on view work (HC: 44.38 → 19.29 ms) | large | - | - |
| 4 | [ ] | 8 | `was_within`: a per-viewer bitset or sorted span instead of the history lookup | 4.4% | 2-4x on it | small | - | - |
| 4 | build flags (#84) | 10 | SIMD distance masks at edge cells: AVX2, 32 wide, as HC does (DB uses AVX-512 for the same width). `build.sh` chooses the instructions at compile time as FoundationDB does (PR #84: `USE_AVX` on, `USE_AVX512F` off); the desk (Zen 2) has AVX2 and no AVX-512, the c6in both | view walk | 1.5-2x on leaves | medium | 61.9% | 1.62x |
| 5 | [ ] | 13 | Sender threads: workers pack into recycled per-port blocks, sender threads `sendmmsg` them while packing goes on (HC, DB) | tick wall time; the kernel send leaves the critical path | wall 1.3-1.6x | medium | - | - |
| 5 | [ ] | 5 | Larger `sendmmsg` batches (32 → 64 HC, 128 DB), `UDP_SEGMENT` set once on the socket (DB) | syscall entry | small (HC: calls halved, CPU under 1%) | small | 61.3% | 1.63x |
| 6 | [ ] | 24 | Near ticks stateless: the 3 near-only ticks of 4 test distance, no history (all three leaders) | AOI walk on near ticks | 1.5x on those | small | - | - |
| 6 | [ ] | 25 | Skip a survey whose cells did not change (DB) | AOI walk | small | small | - | - |
| 6 | [ ] | 26 | Reliable fast path: nothing pending, no reliable work (DB, GT; DB: about 90% of ticks) | send_tick | 1.5x on it | small | - | - |
| 6 | [ ] | 27 | A smaller hot record: only what the tick reads, in one cache line (HC: 2,376 to 192 B) | AOI walk, emit | about 5% | medium | 55.2% | 1.81x |
| 7 | [ ] | 28 | Receive on its own paced threads, `recvmmsg` in batches (DB, GT; HC measured a reader thread slower, so judge it) | receive 6.6% | 1.5x on it | medium | - | - |
| 7 | [ ] | 29 | FDB writes only the rows that changed (plan step 3) | FDB 6.5% | 2x on it | medium | 50.1% | 1.99x |
| 8 | [ ] | 4 | Connected socket a player (`SO_REUSEPORT` + `connect`): the route and address are cached, no `msg_name` | kernel send (`ip_route_output` 3.8%, lookups) | 5-15% of send | medium | - | - |
| 8 | [ ] | 7 | `SO_NO_CHECK` (no UDP checksum on IPv4) | `ip_make_skb` csum | small (ENA offloads) | small | 47.1% | 2.12x |
| 9 | [ ] | 19 | Watch the ENA PPS allowance (`ethtool -S`: `pps_allowance_exceeded`): AWS shapes, then drops, packets above an instance's PPS limit (web). At one datagram a player-tick, 22,000 players is 440,000 packets a second; if that is over the allowance, packet count is the ceiling, not CPU | measurement | decides 1 vs 4 | small | 47.1% | 2.12x |
| 10 | [ ] | 30 | **The layer by processes**: one Garrison process a core beside that core's fdbserver, each its own FDB client (`fdb-net` thread), the 16 UDP ports split between them, the world shared through FDB, the tick boundary agreed through FDB (a design rule of FDB layers: scale by client processes, not one process's threads). Today one process holds a 4-thread pool and one `fdb-net` on CPUs 0-3, and the 4 sibling fdbservers are 74-86% idle | the process shape: FDB client, tick wall time | unknown; a structural step, measured first | large | re-runs the fixed point | - |
| | | | **the fixed point**: the kernel send, one datagram a player a tick (`TICK_END`, every player every tick: `docs/CORE.md`), is on top at 45% and no row cuts it | | | | **47.1%** | **2.12x** |

**On the box.** The desk's floor is mostly loopback: the bots' receive runs
inside GA's `sendmmsg`, 2.93 µs a datagram. HC's figures (1.78 M datagrams a
second, `sendmmsg` 93-110 CPU-ms a tick) give 1.04-1.24 µs on the c6in. With
that, GA today is about 10.1 µs a player-tick (kernel send 11%, not 25%), and
steps 1-8 reach about 4.1 µs: 2.5x on the box's terms. The floor is the
kernel send (0.97 µs), emit (0.61), receive (0.54) and the AOI walk (0.51).

**Capacity.** With records growing in proportion to players, 22,000 players
cost about 7.8 µs a player-tick, 3.45 CPUs: inside GA's 4 colocated tick
threads, with the wire (#19) binding first (HC: 16.67 Gbit/s, 1.78 M
datagrams a second at 21,500 players).

**Not measured yet:** GA's records a player-tick (inferred from about 860 B at
6,000), records growing in proportion to players, and how much of GA's 85 ns
is per viewer, not per record. Step 1 (#23, a profile over the wire with a
records counter) settles all three and re-runs this iteration on measured
shares.

## The layer by processes (#30, 2026-12-13)

Garrison is an FDB layer, and FDB layers scale by client processes: one fdbserver a core is already how `run.sh`
runs the cluster, but the game server is one process, a 4-thread tick pool and a single `fdb-net` thread, pinned to
one hyperthread a core. The shape the owner chose (2026-12-13):

1. One Garrison process a core, pinned beside that core's fdbserver, each with its own FDB client.
2. The 16 UDP ports split between them (4 each on the box), so a player belongs to the process owning its port, and
   each process simulates, views and sends for its own players.
3. The world shared through FDB: a process commits its players' rows and reads the rows its viewers need.
4. The tick boundary agreed through FDB (a tick key each process watches, or the commit version), so the processes
   step together.

Measured before it (the loopback baseline, CHANGELOG 2026-12-13): at 5,048 players the four tick threads are each
32-47% busy, two thirds of it in `send_batch`, and the server's real cost is about 1.15 of the box's 8 vCPUs once the
bots' receive and the desk's firewall are taken out. Not known: what a tick costs when the world comes from FDB
rather than memory (5,048 rows of about 40 bytes, about 200 KB a process a tick), and how the four processes agree
on a tick within its 50 ms.

### 10b: the world as a cell space, read by AOI, as relstore does it (2026-12-13)

10a read the whole world in one blocking get at this tick's version: about 40 ms, the wrong use of FDB. The layer
should read last tick's world at its own committed version (no GRV, no durability wait, inside FDB's MVCC window),
and only each viewer's neighbourhood. Reuse hidama-logic-store (relstore), not Garrison's bespoke `tuple_key`:

- Tuple layer: `StoreTuple.h` (FDB string-tuples, `strinc` for prefix ranges, integers as fixed-width big-endian
  bytes inside `0x02` string elements, so lexicographic key order is numeric order).
- Spaces: named leading string-tuple prefixes (as relstore's `edb`/`edbr`/`rule`/`asset`/`flowrv`), readable by any
  FDB client, not an FDB directory layer of allocated short ids.
- The world space keyed `(space, mortonCell, playerId)` -> row. A viewer at cell c reads one `getRange` over the
  cells its AOI covers (a contiguous key range, because the cell is fixed-width big-endian), at `committed_max`.

Success: conformance 25 of 25 with visibility sourced from the cell-space read (not memory); the per-viewer read
bounded well under the tick; a leader-style write of only changed rows. Measured against 10a's whole-world read and
today's memory visibility. This is the step that makes Garrison an FDB layer rather than a server that journals to
FDB, and the precondition for step 10's multiple processes.

Timeouts are tunable (operator, 2026-12-13): the commit (`commit_timeout_ms`, 40 ms), the FDB budget (`--fdb-budget-ms`, 20 ms) and the AOI read (`world_read_ms`) may be tightened so an FDB op that misses the tick fails fast (a miss; the viewer keeps last tick's view) rather than eating the 50 ms tick. A tick's total FDB blocking stays under the tick.

### 10a: the world from FDB, measured first (2026-12-13)

Before the ports are split, the one unknown the pre-registration names: what it costs a process to read the world
from FDB each tick instead of from memory. A flag `--world-from-fdb` reads the whole ("tidepool", "block", *) range
back after the tick's commit, decodes each 40-byte row (id, write-tick, then the 32-byte Row whose x,y are at
offsets 8 and 12), and checks it against memory (`xs_`/`ys_`/`states_`): with one process every row must match, so a
mismatch is a crossing player (its authoritative row stays at its home until the destination commits) or a bug in the read. The tick line gains `world-read Xms miss N`. Default (flag off):
untouched, so conformance and every other level are unchanged. Success: the flag on, 5,048 held bots, conformance
25 of 25, miss 0, and the read's cost recorded (it sets whether the design can read the world inside a 50 ms tick,
or must read last tick's world while this one is built).

