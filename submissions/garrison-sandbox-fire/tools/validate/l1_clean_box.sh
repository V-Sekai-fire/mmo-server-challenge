#!/usr/bin/env bash
# L1: FDB 8.0.1 on a clean ubuntu:24.04 (CHANGELOG.md, round 1). Prints PASS or FAIL for the real and planted lanes.
here=$(cd "$(dirname "$0")" && pwd)
lane() {
	local name=$1 env=$2
	local out
	out=$(podman run --rm -v "$here:/v:ro,z" $env docker.io/library/ubuntu:24.04 bash -c '
		set -e
		bash /v/install_fdb.sh
		t0=$(date +%s)
		until fdbcli --exec "status minimal" --timeout 5 2>/dev/null | grep -q "The database is available"; do
			[ $(( $(date +%s) - t0 )) -ge 120 ] && { echo "not available after 120 s"; exit 1; }
			sleep 2
		done
		echo "available after $(( $(date +%s) - t0 )) s; $(fdbserver --version | head -1)"
	' 2>&1)
	echo "$name: exit $? :: $(echo "$out" | tail -2 | tr '\n' ' ')"
}
lane real ""
lane planted "-e FDB_BASE=https://github.com/apple/foundationdb/releases/download/0.0.0-missing"
