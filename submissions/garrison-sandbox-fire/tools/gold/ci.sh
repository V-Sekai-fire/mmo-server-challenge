#!/usr/bin/env bash
# The gold check in CI: capture the 200-player conformance run (tools/ci/check.sh,
# the official bot) with tcpdump, then check every pair on every tick.
# Usage: ci.sh <entry-dir> <vsrel build dir> <seed> clean|planted
#   clean:   the run must have no violation.
#   planted: the server hides 1 in 2,000 pairs (--plant-split 2000); the check
#            must find violations, or it cannot see a split brain.
set -euo pipefail
ENTRY=$1 B=$2 SEED=$3 MODE=$4
G=$(cd "$(dirname "$0")" && pwd)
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
out/gold/decode out/gold/trace.pcap 7000 >out/gold/facts.txt
mkdir -p out/gold/pieces
out/gold/items out/gold/facts.txt out/gold/pieces 512
rm -f out/gold/trace.pcap
g=0
bash "$G/check.sh" "$B" out/gold/pieces | tee out/gold/verdict.txt || g=$?
rm -rf out/gold/pieces out/gold/facts.txt
if [ "$MODE" = clean ]; then
	[ "$g" = 0 ] || { echo "gold: FAIL"; exit 1; }
	[ "$rc" = 0 ] || { echo "gold: the official check failed"; exit 1; }
	echo "gold: PASS"
else
	grep -q "incomplete" out/gold/verdict.txt && ! grep -q " 0 incomplete" out/gold/verdict.txt && { echo "gold planted: pieces incomplete"; exit 1; }
	grep -q "^gold: violations" out/gold/verdict.txt || { echo "gold planted: FAIL, the split brain was not found"; exit 1; }
	echo "gold planted: PASS, the split brain was found"
fi
