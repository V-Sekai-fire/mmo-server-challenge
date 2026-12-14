# Changelog: the validation frontier

Each round of frontier learning on the known unknowns of
[`docs/tech-inventory.md`](docs/tech-inventory.md): the rows whose Validated
column is blank. A level is one unknown with fixed attributes; success is
written here before the run; each level has a planted lane that must fail, so
a pass means the check can tell. A level with variance runs 8 seeds; regret is
`1[s >= 1] - s/8`.

## FDB per thread, measured: it steals the tick's cores (2026-12-13)

`run.sh` gains default-off knobs: `FDB_PER_THREAD=1` runs one fdbserver a hyperthread (not one a real core), and
`FDB_COMMIT_PROXIES`/`FDB_GRV_PROXIES`/`FDB_RESOLVERS` configure a richer cluster. Measured in an empty namespace,
200 players, `FDB_PER_THREAD=1 FDB_COMMIT_PROXIES=3 FDB_GRV_PROXIES=1`: the tick's sim jumped to 10-13 ms (from ~2)
and worst ticks ran 50-61 ms with late ticks, because 8 fdbservers and 3 proxies oversubscribe the box's 8 vCPUs and
steal the cores the tick needs. This is the inverted priority made literal: FDB (low priority) taking cycles from the
tick (high). So per-thread FDB only pays with the shared-nothing split (a single-core game server a core, each with
its own fdbserver, coordinating through FDB), never as extra FDB processes beside one monolithic tick. The knobs stay
default-off; the default run (one fdbserver a core, single configuration) is unchanged.

## Step 10b, part 1: the FDB keys reuse relstore's tuple layer (2026-12-13)

Garrison keyed its FDB spaces with a bespoke codec (`put_str`/`put_int`, FDB tuple integers `0x14`). It now uses the
vendored relstore tuple layer (`server/src/vendor/logicstore/StoreTuple.h` from V-Sekai-fire/hidama-logic-store,
Apache-2.0): each element a 0x02-prefixed, 0x00-escaped byte string, `strinc` for a prefix range, and an integer as
one element of 8 big-endian bytes. The big-endian fixed width is the point: a numeric range (a block, and next a
Morton cell for an AOI) is a contiguous key range, which the directory-free named spaces (`tidepool/block`,
`tidepool/cell`, ...) read with one `getRange`. Verified: the conformance check with `--audit 20` (reads every block
back from FDB and checks it against what was written) is CONFORMANT, 25 of 25, audit 0/2066 bad, 0 unread/lost/stale/
split. A pure codec change, no behaviour change; it sets up the cell space and the AOI read (step 10b parts 2-3).

## BPF study: the desk overcharges the server by about a third (2026-12-13)

`tools/ci/sendmmsg_split.sh` splits the server's samples: the time inside `sendmmsg` into the real send, the bots'
receive (a loopback artifact, on the box the bots are a second machine) and the desk's firewall (the box loads no
conntrack), and the rest as the tick's own work. At 6,000 ramp players (fanout 16.6 ms the tick, sim 6.2 ms, worst
54.7 ms, 3 late), the box's 8 vCPUs were 59% idle, so the entry is fanout/tail-bound, not CPU-bound. Of the server's
samples: inside `sendmmsg` 55% (firewall 14.1%, bots' receive 22.3%, real send 18.7%), the tick's own work 45%. So
the desk charges the server about 36% it would not pay on the box, and its real cost is about 64% of the measured.
The tick's own hot leaves are spread thin: `TickPool::work` and `parallel_for` (the spin, level 2's target, about
3%), `send_tick` and `emit_view` (the pack and send), `was_within` and `build_view_node` (visibility), and an
`introsort` in the grid. A level reads these real buckets, not the raw total.

## The ramp's gate: just under impossible for the design we have (2026-12-13)

The ramp (CI `conformance.yml`, `tools/fly/box.sh`) now stops at 9,500 and passes at `PAR` 9,000, just under our
current design's edge (9,000 passes, 9,500 is marginal between runs; docs/challenge-inventory.md), not the old 6,000
or an aspirational 22,000. A ramp that holds 9,000 is as much as this design does, so the gate catches any
regression at the capacity we actually have; the goal of 22,000 waits on the layer by processes (step 10).

## Step 10a: the world from FDB costs a tick's latency (2026-12-13)

The layer by processes (step 10) needs each process to read the rest of the world from FDB each tick. `--world-from-fdb`
reads the whole ("tidepool", "block", *) range back after the commit and checks every row against memory. Measured in
an empty namespace, `run.sh` on CPUs 0-3,8-11, the conformance check (200 players, 120 s, the flag on): CONFORMANT, 25
of 25, and `world-read 39.6 ms` a tick, miss 11 (of about 480,000 row checks: crossing players, whose authoritative
row stays at the home until the destination commits, not a decode bug). The cost is FDB read-transaction latency, one
blocking `get_range`, so it is about 40 ms whatever the player count, most of the 50 ms budget. The lesson for step
10: a process cannot read the world synchronously inside its tick; it must read last tick's committed world while this
tick is built (the layer already hides commit latency this way with `--frames-wait 0`), or read its neighbours' rows
from a cache FDB pushes. Default (flag off) is untouched.

## Tick level 1: the wire abandoned; the loopback baseline at 5,048 (2026-12-13)

The wire (the bots on a USB NIC, by a network namespace, then rootful quadlets on macvlans) never held 5,048:
every run lost all its bots at 2,000 to 2,500 players, through the router or (once) a direct cable, joining 1,000
or 250 at a time, and the bots' adapter (r8152) then sent next to nothing until its link was reset. One run logged a
malformed INFO frame (a name with two wrong bytes) seen only over the wire; the loopback holds had none. Not
resolved; the desk went back to vanilla networking and the levels' "Where" is now loopback (docs/tick-frontier.md).

