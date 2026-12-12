#!/usr/bin/env bash
# Submission contract: runs as a normal user in the foreground. Receives
# HOTSPOT_SEED and PORT (default 7000); binds UDP PORT..PORT+15.
#
# Starts this run's own FoundationDB (one fdbserver, the ssd-rocksdb-v1 engine, in a fresh
# temporary directory: every run is a new world at tick 0), then the server,
# which keeps the world's rows in it. The cluster's files go to /dev/shm (memory,
# as the rules ask) when it has at least 1 GiB free, as on the official box;
# a container's 64 MB /dev/shm is too small (Ratekeeper throttles every
# transaction to 0 there), so CI's container uses /tmp. SQLite grows its files
# in 1 MB chunks, not 100 MB.
set -euo pipefail
T0="$(date +%s.%N)" # the 30 s to answer HELLO count from here
HERE="$(cd "$(dirname "$0")" && pwd)"
set +u
# shellcheck disable=SC1090
source /opt/garrison/devshell.sh
set -u
PORT="${PORT:-7000}"
FDB_PORT="${FDB_PORT:-4790}"
SHM=/tmp
if [ -d /dev/shm ] && [ -w /dev/shm ] && [ "$(df -Pk /dev/shm | awk 'NR==2 {print $4}')" -ge 1048576 ]; then
	SHM=/dev/shm
fi
D="$(mktemp -d "$SHM/garrison-fdb.XXXXXX")"
CF="$D/fdb.cluster"
echo "garrison:run@127.0.0.1:$FDB_PORT" >"$CF"
mkdir -p "$D/data" "$D/log"
fdbserver -p "127.0.0.1:$FDB_PORT" -C "$CF" -d "$D/data" -L "$D/log" \
	--knob_sqlite_chunk_size_pages=256 >"$D/fdbserver.out" 2>&1 &
FDB_PID=$!
SRV_PID=
cleanup() {
	[ -n "$SRV_PID" ] && kill "$SRV_PID" 2>/dev/null
	kill "$FDB_PID" 2>/dev/null
	wait 2>/dev/null
	rm -rf "$D"
}
trap cleanup EXIT
trap 'exit 143' INT TERM
fdbcli -C "$CF" --exec "configure new single ssd-rocksdb-v1" --timeout 20 >/dev/null
for _ in $(seq 1 40); do
	fdbcli -C "$CF" --exec "status minimal" --timeout 5 2>/dev/null | grep -q "database is available" && break
	sleep 0.5
done
cd "$HERE"
# PROBE (ci/rocksdb-stall-probe only): every 5 s, the FDB trace events that can
# stall a commit, counted by type, with the seconds since run.sh started.
(
	while sleep 5; do
		now=$(date +%s.%N)
		ev=$(cat "$D"/log/*.xml 2>/dev/null | grep -oE 'Type="[A-Za-z]*(Slow|Stall|Delay|Flush|Compaction|Throttl|Overload|Recovery)[A-Za-z]*"' | sort | uniq -c | tr -s ' ' | tr '\n' ';')
		echo "probe t=$(awk -v a="$now" -v b="$T0" 'BEGIN{printf "%d", a-b}')s $ev" >&2
	done
) &
build/garrison-server --port "$PORT" --terrain terrain.txt --data data --cluster "$CF" --t0 "$T0" &
SRV_PID=$!
wait "$SRV_PID"
