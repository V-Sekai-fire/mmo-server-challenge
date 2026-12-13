#!/usr/bin/env bash
# The official scoring procedure (docs/CORE.md, Scoring) on Fly.io, from the desk.
# Usage: tools/fly/official.sh <entry ref> [seed]
# ONE=1 (the default): one performance-16x, 32 GB, clean ubuntu:24.04: run.sh and all it starts (FoundationDB
# included) pinned to CPUs 0-7 (the c6in.2xlarge's 8 vCPU), the official tide-bot to CPUs 8-15, over IPv6 loopback.
# Fly's private network (ONE=0: a performance-8x server and a performance-16x load generator) has a path MTU of
# 1,370, which drops the challenge's 1,400-byte datagrams (CHANGELOG, capacity round). Machines are destroyed on
# any exit, and the app is checked for leftovers. Logs: out/fly-official-<time>/.
set -uo pipefail
F=${FLYCTL:-flyctl}; command -v "$F" >/dev/null || F="$HOME/.fly/bin/flyctl"
APP=${APP:-garrison-bench} REGION=${REGION:-iad} REF=${1:?entry ref} SEED=${2:-42}
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="out/fly-official-$(date +%Y%m%d-%H%M%S)"; mkdir -p "$OUT"
say() { echo "official: $*" | tee -a "$OUT/summary.txt"; }
S='' L='' T0=$(date +%s)
cleanup() {
	for m in $(echo $S $L | tr ' ' '\n' | sort -u); do "$F" machine destroy "$m" --app "$APP" --force >/dev/null 2>&1; done
	left=$("$F" machine list --app "$APP" --json | python3 -c 'import json,sys; print(len(json.load(sys.stdin)))')
	say "machines left in $APP: $left; wall time $((($(date +%s) - T0) / 60)) min"
}
trap cleanup EXIT
# flyctl exec splits the command into words without a shell, so run it under
# bash -c (the commands here contain no single quotes).
x() { "$F" machine exec "$1" --app "$APP" --timeout "${3:-120}" "bash -c '$2'" 2>&1 | grep -v -E "^(Exit code|$)"; }
launch() { # name size memory_mb role
	"$F" machine run ubuntu:24.04 --app "$APP" --region "$REGION" --name "$1" --vm-size "$2" --vm-memory "$3" \
		--restart no --autostop=off --detach --file-local "/bench/box.sh=$HERE/box.sh" \
		-- bash -c "bash /bench/box.sh $4 $REF >/tmp/prep.log 2>&1; sleep infinity" |
		grep -oE 'Machine ID: [0-9a-f]+' | cut -d' ' -f3
}
"$F" apps list --json | grep -q "\"$APP\"" || "$F" apps create "$APP" --org personal >/dev/null
ONE=${ONE:-1} SC='' LC=''
if [ "$ONE" = 1 ]; then
	S=$(launch "score-$(echo "$REF" | cut -c1-7)" performance-16x 32768 prep-both); L=$S IP=::1 SC=0-7 LC=8-15
	[ -n "$S" ] || { say "FAILED to start the machine"; exit 1; }
	say "entry $REF seed $SEED | one machine $S performance-16x 32 GB: server CPUs $SC, bots CPUs $LC, IPv6 loopback | $REGION"
else
	S=$(launch "score-server" performance-8x 16384 prep-server)
	L=$(launch "score-loadgen" performance-16x 32768 prep-loadgen)
	[ -n "$S" ] && [ -n "$L" ] || { say "FAILED to start machines"; exit 1; }
	IP=$("$F" machine list --app "$APP" --json | python3 -c "import json,sys; print([m['private_ip'] for m in json.load(sys.stdin) if m['id']=='$S'][0])")
	say "entry $REF seed $SEED | server $S ($IP) performance-8x 16 GB | loadgen $L performance-16x | $REGION"
fi
for m in $(echo $S $L | tr ' ' '\n' | sort -u); do
	for _ in $(seq 1 90); do x "$m" "test -f /tmp/ready && echo BOX_IS_READY" | grep -qx BOX_IS_READY && break
		x "$m" "grep -q FAILED /tmp/prep.log && echo BOX_PREP_FAILED" | grep -qx BOX_PREP_FAILED && { x "$m" "cat /tmp/prep.log" | tee "$OUT/prep-$m.log"; say "FAILED prep on $m"; exit 1; }
		sleep 20; done
	x "$m" "cat /tmp/prep.log" | tee -a "$OUT/prep.log" | grep "box:"
done
step() { # label ramp|hold [count] -> sets RC; reruns a void step once
	for try in 1 2; do
		x "$S" "bash /bench/box.sh serve-start $SEED $SC" | tee -a "$OUT/summary.txt" | grep -q BOX_RUN_BOUND || { RC=9; return; }
		x "$L" "bash /bench/box.sh bot $1-$try $IP $SEED $2 ${3:-0} $LC" >/dev/null
		while ! x "$L" "test -f /tmp/bot-$1-$try.rc && echo BOX_BOT_DONE" | grep -qx BOX_BOT_DONE; do sleep 30; done
		RC=$(x "$L" "cat /tmp/bot-$1-$try.rc" | tr -d '[:space:]')
		x "$L" "cat /tmp/bot-$1-$try.log" >"$OUT/bot-$1-$try.log"
		x "$S" "bash /bench/box.sh serve-stop" | tee -a "$OUT/summary.txt"
		grep -E "players \| (PASS|FAIL)|SCORE|VOID" "$OUT/bot-$1-$try.log" | cut -c1-200 | tee -a "$OUT/summary.txt"
		[ "$RC" = 3 ] || return
		say "step $1 void (load generator stalled): rerun"
	done
}
[ -n "${FLAGS:-}" ] && { x "$S" "echo $FLAGS >/tmp/garrison-flags"; say "server flags: $FLAGS"; }
step ramp ramp
x "$S" "cat /tmp/server-*.log" | grep -E "^tick [0-9]+ \|" >"$OUT/server-ticks.log" # the server's own phase times, by tick
BEST=$(grep -oE "SCORE \(highest passing step\): [0-9]+" "$OUT/bot-ramp-"*.log | tail -1 | grep -oE "[0-9]+$")
say "ramp best: ${BEST:-0}"
[ "${RAMP_ONLY:-0}" = 1 ] && exit 0 # a spike's comparison needs the ramp only
N=${BEST:-0}
while [ "$N" -gt 0 ]; do
	step "hold$N" hold "$N"
	[ "$RC" = 0 ] && { say "SCORE: $N players held for 5 minutes"; exit 0; }
	say "hold $N failed (exit $RC): step down 1,000"
	N=$((N - 1000))
done
say "SCORE: 0"
