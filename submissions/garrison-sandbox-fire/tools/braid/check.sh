#!/usr/bin/env bash
# The braid's commit order, checked with vsrel (V-Sekai-fire/hidama-logic-language).
# Usage: check.sh <dir>, where build.sh <dir> built vsrel_to_json, vkrc and vkr_native.
set -eu
B=$1; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
# A search that ran out of heap stops with "!memory": its count is not an answer.
count() {
	"$B/vsrel_to_json" "$D/$1.vsrel" "$W/$1.json" && "$B/vkrc" "$W/$1.json" "$W/$1.vkr"
	"$B/vkr_native" "$W/$1.vkr" > "$W/$1.out" 2>&1 || true
	if grep -q '^!' "$W/$1.out"; then echo "incomplete ($(grep '^!' "$W/$1.out"))"; else grep -c '^--$' "$W/$1.out" || true; fi
}
fail=0
expect() { local got; got=$(count "$1"); if [ "$got" = "$2" ]; then echo "ok   $1: $got"; else echo "FAIL $1: $got, want $2"; fail=1; fi; }
expect chain 1        # policy A, a chain: one order (c b a)
expect cycle 0        # policy A, a cycle: none
expect swap 0         # policy A, two players crossing one border both ways: none
expect swap_b 6       # policy B, the swap: every order
expect cycle_b 90     # policy B, the cycle: 6!/2^3, all six commit orders
expect cycle_b_lost 0 # policy B: no order loses a player
expect planted_lost 630 # planted (release without waiting): 630 of 720 orders lose one
exit $fail
