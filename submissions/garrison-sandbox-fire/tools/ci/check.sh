#!/usr/bin/env bash
# Start run.sh in the box and run upstream's tide-bot against it.
# Usage: check.sh <entry-dir> <seed> check|ramp  (ramp reads RAMP_ARGS)
# Writes out/: the bot's report, the server log and the FDB trace events, kept
# whether the run passes or fails.
set -euo pipefail
DOCKER=${DOCKER:-docker} # DOCKER=podman on a desk without docker
ENTRY=$1 SEED=$2 MODE=$3
mkdir -p out
chmod +x bot/tide-bot
"$DOCKER" exec -u entrant -e HOME=/home/entrant -e HOTSPOT_SEED="$SEED" -e PORT=7000 -w /entry box bash ./run.sh >out/server.log 2>&1 &
t0=$(date +%s)
for i in $(seq 1 30); do
	ss -uln | grep -q ':7000 ' && break
	sleep 1
done
ss -uln | grep -q ':7000 ' || { echo "server did not bind within 30 s"; tail -50 out/server.log; exit 1; }
echo "bound after $(( $(date +%s) - t0 )) s"
rc=0
if [ "$MODE" = check ]; then
	bot/tide-bot --port 7000 --seed "$SEED" --bot-seed "$SEED" --transport udp --terrain "$ENTRY/terrain.txt" \
		--mode check --count 200 --secs 120 >out/bot.log 2>&1 || rc=$?
else
	# shellcheck disable=SC2086
	bot/tide-bot --port 7000 --seed "$SEED" --transport udp --terrain "$ENTRY/terrain.txt" \
		--mode ramp --step-secs 60 --window 45 $RAMP_ARGS --out out/ramp.json >out/bot.log 2>&1 || rc=$?
fi
"$DOCKER" exec -u 0 box bash -c 'cat /tmp/garrison-fdb.*/log/*.xml /dev/shm/garrison-fdb.*/log/*.xml 2>/dev/null' | \
	grep -E 'Type="[A-Za-z]*(Slow|Stall|Delay|Flush|Compaction|Throttl|Overload|Recovery)' >out/fdb-events.xml || true
tail -40 out/bot.log
grep -E 'warm-up|^tick [0-9]+ \|' out/server.log | head -60 || true
{
	echo "### $MODE, seed $SEED"
	echo '```'
	grep -E 'PASS|FAIL|CONFORM|SCORE|players \|' out/bot.log | tail -40
	echo '```'
} >>"$GITHUB_STEP_SUMMARY"
exit "$rc"
