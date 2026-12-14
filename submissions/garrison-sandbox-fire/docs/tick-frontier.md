# The tick inventory as frontier levels (pre-registered 2026-12-13)

Each step of [the tick inventory](tick-inventory.md) is a frontier level,
written before any run: what it holds fixed, what counts as success, and how
the judge is calibrated. No level has run; every regret is 0 and nothing is
kept yet.

## Fixed for every level

- **Where:** the desk on loopback, in its own network namespace (amended
  2026-12-13, before any level was judged: the wire through the home router
  lost every bot past about 2,000 to 2,500 players, so the desk went back to
  vanilla networking); `run.sh` on CPUs 0-3,8-11 and the bots on 4-7,12-15.
  On loopback the bots' receive and the desk's firewall run inside the
  server's `sendmmsg`, so a level's ns a record carries them on both sides of
  its comparison; read the user-space buckets for the target.
- **Load:** 5,048 players held, the step's build against the last kept build.
- **Seeds:** 8 a level, each a different crowd situation against the Morton
  split lines, from `tools/frontier/seeds.cpp` (not seeds 1 to 8).
- **Metric:** GA's CPU per STATE record delivered (from step 1's records
  counter), and the share of the bucket the step targets (BPF, exclusive
  buckets, as in [the profile](tick-profile.md)).
- **Winner rule:** paired standard error over the 8 seeds: a change is a win
  only if n·(Σd)² > 4·(nΣd² − (Σd)²), with d the per-seed difference in ns a
  record; otherwise a tie, and a tie goes to the simpler build.
- **Null lane:** the last kept build against itself; must tie 8 of 8.
- **Planted lane:** the server's `--plant-slow` (a per-player cost a tick);
  must be found 8 of 8. The smallest size found 8 of 8 is the judge's
  resolution, reported with every result.
- **Success:** the winner rule finds a drop, conformance still passes
  (`tide-bot --mode check`, 25 of 25), and the targeted bucket shrinks.
- **Regret:** `1[s >= 1] - s/8` over the 8 seeds; a level with regret above 0
  is the frontier.
- **The record:** each run goes in `CHANGELOG.md`; a step that misses its
  expected value re-runs the fixed point on the measured shares.

## The levels

Expected is GA's CPU after the step, cumulative, from the fixed point (the
desk's shares); a result is read against it. A level is checked when it is
kept; a row inside it is checked when it is done.

- [ ] **Level 1**, a measurement; expected: rebases the rest.
  Success: the records counter matches bytes sent / 13 within 5%, and the
  bots' receive no longer appears inside `sendmmsg`.
  - [ ] #23 profile over the wire, with a records counter
- [ ] **Level 2**; expected 89.5%. Success: the pool bucket falls.
  - [ ] #12 block, not spin
- [ ] **Level 3**; expected 78.6%. Success: emit and send_tick fall; no
  allocation in `send_tick` (BPF `malloc` count).
  - [ ] #2 write into the datagram
  - [ ] #3 no allocation
- [ ] **Level 4**; expected 61.9%. Success: the AOI walk falls; view work a
  record within 4x of HC's 2.2 ns.
  - [ ] #1 row gather
  - [ ] #8 bit-diff
  - [x] #10 AVX2 masks: the build flags (#84)
- [ ] **Level 5**; expected 61.3%. Success: tick wall time falls (the
  server's fan_ms); CPU not worse.
  - [ ] #13 sender threads
  - [ ] #5 batches
- [ ] **Level 6**; expected 55.2%. Success: the AOI walk and send_tick fall.
  - [ ] #24-#27 the leaders' rest
- [ ] **Level 7**; expected 50.1%. Success: receive and FDB fall; HC measured
  a reader thread slower, so a tie drops #28.
  - [ ] #28 paced receive
  - [ ] #29 FDB changed rows
- [ ] **Level 8**; expected 47.1%. Success: the kernel send falls.
  - [ ] #4 connected sockets
  - [ ] #7 no checksum
- [ ] **Level 9**, a measurement, needs the owner's approval; expected: the
  ceiling. Success: `pps_allowance_exceeded` logged at each ramp step.
  - [ ] #19 PPS allowance on a c6in

- [ ] **Level 10**, structural, the layer by processes (#30); expected: not
  known, measured first. Success: conformance 25 of 25; tick wall time (fanout)
  falls; ns a record, without the loopback and firewall charges, not worse
  beyond the judge's resolution; CI's ramp holds par.
  - [ ] #30 one process a core, ports split, the world and the tick in FDB
- [ ] **Level 10b**, structural, the world as a cell space read by AOI (relstore's
  StoreTuple and named spaces); expected: not known, measured first. Success:
  conformance 25 of 25 with visibility from the FDB cell-space read, the per-viewer
  read bounded under the tick, only changed rows written.
  - [ ] #31 reuse hidama-logic-store; world keyed by Morton cell; AOI getRange at the committed version

## Not decided yet

- [ ] Whether level 10 runs before level 2: it changes what every later level
  measures (each process's own tick and send), so its shares would rebase them.

- [ ] Run level 1 first: every metric after it needs its records counter, and
  its shares replace the desk's loopback shares the expected column uses.
- [ ] Decide whether one level holds two or four rows (levels 3, 4, 6, 7, 8):
  if a level wins, each row is then judged alone against it, so a row that
  adds nothing is dropped (the simpler build).

## Tombstones

Rows that will not become levels, with the reason; a tombstone is checked and
struck out. The rest of the off-path rows are in
[the off-path inventory](tick-inventory-off-path.md).

- [x] ~~#1 shared per-cell STATE blocks~~: Hell Casino measured tile grouping
  slower (36-38 ms against 34.25); level 4's row gather replaces it.
- [x] ~~#14 fewer bytes a record~~: the format is fixed by the harness; far
  rows already go every 4th tick.
- [x] ~~#16 qdisc `noqueue`, XPS/RPS~~: set by `tc` or sysfs, not a sysctl.
- [x] ~~#20 byte queue limits or a shorter Tx queue~~: set by sysfs or
  `ethtool`, not a sysctl.
- [x] ~~#22 more ENA queues~~: c6in.2xlarge already has its maximum, 8.
- [x] ~~#17 kernel bypass (AF_XDP, DPDK)~~: against the rules.
- [x] ~~#18 skip or merge ticks to a player~~: near records are 20 Hz by the
  rules.
