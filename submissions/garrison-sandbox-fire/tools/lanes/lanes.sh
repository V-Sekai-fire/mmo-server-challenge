#!/usr/bin/env bash
# The fault lanes. Each runs the minimal valid check (200 players, 65 s, seed 1)
# against run.sh in the CI box (tools/ci/box.sh), with the audit every 20 ticks.
# Usage: lanes.sh <entry-dir> <tide-bot>   (LANES="gold fuzz" runs a subset;
#        DOCKER=podman on a desk without docker; TASKSET="taskset -c 8-15" pins the bots)
# Writes out/lanes/: each lane's server and bot logs, and summary.txt.
# Gates: control and gold must pass. fuzz explores the failure space and fails
# only on a bad block or a lost or stale player. planted and release are planted
# defects: each must be caught, so its lane passes only when the audit sees it;
# split keeps a player twice at one version, different (a durable split brain). unflushed plants the
# unflushed defect (one tick thread never flushes) under the layer's BUGGIFY (buggify.hpp): datagrams left queued past their tick must show.
# Every other lane requires unflushed 0: a tick's datagrams all leave in that tick.
set -uo pipefail
ENTRY=$(cd "$1" && pwd) BOT=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
DOCKER=${DOCKER:-docker} LANES=${LANES:-control gold fuzz planted release split unflushed} TASKSET=${TASKSET:-}
OUT=out/lanes
mkdir -p "$OUT"
fail=0
num() { grep -oE "$1 [0-9]+" <<<"$2" | tail -1 | cut -d' ' -f2; }
lane() { # name, server flags, rule
	local name=$1 flags=$2 rule=$3
	case " $LANES " in *" $name "*) ;; *) return ;; esac
	"$DOCKER" exec -u 0 box bash -c 'pkill -x garrison-server; pkill -x fdbserver; sleep 1; rm -rf /tmp/garrison-fdb.* /dev/shm/garrison-fdb.*'
	"$DOCKER" exec -u entrant -e HOME=/home/entrant -e HOTSPOT_SEED=1 -e PORT=7000 \
		-e GARRISON_FLAGS="--threads 4 --audit 20 $flags" -w /entry box bash ./run.sh >"$OUT/server-$name.log" 2>&1 &
	for _ in $(seq 1 40); do ss -uln | grep -q ':7000 ' && break; sleep 1; done
	$TASKSET "$BOT" --port 7000 --seed 1 --bot-seed 1 --transport udp --terrain "$ENTRY/terrain.txt" \
		--mode check --count 200 --secs 65 >"$OUT/bot-$name.log" 2>&1
	local v x last
	v=$(grep -oE "NOT CONFORMANT|CONFORMANT" "$OUT/bot-$name.log" | head -1)
	x=$(grep -cE "FAIL +(positions exact|movement exact|move acks|USE balances exact|layer switches|terrain respected)" "$OUT/bot-$name.log")
	last=$(grep -E "^tick [0-9]+ \|" "$OUT/server-$name.log" | tail -1)
	local R G O I B N S L T P C K E U
	R=$(num retries "$last") G=$(num gave-up "$last") O=$(num timeouts "$last") I=$(num injected "$last") S=$(num skipped "$last") U=$(num unflushed "$last")
	B=$(grep -oE "audit [0-9]+/[0-9]+" <<<"$last" | cut -d' ' -f2) N=${B##*/} B=${B%%/*}
	L=$(num lost "$last") T=$(num stale "$last") P=$(num split "$last") C=$(num crossings "$last") K=$(num kept "$last") E=$(num released "$last")
	local ok=FAILURE
	# every lane but the planted one: no datagram left queued past its tick
	if [ -n "$last" ] && { [ "$name" = unflushed ] || [ "${U:-1}" = 0 ]; } &&
		V="$v" R=$R G=$G O=$O I=$I S=$S B=$B N=$N L=$L T=$T P=$P C=$C U=$U bash -c "$rule"; then ok=SUCCESS; else fail=1; fi
	echo "$name | flags: $flags | bot: $v, exact-check failures $x | retries $R gave-up $G timeouts $O injected $I | audit bad/checked $B/$N | skipped ticks $S | unflushed $U | braid: crossings $C kept $K released $E lost $L stale $T split $P | lane: $ok" | tee -a "$OUT/summary.txt"
}
# control: no retry beyond one per commit timeout (a timed-out commit can land
# and make the block's next commit conflict); with no timeouts that is none.
lane control "" '[ "$V" = CONFORMANT ] && [ "$R" -le "$O" ] && [ "$B" = 0 ] && [ "$N" -gt 0 ] && [ "$S" = 0 ] && [ "$C" -gt 0 ] && [ "$L" = 0 ] && [ "$T" = 0 ] && [ "$P" = 0 ]'
lane gold "--inject-fail 50" '[ "$V" = CONFORMANT ] && [ "$I" -gt 0 ] && [ "$R" -ge "$I" ] && [ "$B" = 0 ] && [ "$L" = 0 ] && [ "$T" = 0 ] && [ "$P" = 0 ]'
lane fuzz "--buggify 5 --commit-timeout-ms 250" '[ "$B" = 0 ] && [ "$L" = 0 ] && [ "$T" = 0 ] && [ "$P" = 0 ]'
lane planted "--buggify 5 --no-retry 1 --send-on-failure 1" '[ "$B" -gt 0 ]'
lane release "--buggify 5 --no-retry 1 --early-release 1" '[ "$L" -gt 0 ]'
lane split "--plant-dup 1" '[ "$P" -gt 0 ]'
lane unflushed "--buggify 5 --plant-unflushed 1" '[ "$U" -gt 0 ]'
"$DOCKER" exec -u 0 box bash -c 'pkill -x garrison-server; pkill -x fdbserver' || true
exit $fail
