#!/usr/bin/env bash
# The phased far-band scan, checked with vsrel against the visibility rules
# (docs/CORE.md): every run of one viewer and one other player over 6 ticks, in
# 32 cases (phase, band at tick 0, visible before it). Answers are runs that
# break a rule. Usage: check.sh <dir>, where <dir> holds vsrel_to_json, vkrc and
# vkr_native (nix build .#vsrel: its bin/).
set -eu
B=$1; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
DUES=("[#'y, #'n, #'n, #'n, #'y, #'n]" "[#'n, #'n, #'n, #'y, #'n, #'n]" "[#'n, #'n, #'y, #'n, #'n, #'n]" "[#'n, #'y, #'n, #'n, #'n, #'y]")
# total <step part>: the answers over every case, or "incomplete" if a case ran out of heap
total() {
	local n=0 c=0
	for p in 0 1 2 3; do for s in n f k o; do for v in in out; do
		f="$W/$1-$p$s$v"
		{ cat "$D/$1.part"; sed -e "s/@DUES@/${DUES[$p]}/" -e "s/@START@/#'$s/" -e "s/@VIS0@/#'$v/" "$D/common.part"; } >"$f.vsrel"
		"$B/vsrel_to_json" "$f.vsrel" "$f.json" && "$B/vkrc" "$f.json" "$f.vkr"
		"$B/vkr_native" "$f.vkr" >"$f.out" 2>&1 || true
		grep -q '^!' "$f.out" && { echo "incomplete ($p$s$v: $(grep -m1 '^!' "$f.out"))"; return; }
		n=$((n + $(grep -c '^--$' "$f.out" || true))); c=$((c + 1))
	done; done; done
	echo "$n"
}
fail=0
expect() { local got; got=$(total "$1"); if [ "$got" = "$2" ]; then echo "ok   $1: $got"; else echo "FAIL $1: $got, want $2"; fail=1; fi; }
caught() { local got; got=$(total "$1"); if [[ "$got" =~ ^[0-9]+$ ]] && [ "$got" -gt 0 ]; then echo "ok   $1: $got (caught)"; else echo "FAIL $1: $got, want > 0"; fail=1; fi; }
expect step_full 0   # control: today's full scan breaks no rule
expect step_phased 0 # the phased scan breaks no rule
# planted lanes, one a rule: each must be caught
caught step_planted_near       # within 50, not sent every tick
caught step_planted_send_beyond # a position beyond 155
caught step_planted_quiet      # a visible far player not sent at 5 Hz
caught step_planted_no_enter   # within 150, never entering
caught step_planted_no_leave   # beyond 155, never leaving
one() { "$B/vsrel_to_json" "$D/$1.vsrel" "$W/$1.json" && "$B/vkrc" "$W/$1.json" "$W/$1.vkr"
	"$B/vkr_native" "$W/$1.vkr" >"$W/$1.out" 2>&1 || true
	if grep -q '^!' "$W/$1.out"; then echo incomplete; else grep -c '^--$' "$W/$1.out" || true; fi; }
fixed() { local got; got=$(one "$1"); if [ "$got" = "$2" ]; then echo "ok   $1: $got"; else echo "FAIL $1: $got, want $2"; fail=1; fi; }
# Move and view across two sub-sims: orders, and views at the wrong tick.
fixed order_barrier 8          # a barrier between moving and viewing: 8 orders
fixed order_barrier_wrong 0    # none reads a neighbour at the wrong tick
fixed order_ahead 20           # planted: sub-sims run ahead: 20 orders
fixed order_ahead_wrong 12     # 12 of them read a neighbour at the wrong tick
# The geometric scenarios on the parametric library (geom.part): the world is a
# template (params2d.part: 4x4 cells, 4 sub-sims; params3d.part: 4x4x4, 8 sub-sims).
source "$D/geocheck.sh"
# gexp <label> <want> <dim> <emit> <extra|-> <scenario> <pick kind>
gexp() { local got; got=$(geo "$3" "$4" "$5" "$6" "$7"); if [ "$got" = "$2" ]; then echo "ok   $1: $got"; else echo "FAIL $1: $got, want $2"; fail=1; fi; }
gcaught() { local got; got=$(geo "$2" "$3" "$4" "$5" "$6"); if [[ "$got" =~ ^[0-9]+$ ]] && [ "$got" -gt 0 ]; then echo "ok   $1: $got (caught)"; else echo "FAIL $1: $got, want > 0"; fail=1; fi; }
geom_suite() { local d=$1 area regions ring
	area=$(geo "$d" emit - box_area box); regions=$(geo "$d" emit - regions region); ring=$(geo "$d" emit ring ring_area region)
	echo "     $d: box areas $area, regions $regions, ring cells $ring (controls)"
	gexp "$d box_covered (= the areas)" "$area" "$d" emit - box_covered box
	gexp "$d box_extra" 0 "$d" emit - box_extra box
	gcaught "$d box_extra planted (partial nodes whole)" "$d" emit_planted - box_extra box
	gexp "$d halo_missed" 0 "$d" emit - halo_missed region
	gcaught "$d halo_missed planted (box not grown)" "$d" emit - halo_planted_missed region
	gexp "$d ring_covered (= ring cells)" "$ring" "$d" emit ring ring_covered region
	gexp "$d ring_extra_inner" 0 "$d" emit ring ring_extra_inner region
	gcaught "$d ring_extra_inner planted (inner ignored)" "$d" emit ring_planted ring_extra_inner region
	gexp "$d ring_extra_outer" 0 "$d" emit ring ring_extra_outer region
	[ "$2" = all ] && { gexp "$d ring_far_missed" 0 "$d" emit ring ring_far_missed region
		gcaught "$d ring_far_missed planted (outer grown by 1)" "$d" emit ring ring_planted_far_missed region; }
	true
}
# 2D: the controls and the boundaries are fixed numbers, derived by hand
gexp "2d box areas" 400 2d emit - box_area box             # 20 x 20
gexp "2d regions" 136 2d emit - regions region             # 16 * 17 / 2
gexp "2d adjacent" 100 2d emit - adjacent all              # 10 x 10 (a cell with itself included)
gexp "2d boundary_rows" 60 2d emit - boundary_rows all     # row-major strips (the server today)
gexp "2d boundary_morton" 36 2d emit - boundary_morton all # Morton quadrants
geom_suite 2d all
# 3D: the same files, only the template changes
gexp "3d box areas" 8000 3d emit - box_area box            # 20 ^ 3
gexp "3d regions" 2080 3d emit - regions region            # 64 * 65 / 2
gexp "3d adjacent" 1000 3d emit - adjacent all             # 10 ^ 3
gexp "3d boundary_rows" 680 3d emit - boundary_rows all
gexp "3d boundary_morton" 488 3d emit - boundary_morton all
geom_suite 3d no-far # the radius-2 rule outgrows the heap in 3D; 2D checks it
exit $fail
