#!/usr/bin/env bash
# BPF profile of the entry during a CI ramp (no perf): runs on the runner host,
# finds garrison-server (inside the box container) and samples its user and
# kernel stacks for 15 s once a minute, so every ramp step gets a window, and
# then for 15 s every CPU's utilization across the tick (tools/ci/timeline.bt.tmpl:
# samples bucketed by ms since World::step's entry; tools/ci/spark.py draws them).
# Usage: profile.sh <out dir> (runs until the server exits). Summarise with
# tools/ci/profile_summary.py; fold the full stacks for a flamegraph with tools/ci/fold.py.
set -uo pipefail
OUT=$1
mkdir -p "$OUT"
for _ in $(seq 1 120); do PID=$(pgrep -f '^build/garrison-server' | head -1); [ -n "$PID" ] && break; sleep 1; done
[ -n "${PID:-}" ] || { echo "profile: no garrison-server"; exit 0; }
# the server's binary as the host sees it (it runs in the box container), for the uprobe on World::step
BIN=/proc/$PID/root$(sudo readlink /proc/"$PID"/exe)
HERE=$(cd "$(dirname "$0")" && pwd)
sleep 40 # into the first step's judged window
i=0
while [ -e /proc/"$PID" ]; do # not kill -0: the server is another user
	on=$(grep -E "^tick [0-9]+ \|" out/server.log 2>/dev/null | tail -1 | grep -oE "online [0-9]+" | cut -d' ' -f2 || true)
	# shellcheck disable=SC2024 # the file is meant to be the runner's
	sudo bpftrace -q -e "
profile:hz:199 /pid == $PID/ { @top[ustack(perf, 1), kstack(2)] = count(); @stack[comm, ustack(perf), kstack(perf)] = count(); @thread[comm] = count(); }
interval:s:15 { exit(); }" >"$OUT/w$(printf %02d $i)-online${on:-0}.txt" 2>&1
	sed -e "s#BIN#$BIN#g" -e "s#PID#$PID#g" "$HERE/timeline.bt.tmpl" >"$OUT/timeline.bt"
	# shellcheck disable=SC2024
	sudo BPFTRACE_MAX_MAP_KEYS=100000 bpftrace -q "$OUT/timeline.bt" >"$OUT/t$(printf %02d $i)-online${on:-0}.txt" 2>&1
	i=$((i + 1))
	sleep 30
done