Baseline, measured: main through `run.sh` (CPUs 0-3,8-11, port 7400, the desk's namespace, `setup.sh`'s
sysctls applied), 5,048 held bots on 4-7,12-15, BPF for 15 s at 199 Hz: no late ticks, worst tick 41.6 ms
(budget 50), sim 6.2 ms, fanout 14.2 ms, FDB 0.2 ms, 87 MB/s out. The tick cores 38-51% busy, the fdbserver
siblings 14-26%: the server uses about 1.5 CPUs, so the limit is the tick's tail, not CPU. Of the server's samples
60% are inside `sendmmsg` (on loopback the bots' receive, `_raw_spin_unlock_irqrestore` 7.3%, and the desk's
firewall, netfilter about 9%); in user space `build_view_node` 7.9%, `TickPool::work` and `parallel_for` 5.4%
(level 2's spin), `send_tick` 3.2%, `emit_view` 3.1%, `was_within` 2.7%.

## Tick level 1, part 2: over the wire, first run (2026-12-13)

Same server (main, `run.sh`, CPUs 0-3,8-11, port 7400, `setup.sh`'s sysctls applied), 200 held bots in netns
gbots on the USB NIC (RTL8156) through the router to `enp6s0`: PASS (jitter p95 12 ms, input p95 52 ms). The
server's 4,326 packets a second leave on `enp6s0` (about one a bot a tick) and the bots' 450 a second arrive there.
Measured with one rule on both sides, BPF counting datagrams queued into a socket while that thread is inside
`__sys_sendmmsg`, 15 s each: loopback 60,197 of 66,390 (90.7%), the wire 10,421 of 64,691 (16.1%). (Counting by
thread name instead gives 72% on the wire: a softirq runs on whatever thread the interrupt lands on.) The 16% left
is the bots' receive still on the server's cores: the USB NIC's xHCI (0000:02:00.0, IRQ 40) had irqbalance's
affinity CPUs 1,9, a tick core and its fdbserver sibling. `netns.sh up` now pins the NIC's controller interrupts to
the bots' CPUs (4-7,12-15) with irqbalance stopped while the wire is up; `down` starts it again. Not yet: the rerun
with the interrupts pinned (level 1's rule: about 0%), and the records check `bytes = 13·records + c·datagrams`.

## Tick level 1, part 2: the loopback baseline for the wire (2026-12-13)

Level 1's second rule is that the bots' receive no longer runs inside the server's send. Measured on loopback, the
"before": main at 3803d78 through `run.sh` (CPUs 0-3,8-11, port 7400), 200 held bots on 4-7,12-15 (PASS: jitter
p95 11 ms, input p95 50 ms), BPF on `__udp_enqueue_schedule_skb` for 20 s: 80,040 of 88,621 datagrams queued into
receiving sockets (90.3%) were queued by the server's own threads (`tick-1..3`, `garrison-server`), on the path
`ip_local_deliver_finish` → `__udp4_lib_rcv` → `udp_queue_rcv_one_skb`; the bots' own threads queued 8,469 (the
server's receive of their input). Over the wire that share should fall to about 0. Not measured: the wire (the
units in `tools/wire/` need root to install and the namespace's NIC; the bots now run the `tide-bot` built in the
`harness` devshell).

## The gate restored: spike 6003-001's flush, bisected and removed (2026-12-13)

Bisect from ea9cee2 (CONFORMANT) to 29ce4db (not), each commit built and run in its own devshell (realised from
Cachix, one per flake.nix and flake.lock pair), in a private network namespace (loopback only, as the box), the
challenge's check judging, `tide-bot` built in the new `harness` devshell: f709133 CONFORMANT (missed 0.00%,
jitter p95 12 ms), 2cde24e NOT CONFORMANT (8.31%, 52 ms). The parked spike's flags were off, but its `each_viewer`
refactor stayed in the default path, and its `send_views` flushed each thread's send queue by the running thread's
index over a `parallel_for` that hands items out dynamically: a thread could take several items and another none,
so that queue's datagrams left a tick late. The desk's netfilter and the colocated fdbservers were ruled out first
(an empty namespace and the pre-colocation `run.sh` both still failed; BPF: the box's CPUs 97% idle, worst run-queue
wait 3.8 ms). With the spike's code removed, main is **CONFORMANT** at 200 players (missed 0.00%, jitter p95 12
ms, input p95 51 ms). FDB's client buggify could not see this: the bug was in the layer's own scheduling. The layer
now has its own BUGGIFY (`buggify.hpp`, a late-waking tick worker) and an invariant every lane checks (`unflushed`
0: every tick's datagrams leave in that tick), with a planted lane that must trip it (measured: 0 clean, 162,811
planted). The tick levels can be judged again; level 1's wire run still waits for the root step.

## The gate every tick level needs: not conformant at 200 players (2026-12-13)

