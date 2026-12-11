# AGENTS.md

## This repository

Garrison, an entry to the MMO Server Challenge
([arjaythedev/mmo-server-challenge](https://github.com/arjaythedev/mmo-server-challenge)).
It is a fork of the challenge's reference entry, Tidepool. Today `crates/`,
`web/`, `data/`, `ops/`, `tools/`, `terrain.txt` and the four scripts are
Tidepool byte for byte. Garrison itself is still a design, in `docs/`:

- `docs/DESIGN.md`: the game (a co-op garrison: the fortress, the Port, the
  Remnant, the POI) on the six primitives MOVE, USE, LAYER (frozen core) and
  SCULPT, COMMAND, TRAIN (extensions).
- `docs/issues/RFD66606-6001.md` to `6006.md`: design, codec, server, theme,
  flake and client. The register is `docs/rfd/SERIALS.md` (this repository
  allocates 6NNN serials).
- `docs/spike/`: spikes 6007 (AsyncAPI contract) and 6008 (the hidama-netphysd
  FDB demo). `build.sh` does not build them.

### Publishing

V-Sekai-fire/mmo-server-challenge vendors this repository as a git subrepo at
`submissions/garrison-sandbox-fire`. Change this repository through a PR, then
in mmo-server-challenge run `git subrepo pull submissions/garrison-sandbox-fire`
and push. Never edit that folder in mmo-server-challenge. The entry is submitted
by a PR from that fork to arjaythedev/mmo-server-challenge. The deadline is
2026-12-26.

### Challenge rules that bind this tree

The challenge README and `docs/CORE.md` there are the rules (v1, frozen). The
ones a change here can break:

- The folder is self-contained. CI runs every script from inside it. `build.sh`
  and `run.sh` find `crates/server/Cargo.toml` by walking up from the folder, so
  the workspace stays here.
- `install.sh` runs once as root on a clean Ubuntu 24.04 box. `build.sh` runs as
  a normal user, with network access and a 10-minute limit. `run.sh` runs in the
  foreground with `PORT` (default 7000) and `HOTSPOT_SEED`, binds UDP
  `PORT..PORT+15` and answers `HELLO` within 30 seconds. `web/index.html` must
  exist after `build.sh`. The bots load `terrain.txt` with `--terrain`.
- Source only: no build output and no prebuilt binaries. `target/` is ignored.
  Known violation: `docs/spike/6008-fdb-demo/net/engine/cube-engine.wasm` (1.6
  MB) is a committed binary.
- The wire format is fixed. Bots are players: no special-casing, and extension
  messages (`0xA0`-`0xFF`) go through the same code path. No kernel bypass
  (AF_XDP, DPDK, raw sockets).
- The submission PR touches only `submissions/garrison-sandbox-fire/`.

### Checks

This repository has no CI. The gate is the "Submission conformance check" job of
mmo-server-challenge's `.github/workflows/ci.yml`. It runs only on pull
requests, so a push to the fork's main runs the Tidepool job alone. Run the
check locally before a PR:

```sh
cargo build --release
PORT=7400 HOTSPOT_SEED=42 bash run.sh &
./target/release/tide-bot --port 7400 --ports 16 --seed 42 \
  --mode check --terrain terrain.txt
```

Last measured on 2026-12-11: 25 of 25 core checks, 200 players for 120 s, on a
desk, not the official box. CI runs the same check in a clean `ubuntu:24.04`
container after `install.sh` and `build.sh`.

### Generated files

- `Cargo.lock`: written by cargo.
- `target/`: build output, ignored.

### Vendored trees

`docs/spike/6008-fdb-demo/third_party/hidama-flowrv`, `hidama-island`,
`hidama-logic-language`, `hidama-logic-store` and `hidama-wt` are git subrepos
that track `main`. hidama-island and hidama-logic-language each carry their own
hidama-logic-store subrepo. Change each in its own repository, never in place.
Then run `git subrepo pull <dir>` here. Merge subrepo PRs with a merge commit,
never a squash, so that each `.gitrepo` parent stays reachable.

`docs/spike/6008-fdb-demo` itself is a plain copy, not a subrepo: `src/`,
`include/`, `tools/` and `CMakeLists.txt` come from hidama-netphysd, and `net/`
and `index.html` come from hidama-netphysd's
`hidama-fdb/spike/5020-cube-sandbox`. The copy here is newer than that source.

### Writing

A claim in `docs/` states what was measured, with the date, the setup and what
was not measured. RFD66606-6001 and `docs/DESIGN.md` show the form: Measured,
Not measured, Required.
