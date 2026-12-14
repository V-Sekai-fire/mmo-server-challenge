#!/usr/bin/env bash
# In garrison-wire-bots@COUNT: the address on the macvlan, then COUNT held bots against SERVER for SECS seconds.
set -euo pipefail
set +u; source /mnt/fire/3-interactor/mmo-server-challenge/target/harness-devshell.sh >/dev/null; set -u
ip link set eth0 up && ip addr add "$ADDR" dev eth0
cd /mnt/fire/3-interactor/mmo-server-challenge/submissions/garrison-sandbox-fire
exec /mnt/fire/3-interactor/mmo-server-challenge/target/release/tide-bot --host "$SERVER" --port 7400 --seed 42 --transport udp --terrain terrain.txt \
	--mode hold --count "$COUNT" --secs "$SECS" \
	--start "${START:-1000}" --step "${STEP:-1000}" --step-secs "${STEP_SECS:-60}"
