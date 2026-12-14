#!/usr/bin/env bash
# irqs.sh up|down: the wire's NIC interrupts on the right cores, irqbalance stopped while it is up. The bots' USB NIC
# (its xHCI's MSI vectors) on the bots' CPUs, so their receive does not run on the server's cores (BPF, 2026-12-13:
# 16% of the bots' queued datagrams inside the server's sendmmsg with the xHCI on CPUs 1,9); the server's NIC on the
# server's CPUs, as on the box. Run as root by garrison-wire-irqs.service.
set -euo pipefail
BOTS_NIC=${BOTS_NIC:-enp2s0f0u2u1} SERVER_NIC=${SERVER_NIC:-enp6s0} BOT_CPUS=${BOT_CPUS:-4-7,12-15} SERVER_CPUS=${SERVER_CPUS:-0-3,8-11}
pin() { # NIC CPUS: every MSI vector of the NIC's PCI device (a USB NIC: its controller's)
	local pci i
	[ -e "/sys/class/net/$1/device" ] || { echo "$1: no such NIC here (still in another namespace?), interrupts left as they are"; return 0; }
	pci=$(readlink -f "/sys/class/net/$1/device" | grep -oE '0000:[0-9a-f]{2}:[0-9a-f]{2}\.[0-9a-f]' | tail -1 || true)
	[ -n "$pci" ] || { echo "$1: no PCI device, interrupts left as they are"; return 0; }
	for i in $(ls "/sys/bus/pci/devices/$pci/msi_irqs"); do
		if [ -e "/proc/irq/$i" ]; then echo "$2" >"/proc/irq/$i/smp_affinity_list"; fi
	done
	echo "$1 on $pci: interrupts $(ls "/sys/bus/pci/devices/$pci/msi_irqs" | tr '\n' ' ')-> CPUs $2"
}
case ${1:-} in
up) systemctl stop irqbalance || true; pin "$BOTS_NIC" "$BOT_CPUS"; pin "$SERVER_NIC" "$SERVER_CPUS" ;;
down) systemctl start irqbalance || true; echo "irqbalance started" ;;
*) echo "usage: irqs.sh up|down" >&2; exit 2 ;;
esac
