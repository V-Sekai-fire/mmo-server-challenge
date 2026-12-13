#!/usr/bin/env bash
# Start run.sh in the box and run upstream's tide-bot against it.
# Usage: check.sh <entry-dir> <seed> check|ramp  (ramp reads RAMP_ARGS)
# Writes out/: the bot's report, the server log and the FDB trace events, kept
# whether the run passes or fails.
set -euo pipefail
DOCKER=${DOCKER:-docker} # DOCKER=podman on a desk without docker
ENTRY=$1 SEED=$2 MODE=$3
GITHUB_STEP_SUMMARY=${GITHUB_STEP_SUMMARY:-/dev/null} # off CI, the summary goes nowhere
mkdir -p out
chmod +x bot/tide-bot
# WORKDIR: the tree run.sh starts from inside the box (a paired probe also runs a base tree)
"$DOCKER" exec -u entrant -e HOME=/home/entrant -e HOTSPOT_SEED="$SEED" -e PORT=7000 -e GARRISON_FLAGS="${GARRISON_FLAGS:-}" -w "${WORKDIR:-/entry}" box bash ./run.sh >out/server.log 2>&1 &
t0=$(date +%s)
for i in $(seq 1 30); do
	ss -uln | grep -q ':7000 ' && break
	sleep 1
done
ss -uln | grep -q ':7000 ' || { echo "server did not bind within 30 s"; tail -50 out/server.log; exit 1; }
echo "bound after $(( $(date +%s) - t0 )) s"
rc=0
if [ "$MODE" = probe ]; then # the training signal: server CPU at a fixed load
	(	for _ in $(seq 1 120); do P=$(pgrep -f '^build/garrison-server' | head -1); [ -n "$P" ] && break; sleep 1; done
		hz=$(getconf CLK_TCK)
		while [ -e /proc/"$P" ]; do # not kill -0: the server is another user
			on=$(grep -E "^tick [0-9]+ \|" out/server.log | tail -1 | grep -oE "online [0-9]+" | cut -d' ' -f2 || true)
			echo "$(date +%s.%N) ${on:-0} $(awk -v hz="$hz" '{print ($14 + $15) / hz}' /proc/"$P"/stat)"
			sleep 5
		done >out/cpu.txt ) &
	CPU=$!
fi
if [ "${PROFILE:-}" = true ] && [ "$MODE" != check ]; then
	sudo apt-get install -y -qq bpftrace >/dev/null 2>&1 || echo "profile: no bpftrace"
	bash "$ENTRY/tools/ci/profile.sh" out/profile &
	PROF=$!
fi
if [ "$MODE" = check ]; then
	bot/tide-bot --port 7000 --seed "$SEED" --bot-seed "$SEED" --transport udp --terrain "$ENTRY/terrain.txt" \
		--mode check --count 200 --secs 120 >out/bot.log 2>&1 || rc=$?
elif [ "$MODE" = probe ]; then # up to PROBE_N, 1,000 every PROBE_STEP_SECS (30: base and candidate fit CI's 10 minutes), then 60 s judged
	bot/tide-bot --port 7000 --seed "$SEED" --transport udp --terrain "$ENTRY/terrain.txt" --mode hold \
		--count "$PROBE_N" --secs 60 --start 1000 --step 1000 --step-secs "${PROBE_STEP_SECS:-30}" >out/bot.log 2>&1 || rc=$?
else
	# shellcheck disable=SC2086
	bot/tide-bot --port 7000 --seed "$SEED" --transport udp --terrain "$ENTRY/terrain.txt" \
		--mode ramp --step-secs 60 --window 45 $RAMP_ARGS --out out/ramp.json >out/bot.log 2>&1 || rc=$?
fi
"$DOCKER" exec -u 0 box bash -c 'cat /tmp/garrison-fdb.*/log/*.xml /dev/shm/garrison-fdb.*/log/*.xml 2>/dev/null' | \
	grep -E 'Type="[A-Za-z]*(Slow|Stall|Delay|Flush|Compaction|Throttl|Overload|Recovery)' >out/fdb-events.xml || true
if [ -n "${CPU:-}" ]; then
	kill "$CPU" 2>/dev/null || true
	# cores used while all PROBE_N players were online (the judged window)
	awk -v n="$PROBE_N" -v rc="$rc" '$2 >= 0.99 * n { if (!t0) {t0 = $1; c0 = $3} t1 = $1; c1 = $3 }
		END { cores = (t1 > t0) ? (c1 - c0) / (t1 - t0) : 0
			printf "probe: %d players | server %.3f cores (%.3f per 1,000 players) over %.0f s | bot exit %d\n", n, cores, cores * 1000 / n, t1 - t0, rc }' out/cpu.txt | tee out/probe.txt
	cat out/probe.txt >>"$GITHUB_STEP_SUMMARY"
fi
if [ -n "${PROF:-}" ]; then # the profiler runs while the server does; stop it
	kill "$PROF" 2>/dev/null || true
	sudo pkill -f "^bpftrace -q" 2>/dev/null || true
	python3 "$ENTRY/tools/ci/profile_summary.py" out/profile >out/profile/summary.txt
	cat out/profile/summary.txt
	{ echo "### BPF profile per ramp step"; echo '```'; cat out/profile/summary.txt; echo '```'; } >>"$GITHUB_STEP_SUMMARY"
	# each CPU's utilization across the tick, a sparkline a CPU, for every window
	for t in out/profile/t*-online*.txt; do
		[ -e "$t" ] || continue
		python3 "$ENTRY/tools/ci/spark.py" "$t" "$(basename "$t" .txt)" >"${t%.txt}.spark" || continue
		{ echo "#### Utilization across the tick, $(basename "$t" .txt)"; echo '```text'; cat "${t%.txt}.spark"; echo '```'; } >>"$GITHUB_STEP_SUMMARY"
	done
fi
tail -40 out/bot.log
grep -E 'warm-up|^tick [0-9]+ \|' out/server.log | head -60 || true
{
	echo "### $MODE, seed $SEED"
	echo '```'
	grep -E 'PASS|FAIL|CONFORM|SCORE|players \|' out/bot.log | tail -40
	echo '```'
} >>"$GITHUB_STEP_SUMMARY"
# PAR: the ramp passes at the last winning entry's hold or better (the frontier moves only forward).
if [ "$MODE" = ramp ] && [ -n "${PAR:-}" ]; then
	score=$(grep -o '"score":[0-9]*' out/ramp.json 2>/dev/null | cut -d: -f2)
	if [ "${score:-0}" -ge "$PAR" ]; then v=PASS; else v=FAIL; rc=1; fi
	echo "PAR $v: ramp held ${score:-0} players, par $PAR" | tee -a "$GITHUB_STEP_SUMMARY"
fi
exit "$rc"