Every level of `docs/tick-frontier.md` counts as a success only if conformance still passes 25 of 25. Measured on
the desk: main at 6d54440 through `run.sh` itself (its own FoundationDB, 4 fdbservers on CPUs 8-11, tick threads on
0-3, as on the box's 4 cores), `tide-bot --mode check` on CPUs 4-7,12-15, loopback: **22 of 25, not conformant**.
Failed: tick timing (jitter p95 53 ms, limit 50), missed ticks 9.33% (limit 0.5%), USE answered in 2 ticks (50 of
3,425 late). Held runs at 200 players agree (missed 10-15%). What it is not: lost datagrams (the kernel's UDP
counters over a run: 234,012 in, 233,712 out, no receive or send buffer errors), late server ticks (`late 0`,
`skipped 0`, worst tick 18-31 ms), or reordering (a TICK_END not after the last is a bot violation; 0). The server
writes one TICK_END a viewer a tick (`build_view_node` has no early return) and sends one datagram a player a tick
(4,000 a second), yet the bots' tick numbers skip about 1 in 10. A second `run.sh` (8 fdbservers in all, 4 on the
bots' CPUs) made it worse (14.7%), so the desk's load moves it but is not the cause. On 2026-12-11 the entry passed
25 of 25 at 200 players: the next step is a bisect from that commit with the check as the judge, not more counters.
Until it passes, no level can be kept.

## Tick level 1, part 1: measured on loopback, a miss (2026-12-13)

Run: this branch's server (run.sh's flags: `--frames-wait 0 --fdb-budget-ms 20 --history-vis 3`) on UDP 7400
against a standing FoundationDB 8.0.1 on the desk (not run.sh's own), 200 held bots on loopback for 60 s, no CPU
pinning. Measured, per 5 s tick line: records 18,000-34,000 a second and S 44-64% of the bytes sent, rising as the
crowd gathers; the earlier run without `--history-vis 3` gave 4,100-21,000 and 17-54%. **A miss**: the rule (S
within 5% of 100) was wrong, because a datagram carries more than records. A datagrams counter
(`NetStats::dgrams_out`, `dgrams N/s (B other bytes each)` on the tick line) measures 4,000-4,040 datagrams a
second (200 players at 20 Hz: one a player a tick) with 61-74 other bytes each: the 21-byte data header, the 9-byte
STATE frame header, TICK_END and reliable frames. So the counter's check is now `bytes = 13·records + c·datagrams`
with c steady, and c is itself a row of the inventory (per player-tick, not per record). The bots' verdict on both
runs was FAIL at 200 players (missed ticks 33-37%, tick p95 103-105 ms) while the server reported `late 0` and sent
one datagram a player a tick: the known Garrison defect, not explained here. Not measured: the wire (part 2).

## Tick level 1, part 1: a records counter (written before the run, 2026-12-13)

Level: level 1 of `docs/tick-frontier.md` needs a count of STATE records
delivered before any other level can be measured. The server now counts the
records the packer takes in (`NetStats::state_records`: a STATE frame's records,
whether it fits a datagram whole or is split) and the tick line prints them as
`records N/s (S% of bytes)`, S being 13 bytes a record over the bytes sent.
Success, fixed now: on loopback, `run.sh` on the desk with 200 held bots for 60
s, the counter is non-zero and S is within 5% of 100 (the level's rule: the
counter matches bytes sent / 13). A miss is recorded with the measured S and
what the other bytes are. Not this part: the wire (#23's network namespace on a
USB NIC needs root, outside this session's sandbox), so the level stays open.
## Spike 6003-001: views by block, dropped (2026-12-13)

Level: does handing out whole colour blocks of viewers to whichever tick
thread is free (`--views-by-block 1`) cut GA's CPU? The Fly profile at 6,000
players had the tick threads 2.4x apart. Probe run 49168668284: base and
candidate on the same runner, 6,000 players, the gate's 8 crowd-class seeds.
Winner rule: the paired standard error, a tie to the simpler build.

Result: a tie. Cores per 1,000 players changed by -0.0025 on average (seeds
from -10.4% to +9.5%), tick wall time by +0.14 ms; both far inside the
rule's noise. No null or planted lane ran, so the resolution is unknown.
Dropped: the flag and its branch in `each_viewer`; `--view-chunk`,
`--block-cost` and `--tree-leaf` stay, off by default.

Also seen: 3 of the 8 seeds (1, 3, 6) fail the 6,000-player hold on both
sides (tick p99 783 to 2,001 ms) and seed 28 is void, so 6,000 on this
runner passes only on some crowd situations.

## Tick inventory: the steps pre-registered as levels (2026-12-13)

Level: each step of `docs/tick-inventory.md`, written as a frontier level
before any run in `docs/tick-frontier.md`: fixed attributes (the desk over a
wire, 5,048 players, CPUs 0-3,8-11), 8 seeds of distinct crowd situations
(`tools/frontier/seeds.cpp`), a null lane (must tie 8 of 8), a planted lane
(`--plant-slow`, must be found 8 of 8), the paired-standard-error winner rule
on ns a record delivered, and the expected value from the fixed point. Nothing
has run: every regret is 0 and nothing is kept. Level 1 (a profile over the
wire with a records counter) runs first.

## build.sh: vector instructions as FoundationDB chooses them (2026-12-13)

Level: does building for AVX2 keep conformance and leave room for SIMD masks?
FoundationDB picks vector instructions at compile time (`USE_AVX` on by
default, `USE_AVX512F` off), and its code chooses a path with `#if`. `build.sh`
now does the same: `USE_AVX=1` adds `-mavx2 -mbmi2 -mpopcnt` (the c6in box, CI
and the desk all have them), `USE_AVX512F=1` adds AVX-512 (the box only).
Rule: compiler flags on a build from source on the box (legal).
Success: conformance passes and the ramp holds par (6,000). Measured: the
clean box builds in 24 s; the binary has 2,054 256-bit and no 512-bit
instructions.

## setup.sh: the leaders' socket and NIC sysctls (2026-12-13)

Level: do bigger socket buffer caps and NIC budgets raise the players held?
`tune-linux.sh` caps socket buffers at 16 MB while the server asks for 32 MB;
`setup.sh` raises the caps to 128 MB and the NIC budget as DOORBUSTER and
Ghost Town do (sysctl only, as the rules allow). The ramp job now runs
`setup.sh` on the runner, whose default cap is about 208 KB. Success, written
before the run: the ramp beats par (6,000, the last winner).

## Colocated: an fdbserver and a game-server sidecar on each real core (2026-12-13)

Level: does giving FoundationDB one process a real core, pinned, beside a
pinned tick thread on its sibling, raise the players held? `run.sh` groups
the CPUs it may use by `thread_siblings_list`, starts one fdbserver a core
(one cluster) on one hyperthread, and pins the server to the others.
Success, written before the run: the gate still passes 8 of 8 seeds, and
the ramp (now on every server pull request, 2,000 to 40,000 by 2,000, so it
shows the most it holds) passes par: the last winning entry's ramp on this
runner, 6,000 (`PAR`). Each kept step raises par to its own score.

## Capacity model (2026-12-13): the ceilings, in vsrel

Level: how many players the rules let one box hold. `tools/capacity/check.sh`
runs the model in vsrel (`.#vsrel`) as one program, `tools/capacity/model.part`.
On hidama 9183e66 a KHR `while` kept about 262 heap words an iteration, so
the model first ran one program a piece (12 s). Hidama #46 (depth-first
search with heap compaction) and #47 (a switch's guard chain read whole)
fixed the leak: the whole model now runs in 20,527 heap words in 0.5 s, with
the same output as the pieces. On #46 alone `check.sh` still reports
`!memory`, so the gate catches the leak. The pin is hidama 7b35d9a (#47
merged). `tools/aoi/check.sh` still fails 7 of its 3d checks with `!memory` on
both #46 and #47: a separate leak, not from this change.

- Chasers (40% of players) aim uniformly over 1.5 hotspot radii (300 units,
  `crates/bot/src/shard.rs`). A chaser sees 3,854 records a second there; edge
  factor 0.806 of a full view disc. Headers add 4.2% (IP+UDP 28, DATA 21,
  STATE 9 a 105-record datagram).
- Reproduces the three leaders' official bytes a player a second: Hell Casino
  22,000 model 65,355 measured 62,775; DOORBUSTER 20,000 model 59,449
  measured 56,221; Ghost Town 18,000 model 53,562 measured 58,923. Planted
  lane (aim 150) misses by 3x: caught.
- The gate (every leader within 15%) was set after the first run, which
  showed two leaders 4-6% under a full disc (chasers in transit are not on
  it). Post-hoc; the planted lane still fails it by 3x.

| Ceiling | Players |
| --- | --- |
| 12.5 Gbps, one box (load 1) | 22,900 |
| same at load 0.5 (M/M/1/4 blocking about 3%) | 16,200 |
| 100 KB a player a second (any number of boxes) | 33,700 |
| 100 datagrams a player a second | 38,100 |
| 2 / 3 / 4 boxes, network only | 32,400 / 39,700 / 45,900 |

So one box's roof is the network card near 23,000, where Hell Casino (22,000,
p99 23 ms) already is: past it only burst bandwidth helps (c6in.2xlarge
bursts above 12.5 Gbps on credits; not measured). The rules' roof is 33,700,
reached with two boxes.

