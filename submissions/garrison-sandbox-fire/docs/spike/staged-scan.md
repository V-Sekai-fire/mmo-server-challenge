# Spike: a coarse stage before scan_run2 (robust residual FSQ as a compiler optimization)

Question: does a coarse, quantized stage before the exact view test save CPU, as
robust residual FSQ's coarse stages would, if it keeps the exact answer?

The stage: a run of Morton-sorted players carries its quantized box. From the
viewer, the box's least and greatest squared distance decide the whole run
exactly when the box lies inside one band of `GarrisonScan.decide1`: beyond 155
no word, within 50 every player near and entered, 50 to 150 due players entered,
150 to 155 due players kept. Otherwise `scan_run2` decides the run.
`tools/sim/staged_scan.c` requires the words to equal `scan_run2`'s on every
viewer.

| crowd (8,000 players, half in the crowd) | runs decided by the box | viewers differing | scan_run2 | staged |
| --- | --- | --- | --- | --- |
| radius 150, leaves of 8 | 60.3% | 0 | 53.4 ms | 60.3 ms (0.89x) |
| radius 300, leaves of 8 | 46.7% | 0 | 30.7 ms | 36.4 ms (0.84x) |
| radius 600, leaves of 8 | 29.1% | 0 | 21.4 ms | 25.6 ms (0.84x) |
| radius 300, leaves of 32 | 16.7% | 0 | 25.3 ms | 25.9 ms (0.97x) |
| planted: 150 to 155 entered | 49.7% | 2,418 (caught) | - | - |

Result: exact, and slower. `scan_run2` is vectorized at a few cycles a player,
and a decided run still writes one word a player, so the box test and its
branches cost more than the arithmetic they skip. A coarse stage pays only where
everything after it works on whole runs (no word a player); that is the per-pair
state work that phase and history visibility tried (round 4, not kept). Not
built as a Trust-Lean pass.

Rebuild: `cc -std=c11 -O2 -I server/src -o staged_scan tools/sim/staged_scan.c
server/src/scan_run_gen.c -lm`; `staged_scan <players> <crowd fraction> <crowd
radius> <leaf size> [plant]` (exit 0 when clean, or when planted and caught).
