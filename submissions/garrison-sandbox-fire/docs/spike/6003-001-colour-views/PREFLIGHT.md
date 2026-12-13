# Preflight and postflight for the local spike runs

Two scripts bracket every run of `run.sh` (tools/spike/preflight.sh and
postflight.sh, after the preflight-postflight-checks skill): each prints
`Checking <name>... OK/FAIL`, stops at the first failure and exits 0 OK,
1 unreachable, 2 precondition (an operator must act; for postflight, the
result is not there yet), 3 invalid (the result is wrong: do not use it).
Every check has a planted trigger that must make it fail.

## Preflight: can this run start?

| # | Check | Fails with | Planted trigger |
| --- | --- | --- | --- |
| P1 | Profiler: `perf` from the devshell samples a dummy process of ours (`perf record -e cpu-clock:u`, `perf_event_paranoid` at most 2). BPF (`bpftrace`, kernel stacks) only where root works: never inside the Freehand sandbox (its user namespace maps root to nobody) | 2 | `perf_event_paranoid` read as 3 |
| P2 | Desk idle: no garrison-server, tide-bot or run fdbserver of ours; UDP 7000-7015 free; load average under 1 | 2 | a listener on UDP 7000 |
| P3 | Server binary built from the committed tree: its embedded git hash equals `HEAD`, the tree clean | 2 | a modified source file |
| P4 | tide-bot present, built from the harness ref the gates use; `terrain.txt` equals the entry's | 2 | a different terrain file |
| P5 | FoundationDB from the devshell; `/dev/shm` has at least 1 GiB free | 2 | `/dev/shm` reported full |
| P6 | Every flag of the run list is one the server parses: it prints its tuning at start (views-by-block, view-chunk, block-cost, blocks, tree-leaf, audit) and the line must match the flags | 2 | a misspelled flag |
| P7 | The levels (README) are committed before the evidence: the README's commit is older than the run, and the evidence directory is new | 2 | an evidence directory that exists |
| P8 | Zero Fly spend: the `garrison-bench` app has 0 machines | 1 if the API is down, 2 if machines exist | a machine left from a run |

## Postflight: did the run finish provably sound?

| # | Check | Fails with | Planted trigger |
| --- | --- | --- | --- |
| Q1 | Every run directory has `bot.log` with a verdict line, `server.log` with ticks at the full count, both thread snapshots and the profile | 2 | a run directory without `bot.log` |
| Q2 | The count was held: online at least 99% of N for the judged window | 3 | N set above what the run reached |
| Q3 | The audit and the braid are clean: audit bad 0, lost 0, stale 0, split 0 | 3 | the `split` lane's log (`--plant-dup`) |
| Q4 | The measure can tell: planted-slow's tick time above baseline's by more than the spread of the 100-tick medians | 3 | baseline's log in place of planted-slow's |
| Q5 | The summary table regenerated from the evidence equals the committed one, byte for byte | 3 | one edited number in the table |
| Q6 | Zero Fly spend after the run, as P8 | as P8 | as P8 |

## Today's gaps

- [ ] P1: BPF is not available inside the sandbox; the runs profile with
  `perf` (user stacks only). Kernel stacks need a run outside the sandbox.
- [ ] P3 and P6: the server does not embed its git hash or print its tuning
  flags yet; both are small additions to `main.cpp`.
- [ ] The six runs started at 05:35 ran without a profiler and before this
  plan: they are kept as evidence, but a postflight pass decides whether
  they count.
