#!/usr/bin/env bash
# Per-entry sysctl settings, applied as root after ops/tune-linux.sh (sysctl only, as the rules allow).
# tune-linux caps socket buffers at 16 MB; the server asks for 32 MB a socket (server/src/udp.cpp), so the caps
# go to 128 MB. The NIC's receive budget per softirq grows, and UDP may use more memory. The same settings the
# leaders use (DOORBUSTER, Ghost Town). -e: a key this kernel lacks is skipped, not an error.
set -euo pipefail
sysctl -e -w \
	net.core.rmem_max=134217728 \
	net.core.wmem_max=134217728 \
	net.core.rmem_default=16777216 \
	net.core.wmem_default=16777216 \
	net.core.optmem_max=262144 \
	net.core.netdev_max_backlog=250000 \
	net.core.netdev_budget=1200 \
	net.core.netdev_budget_usecs=8000 \
	net.core.dev_weight=128 \
	net.core.dev_weight_tx_bias=2 \
	net.core.netdev_tstamp_prequeue=0 \
	net.ipv4.udp_mem="524288 1048576 2097152" \
	>/dev/null
