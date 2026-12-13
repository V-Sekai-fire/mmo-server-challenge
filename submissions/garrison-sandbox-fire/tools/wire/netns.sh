#!/usr/bin/env bash
# netns.sh up|down: tick level 1's wire (docs/tick-frontier.md). Moves one USB NIC into the network namespace
# gbots with a fixed address, so bots inside it reach the server's address through the cable and the router's switch,
# not the kernel's local delivery. Run as root by garrison-wire-netns.service. NIC, ADDR: from the unit.
set -euo pipefail
NIC=${NIC:?} ADDR=${ADDR:?} NS=${NS:-gbots}
case ${1:-} in
up)
	ip netns list | grep -qw "$NS" && { echo "$NS already up"; exit 0; }
	nmcli dev set "$NIC" managed no 2>/dev/null || true
	ip netns add "$NS"
	ip link set "$NIC" netns "$NS"
	ip netns exec "$NS" ip link set lo up
	ip netns exec "$NS" ip link set "$NIC" up
	ip netns exec "$NS" ip addr add "$ADDR" dev "$NIC"
	for i in $(seq 1 20); do [ "$(ip netns exec "$NS" cat /sys/class/net/"$NIC"/operstate)" = up ] && break; sleep 0.5; done
	echo "$NS: $NIC $ADDR $(ip netns exec "$NS" cat /sys/class/net/"$NIC"/speed) Mbit/s $(ip netns exec "$NS" cat /sys/class/net/"$NIC"/operstate)" ;;
down)
	ip netns list | grep -qw "$NS" && ip netns del "$NS" # the NIC returns to the host namespace
	for i in $(seq 1 20); do [ -e /sys/class/net/"$NIC" ] && break; sleep 0.5; done
	nmcli dev set "$NIC" managed yes 2>/dev/null || true
	echo "$NS down; $NIC back with NetworkManager" ;;
*) echo "usage: netns.sh up|down" >&2; exit 2 ;;
esac
