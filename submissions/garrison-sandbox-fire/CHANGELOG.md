# Changelog: the validation frontier

Each round of frontier learning on the known unknowns of
[`docs/tech-inventory.md`](docs/tech-inventory.md): the rows whose Validated
column is blank. A level is one unknown with fixed attributes; success is
written here before the run; each level has a planted lane that must fail, so
a pass means the check can tell. A level with variance runs 8 seeds; regret is
`1[s >= 1] - s/8`.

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
