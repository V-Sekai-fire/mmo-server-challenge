#!/usr/bin/env bash
# The coherent dataflow schedule (round 3), checked with vsrel: three blocks in a row, each event placed only when
# the events it depends on are placed (dataflow.part). Schedules are built in dependency order, not as permutations
# filtered afterwards, so they finish on the runtime's fixed heap. Usage: dataflow.sh <dir with vsrel_to_json,
# vkrc and vkr_native> (nix build .#vsrel: its bin/). Exits 1 when a count differs.
set -eu
B=$1; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); fail=0
DF="[#'ma1, #'va1, #'vb1]"   # a's tick-2 move waits for its own move and the views that read a
BAR="[#'ma1, #'va1, #'vb1, #'vc1]" # planted: a global barrier, every tick-1 view first
MISS="[#'ma1, #'va1]"        # planted: a's tick-2 move does not wait for b's view, which reads a
count() { # name ma2-preds goal
	{ sed "s/@MA2@/$2/" "$D/dataflow.part"
		printf "run (q):\n  sched([#'ma1, #'mb1, #'mc1, #'va1, #'vb1, #'vc1, #'ma2], [], q)\n%b\n" "$3"; } >"$W/$1.vsrel"
	# a model that does not compile or run is an error, never a count (a lane wanting 0 would pass on it)
	if ! "$B/vsrel_to_json" "$W/$1.vsrel" "$W/$1.json" >"$W/$1.err" 2>&1 || ! "$B/vkrc" "$W/$1.json" "$W/$1.vkr" >>"$W/$1.err" 2>&1; then
		echo error; return
	fi
	"$B/vkr_native" "$W/$1.vkr" >"$W/$1.out" 2>&1 || true
	if grep -q '!memory' "$W/$1.out"; then echo incomplete; else grep -c '^(' "$W/$1.out" || true; fi
}
want() { local got; got=$(count "$1" "$2" "$3"); if [ "$got" = "$4" ]; then echo "ok   $1: $got"; else echo "FAIL $1: $got, want $4"; fail=1; fi; }
want dataflow_all "$DF" "" 58               # the schedules (a brute-force count gives 58)
want dataflow_ahead "$DF" "  happened(#'ma2, #'vc1, q)" 14 # a moves to tick 2 while c still views tick 1
want dataflow_wrong "$DF" "  wrong(q)" 0     # none reads a block at the wrong tick
want barrier_ahead "$BAR" "  happened(#'ma2, #'vc1, q)" 0  # planted: the barrier allows no run-ahead
want missing_wrong "$MISS" "  wrong(q)" 36    # planted: 36 schedules read a at the wrong tick
exit $fail
