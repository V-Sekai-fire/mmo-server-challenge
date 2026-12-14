#!/usr/bin/env bash
# The official ramp, run cyclically: ramp to a ceiling, wait a period, ramp again, for --cycles cycles (0 = forever).
# The marginal band (docs/challenge-inventory.md: 9,000 passes, 9,500 flips between runs) shows as the score bouncing
# across cycles, so a soak over many cycles pins where the entry is solid, not one lucky or unlucky ramp. Pass --half 0
# so a cycle never drops below a failing step (it ramps up only, never cycling down). The server
# and tide-bot are the frozen harness; this only drives `tide-bot --mode ramp` and summarises its JSON scores.
#   ramp_cyclic.sh <tide-bot> [opts]
#     --host H (127.0.0.1) --port P (7400) --ports N (16) --seed S (42) --terrain F (terrain.txt)
#     --start N (6000) --step N (500) --max N (10000) --step-secs S (60) --window S (45) --half N (500)
#     --cycles C (0=forever) --period S (30 between cycles) --out DIR (per-cycle JSON + summary.txt)
set -uo pipefail
BOT=$1; shift
HOST=127.0.0.1 PORT=7400 PORTS=16 SEED=42 TERRAIN=terrain.txt START=6000 STEP=500 MAX=10000 STEP_SECS=60 WINDOW=45 HALF=500 CYCLES=0 PERIOD=30 OUT=out/ramp-cyclic
while [ $# -gt 0 ]; do case $1 in
	--host) HOST=$2;; --port) PORT=$2;; --ports) PORTS=$2;; --seed) SEED=$2;; --terrain) TERRAIN=$2;;
	--start) START=$2;; --step) STEP=$2;; --max) MAX=$2;; --step-secs) STEP_SECS=$2;; --window) WINDOW=$2;; --half) HALF=$2;;
	--cycles) CYCLES=$2;; --period) PERIOD=$2;; --out) OUT=$2;;
	*) echo "ramp_cyclic.sh: unknown $1" >&2; exit 2;; esac; shift 2; done
mkdir -p "$OUT"; : >"$OUT/summary.txt"
scores=()
c=0
while :; do
	c=$((c + 1))
	"$BOT" --host "$HOST" --port "$PORT" --ports "$PORTS" --seed "$SEED" --terrain "$TERRAIN" \
		--mode ramp --start "$START" --step "$STEP" --max "$MAX" --step-secs "$STEP_SECS" --window "$WINDOW" --half "$HALF" \
		--out "$OUT/cycle-$(printf %03d "$c").json" >"$OUT/cycle-$(printf %03d "$c").log" 2>&1 || true
	s=$(grep -o '"score":[0-9]*' "$OUT/cycle-$(printf %03d "$c").json" 2>/dev/null | head -1 | cut -d: -f2)
	scores+=("${s:-0}")
	# running summary: cycles so far, and the min / median / max ceiling (the marginal band is min..max)
	sorted=$(printf '%s\n' "${scores[@]}" | sort -n); n=${#scores[@]}
	mn=$(echo "$sorted" | head -1); mx=$(echo "$sorted" | tail -1); md=$(echo "$sorted" | sed -n "$(((n + 1) / 2))p")
	line="cycle $c: score ${s:-0} | over $n cycles min $mn median $md max $mx"
	echo "$line" | tee -a "$OUT/summary.txt"
	[ "$CYCLES" -ne 0 ] && [ "$c" -ge "$CYCLES" ] && break
	sleep "$PERIOD"
done
