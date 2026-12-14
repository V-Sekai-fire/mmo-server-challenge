#!/usr/bin/env bash
# bots.sh COUNT SECS: held tide-bots against the server's address over the wire (run by garrison-wire-bots@COUNT
# inside netns gbots). A unit runs it as /usr/bin/bash bots.sh: SELinux lets systemd exec bash, not a binary on /mnt.
# tide-bot is the one built in the harness devshell (nix develop .#harness, cargo build --release -p tide-bot).
set -euo pipefail
cd "$(dirname "$0")/../.."
ulimit -n "$(ulimit -Hn)" # a socket a player: 5,048 bots need more than the default soft limit of 1,024
exec /mnt/fire/3-interactor/mmo-server-challenge/target/release/tide-bot --host 192.168.1.230 --port 7400 --seed 42 \
	--transport udp --terrain terrain.txt --mode hold --count "${1:?count}" --secs "${2:-90}"
