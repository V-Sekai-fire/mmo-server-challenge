#!/usr/bin/env bash
# Where the server's time goes at a fixed load, on one Fly machine as official.sh ONE=1 scores: run.sh pinned to
# CPUs 0-7, the official tide-bot holding <count> players on CPUs 8-15 over IPv6 loopback, and, once every player
# is online, three 20-second BPF windows of the server's user and kernel stacks (bpftrace pinned to CPUs 8-15, so
# it does not run on the server's). The server's own per-tick phase times (sim, fdb, fanout) are kept beside them.
# Usage: tools/fly/profile.sh <entry ref> [count] [seed]   Summary: tools/ci/profile_summary.py <out dir>/profile
set -uo pipefail
F=${FLYCTL:-flyctl}; command -v "$F" >/dev/null || F="$HOME/.fly/bin/flyctl"
APP=${APP:-garrison-bench} REGION=${REGION:-iad} REF=${1:?entry ref} N=${2:-6000} SEED=${3:-42}
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="out/fly-profile-$(date +%Y%m%d-%H%M%S)"; mkdir -p "$OUT/profile"
say() { echo "profile: $*" | tee -a "$OUT/summary.txt"; }
M='' T0=$(date +%s)
cleanup() { [ -n "$M" ] && "$F" machine destroy "$M" --app "$APP" --force >/dev/null 2>&1; say "wall time $((($(date +%s) - T0) / 60)) min"; }
trap cleanup EXIT
x() { "$F" machine exec "$1" --app "$APP" --timeout "${3:-120}" "bash -c '$2'" 2>&1 | grep -v -E "^(Exit code|$)"; }
M=$("$F" machine run ubuntu:24.04 --app "$APP" --region "$REGION" --name "profile-$(echo "$REF" | cut -c1-7)" \
	--vm-size performance-16x --vm-memory 32768 --restart no --autostop=off --detach --file-local "/bench/box.sh=$HERE/box.sh" \
	-- bash -c "bash /bench/box.sh prep-both $REF >/tmp/prep.log 2>&1; sleep infinity" | grep -oE 'Machine ID: [0-9a-f]+' | cut -d' ' -f3)
[ -n "$M" ] || { say "FAILED to start the machine"; exit 1; }
say "entry $REF | $N players, seed $SEED | machine $M performance-16x: server CPUs 0-7, bots and bpftrace CPUs 8-15"
for _ in $(seq 1 90); do x "$M" "test -f /tmp/ready && echo BOX_IS_READY" | grep -qx BOX_IS_READY && break
	x "$M" "grep -q FAILED /tmp/prep.log && echo BOX_PREP_FAILED" | grep -qx BOX_PREP_FAILED && { x "$M" "cat /tmp/prep.log" >"$OUT/prep.log"; say "FAILED prep"; exit 1; }
	sleep 20; done
x "$M" "apt-get install -y -qq bpftrace >/dev/null 2>&1; bpftrace --version" | tee -a "$OUT/summary.txt"
x "$M" "bash /bench/box.sh serve-start $SEED 0-7" | tee -a "$OUT/summary.txt"
x "$M" "bash /bench/box.sh bot hold ::1 $SEED hold $N 8-15" >/dev/null
for _ in $(seq 1 60); do # until every player is online
	on=$(x "$M" "grep -E \"^tick [0-9]+ \\|\" /tmp/server-0.log | tail -1 | grep -oE \"online [0-9]+\" | cut -d\" \" -f2")
	[ "${on:-0}" -ge $((N * 99 / 100)) ] && break; sleep 15; done
say "online ${on:-0} of $N"
for w in 0 1 2; do
	x "$M" "P=\$(pgrep -f \"^build/garrison-server\" | head -1); taskset -c 8-15 bpftrace -q -e \"profile:hz:199 /pid == \$P/ { @top[ustack(perf, 1), kstack(2)] = count(); @thread[comm] = count(); } interval:s:20 { exit(); }\"" 90 >"$OUT/profile/w0$w-online${on:-0}.txt"
	x "$M" "grep -E \"^tick [0-9]+ \\|\" /tmp/server-0.log | tail -1" | cut -c1-200 | tee -a "$OUT/summary.txt"
	sleep 20
done
while ! x "$M" "test -f /tmp/bot-hold.rc && echo BOX_BOT_DONE" | grep -qx BOX_BOT_DONE; do sleep 30; done
x "$M" "cat /tmp/bot-hold.log" >"$OUT/bot.log"
grep -E "players \| (PASS|FAIL)" "$OUT/bot.log" | cut -c1-220 | tee -a "$OUT/summary.txt"
x "$M" "bash /bench/box.sh serve-stop" | tee -a "$OUT/summary.txt"
python3 "$HERE/../ci/profile_summary.py" "$OUT/profile" 15 | tee "$OUT/profile/summary.txt"
