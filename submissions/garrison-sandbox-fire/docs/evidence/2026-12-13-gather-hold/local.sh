#!/usr/bin/env bash
# local.sh <server-binary> <seed> <tide-bot args...>: run.sh's setup in the devshell, then tide-bot; cleans up by PID.
set -u
SRV=$1 SEED=$2; shift 2
REPO=/mnt/fire/5-repository/garrison-sandbox-fire
D=$(mktemp -d /dev/shm/gl-fdb.XXXX); CF=$D/fdb.cluster; P=$((4900 + RANDOM % 50))
echo "gl:run@127.0.0.1:$P" >"$CF"; mkdir -p "$D/data" "$D/log"
fdbserver -p "127.0.0.1:$P" -C "$CF" -d "$D/data" -L "$D/log" --knob_sqlite_chunk_size_pages=256 >"$D/fdb.out" 2>&1 & FPID=$!
cleanup() { [ -n "${SPID:-}" ] && kill "$SPID" 2>/dev/null; kill "$FPID" 2>/dev/null; wait 2>/dev/null; rm -rf "$D"; }
trap cleanup EXIT
fdbcli -C "$CF" --exec "configure new single ssd-rocksdb-v1" --timeout 20 >/dev/null
for _ in $(seq 1 40); do fdbcli -C "$CF" --exec "status minimal" --timeout 5 2>/dev/null | grep -q "database is available" && break; sleep 0.5; done
cd "$REPO"
HOTSPOT_SEED=$SEED "$SRV" --port 7000 --terrain terrain.txt --data data --cluster "$CF" --t0 "$(date +%s.%N)" --frames-wait 0 --fdb-budget-ms 20 ${SRV_FLAGS:-} >"/tmp/gl/server-$SEED.log" 2>&1 & SPID=$!
for _ in $(seq 1 60); do ss -uln | grep -q ':7000 ' && break; sleep 0.5; done
if [ -n "${CPU_LOG:-}" ]; then # server CPU every 5 s, with the online count (as tools/ci/check.sh's probe)
	( hz=$(getconf CLK_TCK); while kill -0 "$SPID" 2>/dev/null; do
		on=$(grep -E "^tick [0-9]+ \|" "/tmp/gl/server-$SEED.log" | tail -1 | grep -oE "online [0-9]+" | cut -d' ' -f2 || true)
		echo "$(date +%s.%N) ${on:-0} $(awk -v hz="$hz" '{print ($14 + $15) / hz}' /proc/$SPID/stat)"; sleep 5; done >"$CPU_LOG" ) &
fi
/mnt/fire/mmo-server-challenge/target/release/tide-bot --port 7000 --seed "$SEED" --transport udp --terrain "$REPO/terrain.txt" "$@"
