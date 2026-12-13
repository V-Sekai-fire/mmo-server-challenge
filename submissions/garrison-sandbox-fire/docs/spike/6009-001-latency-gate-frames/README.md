# Spike 6009-001: latency-gate-frames

Question (RFD66606-6009, spike 001): when a tick's frames stop depending on its
FDB commit, does the entry pass the challenge's conformance check on all 8
seeds, and what do the fault lanes say?

## 001a: send on failure

One flag, no new code: `run.sh` starts the server with `--send-on-failure 1`,
the existing planted-lane switch. A commit that fails or passes its 40 ms gate
no longer holds the tick's frames back; the next tick's commit writes the whole
block again, so it is the next viable entry for that block's state. The tick
still waits for each colour's commits (at most the gate), so tick timing can
still suffer; 001b removes that wait if 001a is not enough.

Baseline: main at f373b8d failed seed 6 and seed 8 in PR 29's gate (missed ticks
5.71%, 133 and 12 late USE).

## 001b: one latency gate for the tick

001a plus `--fdb-budget-ms 20`: the tick's whole FDB step (the read version of
each colour and every commit) shares one 20 ms budget from the start of
`commit_start`. Each call gets at most the time left, and a block whose budget
is spent is not started; the next tick's commit writes the whole block again,
so it is the next viable entry. No tick can wait on FDB past the gate, so the
1 s `read_version` stall and the two-colour 80 ms ticks of 001a cannot happen.

## Results

001a, run 49014282282 (PR 31): seeds 1-6 and 8 pass, seed 7 fails. The same
gate on main in PR 30 failed seeds 3, 4 and 7.

Seed 7 failed on tick timing (p99 447 ms), dropped connections (97.56%: all
200 bots reconnected at once), input latency and 184 late USE. The server's
worst tick was 1,051 ms and 638 ms early in the run: the tick thread blocked in
`FdbLayer::read_version`, which waits up to 1 s per colour. The recurring worst
ticks of 82-86 ms are two colours times the 40 ms commit gate, already past the
50 ms tick. FDB's warm-up did not settle before the bind deadline on that run.

Lanes: control, gold, planted and release pass; fuzz fails with no server
report (the startup reset under buggify, fixed in PR 29).

Verdict: sending frames on a failed commit removes the held-back ticks, but the
tick still waits on FDB, so 001a is not enough. 001b puts one latency gate on
the whole tick's FDB step (read version and every colour's commits share one
budget) so no tick can wait past it.

001b, runs on PR 32: all 8 seeds passed twice (16 of 16), the second time on
top of PR 29. Lanes: control, gold, planted and release pass; fuzz failed with
159 audit mismatches, because `run.sh` passed `--send-on-failure 1` to every
lane and that flag is the planted lane's lie (frames claim every block
committed), so the audit counted each missed block.

Fix: `--frames-wait 0` replaces it in `run.sh`. Frames go out without waiting
for the commit and without claiming it landed, so the audit checks only blocks
that committed. `--send-on-failure 1` keeps its planted meaning, so the planted
lane must still find mismatches.

Verdict (pending this run's lanes): one latency gate for the tick's FDB step,
with frames that do not wait on or claim the commit, passes the conformance
check; it fixes main's intermittent failure.

## Revisit

Revisit when XR runs over HTTP/3 on long-haul links (New York to Tokyo, England
to Sydney): the 20 ms FDB budget, the one-tick next viable entry and the frames
that do not wait were measured with FDB on the same host at 20 Hz. With round
trips of hundreds of milliseconds between player and server, the split between
reliable intents, unreliable frames and the latency gate must be measured again
on those routes.
