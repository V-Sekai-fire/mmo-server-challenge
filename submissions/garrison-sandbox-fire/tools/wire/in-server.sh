#!/usr/bin/env bash
# In garrison-wire-server: the address on the macvlan (the harness devshell's ip), then the entry's own run.sh.
set -euo pipefail
set +u; source /mnt/fire/3-interactor/mmo-server-challenge/target/harness-devshell.sh >/dev/null; set -u
ip link set eth0 up && ip addr add "$ADDR" dev eth0
cd /mnt/fire/3-interactor/mmo-server-challenge/submissions/garrison-sandbox-fire && exec bash run.sh
