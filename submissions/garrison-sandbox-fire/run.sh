#!/usr/bin/env bash
# Submission contract: runs as a normal user in the foreground. Receives
# HOTSPOT_SEED and PORT (default 7000); binds UDP PORT..PORT+15.
#
# Starts this run's own FoundationDB (one fdbserver, the ssd-rocksdb-v1 engine, in a fresh
# temporary directory: every run is a new world at tick 0), then the server,
# which keeps the world's rows in it. The cluster's files go to /dev/shm (memory,
# as the rules ask) when it has at least 1 GiB free, as on the official box;
# a container's 64 MB /dev/shm is too small (Ratekeeper throttles every
# transaction to 0 there), so CI's container uses /tmp.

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
# Colocated, one pair a real core: an fdbserver on one hyperthread, and the game server's sidecar (one
# tick thread) on its sibling. The cores are this run's allowed CPUs grouped by thread_siblings_list; a
# core with one allowed thread holds both. The fdbservers form one cluster, the first its coordinator.
cpus() { tr , '\n' | awk -F- '{for (c = $1; c <= ($2 == "" ? $1 : $2); c++) print c}'; }
declare -A OK=() SEEN=()
for c in $(taskset -pc $$ 2>/dev/null | sed 's/.*: //' | cpus); do OK[$c]=1; done
FDB_CPUS=() SRV_CPUS=()
for c in $(printf '%s\n' "${!OK[@]}" | sort -n); do
	[ -n "${SEEN[$c]:-}" ] && continue
	T=()
	for s in $(cpus <"/sys/devices/system/cpu/cpu$c/topology/thread_siblings_list" 2>/dev/null || echo "$c"); do
		[ -n "${OK[$s]:-}" ] && { T+=("$s"); SEEN[$s]=1; }
	done
	SRV_CPUS+=("${T[0]}") FDB_CPUS+=("${T[-1]}")
done
[ "${#FDB_CPUS[@]}" -gt 0 ] || FDB_CPUS=("") # no taskset: one fdbserver, nothing pinned
# FDB_PER_THREAD=1: one fdbserver a hyperthread (not one a real core), so the cluster has more processes to place
# commit and GRV proxies on (FDB_COMMIT_PROXIES / FDB_GRV_PROXIES). Evidence a richer cluster holds (fdb-benchmark);
# the game server still pins to SRV_CPUS. The shared-nothing split (a single-core game server a core) is step 10.
if [ "${FDB_PER_THREAD:-0}" = 1 ]; then
	FDB_CPUS=(); for c in $(printf '%s\n' "${!OK[@]}" | sort -n); do FDB_CPUS+=("$c"); done
fi
FDB_PIDS=()
for i in "${!FDB_CPUS[@]}"; do
	pin=(); [ -n "${FDB_CPUS[$i]}" ] && pin=(taskset -c "${FDB_CPUS[$i]}")
	mkdir -p "$D/data/$i" "$D/log/$i"
	"${pin[@]}" fdbserver -p "127.0.0.1:$((FDB_PORT + i))" -C "$CF" -d "$D/data/$i" -L "$D/log/$i" \
		--knob_sqlite_chunk_size_pages=256 >"$D/fdbserver-$i.out" 2>&1 &
	FDB_PIDS+=($!)
done
SRV_PIN=(); [ "${#SRV_CPUS[@]}" -gt 0 ] && SRV_PIN=(taskset -c "$(IFS=,; echo "${SRV_CPUS[*]}")")
SRV_PID=
SRV_PIDS=()
cleanup() {
	[ -n "$SRV_PID" ] && kill "$SRV_PID" "${SRV_PIDS[@]:-}" 2>/dev/null
	kill "${FDB_PIDS[@]}" 2>/dev/null
	wait 2>/dev/null
	rm -rf "$D"
}
trap cleanup EXIT
trap 'exit 143' INT TERM
# The shared-nothing split (GARRISON_NPROC>1) runs several game-server processes against one cluster: give it more
# commit and GRV proxies so their simultaneous commits do not queue behind one proxy (fdb-benchmark).
if [ "${GARRISON_NPROC:-1}" -gt 1 ]; then
	FDB_COMMIT_PROXIES="${FDB_COMMIT_PROXIES:-$(( GARRISON_NPROC > 4 ? 4 : GARRISON_NPROC ))}"
	FDB_GRV_PROXIES="${FDB_GRV_PROXIES:-2}"
	FDB_RESOLVERS="${FDB_RESOLVERS:-1}"
fi
FDB_CFG="configure new single ssd-rocksdb-v1"
[ -n "${FDB_COMMIT_PROXIES:-}" ] && FDB_CFG="$FDB_CFG commit_proxies=$FDB_COMMIT_PROXIES"
[ -n "${FDB_GRV_PROXIES:-}" ] && FDB_CFG="$FDB_CFG grv_proxies=$FDB_GRV_PROXIES"
[ -n "${FDB_RESOLVERS:-}" ] && FDB_CFG="$FDB_CFG resolvers=$FDB_RESOLVERS"
fdbcli -C "$CF" --exec "$FDB_CFG" --timeout 20 >/dev/null
for _ in $(seq 1 40); do
	fdbcli -C "$CF" --exec "status minimal" --timeout 5 2>/dev/null | grep -q "database is available" && break
	sleep 0.5
done
cd "$HERE"
# GARRISON_FLAGS: extra server flags for our own fault lanes (tools/lanes); the harness never sets it.
# shellcheck disable=SC2086
# GARRISON_FLAGS come first: the server takes a flag's first occurrence, so they override the defaults after them.
# shellcheck disable=SC2086
# GARRISON_NPROC: the shared-nothing split (tick-inventory #30). 1 (default): one process, the history-vis path, exactly
# as the official run; N>1: N game-server processes, one a slice of the 16 ports, each its own FDB client, the world
# shared through FDB and the tick agreed through an FDB barrier (per-pair visibility, ghosts).
NPROC="${GARRISON_NPROC:-1}"
if [ "$NPROC" -le 1 ]; then
	# shellcheck disable=SC2086
	"${SRV_PIN[@]}" build/garrison-server ${GARRISON_FLAGS:-} --port "$PORT" --terrain terrain.txt --data data --cluster "$CF" --t0 "$T0" --frames-wait 0 --fdb-budget-ms 20 --history-vis 3 &
	SRV_PID=$!
	wait "$SRV_PID"
else
	ncpu="${#SRV_CPUS[@]}"
	for i in $(seq 0 $((NPROC - 1))); do
		pin=(); [ "$ncpu" -gt 0 ] && pin=(taskset -c "${SRV_CPUS[$((i % ncpu))]}")
		# shellcheck disable=SC2086
		"${pin[@]}" build/garrison-server ${GARRISON_FLAGS:-} --port "$PORT" --ports 16 --proc "$i" --nproc "$NPROC" \
			--terrain terrain.txt --data data --cluster "$CF" --t0 "$T0" --frames-wait 0 --fdb-budget-ms 20 --history-vis 0 &
		SRV_PIDS+=($!)
	done
	SRV_PID="${SRV_PIDS[0]}"
	wait -n "${SRV_PIDS[@]}" 2>/dev/null || wait "${SRV_PIDS[@]}"
fi