Not measured: chasers in transit (modelled as on the disc), wanderers and
standers (modelled as 0 records), burst credits over a ramp and hold.

## Round 4 (2026-12-13): CPU per player tick; written before the run

The problem (operator: beat the leader's CPU per player tick): Hell Casino
spends about 6.4 to 7.3 µs of server CPU per delivered player tick; main
spends 16.2 µs at 8,000 players on the desk (about 15 after the desk's own
netfilter and loopback costs). At 8,000 the user-space part is about 7.8 µs
against the leader's about 2, and a third of it is `build_view` stamping and
diffing every visible pair every tick.

Level: **D8**, the desk's official-like split (server and FDB on CPUs 0-3 and
8-11, the 4 physical cores of a c6in.2xlarge's 4 by 2; tide-bot on the rest),
seed 42, an 8,000 hold (ramp by 2,000 a 20 s, 60 s judged). Score: server CPU
per player tick over the held window (utime + stime over players online times
20). Gate: the official conformance check (200 bots, 120 s) and the hold pass;
then, in CI, invariant, gold, control and fuzz. A player is kept when it
passes the gate and its CPU per player tick is lower than main's by more than
the spread of three runs of main-derived builds (16.24, 17.05, 17.02 µs: 5%).

Players:

- **P1** history-mode visibility (`--history-vis 1`), after Hell Casino: no
  per-pair visibility state. A viewer surveys every 4th tick (and on
  arrival); visible at a survey when within 150, or within 155 and visible at
  the previous survey, computed from the last 5 ticks' positions and the
  survey's band list; enters and leaves are the two circles' difference;
  other ticks send the last survey's members within 50. Simmed first
  (`tools/sim/history_vis.cpp`, 1,200 players, 240 ticks, random turns every
  tick, respawns as new players, every pair and tick against the rules): 0
  violations on two seeds; a planted near radius of 40 caught (28.6M missed
  near rows). Candidates touched 0.78 of today's scan with the leave pass,
  about 0.26 of today's scan plus stamp and diff.
  Result (D8, back to back on the desk): the official check CONFORMANT (near
  0 of 90,745 and far 0 of 328,162 missed); the 8,000 hold passes (tick
  jitter p95 20 / p99 26 ms); CPU per player tick 16.34 µs against main's
  16.62 (−1.7%, inside the 5% spread): not kept. The survey ticks touch two
  circles with a history lookup a candidate, which takes most of what the
  near-only ticks save; `build_view` fell from 31.9% to 27.6% of the CPU.
  The send path is 56% of the CPU (about 9.3 µs a player tick) on the desk.
- **Correction (2026-12-13, measured before any send change):** the send
  path is not the gap. Of main's 16.62 µs at 8,000, BPF puts 2.98 µs in the
  bots' sockets receiving on loopback (the receive runs on the sender's CPU)
  and 2.08 µs in Fedora's netfilter and SELinux: neither exists on the
  official box. Transmit itself is 2.26 µs and our packing 1.71 µs.
  `tools/sim/send_gso.c` agrees: our shape (a GSO message of two 1,400-byte
  segments a viewer, 8,000 viewers, 8 threads) costs 2.67 µs a viewer tick
  with a reader process draining the ports, in an empty network namespace;
  batches of 64 change nothing, one message a segment doubles it. On a clean
  box main is about 11.6 µs against the leader's about 7: `build_view` is
  5.3 µs (the scan 1.26, the per-pair stamp set and diff about 1.5) against
  the leader's about 0.9 for visibility, so visibility is the gap. D8 runs
  in an empty network namespace from here (no netfilter); the loopback
  receive stays and is subtracted from BPF when reported.

### Round 4, level 3 (2026-12-13): node-level visibility on Morton AABBs; written before the run

The gap is user space: about 9 µs a player tick against the leader's about
1.6 (its in-process delivery, 32.03 CPU-ms a tick at 20,000). Three local
trims (history surveys, phase visibility, the split scan; the split scan
proved equal to the full scan on 16.9M views) each moved the per-pair work
rather than removing it. The cells and halos are the AABBs of Morton runs.

