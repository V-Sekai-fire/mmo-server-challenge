# AGENTS.md

## This repository

Garrison, an entry to the MMO Server Challenge
([arjaythedev/mmo-server-challenge](https://github.com/arjaythedev/mmo-server-challenge)).
It is a fork of the challenge's reference entry, Tidepool. The server is
`server/` (C++): Tidepool's game as a FoundationDB layer on the challenge's UDP
ports (RFD66606-6003). `web/`, `data/`, `ops/`, `tools/` and `terrain.txt` are
Tidepool's; `crates/` keeps only the challenge's harness (`tide-bot`,
`crates/bridge` and their `crates/common`). Garrison's game is still a design,
in `docs/`:

- `docs/DESIGN.md`: the game (a co-op garrison: the fortress, the Port, the
  Remnant, the POI) on the six primitives MOVE, USE, LAYER (frozen core) and
  SCULPT, COMMAND, TRAIN (extensions).
- `docs/issues/RFD66606-6001.md` to `6006.md`: design, codec, server, theme,
  flake and client. The register is `docs/rfd/SERIALS.md` (this repository
  allocates 6NNN serials).
- `docs/spike/`: spike 6007 (AsyncAPI contract). `build.sh` does not build it.
- `third_party/hidama-logic-store/`: V-Sekai-fire/hidama-logic-store (relstore), a git subrepo, header-only; the
  FDB tuple layer and named spaces the server's keys use (`#include <logicstore/StoreTuple.h>`, `build.sh` adds
  `-Ithird_party/hidama-logic-store/include`). It is also vendored inside the `hidama-logic-language` flake input;
  kept as a subrepo here so the C++ build does not reach into that input's layout. Update with
  `git subrepo pull submissions/garrison-sandbox-fire/third_party/hidama-logic-store`.
- `docs/tech-inventory.md`: every technology in the plan, its state and whether
  a check validated it; `CHANGELOG.md` records the validation frontier.

### Publishing

V-Sekai-fire/mmo-server-challenge vendors this repository as a git subrepo at
`submissions/garrison-sandbox-fire`. Change this repository through a PR, then
in mmo-server-challenge run `git subrepo pull submissions/garrison-sandbox-fire`
and push. Never edit that folder in mmo-server-challenge. The entry is submitted
by a PR from that fork to arjaythedev/mmo-server-challenge. The deadline is
2026-12-26.

### Zones of control

Garrison controls two things: the public web folder (`web/`) and the server.
The bots and the challenge's harness (`tide-bot`, `crates/bridge`, CI) are the
challenge's, not ours. In the two zones, Rust and Node are blocklisted, except
for baking: a build-time bake tool may use them, nothing that runs may.

### Challenge rules that bind this tree

The challenge README and `docs/CORE.md` there are the rules (v1, frozen). The
ones a change here can break:

- The folder is self-contained. CI runs every script from inside it.
  `install.sh` realises the Nix devshell of `flake.nix` (g++, FoundationDB
  8.0.1 from Apple's release packages) and writes its environment to
  `/opt/garrison/devshell.sh`; `build.sh` and `run.sh` source it.
- `install.sh` runs once as root on a clean Ubuntu 24.04 box. `build.sh` runs as
  a normal user, with network access and a 10-minute limit. `run.sh` runs in the
  foreground with `PORT` (default 7000) and `HOTSPOT_SEED`, binds UDP
  `PORT..PORT+15` and answers `HELLO` within 30 seconds. `web/index.html` must
  exist after `build.sh`. The bots load `terrain.txt` with `--terrain`.
- Source only: no build output and no prebuilt binaries. `target/` is ignored.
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
sudo bash install.sh   # once
bash build.sh
PORT=7400 HOTSPOT_SEED=42 bash run.sh &
cargo build --release -p tide-bot
./target/release/tide-bot --port 7400 --ports 16 --seed 42 \
  --mode check --terrain terrain.txt
```

Last measured on 2026-12-11: 25 of 25 core checks, 200 players for 120 s, in a
clean `ubuntu:24.04` container on a desk (`install.sh` 30 s, `build.sh` 16 s),
`run.sh` pinned to 8 cores; not the official box. CI runs the same check after
`install.sh` and `build.sh`.

### Generated files

- `Cargo.lock`: written by cargo (the harness crates).
- `flake.lock`: written by `nix flake lock`.
- `target/`, `build/`: build output, ignored.

### Writing

A claim in `docs/` states what was measured, with the date, the setup and what
was not measured. RFD66606-6001 and `docs/DESIGN.md` show the form: Measured,
Not measured, Required.
