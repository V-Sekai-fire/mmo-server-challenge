# Challenge inventory: the scoring box, the rules, the leaders, our position

Sources: the challenge's `docs/CORE.md` and `ops/` at upstream `6df619e`, the
leader's research notes (`submissions/hell-casino-spaceghost/research/scaling/`
at `4615a4e`), the official benchmark comments on the upstream entry pull
requests, and our own measurements (`CHANGELOG.md`, rounds 2 to 4).

## The scoring machines

| | Game server | Load generator |
| --- | --- | --- |
| Instance | AWS `c6in.2xlarge` | AWS `c6in.8xlarge` |
| CPU | 8 vCPU: 4 Ice Lake cores, 2 threads each | 32 vCPU |
| Memory | 16 GB, everything in memory | |
| OS | clean Ubuntu 24.04, no language runtimes | |
| Network | ENA, a receive queue per core (RPS off), private network, one placement group, `us-east-2`; 12.5 Gbit/s baseline, burst above it on AWS allowance credits | same placement group |
| Tuning | `ops/tune-linux.sh`: socket buffers 16 MB max, `netdev_max_backlog` 250,000, 1M files, conntrack not loaded | |

- `install.sh` runs once as root; `build.sh` runs on the scoring box as a
  normal user with network access, 10-minute limit (so a CPU-specific build,
  `-march=x86-64-v3` or runtime dispatch, is allowed: the leader does it);
  `setup.sh` runs as root for extra `sysctl` only; `run.sh` runs as a normal
  user with `HOTSPOT_SEED` and `PORT` and answers `HELLO` on 16 UDP ports
  within 30 s.
- No other machines: FoundationDB runs on the same box, in our CPU budget.

## The network rules

- Normal kernel networking only: epoll, io_uring, `sendmmsg`, UDP GSO, socket
  options, `sysctl`, CPU pinning. No AF_XDP, DPDK, raw sockets, packet-building
  eBPF, custom kernels or modules.
- Fixed wire: frames `u16 len, u8 opcode, payload`, little-endian; datagrams
  at most 1,400 bytes; the cookie handshake; a STATE record is 13 bytes (id,
  x, y, flags). Packing, batching, threads, socket count and the spread of
  clients over the 16 ports are ours.
- Clients must survive lost, duplicated and reordered datagrams (a few in a
  million on the official box).
- A server above 100 KB or 100 datagrams a player a second owns any load
  generator overload: the step fails instead of being void.
