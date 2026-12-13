#!/usr/bin/env bash
# The capacity model (docs/capacity-inventory.md), run in vsrel as one program
# (model.part). Usage: check.sh <dir> [aim radius], where <dir> holds
# vsrel_to_json, vkrc and vkr_native (nix build .#vsrel: bin/). With no radius:
# the bots' 300 must reproduce the leaders and the planted 150 must not. A run
# that prints a `!` line (such as !memory) is incomplete: FAIL.
set -eu
B=$1; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
STEP=10
model() { # model <aim>: EDGE, LEADER, CEILING and CENSUS lines, or exit 3 if incomplete
	sed -e "s/@AIM@/$1/g" -e "s/@STEP@/$STEP/g" "$D/model.part" >"$W/m.vsrel"
	"$B/vsrel_to_json" "$W/m.vsrel" "$W/m.json" && "$B/vkrc" "$W/m.json" "$W/m.vkr"
	"$B/vkr_native" "$W/m.vkr" >"$W/m.out" 2>&1 || true
	if grep -q '^!' "$W/m.out"; then echo "incomplete: $(grep -m1 '^!' "$W/m.out")" >&2; return 3; fi
	grep -v -e '^$' -e '^--$' "$W/m.out"
}
# judge <lines>: every leader within 15% of the model (set after the first run
# showed chasers in transit put measured leaders 4-6% under a full disc).
judge() {
	local name n pred meas k=0
	while read -r _ name n pred meas; do
		k=$((k + 1))
		[ "$pred" -gt 0 ] && [ "$((meas * 100))" -ge "$((pred * 85))" ] && [ "$((meas * 100))" -le "$((pred * 115))" ] ||
			{ echo "  $name: measured $meas, model $pred"; return 1; }
	done < <(grep "^LEADER" <<<"$1")
	[ "$k" -eq 3 ] || { echo "  $k leaders, want 3"; return 1; }
}
if [ $# -ge 2 ]; then model "$2"; exit; fi
fail=0
out=$(model 300) || { echo "FAIL model 300: incomplete"; exit 1; }
echo "$out"
if judge "$out"; then echo "ok   model 300 reproduces the leaders"; else echo "FAIL model 300"; fail=1; fi
planted=$(model 150) || { echo "FAIL planted 150: incomplete"; exit 1; }
if judge "$planted" >/dev/null; then echo "FAIL planted aim 150 passed"; fail=1; else echo "ok   planted aim 150 caught"; fi
exit $fail
