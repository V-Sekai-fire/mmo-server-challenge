# Spike 6003-001: colour-views

Question (RFD66606-6003, the tick as coloured blocks): the Fly profile at
6,000 players (docs/evidence/2026-12-13-fly-profile-6000) found 3.6 of 8 CPUs
busy and the tick threads 2.4 times apart (750 to 1,800 samples), because the
views are split over the threads by count, in Morton order, so the hotspot's
crowd lands on one or two threads. Do the views follow the blocks instead?

## Variants (server flags, defaults unchanged)

| Run | Flags |
| --- | --- |
| baseline | none |
| views-by-block | `--views-by-block 1`: each block's viewers built and sent by whichever thread takes the block next (tied on 8 seeds, dropped: `CHANGELOG.md`) |
| block-cost | plus `--block-cost 1`: blocks cut at equal cumulative view cost (1 + last tick's visible count) |
| blocks64 | plus `--blocks 64` |
| view-chunk64 | `--view-chunk 64`: viewers handed out 64 at a time, blocks unchanged |
| planted-slow | `--plant-slow 3000`: a per-player cost the measure must see |

## Levels, written before the runs

Local desk (WSL, 8 CPUs, bots on the same CPUs), 2,000 players arriving at
once, 60 s judged, seed 42, `--audit 20` (tools/gold/../spike runner
`run.sh`).

- A variant succeeds when its tick threads' imbalance (busiest over mean CPU
  in 45 s at full load) is below baseline's, `sim + fanout` is below
  baseline's by more than the spread of the server's 100-tick medians, the
  hold passes, and the audit and the braid stay clean: audit bad 0, lost 0,
  stale 0, split 0.
- planted-slow must show a higher tick time than baseline, or the measure
  cannot tell.
- Not measured: the official box, more than 2,000 players (the desk cannot
  hold 4,000), CPUs of their own for the bots.

## Results

Pending: docs/evidence/2026-12-13-spike-6003-local/.