- The bytes the rules require grow with crowd density: a group of `K` players
  all within 50 units needs `2,080 × K × (K − 1)` bit/s of records alone. At
  the standard crowd (40% chase the hotspot) 22,500 players need about 12.2
  Gbit/s of IPv4 traffic, the NIC's baseline. Past about 22,000 every entry
  is limited by the network, not the CPU (leader's measurement).

## The game rules (core v1, frozen)

- One 2D world, 10,000 by 10,000 units, no shards, instances or layers of
  the world. Splitting the work inside the box is free.
- 20 ticks a second; every player gets TICK_END every tick. Movement 100
  units a second (5 a tick), exact, on the shared terrain map (at most 20%
  blocked, connected, no dead zones, spawns on layer 0).
- The hotspot jumps exactly 3,000 units every 60 s (radius 200, splitmix64
  from `HOTSPOT_SEED`). Bots: 40% wander, 40% chase the hotspot, 20% stand and
  USE. At least 50% of chasers must reach the hotspot before each jump.
- Visibility: everyone within 150, nobody beyond 155; within 50 a position
  every tick; 50 to 155 at least every 4th tick; enter and leave within 4
  ticks; INFO before the first position.
- USE: one outcome from `data/core.json`, answered within 2 ticks, too-early
  USE rejected (`REJECT 0x03, 15`), balances exact, odds within 5σ over the
  run (a miss scores the run 0).
- Spawn points are each game's choice; spreading them thins crowds and can
  raise the score (CORE.md design notes). Extension opcodes 0xA0 to 0xFF are
  free. No special-casing bots (audited in the open source).
- A playable browser client in `web/index.html`, through the bridge's
  WebSocket at `/ws`. MIT. One entry a person, a pull request into
  `submissions/<game>-<user>/` before 2026-12-26.

## Scoring

| Check | Pass |
| --- | --- |
| Tick jitter | p95 < 50 ms, p99 < 100 ms |
| Input latency | MOVE ack and USE result: p95 < 100 ms, p99 < 150 ms |
| Coverage | missed ticks + drops < 0.5%; 99% connected; 99.9% welcomed in 2 s |
| Visibility | 99.9% of checks; at most 0.01% of records beyond 155.5 |
| Exact rules | at most 0.2% wrong |

The ramp starts at 1,000 and adds 1,000 a minute; on a failure it drops 500
and judges once more. A fresh run then holds that count for 5 minutes,
stepping down 1,000 until a hold passes: the score. Ties: hold jitter p99,
then bytes a player. A maintainer labels the pull request `benchmark` to run
it. The top 5 go live in the browser for the Best MMO vote.

## The leaders (official scores, upstream pull requests, 2026-12-13)

| Entry | Score | What it does |
| --- | --- | --- |
| Hell Casino (Spaceghost, Nelua) | **22,000** (23,000 failed the hold) | in memory; each 13-byte row encoded once a tick and copied in runs; 16 ports claimed by an atomic counter; 4 transmit blocks a port and up to 8 sender threads (`sendmmsg` of 64, GSO); per-viewer survey turns spread over each port; 5-tick shared position history; x86-64-v3 code path chosen at startup; hot record shrunk 2,376 to 192 bytes; in-process replay harness with byte-identical checks |
| Starfall Arena | 15,000 | AVX-512 filter, 16 positions at a time |
| Starfall Meadow | 14,000 | |
| Snow Man's Land, ABYSS | 13,000 | |
| Ghost Town | no official score (claims about 20,000 to 21,000) | pre-encoded fixed-width records written straight into packets |
| DOORBUSTER | needs review (claims 30,000) | |
| Million-Pound Fish | | shares interior STATE blocks between nearby viewers |

Leader cost: 6.38 µs of server CPU a delivered player tick (20,000 players,
in-process delivery 32.03 CPU-ms a tick, about 1.6 µs a player; the kernel
send call the rest). Official hold at 22,000: jitter 17 / 23 ms, 64.5 KB a
player a second.

## Our position (2026-12-13)

Desk: Ryzen 7 3800X (Zen 2), the server on 4 cores (8 threads), the bots on
the other 4, one machine, an empty network namespace (no firewall). The desk
charges the bots' loopback receive to the server's sends (about 18% of the
server CPUs); the official box does not, so desk numbers read pessimistic.

| | Garrison (desk) | Leader (official) |
| --- | --- | --- |
| Capacity | 9,000 passes; 9,500 passes or fails between runs | 22,000 |
| CPU a player tick | 13.1 µs at 8,000 on the desk (node visibility, #76), about 10 µs without the desk-only loopback receive | 6.4 to 7.3 µs |
| User-space part | 6.9 µs | about 1.6 µs |
| Jitter at our capacity | p95 19 to 23, p99 25 to 29 ms | 17 / 23 ms at 22,000 |
| FoundationDB | 0.23 ms of the tick; every row committed | none |
| Official score | none (submission later, by decision) | 22,000 |

## The entries we studied

Every entry is MIT (a challenge rule), so we reuse their approaches with
credit. Downloaded from each upstream pull request's head (2026-12-13):

| Entry | Language, lines | Techniques found in the code |
| --- | --- | --- |
| Hell Casino (#3) | Nelua and C, 7,228 | `sendmmsg` + GSO, `recvmmsg`, pinning, AVX, x86-64-v3 dispatch, survey turns, 5-tick history |
| Starfall Arena (#4) | Rust, 4,314 | `sendmmsg` + GSO, `recvmmsg`, epoll |
| Starfall (#5) | Rust, 2,857 | the same, pinning |
| Ghost Town (#6) | Valk | 16-port parallel fan-out, staggered near and far updates over shared read-only snapshots |
| Snow Man's Land (#7) | Rust, 9,799 | `sendmmsg` + GSO, pinning |
| DOORBUSTER (#8) | Rust, 9,707 | `target-cpu=native` + fat LTO; parallel dirty-cell counting-sort grid; `prev4_aabb` cell culling; 1-in-4 survey with a per-socket balanced phase; bit-identical SIMD; rows copied as contiguous spans into a single-lock GSO transmit pipeline |
| ABYSS (#9) | C, 3,878 | 2 receive threads into SPSC rings, 1 tick thread, 8 fan-out workers; skips stamping when the set is provably unchanged; AVX-512 compress-store filter; counting-sort grid, 16-bit slots; GSO bundles of at most 42 datagrams; one `sendmmsg` of up to 1,024 a port a tick; arenas, no steady-state allocation |
| Million-Pound Fish (#11) | Rust, 44,505 | hot and cold data split, contiguous coordinates for SIMD, busy polling, pinning, shared interior STATE blocks |
| Xenofauna (#12) | Go, 7,543 | `sendmmsg`, `recvmmsg` |

## The capacity model

**Network bound.** The rules' records cost `2,080 × K × (K − 1)` bit/s for
`K` players within 50 units of each other. At the standard crowd the leader
counted 67.9 KB a player a second of required IPv4 traffic at 22,500 players
(12.221 Gbit/s), and a player's share grows in proportion to `N` (the crowd
is a fixed fraction of everyone). So the server's traffic is
`N² × 67.9 KB / 22,500` a second, and the NIC's 12.5 Gbit/s baseline gives

`N_net = √(1.5625 GB/s × 22,500 / 67.9 KB) ≈ 22,750 players.`

The leader's official holds agree: 22,000 passed, 23,000 failed (burst
credits carry it a little past the baseline). Our 8,000 hold sent 29.2 KB a
player a second against a floor of about 24.1 KB (1.2×), so our network
bound is about `22,750 / √1.2 ≈ 20,800`. This bound holds for every entry on
this box; only a less dense crowd moves it, and the core fixes the crowd.

**CPU bound.** 8 vCPU × 50 ms is 400 vCPU-ms a tick. Dense ticks cost about
1.6 times the mean, so the usable mean is about 240 vCPU-ms. A player's cost
is `c(N) = a + b·N`: a fixed part and a part that grows with the visible
crowd. The capacity is the `N` where `N·c(N) = 240 ms`.

| | `c` at the measured point | Capacity, half of `c` growing with `N` |
| --- | --- | --- |
| Leader | 6.38 µs at 20,000 | about 30,000 (so the network binds first, at 22,750) |
| Garrison, clean-box estimate | about 10 µs at 8,000 | about 16,000 |
| **Target** | **5.5 µs at 8,000** | **22,750: the network bound** |

So parity with the leader means about 5.5 µs a player tick at 8,000 on a
clean box, 1.8 times less than now. Beyond it only bytes matter.

**Memory and FoundationDB.** 16 GB holds a 192-byte hot record for a million
players; not a bound. FoundationDB commits every row: at 22,750 players,
455,000 rows a second in 320 block transactions a second (16 blocks, 20
ticks), about 18 MB a second; today 0.23 ms of a 50 ms tick. Not a bound.

## What each approach can save, at most

Amdahl bounds on our measured split (node visibility, 8,000 players, 13.1 µs
on the desk; 3.15 µs of it is the bots' loopback receive, which the official
box does not charge to us):

| Cost now (µs a player tick) | Approach (source) | Most it can save |
| --- | --- | --- |
| Packing datagrams 1.65 + emitting frames 1.45 | rows written once straight into the GSO buffer (Ghost Town, DOORBUSTER, Hell Casino) | about 2.6 µs (the leader's whole user space is 1.6) |
| Pool waits 1.37 | ports claimed from a counter, senders overlapping builders (Hell Casino, ABYSS) | 1.37 µs |
| Node visibility 1.58 | skip stamping when the set is provably unchanged (ABYSS), balanced survey phase a socket (DOORBUSTER) | about 1.1 µs |
| Kernel transmit 2.72 | one `sendmmsg` a port a tick, GSO bundles of 42 (ABYSS) | about 0.5 µs (our simulation found batch size worth under 1%) |
| Cache misses across user space | a compact hot record (Hell Casino, Million-Pound Fish) | about 1 µs (estimate) |
| Vectorizable kernels 0.3 | the scoring CPU's instruction set (everyone) | about 0.3 µs plus a few percent compiler-wide |
| FoundationDB client 0.35 | completion callbacks instead of waits | 0.35 µs |

The bounds add to about 7 µs against the 4.5 µs needed (10 to 5.5); parity
needs about two thirds of them. The first two rows alone give 4 µs.

## Many servers (a future season; the current rules allow one machine)

FoundationDB is already the coherent store, so several game servers can
share one world with crash-fault (non-Byzantine) tolerance:

- Each server owns a set of Morton ranges (AABBs), recorded in FoundationDB
  with a lease and a version. A handoff or a takeover after a missed lease is
  one transaction; FoundationDB's coordinators (Paxos) and strictly
  serializable transactions make every server agree on the owner. No
  server's word is trusted beyond its lease: the model is crash faults, not
  lies (no Byzantine agreement needed among our own machines).
- A server sends only to its own clients; it reads the rows of players near
  its clients from the owners' committed blocks (a few MB a second: at
  100,000 players the hotspot crowd is about 40,000 rows of 13 bytes, 20
  times a second, about 10 MB/s a server).
- The network bound becomes `(N / S) × N × 67.9 KB / 22,500 ≤ 1.5625 GB/s`
  a server, so `N ≈ 22,750 × √S`: 45,500 on 4 servers, 91,000 on 16. The
  square root is the crowd: every player's bytes still grow with `N`.
- FoundationDB at 91,000 players: 1.8M rows a second, about 73 MB a second,
  in `S × 320` transactions a second; a small FoundationDB cluster, not one
  process.

## Frontier learning policy (from round 5)

- A **level** is a hold at `N` players on the desk split (server CPUs 0-3 and
  8-11, bots 4-7 and 12-15, empty network namespace), 60 s judged, on round
  2's 8 crowd-situation seeds (3, 6, 106, 44, 1, 28, 19, 2) by `HOTSPOT_SEED`.
- **Success** of a seed: the hold PASSes every bot check. `s` of 8; regret is
  1[s ≥ 1] − s/8. The frontier is the lowest `N` where main's `s` is below 8.
- **Keep a player** when its `s` beats main's on the same desk session by at
  least 2 (the null margin measured in round 3); at a mastered level, when its
  CPU a player tick falls beyond the spread of main's own holds. Tick p99 and
  bytes a player break ties.
- Every round: a null lane (main against main), a planted lane (a known cost
  or defect that must be seen), success written before any result, and the
  8-seed conformance gate in CI. Sim first: a model with a brute-force rule
  check and a planted bug before any server change.
- Level search: a level both sides master moves up 500 players.
- Validation, not training: the official box, through the upstream pull
  request, when the operator decides.

## The commitment rule (operator, 2026-12-13)

Any optimization that frontier learning discovers and validates (kept by the
policy above, through the CI gate) is committed and shipped, unless one of
the items below forbids it explicitly. Nothing else holds a validated
optimization back. FoundationDB is used in every build: every player's row
reaches it; its settings, commit shape and timing may be tuned.

Explicitly forbidden (the complete list we check a change against):

| Source | Forbidden |
| --- | --- |
| CORE.md, wire | changing the frame layout, the datagram layout, the handshake, or the 1,400-byte datagram limit; v1 is frozen |
| CORE.md, world | shards, instances, layers or copies of the world: two players next to each other always see each other |
| CORE.md, movement | any movement other than the exact rule on the shared terrain map; a terrain map breaking its validity rules (at most 20% blocked, connected, no dead zones, spawns on layer 0, free layers reachable, the crowd can follow the hotspot) |
| CORE.md, visibility | any position beyond 155 units; near players less than every tick; far players less than every 4th tick; enter or leave later than 4 ticks; a position before INFO |
| CORE.md, USE | other odds than `data/core.json`; a balance anything but USE's own total; answers later than 2 ticks; accepting a too-early USE or an illegal LAYER |
| CORE.md, networking | kernel bypass: AF_XDP, DPDK, raw sockets, packet-building eBPF, custom kernels or kernel modules |
| CORE.md, bots | special-casing bots: a human and a bot get the same bytes from the same code path and the same build |
| CORE.md, machine | other machines or services off the box; anything not built and run from our submission folder by the four scripts within their limits (`build.sh` 10 minutes, `run.sh` answering in 30 s) |
| CORE.md, load generator | more than 100 KB or 100 datagrams a player a second if it overloads the load generator (the step fails) |
| CORE.md, entry | more than one entry; a license other than MIT; no playable browser client in `web/`; dropping a client for anything but a malformed or unknown core frame |
| AWS Acceptable Use Policy | touching anything but our own instance: the load generator, the benchmark account, other hosts, network abuse or security probing |

Allowed by name, and so in scope for frontier learning: packing and batching
(`sendmmsg`, GSO, io_uring), threads, sockets, the spread over the 16 ports,
resend timing, socket options, `sysctl` through `setup.sh`, CPU pinning,
memory layout, a CPU-specific build on the scoring box, splitting the work
over threads or processes on the box, spawn placement (CORE.md: "spreading
spawns out thins crowds and can raise your score"), extension opcodes, and
lighter games ("a server that sends minimal data outside the core can score
higher").

## Round 5 players, toward parity, in order of their bound

Registered before any of them runs (the order follows the bounds above):

1. Frames written once: rows go straight into the GSO datagram buffer, no
   `view.out` then `Packer` copy (Ghost Town, DOORBUSTER). Bound 2.6 µs.
2. No pool waits: ports claimed from a counter and senders overlapping the
   builders (Hell Casino, ABYSS). Bound 1.37 µs.
3. Node visibility without stamps where the set is provably unchanged
   (ABYSS), a survey phase balanced a socket (DOORBUSTER). Bound 1.1 µs.
4. A compact hot record (Hell Casino, Million-Pound Fish). About 1 µs.
5. The scoring CPU's instruction set, `-march=native` in `build.sh` (all of
   them; ready on `frontier/march-native`). About 0.3 µs and more.
6. One `sendmmsg` a port a tick, GSO bundles of 42 (ABYSS). About 0.5 µs.

## Viability

- The leader's design is the measured path to 22,000: our three previous
  visibility rewrites moved per-pair work; node visibility is the first that
  removed it (−15.6%). The remaining 2× is user space (frames, records, the
  per-player work node mode leaves).
- FoundationDB is not the cost (0.23 ms a tick) and stays.
- The desk is a training signal only. The score is the official box; a
  submission gives it, 13 days before the deadline.
- Every change lands as a pull request with a task list, a simulation first,
  a planted lane, the 8-seed gate and a measured result, so many people can
  work on it in parallel and every claim is checkable.
