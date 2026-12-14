#!/usr/bin/env bash
# A ramp that retries each step's judged window, for the marginal band where a load passes or fails between runs
# (docs/challenge-inventory.md: 9,000 passes, 9,500 is marginal). The official ramp (tide-bot --mode ramp) stops at
# the first failing step; here a step is a `hold` at N players, judged --window seconds, retried up to --retries
# times. A step passes if any try passes; the ramp stops when a step fails every try, and reports the highest N that
# passed. The server and tide-bot are the frozen harness; this only drives them.
#   ramp_retry.sh <tide-bot> [opts]
#     --host H (127.0.0.1)  --port P (7400)  --ports N (16)  --seed S (42)  --terrain F (terrain.txt)
#     --start N (1000)  --step N (1000)  --max N (0=no cap)  --window S (45 judged)  --retries R (3)
#     --out FILE (JSON: the steps, their tries, and the ceiling)
set -uo pipefail
BOT=$1; shift
HOST=127.0.0.1 PORT=7400 PORTS=16 SEED=42 TERRAIN=terrain.txt START=1000 STEP=1000 MAX=0 WINDOW=45 RETRIES=3 OUT=
while [ $# -gt 0 ]; do case $1 in
	--host) HOST=$2;; --port) PORT=$2;; --ports) PORTS=$2;; --seed) SEED=$2;; --terrain) TERRAIN=$2;;
	--start) START=$2;; --step) STEP=$2;; --max) MAX=$2;; --window) WINDOW=$2;; --retries) RETRIES=$2;; --out) OUT=$2;;
	*) echo "ramp_retry.sh: unknown $1" >&2; exit 2;; esac; shift 2; done
best=0; steps_json=""
for ((N=START; MAX==0 || N<=MAX; N+=STEP)); do
	passed=0
	for ((r=1; r<=RETRIES; r++)); do
		# a step: hold N players (ramp warmup to N), judge WINDOW seconds; one try
		line=$("$BOT" --host "$HOST" --port "$PORT" --ports "$PORTS" --seed "$SEED" --terrain "$TERRAIN" \
			--mode hold --count "$N" --secs "$WINDOW" 2>&1 | grep -E "^ *$N players \|" | tail -1)
		v=$(echo "$line" | grep -oE 'PASS|FAIL' | head -1)
		echo "N=$N try $r/$RETRIES: ${v:-NORESULT} | $(echo "$line" | grep -oE 'missed ticks [0-9.]+%|tick p95 [0-9]+ms' | paste -sd' ')"
		steps_json="$steps_json{\"players\":$N,\"try\":$r,\"verdict\":\"${v:-NORESULT}\"},"
		[ "$v" = PASS ] && { passed=1; break; }
	done
	if [ "$passed" = 1 ]; then best=$N; else echo "ceiling: $best players (N=$N failed $RETRIES tries)"; break; fi
done
[ -n "$OUT" ] && { mkdir -p "$(dirname "$OUT")"; printf '{"ceiling":%d,"retries":%d,"window":%d,"steps":[%s]}\n' "$best" "$RETRIES" "$WINDOW" "${steps_json%,}" >"$OUT"; }
echo "RAMP-RETRY ceiling: $best players"
