# The gold check

The rule (docs/CORE.md, "What every player sees") over every pair of players on
every tick of a captured run: within 148 units for five ticks, a player is sent
the other's position every tick if within 49, at least once in four ticks
otherwise; nobody is sent a position beyond 155.5 units; every sent position is
exact. The official bot samples and passes at 99.9%; this check passes at none
missed.

1. Capture the server's UDP ports with `tcpdump` during a run of the official
   bot (the harness is not changed).
2. `decode.c`: the capture to facts (`own`: TICK_END positions, `seen`: STATE
   records), splitting UDP GSO batches at their DATA headers.
3. `items.c`: the facts to items, pieces of balanced trees: every pair within
   160 units at a tick (a superset of what the rule looks at), with both
   players' positions over five ticks and whether one was sent the other; and
   every STATE record with both players' positions. When a player's own
   position at that tick is missing (a TICK_END lost on the unreliable lane, or
   the tick of a join), the record is checked against the nearest known one,
   up to 4 ticks away, with 5 units of movement a tick (plus 0.01 of float
   rounding: a player moving straight is exactly on that bound).
4. `gold.vsrel`: the rule, as truth-table relations that run both ways;
   `check.sh` runs every piece on vsrel's native runtime and fails on any
   violation or any incomplete piece.

Built with the flake's vsrel (`nix build .#vsrel`; its `bin/` is the build dir).

Measured 2026-12-12 on the desk, 30 s of 200 players: 1,126,846 pairs and
409,235 records, 0 violations, 88 s on 12 CPUs. With `--plant-split 2000` (1 in
2,000 pairs never see each other) the official bot passes (visibility 100.000%)
and this check finds 1,236 violations. Run backwards, the rule gives exactly the
sent flags that make a real near pair a violation (tick e not sent: 8 of 16).

CI: `.github/workflows/conformance.yml`, on pushes to `main` and by hand
(`gold: true`): `gold-capture` (the box and the captured run, cut into pieces
of every 4th tick, `items … 512 4`) and `gold-check` (every piece, then the
verdict), each under 10 minutes. All ticks take about 28 CPU-minutes a mode; a
pair's item carries its whole five-tick window, so every 4th tick still checks
each kept window in full.
