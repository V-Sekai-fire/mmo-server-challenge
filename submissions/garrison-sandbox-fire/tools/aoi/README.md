# Sub-sims, halos and the phased scan: parked 2026-12-12

Goal: hold the leaderboard's 25,000 players (the peer's count) on the one
scoring box, one world, by cutting the work per tick. Simmed in vsrel before any
server change: `tools/aoi/check.sh <vsrel build>` (`nix build .#vsrel`; its
`bin/` holds the tools), about 6 minutes, every boundary parametric (2D and 3D).

## The design

- Sub-sims: the 16 blocks become contiguous Morton ranges instead of
  row-major strips; a block's thread moves its players and builds its viewers'
  views, with the barrier between moving and viewing kept.
- Halos are boxes in Morton form: a sub-sim's range's bounding box grown by
  2 cells (inner, 50 units, read every tick) and 7 cells (outer, 155 units),
  read as Morton intervals over the Morton-sorted players.
- The outer ring (outer box minus inner box, a CSG difference) is read in
  phases: only the due quarter, `(tick + id) % 4`, each tick. The rules allow
  it: within 50 units every tick; 50 to 155 at least every 4th tick, entering
  and leaving within 4 ticks.
- Set operations reuse Manifold's ideas (`thirdparty/manifold/src`): the
  Morton sort, the radix tree from sorted codes, bottom-up node boxes, the box
  query that takes, skips or splits a node.

## What was measured

- In vsrel (2D / 3D): box intervals exact (400 / 8000 cells, 0 outside);
  halo boxes miss 0 neighbours; the ring is exact (388 / 24952); radius-2
  players in neither inner box nor ring 0 (2D); straddling pairs row-major
  60 / 680, Morton 36 / 488; the phased scan breaks no rule (5 planted lanes
  caught); a barrier gives 0 views at the wrong tick (run-ahead 12 of 20).
- On the runner: CI ramp 6,000 players (main after PR 38); paired probe
  (PR 43) noise about +/-5% a seed; build_view 31% of the server at 6,000,
  send_views 11%, the tick thread about 0.7 CPU.

## What was not measured

- The 3D radius-2 check (outgrows the vsrel heap; split by first and last
  cell to run it).
- The radix-tree query against the quadtree decomposition (planned sim 3).
- Any of it in C++: no server change yet.

## Resume

1. Merge PR 43 (the paired probe) so every branch has the training signal.
2. C++ step 1: Morton cell key for the grid and the blocks; 8-seed gates, then
   the paired probe against main (keep only beyond twice the A/A spread).
3. Step 2: views per sub-sim from the halo boxes' intervals; step 3: the
   phased outer ring. Run the ramp (validation) only after the probe gains.

## The coherent dataflow schedule (round 3)

`dataflow.sh <vsrel bin>`: three blocks in a row; each event is placed only
when the events it depends on are placed, with no global barrier. Of the 58
schedules (a brute-force count agrees), 14 have block a on tick 2 while c
still builds tick-1 views, and none reads a block at the wrong tick. Planted:
a global barrier allows no run-ahead (0); a tick-2 move that does not wait
for a neighbour's view gives 36 wrong reads. Schedules are built in
dependency order, so the search finishes on the fixed heap.

## Known (2026-12-13): does not finish on the runtime's fixed heap

`.#vsrel` builds the runtime with its own fixed heap (24M words), as the FlowRV
guest has it; aoi was written against an 8x heap that is gone.

- [ ] `step_*` and `order_*` finish on the fixed heap (they run out,
  `!memory`): cut into pieces as `tools/braid`'s are, or the kernel's heap
  grows with live streams (V-Sekai-fire/hidama-logic-language#38).
- [ ] The 3D geometry finishes on the fixed heap (the 2D geometry passes).
- [ ] `3d box_covered` and `3d ring_covered` fail when their control is
  incomplete: today they compare two incomplete counts and print `ok`.
- [x] The 8x heap patch (`tools/braid/build.sh`): removed.
