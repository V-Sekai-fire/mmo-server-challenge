# The tick inventory as frontier levels (pre-registered 2026-12-13)

Each step of [the tick inventory](tick-inventory.md) is a frontier level,
written before any run: what it holds fixed, what counts as success, and how
the judge is calibrated. No level has run; every regret is 0 and nothing is
kept yet.

## Fixed for every level

- **Where:** the desk over a wire (step 1's network namespace on a USB NIC,
  2.5 Gbit/s), the box's processes on CPUs 0-3,8-11 and the bots on
  4-7,12-15, by `tools/ci/profile_hold.sh`.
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
desk's shares); a result is read against it.

| Level | Rows | Success, besides the shared rule | Expected |
| --: | --- | --- | --: |
| 1 | #23 over the wire, records counter | a measurement: the counter matches bytes sent / 13 within 5%; the bots' receive no longer appears inside `sendmmsg` | rebases the rest |
| 2 | #12 block, not spin | the pool bucket falls | 89.5% |
| 3 | #2 write into the datagram, #3 no allocation | emit and send_tick fall; no allocation in `send_tick` (BPF `malloc` count) | 78.6% |
| 4 | #1 row gather, #8 bit-diff, #10 AVX2 masks | the AOI walk falls; view work a record within 4x of HC's 2.2 ns | 61.9% |
| 5 | #13 sender threads, #5 batches | tick wall time falls (the server's fan_ms); CPU not worse | 61.3% |
| 6 | #24-#27 the leaders' rest | the AOI walk and send_tick fall | 55.2% |
| 7 | #28 paced receive, #29 FDB changed rows | receive and FDB fall; HC measured a reader thread slower, so a tie drops #28 | 50.1% |
| 8 | #4 connected sockets, #7 no checksum | the kernel send falls | 47.1% |
| 9 | #19 PPS allowance on a c6in | a measurement, needs the owner's approval: `pps_allowance_exceeded` logged at each ramp step | the ceiling |

## Not decided yet

- Level 1 must run first: every metric after it needs its records counter, and
  its shares replace the desk's loopback shares the expected column uses.
- Whether one level holds two or four rows (levels 3, 4, 6, 7, 8): if a level
  wins, each row is then judged alone against it, so a row that adds nothing
  is dropped (the simpler build).