- **P5 node visibility** (operator's choice; after Hell Casino's survey turns
  and shared history): a viewer surveys every 4th tick by its id and on
  arrival, sending rows for everyone visible; between surveys, rows for those
  within 50. Membership is computed, never stored a pair: within 150 at the
  last survey (5 ticks of positions and ids), the band list (150 to 155 then)
  or the near-enter list. A survey walks the MortonTree and classifies a node
  by its AABB with the speed cap (a pair closes at most 10 units a tick):
  inside 150 now and then (the AABB grown by 5 a tick, no player born since)
  is copied as one row run; outside 155 now and 150 then is skipped; the rest
  is tested a player. `tools/sim/node_vis.cpp` (the server's MortonTree,
  every pair and tick against a model client's rules and event stream): 0
  violations at 600 players (seed 7) and 1,200 (seed 23); planted lanes
  caught (no speed margin: 1.74M late enters; no born check: 1.27M). At
  1,200: 324 per-player tests and 438 bulk rows a viewer tick against main's
  1,180-candidate scan plus two passes over a 1,000-player visible set.
  Kept when it passes the gate and CPU a player tick falls beyond the spread.
- Result (desk, empty network namespace, 8,000 holds alternating with main
  2174926): node 13.70 and 13.11 µs a player tick, main 16.17 and 15.61; mean
  13.41 against 15.89, −15.6%, beyond the spread. Both pass (node p99 26 and
  25 ms, main 28 and 27). Official conformance check: CONFORMANT, near 0 of
  138,879 and far 0 of 622,766 missed, 0 of 40,473 records beyond 155, 0
  wrong. Kept: `run.sh` runs `--history-vis 3`.

### Round 4, level 2 (2026-12-13): the serial path to zero, FDB tuned; D8 in an empty network namespace

Operator: reduce the serial portion to zero; FDB may be tuned. Utilization
is reported a CPU at a time (0 to 100%), across the tick as framed
sparklines (`tools/ci` BPF: `profile:hz:999` bucketed by ms since
`World::step`'s entry). Main-thread phase wall times from uprobes.

- **P2 phase visibility** (`--history-vis 2`, evaluate a pair on its due tick
  or when near; `tools/sim/phase_vis.cpp` checks it against a model client:
  0 violations, two planted lanes caught). Conformant both times (near 0 of
  104,497 and far 0 of 436,004 missed). First version 16.72 and 17.20 µs
  against main's 15.78; on due-quarter stamps with the Trust-Lean kernels
  `circle_run` and `member_at` (server/lean/GarrisonPhase.lean: specified,
  printer round trip proved, the evaluator equal to the specification on 600
  cases, the C equal to Lean, planted lanes caught) 16.27 and 16.69 against
  15.49 and 16.47: not kept. The work moves (three tree queries and two-pass
  circles a viewer) rather than shrinks. Kept on branch frontier/phase-vis.
- **P3 zero serial**: `tick_flush` walked every session to zero two counters
  (about 1 ms a tick on the main thread); the counters now reset when a
  session next receives, so it is O(1) (0.01 ms). The Morton keys sort with
  one fixed-work primitive, a parallel LSD radix sort (4 passes of 8 bits;
  equal to `std::sort` on 200 cases, `tools/sim/radix_sort_check.cpp`; 90
  against 293 µs on one thread at 8,000). 8,000 holds: PASS 2 of 2 at 15.03
  and 15.44 µs, main PASS 1 of 2 (p99 250 ms once) at 15.73 and 16.04: kept
  for frontier success (2 of 2 against 1 of 2) and the serial path; the CPU
  change (−4%) is inside the spread.
- **FDB budget 1 ms: rejected.** 22,810 of 47,383 commits (48%) were
  abandoned at the gate; the tick looked fine because half the rows never
  reached FDB. The budget stays 20 ms.
- **`--fdb-rv-chain`** (read versions from our own commit versions, under 2 s
  old): read-version round trips 3.1 to 0 a tick, but the commit waits rose
  0.71 to 1.05 ms and 1,183 colour conflicts (2.5%) appeared, measured at
  budget 1; off by default until measured at 20.
- Main thread at 8,000 (one CPU, 50 ms tick): `step` 25.6 ms; serial in it
  `commit_start` 2.7 (colouring 0.5, read versions 0.4, commit waits 0.7),
  `encode_and_grid` 1.2; parallel `build_views` 8.3, `send_views` 11.6;
  `poll_until` between ticks 21.9. Every server CPU: a serial head 0 to 4 ms,
  85 to 90% busy 5 to 22 ms, a tail to 30 ms, idle 30 to 50 ms.
- Desk ramp from 6,000 by 1,000 (70 s steps): PASS to 9,000, FAIL at 10,000.
  At 9,500 every server CPU is 85 to 98% busy from 4 to 30 ms and the dense
  phases run 48 to 53 ms ticks: the limit there is CPU a player tick, not a
  serial step (the head is about 4 ms, FDB 0.23 ms a tick).
- The desk cannot split load as the official box does (a 32-vCPU load
  generator on its own machine). Loopback runs the bots' receive on the
  sender's CPU, about 18% of the server CPUs; steering it to the bots' CPUs
  (`rps_cpus`) cuts the sender's tick wall 9.20 to 6.27 ms in
  `tools/sim/send_gso.c`, but the 8 bot CPUs then stall (a VOID step at
  7,000). Desk numbers stay unsteered and read pessimistic for the server.

## Round 3 (2026-12-12): the tick's serial path, FDB kept; written before the run

The problem: the tick's serial path limits the players held (Amdahl), not the
CPU in all. The leader (Hell Casino, 22,000 held) claims its 16 ports from an
atomic counter, overlaps building with async senders, encodes each 13-byte
row once and copies runs of rows. Garrison keeps FoundationDB: every player's
row is committed every tick, and the audit lane must still find every
confirmed player in FDB. A candidate that drops or bypasses FDB is out.

Gate (any failure drops a candidate): the 8-seed conformance check; the fault
lanes, `split` included; the gold check; the audit lane (what a reader of FDB
sees holds every confirmed player).

Level: **L5b**, the paired probe at 4,000 players on the runner, periods 3 to
4, seeds 3, 6, 106, 44, 1, 28, 19, 2 (round 2's crowd classes 1 to 8).

Success, fixed before any result (amended before results, operator: "that
needs to be frontier learning"; the first text kept a change on a paired
significance test of tick p99, which is a cost, not frontier success): a seed
succeeds when the probe's hold passes every check of the bot (tick jitter,
input latency, visibility, odds, the crowd at the hotspot). s is the successes
of 8, for the base and for the candidate sides of the same run (paired on the
same runner). Regret of a level `1[s >= 1] - s/8`; a level with regret above 0
is the frontier. A player is kept when it passes the gate and its s on the
frontier level is higher than the base's s. Level search: when base and
candidate both pass 8 of 8, the level is mastered and the next one runs at
1,000 more players (L5c 5,000, L5d 6,000); when the base passes 0 of 8, the
next one runs at 1,000 fewer. Cost, for ties only: per seed d = the
candidate's tick jitter p99 minus the base's; among players of equal s the
lower mean d wins, a tie by the paired standard error (n(Σd)² > 4(nΣd² −
(Σd)²) or it is a tie) going to the simpler code. Server tick wall and cores
per 1,000 players are side numbers; burning CPU off the serial path is
allowed. The round reports which crowd classes moved.

Planted lanes (calibration; the level counts only when both hold):

- **null:** main against main; s must not rise.
- **slow:** `--plant-slow 1500` (about 5 ms a tick of serial work at 4,000);
  s must fall, or, where the base already fails, d must be above 0.

Calibration, run before any player's result was read (runs 49079004683 and
49079013197): the slow lane was found (s 6 to 4; d above 0 on all 8 seeds).
The null lane was not: s rose 5 to 6 with the same code, seed 3 (class 1)
flipping on "USE answered late 152 of 33,852", the intermittent late USE of
fact 1198. One attribute changes: a player is kept when its s is at least 2
above the base's (the null rose 1, the slow lane fell 2). One null run sets
that margin, so a second null run checks it before a player is kept.

The second null run (49079919204) rose 6 to 8 (classes 5 and 1, late USE
answers again): the margin of 2 is not calibrated on the old main either. No
player is judged on the old main. The level is recalibrated on main after
P0fix (8b162ed), whose drain is the cause of those flips; P1b ran on the old
main and moved nothing (s 6 to 6, mean d 0.0 ms), so it is dropped there.

On main after P0fix, L5b is mastered: the base passed 23 of 24 seeds over
three runs (null 49081226630: 8 to 7; P1 49081007558: 8 to 8, mean d −4.9
ms; P2 49081016429: 7 to 8). Two single-seed spikes remain, tick p99 255 ms
(seed 19, null candidate) and 994 ms (seed 3, P2 base), on code that passes
those seeds in the other runs. By the level search the round moves to L5c
(5,000 players, same seeds), where null, P1 and P2 run again.

A finding on the real artifact (its own lane, not in any rate): on main, seed
19 (class 7, the crowd interior) fails on both sides of the null run: about
2,600 of 4,000 players connected, dropped connections above 140%, tick p99
about 345 ms, and the server accepted illegal LAYER (25 to 34), locked LAYER
and too-early USE messages.

Players, one change each, in order, each kept only when frontier success rises:

- **P0fix** a late tick drains every socket once before `poll_until` returns
  (PR 66), the cause of seed 19 and of the late USE answers. Registered after
  the finding, before its run. `tools/sim/late_rx.c` first: the returning loop
  times out every session once ticks run just over 50 ms (buffers 400 and
  16,000), and on 30 late ticks of 100 ages input to p99 640 ms; the draining
  loop times out none, p99 input age at most 60 ms. The probe confirms on
  L5b; its s also re-bases the players after it. Merged (8b162ed) on the
  operator's call before its gate and probe finished; both run on main.
  Probe (49080605195, old main against the fix): s 6 to 7 (class 1 to a
  pass), within the null margin. Failure modes: the old main failed 2 seeds
  with mass drops (dropped connections 99% and 324%, input latency p99 up to
  1.2 s); the fix failed none that way. Its one failure (seed 1, class 5) is
  tick time on the shared runner (p99 187 ms), with no drops.
- **The schedule in vsrel** (`tools/aoi/dataflow.sh`, the operator's ask):
  three blocks, each event placed when its inputs are: 58 schedules, 14 with
  a block on tick 2 while a non-neighbour views tick 1, none reading a block
  at the wrong tick; planted, a global barrier allows 0 run-ahead and a
  missing wait gives 36 wrong reads (a brute-force count agrees on all).
- **P1** `--fdb-budget-ms 1` in `run.sh` (20 on main). Found 8 of 8 lower
  tick p99 on seeds 1 to 8 (PR 64); those seeds repeat one problem, so it
  runs again on L5b.
- **P1b** `--commit-timeout-ms 10` (40 on main): a commit lives a quarter as
  long before it is abandoned and the next tick's commit writes the block
  whole. Added before it ran (operator: reduce the FDB timeout). Its risk is
  durability lag, which the audit lane in the gate bounds; PR 27's 5 s bound
  failed, the 40 ms one passed (fact 1146), and nothing below 40 is measured.
- **P2** the fanout copies runs of 13-byte wire rows from one Morton-ordered
  array, filled in the same pass that sorts the players, in place of one copy
  a record by player index; the frames carry the same bytes in the same order.
  FDB keeps its 40-byte rows (amended before P2 ran: the audit needs the whole
  row, so the wire rows cannot be the FDB value).
- **P3** the fanout claims ports from an atomic counter; async senders,
  64-message GSO batches.
  Simmed first (`tools/sim/send_owners.c`, loopback, 8 threads, 20,000
  viewers of 1,400 bytes): ports owned by one thread 14.80 ms a tick against
  14.90 shared (−0.7%), batches of 64 14.04 (−5.8%), p99 within 1 ms; at
  4,000 viewers no difference. The send's cost is the kernel's per datagram
  and already scales with threads (4.9 ms on 4, 3.1 ms on 8), so P3 does not
  run; the batch of 64 is a one-constant change kept for a later round.
- **P2b** `scan_run2`, the view scan in two passes (Trust-Lean MicroC,
  `server/lean/GarrisonScan.lean`): a straight-line pass writes one word a
  candidate, which GCC vectorizes, then a compaction. Registered before its
  run (operator: SIMT through Trust-Lean, "leantrust"). Simmed first on 5,000
  players viewing one crowd, output equal to `scan_run` for every viewer:
  2.3× at the server's `-O2`, 4.1× at `-O3 -march=x86-64-v3` (32-byte vectors).
  `scan_run` is about 2% of server CPU, so a rise in s is not expected from it
  alone; its gate is Lean's evaluator equal to `scanSpec` on the 400 seeded
  runs and the C equal to those words (ASan, UBSan, planted lane).
- **P4** the simulation per block: intents per port, the USE draws from
  (seed, tick, player), no colour lockstep.
- **P5** port groups as processes, only if P2 to P4 leave cores idle.

Not measured by this round: the official c6in.2xlarge; the off-CPU time of
the tick thread (the BPF profile samples on-CPU stacks only).

## Capacity round (2026-12-12): toward the 25,000-player leaderboard

Level: players held. The CI ramp on the GitHub runner (4 vCPU, server and bots
together) is the validation set and runs sparingly; the training signal is the
paired probe (`tools/ci/check.sh probe`, PR 43): 4,000 players held, 8 seeds,
base and candidate on the same runner, server CPU per 1,000 players. Success
before the run: a lower median with every seed passing, outside twice the A/A
spread. The peer to match holds 25,000.

- Commit gate on blocking time only (PR 38): kept. Failed FDB commits in the
  ramp 37,305 of 74,458 (PR 32) to 68 of 100,479; CI ramp score 4,000 to 6,000.
- A/A calibration (identical server code): paired changes about +/-5% per
  seed, one +13% outlier. That is the noise floor.
- Records copied in grid order (PR 45): not kept. Median -0.85% (6 of 8 seeds
  lower, largest -5.4%), inside the noise floor.
- Fly.io as a two-machine scoring box: not viable. Its private network is
  IPv6 only with a path MTU of 1,370, so 1,400-byte datagrams are dropped
  (score 0 at 1,000). Measured with ping; the runner (PR 37) and dual-stack
  sockets (PR 40) are merged but unused for scoring.
- Profile on the runner at 6,000 (BPF): `build_view` 31% of server samples,
  `send_views` 11%, memcpy 7%; the tick thread alone about 0.7 CPU.

Next frontier: the tick thread's serial work and `build_view`'s per-candidate
scan, which grow with crowd density; micro-copies are below the noise floor.

## Round 1 (2026-12-11): levels written before the run

Order: the unknowns that can stop the plan first.

- [x] **L1 FDB on a clean box.** In a fresh `ubuntu:24.04` container,
  an install script as root downloads Apple's official
  `foundationdb-clients_8.0.1-1_amd64.deb` and
  `foundationdb-server_8.0.1-1_amd64.deb` from the GitHub release, installs
  them, and the database reports available. Success: `fdbcli --exec status`
  says the database is available within 120 s of the install ending, with no
  prompt. Planted lane: a release URL that does not exist must make the script
  fail. One run (no seed variance).
  Result: **pass**. `tools/validate/l1_clean_box.sh` on the desk with podman:
  the packages installed as root with no prompt, `fdbserver --version` said
  `FoundationDB 8.0 (v8.0.1)`, and the database was available at the first
  `status` after the install (0 s). The planted lane failed: curl exit 22, a
  404 on the missing release. The install took 27 s for both lanes together.
  Not measured: the official box (systemd starts the service there; the
  container starts `fdbmonitor`).
- [x] **L2 FDB commit at 20 Hz.** One transaction a tick that sets one row a
  player (32-byte key, 64-byte value), committed every 50 ms for 400 ticks.
  Levels: 200, 1,000 and 5,000 players. Seeds 1 to 8 draw the keys and values.
  Success of a seed: commit latency p99 at most 25 ms (half the tick) and no
  commit over 50 ms. Planted lane: one transaction a row (each committed on its
  own) must fail at 1,000 players. Against the desk's FDB 7.4.10, one process,
  memory engine: not the official box, not 8.0.1.
  Result: `tools/validate/l2_run.sh` (`l2_commit.c`). 200 players: **8 of 8**
  (p99 2.9 to 10.3 ms, worst commit 33.1 ms). 1,000 players: **8 of 8** (p99
  17.7 to 18.9 ms, worst 23.7 ms). 5,000 players: **0 of 8** (p99 33.2 to
  36.9 ms, worst 42.7 ms: under the tick, over half of it). The planted lane
  failed 8 of 8 at 1,000 players (p50 about 1,070 ms a tick), so the level is
  calibrated. No cell is partial, so this round has no frontier cell; the limit
  of one commit of every player row a tick lies between 1,000 and 5,000
  players on this desk. The planted lane ran 40 ticks a seed, not 400.
- [x] **L3 FDB C ABI pairing.** A C program built against the installed
  `fdb_c.h` selects the library's own maximum API version, sets, reads back and
  clears a key. Success: the value read equals the value set. Planted lane:
  selecting an API version above the library's maximum must fail with an error
  code, not run. One run.
  Result: **pass**. `tools/validate/l3_abi.c` against the desk's FDB 7.4.10
  (API 740) and, in a clean `ubuntu:24.04` with L1's 8.0.1 install, against
  8.0.1 (API 800): the value read back equal both times. The planted lane
  failed both times with error 2203, "API version not supported" (API 800 on
  7.4.10, API 999 on 8.0.1). Spike 6010's UNIMPLEMENTED abort came from a header
  and library of different versions; a host that selects the library's own
  maximum does not hit it.
- [x] **L4 The bridge round trip.** Withdrawn before its run: the bridge is
  the challenge's harness, outside Garrison's zones of control (`web/` and the
  server, AGENTS.md). As written: `tide-bridge` in front of `tide-server`, a
  WebSocket client sends `HELLO` on `/ws`, a reply within 2 s for
  `HOTSPOT_SEED` 1 to 8; planted lane, the bridge pointed at a closed port.
- [x] **L5 Godot loads glTF 2.1.** Withdrawn before its run: the Godot client
  left the plan (6006), so nothing in the plan loads glTF in Godot. As written:
  Godot 4.8 (the desk's linux editor build, headless) loads a glTF whose
  `asset.version` is `"2.1"`; success, `GLTFDocument.append_from_file`
  returns `OK` with the one mesh.
- [ ] **L6 Lottie frame time** (written before its run; renderer and driver
  set by 6006). N units on a 1280x720 canvas, each showing one of 8 animated
  Lottie files drawn by ThorVG's webcanvas through the frame cache; a vsrel
  relation, run in the page as WebAssembly, picks each unit's animation and
  frame from its state and the tick. Levels: N = 100, 500 and 1,000. Seeds 1
  to 8 place the units and pick their states. Success of a seed: over 600
  frames in headless Chromium, frame time p99 at most 16.7 ms. Planted lane:
  one live ThorVG animation a unit (no cache) must miss the budget at N = 500.

Next round's candidates for L2 (one attribute each):

- [ ] Commit only the rows that changed this tick (most players stand still).
- [ ] Split the tick's rows over several transactions committed in parallel.
- [ ] Run more FDB storage processes on the box's 8 vCPUs.
- [ ] Add 2,000 and 3,000 players as levels to place the limit.

Winner rule: not used this round (no competing players); each level passes or
fails on its own.

## Round 2 (2026-12-12): capacity, the spatial structure; written before the run

The problem: hold as many players as the official scoring holds (a peer entry
holds 25,000). Main scores 6,000 on a 4-vCPU GitHub runner (CI ramp after PR
38) and 7,500 to 8,000 on the desk. At 6,000 on the runner `build_view` is 31%
of the server, `send_views` 11%, and the tick thread about 0.7 CPU (spike PR
48, `tools/aoi/README.md`). The leaderboard ranks by players held, so
correctness gates and speed is the objective.

Objectives, in order:

1. **Gate (must hold; any failure drops a candidate whatever its speed):** the
   8-seed conformance check; the fault lanes, `split` included; the gold check
   (`tools/gold`): every pair on every tick, 0 violations clean, and the planted
   split brain found.
2. **Training signal:** the paired probe (`probe` input of the conformance
   workflow): base `main` and the candidate on the same runner, one run each,
   order alternating by seed; server CPU in cores per 1,000 players over the
   60 s judged window at a fixed load. Lower is better.
3. **Validation, used sparingly (limited resources):** one ramp for a kept
   candidate only, against main's last ramp (6,000).

Levels (fixed attributes; 8 seeds each):

- **L5a** probe at 2,000 players (the runner below saturation); its judged
  window covers hotspot periods 1 to 2 (ticks about 1,600 to 2,900).
- **L5b** probe at 4,000 players (two thirds of main's ramp score); periods 3
  to 4 (ticks about 3,900 to 5,200, measured on run 49033716937).

Seeds are problems, not repeats. A seed draws only the hotspot path, and every
period jumps exactly 3,000 units, so the crowd packs equally tightly on every
seed (docs/CORE.md); what a seed changes is where the crowd stands. The terrain
keeps the hotspot on the coast (x 1,000 to 1,550), so a level's 8 seeds are
chosen, one each, for 8 situations of the crowd (radius 155) against the
spatial structure's boundaries in the judged periods, by
`tools/frontier/seeds.cpp` on the server's own path code (first seed of each
class among seeds 1 to 2,000):

| class | the crowd in the judged periods | L5a seed | L5b seed |
| --- | --- | --- | --- |
| 1 | on the top Morton split y=5000 | 36 | 3 |
| 2 | the jump crosses y=5000 in the window | 1 | 6 |
| 3 | on a second-level split y=2500 or 7500 | 34 | 106 |
| 4 | on a third-level split y=1250+2500k | 6 | 44 |
| 5 | on the x=1250 split | 3 | 1 |
| 6 | at the world's y edge | 27 | 28 |
| 7 | interior, 400+ units from every split | 16 | 19 |
| 8 | x=1250 and a y split cross in the crowd | 2 | 2 |

A class a candidate fails is a finding about that boundary, not noise: the
round reports which classes moved, not only how many.

Success of a seed, fixed now: the candidate's probe bot passes its hold, and
its change in cores per 1,000 players is below minus twice the A/A spread,
the spread being the largest absolute change the null lane shows on that level
(the spike measured about 5% a seed, so about -10%). Regret of a level
`1[s >= 1] - s/8`. Winner rule: lowest mean change over the 8 seeds; a tie
within twice the seed spread goes to the simpler code.

Planted lanes (calibration: a level counts only when both pass 8 of 8):

- **null (A/A):** the candidate is main itself; it fixes the spread, and no
  seed may pass the success bar (a probe that finds gains in no change cannot
  rank anything).
- **slow:** a planted per-player cost (`--plant-slow N`, N hash rounds a live
  player a tick on the tick thread), sized to about +20% at load, must be
  seen on every seed as worse than plus twice the spread. Desk calibration at
  2,000 players: N = 1000 adds about 5%, within the desk's run-to-run noise.

Players, one change each, in order (each kept only when frontier success
rises), following the parked spike's resume (PR 48):

- **P0** main: the uniform 25-unit cell grid and row-major blocks (the base).
- **P1** Morton cell key for the grid and the blocks: the 16 blocks become
  contiguous Morton ranges (spike step 1).
- **P2** views per sub-sim from the halo boxes' Morton intervals (step 2).
- **P3** the phased outer ring: the 50 to 155 unit ring read a quarter a tick,
  `(tick + id) % 4` (step 3; the rules allow 4 ticks for far updates).
- **P4** predictive: boxes widened by 5 units a tick, rebuilt every k ticks.
- **P5** a per-axis CDF warp of the positions under the Morton key (non-uniform
  cells where the hotspot crowds), after Flood (doi:10.1145/3318464.3380579)
  and Extended Morton Codes (doi:10.1145/3105762.3105782).

The 2D Morton boxes, halos, rings and the phased scan were simmed in vsrel by
PR 48 (parametric, 2D and 3D, planted lanes caught); P1 to P3 implement them.
The Morton broadphase follows Lauterbach et al. 2009
(doi:10.1111/j.1467-8659.2009.01377.x).

Not measured by this round: the official c6in.2xlarge (the runner and the desk
stand in; compare runs with each other, not with the leaderboard).
