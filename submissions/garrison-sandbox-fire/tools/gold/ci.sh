#!/usr/bin/env bash
# The gold check in CI, in two jobs a mode so that each fits CI's 10-minute limit:
#   ci.sh capture <entry-dir> <seed> clean|planted
#       capture the 200-player conformance run (tools/ci/check.sh, the official bot) with tcpdump and cut it into
#       pieces of every 4th tick (each pair's item still carries its whole five-tick window; all ticks take about
#       28 CPU-minutes, past the limit): out/gold/pieces/, out/gold/official-rc (the official check's exit status).
#   ci.sh check <vsrel bin dir> <pieces dir>
#       check every piece with check.sh: out/gold/verdict.txt.
#   ci.sh verdict clean|planted <dir>
#       read the verdict-*.txt in <dir> (with its official-rc). clean: no violation, no incomplete piece and
#       the official check passed. planted (the server hides 1 in 2,000 pairs, --plant-split 2000): no incomplete
#       piece and violations found, or the check cannot see a split brain.
set -euo pipefail
G=$(cd "$(dirname "$0")" && pwd)
cmd=$1; shift
case $cmd in
capture)
	ENTRY=$1 SEED=$2 MODE=$3
	mkdir -p out/gold
	cc -std=c11 -O2 -Wall -o out/gold/decode "$G/decode.c"
	cc -std=c11 -O2 -Wall -o out/gold/items "$G/items.c"
	[ "$MODE" = planted ] && export GARRISON_FLAGS="--plant-split 2000"
	command -v tcpdump >/dev/null || sudo apt-get install -y -qq tcpdump >/dev/null
	sudo tcpdump -Z root -i lo -s 0 -B 262144 -U -w - "udp and portrange 7000-7015" >out/gold/trace.pcap 2>out/gold/tcpdump.log &
	sleep 2
	rc=0
	bash "$G/../ci/check.sh" "$ENTRY" "$SEED" check || rc=$?
	sleep 1
	sudo pkill -INT -f "[t]cpdump -Z root -i lo -s 0 -B 262144 -U -w -" || true
	sleep 2
	tail -3 out/gold/tcpdump.log
	echo "official check exit $rc"
	echo "$rc" >out/gold/official-rc
	out/gold/decode out/gold/trace.pcap 7000 >out/gold/facts.txt
	mkdir -p out/gold/pieces
	out/gold/items out/gold/facts.txt out/gold/pieces 512 4
	rm -f out/gold/trace.pcap out/gold/facts.txt
	echo "gold capture: $(ls out/gold/pieces | wc -l) pieces"
	;;
check)
	B=$1 P=$2
	mkdir -p out/gold
	bash "$G/check.sh" "$B" "$P" | tee out/gold/verdict-0.txt || true
	;;
verdict)
	MODE=$1 V=$2
	pieces=$(cat "$V"/verdict-*.txt | { grep -oE "^gold: [0-9]+ pieces" || true; } | awk '{s += $2} END {print s + 0}')
	bad=$(cat "$V"/verdict-*.txt | { grep -oE "[0-9]+ incomplete" || true; } | awk '{s += $1} END {print s + 0}')
	viol=$(cat "$V"/verdict-*.txt | { grep "^gold: violations" || true; } | awk '{s += $3} END {print s + 0}')
	rc=$(cat "$V/official-rc")
	echo "gold: $pieces pieces, $bad incomplete, $viol violations, official check exit $rc"
	cat "$V"/verdict-*.txt | { grep "^gold: violations" || true; } | awk '{c[$4] += $3} END {for (k in c) print "gold: violations " c[k] " " k}'
	[ "$pieces" -gt 0 ] || { echo "gold: FAIL, no piece was checked"; exit 1; }
	[ "$bad" = 0 ] || { echo "gold: FAIL, pieces incomplete"; exit 1; }
	if [ "$MODE" = clean ]; then
		[ "$viol" = 0 ] || { echo "gold: FAIL"; exit 1; }
		[ "$rc" = 0 ] || { echo "gold: the official check failed"; exit 1; }
		echo "gold: PASS"
	else
		[ "$viol" -gt 0 ] || { echo "gold planted: FAIL, the split brain was not found"; exit 1; }
		echo "gold planted: PASS, the split brain was found"
	fi
	;;
*) echo "usage: ci.sh capture|check|verdict ..." >&2; exit 2 ;;
esac
