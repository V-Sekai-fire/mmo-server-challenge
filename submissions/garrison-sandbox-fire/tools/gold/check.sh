#!/usr/bin/env bash
# The gold check of a captured run: every piece of items through gold.vsrel's
# gold_feed on the native vsrel runtime; prints each kind of violation and exits
# 1 if there is any, or if a piece gave no answer or ran out of heap.
# Usage: check.sh <vsrel build dir> <pieces dir> [jobs]
set -u
B=$1 P=$2 J=${3:-$(nproc)}
D=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d)
export B D W
piece() {
	n=$(basename "$1" .tree)
	{ cat "$D/gold.vsrel"; printf '\nrun 1 (q):\n  gold_feed(%s, q)\n' "$(cat "$1")"; } >"$W/$n.vsrel"
	"$B/vsrel_to_json" "$W/$n.vsrel" "$W/$n.json" && "$B/vkrc" "$W/$n.json" "$W/$n.vkr" &&
		"$B/vkr_native" "$W/$n.vkr" >"$W/$n.out" 2>&1
	if grep -q '^!' "$W/$n.out" || ! grep -q '^--$' "$W/$n.out"; then echo "INCOMPLETE $n"; fi
	grep -o -E "\((near_missed|far_missed|beyond|inexact) [0-9]+ [0-9]+ [0-9]+\)" "$W/$n.out" || true
	rm -f "$W/$n".*
}
export -f piece
ls "$P"/*.tree | xargs -P "$J" -I{} bash -c 'piece {}' >"$W/all.txt"
pieces=$(ls "$P"/*.tree | wc -l)
bad=$(grep -c '^INCOMPLETE' "$W/all.txt")
echo "gold: $pieces pieces, $bad incomplete"
grep -v '^INCOMPLETE' "$W/all.txt" | awk '{print $1}' | tr -d "(" | sort | uniq -c | sed 's/^/gold: violations /'
n=$(grep -c -v '^INCOMPLETE' "$W/all.txt")
[ -n "${GOLD_KEEP:-}" ] && cp "$W/all.txt" "$GOLD_KEEP"
rm -rf "$W"
[ "$bad" = 0 ] && [ "$n" = 0 ]
