#!/usr/bin/env bash
# The geometric scenarios (sc/*.vsrel) on the parametric library (geom.part),
# for a world given as params<dim>.part. A scenario that would outgrow the
# vsrel heap is split into cases by its pick(...) goal: boxes by the first
# axis's [lo, hi], regions by their first cell. Sourced by check.sh.
# width of the first axis, from the template line in params<dim>.part
w_of() { grep -m1 "t == " "$D/params$1.part" | sed -E 's/.*\[\[([^]]*)\].*/\1/' | grep -o "#'u" | wc -l; }
axes_of() { grep -m1 "t == " "$D/params$1.part" | grep -o "\[#'u" | wc -l; }
# every coordinate of width w, as vsrel bit lists, in order
coords() { local w=$1 n i b s
	for ((n = 0; n < (1 << w); n++)); do s=""; for ((i = w - 1; i >= 0; i--)); do b=$(((n >> i) & 1)); s+="${s:+, }#'b$b"; done; echo "[$s]"; done; }
# the pick cases: "all", "box" (first-axis [lo, hi]) or "region" (first cell)
picks() { local kind=$1 dim=$2 w a lo hi
	w=$(w_of "$dim"); a=$(axes_of "$dim")
	case $kind in
	all) echo "relation pick(x):
  x == x" ;;
	box) mapfile -t cs < <(coords "$w")
		for ((lo = 0; lo < ${#cs[@]}; lo++)); do for ((hi = lo; hi < ${#cs[@]}; hi++)); do
			echo "relation pick(x):
  fresh (r):
    x == [[${cs[$lo]}, ${cs[$hi]}], & r]
@@"; done; done ;;
	region) mapfile -t cs < <(coords "$w")
		local pts=("") p c k
		for ((k = 0; k < a; k++)); do local nx=(); for p in "${pts[@]}"; do for c in "${cs[@]}"; do nx+=("${p:+$p, }$c"); done; done; pts=("${nx[@]}"); done
		for p in "${pts[@]}"; do echo "relation pick(x):
  fresh (r):
    x == [[$p], & r]
@@"; done ;;
	esac
}
# geo <dim> <emit part> <extra part or -> <scenario> <pick kind>: the answers over every case
geo() { local dim=$1 em=$2 ex=$3 sc=$4 kind=$5 n=0 i=0 f got
	while IFS= read -r -d '@' blk; do
		[ -z "${blk//[$'\n@']/}" ] && continue
		f="$W/$dim-$em-$ex-$sc-$i"; i=$((i + 1))
		{ cat "$D/geom.part" "$D/params$dim.part" "$D/$em.part"; [ "$ex" != - ] && cat "$D/$ex.part"; printf '%s\n' "${blk#$'\n'}"; cat "$D/sc/$sc.vsrel"; } >"$f.vsrel"
		"$B/vsrel_to_json" "$f.vsrel" "$f.json" && "$B/vkrc" "$f.json" "$f.vkr"
		"$B/vkr_native" "$f.vkr" >"$f.out" 2>&1 || true
		grep -q '^!' "$f.out" && { echo "incomplete (case $i: $(grep -m1 '^!' "$f.out"))"; return; }
		got=$(grep -c '^--$' "$f.out" || true); n=$((n + got))
	done < <(picks "$kind" "$dim"; echo "@")
	echo "$n"
}
