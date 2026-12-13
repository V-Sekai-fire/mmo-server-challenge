# The official scoring procedure on Fly.io

The leaderboard scores how many bots an entry holds for 5 minutes on one AWS
`c6in.2xlarge`, not the 200-player check. `official.sh` runs the scoring
procedure of `docs/CORE.md` (Scoring) as the rules give it:

```sh
tools/fly/official.sh <entry ref> [seed]   # seed defaults to 42
```

- The scoring box: a `performance-8x` machine with 16 GB (the c6in.2xlarge's
  8 vCPU and 16 GB), a clean `ubuntu:24.04`. `install.sh` runs as root, then
  the harness's `ops/tune-linux.sh`, then `setup.sh` if the entry has one, then
  `build.sh` as a normal user with a 10-minute limit. `run.sh` runs as a normal
  user with `HOTSPOT_SEED` and `PORT=7000`, restarted fresh for the ramp and
  for each hold.
- The load generator: a separate `performance-16x` with the same tuning and the
  official `tide-bot` from `arjaythedev/mmo-server-challenge`, given the
  entry's own `terrain.txt`. It reaches the server over Fly's private network,
  which is IPv6 only; the entry's sockets are dual-stack for this.
- The procedure: the ramp (1,000 bots, plus 1,000 a minute; a failed step drops
  500 and is judged once more), then 5-minute holds from the ramp's best count,
  stepping down 1,000 until one passes. That count is the score. A step the
  bot reports void (load generator stalled) is rerun once.

Needs `flyctl` signed in (`fly auth login`). Both machines are destroyed on any
exit, and the script prints how many machines the app still has (0 expected).
Logs and the summary are kept in `out/fly-official-<time>/`.

## Cost

Fly bills machines by the second while they exist: performance vCPUs cost about
$0.046 an hour each, so the pair (24 vCPU) costs about $1.10 an hour in `iad`.
Preparing both takes about 5 minutes; the ramp takes a minute per 1,000 bots,
each hold 5 minutes plus its ramp-up. A run that scores 8,000 takes about 35
minutes, about $0.65.

## How it differs from the official run

- Fly's CPUs and network are not the c6in.2xlarge's (12.5 Gbps NIC), so
  compare runs with each other and treat the count as an estimate.
- Machines are Firecracker VMs: `tune-linux.sh` may refuse some settings (see
  `/tmp/tune.log` on the machine).
