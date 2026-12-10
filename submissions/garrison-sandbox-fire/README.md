# Garrison — top-down MMO on the Tidepool fork

Garrison is a top-down survival MMO built on the frozen Tidepool core. It ships
as a fork of Tidepool: the same `crates/` Rust workspace, the same `data/`
(core numbers and terrain), and Tidepool's working Rust server
(`tide-server`) plus the browser bridge.

## Files
- `install.sh`, `build.sh`, `run.sh`, `setup.sh` — the submission-contract
  scripts (run on a clean Ubuntu 24.04 box).
- `crates/` — Rust workspace: `server` (tide-server), `bot` (load-generator
  and referee), `bridge` (WebSocket<->UDP proxy), `common` (core rules).
- `data/` — `core.json`, `game_data.json`, `tidepool_terrain.txt`.
- `docs/` — design, RFDs, and the 6008 FDB demo.
- `web/` — the playable browser client. It is Tidepool's working client
  (see the reference entry in the parent repo); it serves the fun round
  through `crates/bridge`, which proxies WebSocket to the server's UDP core
  plus the entry's `0xA0`-`0xFF` extension opcodes.

## Run it
`install.sh` (root) → `build.sh` (normal user, 10-minute limit) → `run.sh`
(UDP ports `PORT..PORT+15`, foreground). The reference run uses
`HOTSPOT_SEED=42 ./run.sh`; the bots check core conformance, movement,
visibility, USE odds, and the seeded hotspot.

`build.sh` only builds `tide-server`. `web/` is committed directly, so the
entry's browser client is available to the fun round without extra build
steps.

## Terrain
`run.sh` serves `terrain.txt` if it exists next to itself; otherwise it falls
back to `data/tidepool_terrain.txt`. This entry ships no extra `terrain.txt`,
so it plays on Tidepool's reference map.
