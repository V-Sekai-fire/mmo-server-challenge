#!/usr/bin/env bash
# The braid's commit order, checked with vsrel (V-Sekai-fire/hidama-logic-language).
# Usage: check.sh <dir>, where <dir> holds vsrel_to_json, vkrc and vkr_native (nix build .#vsrel: its bin/).
# Each program runs in pieces, one a first event (pieces.py): the runtime's heap is fixed, and a search
# that needs more is cut by its driver, never given more. A piece that runs out stops with "!memory" and
# fails the check. When vkr_flowrv and VSREL_GUEST are present (the devshell), every piece also runs on
# FlowRV and must print exactly what the native runtime prints.
set -eu
B=$1; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
FR=$(command -v vkr_flowrv || true); G=${VSREL_GUEST:-}
flowrv=0; [ -n "$FR" ] && [ -f "$G" ] && flowrv=1
fail=0
count() {
	local n=0 out
	for p in $(python3 "$D/pieces.py" "$D/$1.vsrel" "$W"); do
		"$B/vsrel_to_json" "$p" "${p%.vsrel}.json" && "$B/vkrc" "${p%.vsrel}.json" "${p%.vsrel}.vkr"
		out=${p%.vsrel}.out
		"$B/vkr_native" "${p%.vsrel}.vkr" >"$out" 2>&1 || true
		if grep -q '^!' "$out"; then echo "incomplete ($(basename "$p"): $(grep '^!' "$out" | head -1))"; return; fi
		if [ $flowrv = 1 ]; then
			"$B/vkrc" "${p%.vsrel}.json" "$G" "${p%.vsrel}.elf"
			"$FR" "${p%.vsrel}.elf" >"${out%.out}.flowrv" 2>&1 || true
			cmp -s "$out" "${out%.out}.flowrv" || { echo "flowrv differs ($(basename "$p"))"; return; }
		fi
		n=$((n + $(grep -c '^--$' "$out" || true)))
	done
	echo "$n"
}
expect() { local got; got=$(count "$1"); if [ "$got" = "$2" ]; then echo "ok   $1: $got"; else echo "FAIL $1: $got, want $2"; fail=1; fi; }
[ $flowrv = 1 ] && echo "every piece also on FlowRV ($FR)"
expect chain 1        # policy A, a chain: one order (c b a)
expect cycle 0        # policy A, a cycle: none
expect swap 0         # policy A, two players crossing one border both ways: none
expect swap_b 6       # policy B, the swap: every order
expect cycle_b 90     # policy B, the cycle: 6!/2^3, all six commit orders
expect cycle_b_lost 0 # policy B: no order loses a player
expect planted_lost 630 # planted (release without waiting): 630 of 720 orders lose one
exit $fail
