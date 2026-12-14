#!/usr/bin/env bash
# netns.sh up|down: tick level 1's wire (docs/tick-frontier.md). Moves one USB NIC into the network namespace
# gbots with a fixed address, so bots inside it reach the server's address through the cable and the router's switch,
# not the kernel's local delivery. Run as root by garrison-wire-netns.service. NIC, ADDR: from the unit.
set -euo pipefail
NIC=${NIC:?} ADDR=${ADDR:?} NS=${NS:-gbots} BOT_CPUS=${BOT_CPUS:-4-7,12-15}
# The NIC's controller interrupts (a USB NIC: its xHCI's MSI vectors; a PCI NIC: its own) go to the bots' CPUs,
# with irqbalance stopped while the wire is up: on the server's cores, the bots' receive ran inside the server's
# sendmmsg after all (BPF, 2026-12-13: 16% of queued datagrams on the wire with xHCI IRQ 40 on CPUs 1,9).
pin_irqs() {
	local pci; pci=$(readlink -f "/sys/class/net/$NIC/device" | grep -oE '0000:[0-9a-f]{2}:[0-9a-f]{2}\.[0-9a-f]' | tail -1)
	[ -n "$pci" ] || { echo "no PCI device for $NIC; interrupts left as they are"; return; }
	systemctl stop irqbalance 2>/dev/null || true
	for i in $(ls "/sys/bus/pci/devices/$pci/msi_irqs" 2>/dev/null); do if [ -e "/proc/irq/$i" ]; then echo "$BOT_CPUS" >"/proc/irq/$i/smp_affinity_list"; fi; done # unused vectors have none
	echo "$NIC on $pci: interrupts $(ls "/sys/bus/pci/devices/$pci/msi_irqs" | tr '\n' ' ')-> CPUs $BOT_CPUS (irqbalance stopped)"
}
case ${1:-} in
up)
	ip netns list | grep -qw "$NS" && { echo "$NS already up"; exit 0; }
	pin_irqs # before the move: in the namespace the NIC's sysfs path is not the host's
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
	systemctl start irqbalance 2>/dev/null || true # it spreads the interrupts again
	echo "$NS down; $NIC back with NetworkManager" ;;
*) echo "usage: netns.sh up|down" >&2; exit 2 ;;
esac
