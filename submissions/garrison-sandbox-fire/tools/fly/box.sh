#!/usr/bin/env bash
# Runs on the Fly machines of tools/fly/official.sh (as root, ubuntu:24.04).
#   box.sh prep-server <ref>     the scoring box: install.sh, tune, setup.sh, build.sh
#   box.sh prep-loadgen <ref>    the load generator: tune, official tide-bot, the map
#   box.sh prep-both <ref>       both on one machine (official.sh ONE=1)
#   box.sh serve-start <seed> [cpus]   a fresh run.sh as a normal user (kills the old one), pinned to cpus if given
#   box.sh serve-stop            stop run.sh; prints its peak memory
#   box.sh bot <label> <host> <seed> ramp|hold [count] [cpus]   detached, pinned to cpus if given; /tmp/bot-<label>.*
set -uo pipefail
HARNESS=https://github.com/arjaythedev/mmo-server-challenge
ENTRY=https://github.com/V-Sekai-fire/garrison-sandbox-fire
export DEBIAN_FRONTEND=noninteractive
log() { echo "box: $*"; }
base() {
	apt-get update -qq
	apt-get install -y -qq --no-install-recommends ca-certificates curl wget git gnupg \
		xz-utils python3 iproute2 procps sudo lsb-release util-linux >/dev/null
	git clone -q "$HARNESS" /harness
	bash /harness/ops/tune-linux.sh >/tmp/tune.log 2>&1 || log "tune-linux.sh exit $? (see /tmp/tune.log)"
}
server() {
	git clone -q "$ENTRY" /entry && git -C /entry checkout -q "$1" || { log "FAILED checkout $1"; return 1; }
	useradd -m -s /bin/bash entrant && chown -R entrant: /entry
	t=$(date +%s); (cd /entry && bash ./install.sh) >/tmp/install.log 2>&1 || { log "FAILED install.sh"; tail -20 /tmp/install.log; return 1; }
	log "install.sh $(($(date +%s) - t)) s"
	[ -f /entry/setup.sh ] && { (cd /entry && bash ./setup.sh) >/tmp/setup.log 2>&1 || log "setup.sh failed"; }
	t=$(date +%s); su entrant -c "cd /entry && timeout 600 bash ./build.sh" >/tmp/build.log 2>&1 || { log "FAILED build.sh"; tail -20 /tmp/build.log; return 1; }
	log "build.sh $(($(date +%s) - t)) s; entry $(git -C /entry rev-parse --short HEAD)"
}
loadgen() {
	apt-get install -y -qq --no-install-recommends build-essential pkg-config >/dev/null
	curl -sSf https://sh.rustup.rs | sh -s -- -y -q --profile minimal >/dev/null
	(cd /harness && "$HOME/.cargo/bin/cargo" build -q --release -p tide-bot) || { log "FAILED tide-bot"; return 1; }
	[ -d /entry ] || { git clone -q "$ENTRY" /entry && git -C /entry checkout -q "$1"; }
	log "tide-bot built; harness $(git -C /harness rev-parse --short HEAD)"
}
case "$1" in
prep-server) base; server "$2" || exit 1; touch /tmp/ready ;;
prep-loadgen) base; loadgen "$2" || exit 1; touch /tmp/ready ;;
prep-both) base; server "$2" || exit 1; loadgen "$2" || exit 1; touch /tmp/ready ;;
serve-start)
	pkill -u entrant || true; sleep 2; pkill -9 -u entrant || true
	rm -rf /tmp/peak_kb; n=$(ls /tmp/server-*.log 2>/dev/null | wc -l)
	pin=(); [ -n "${3:-}" ] && pin=(taskset -c "$3")
	flags=$(cat /tmp/garrison-flags 2>/dev/null) # official.sh FLAGS: server flags for a spike, passed as run.sh's GARRISON_FLAGS
	setsid "${pin[@]}" su entrant -c "cd /entry && HOTSPOT_SEED=$2 PORT=7000 GARRISON_FLAGS=\"$flags\" exec bash ./run.sh" >/tmp/server-$n.log 2>&1 </dev/null &
	setsid bash -c 'while sleep 2; do kb=$(ps -u entrant -o rss= | awk "{s+=\$1} END {print s+0}"); [ "$kb" -gt "$(cat /tmp/peak_kb 2>/dev/null || echo 0)" ] && echo $kb >/tmp/peak_kb; done' >/dev/null 2>&1 </dev/null &
	for _ in $(seq 1 30); do ss -uln | grep -q ':7000 ' && { log "BOX_RUN_BOUND run.sh bound (log /tmp/server-$n.log)"; exit 0; }; sleep 1; done
	log "FAILED run.sh did not bind in 30 s"; tail -20 /tmp/server-$n.log; exit 1 ;;
serve-stop)
	pkill -u entrant || true; sleep 2; pkill -9 -u entrant || true; pkill -f "[p]eak_kb" || true
	log "peak memory $(awk '{printf "%.2f GB", $1/1048576}' /tmp/peak_kb 2>/dev/null) (official box: 16 GB)" ;;
bot)
	L=$2 H=$3 S=$4 M=$5 N=${6:-0}
	B=(/harness/target/release/tide-bot --host "[$H]" --port 7000 --seed "$S" --transport udp --terrain /entry/terrain.txt)
	[ "$M" = ramp ] && A=(--mode ramp --start 1000 --step 1000 --step-secs 60 --window 45 --max 9500) # just past our current design's 9,000 / 9,500 edge || A=(--mode hold --count "$N" --secs 300)
	[ -n "${7:-}" ] && B=(taskset -c "$7" "${B[@]}")
	setsid bash -c 'ulimit -n 1000000; "$@" >/tmp/bot-'"$L"'.log 2>&1; echo $? >/tmp/bot-'"$L"'.rc' _ "${B[@]}" "${A[@]}" </dev/null >/dev/null 2>&1 &
	log "bot $L started" ;;
esac
