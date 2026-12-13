#!/usr/bin/env bash
# The FoundationDB step of install.sh: Apple's official 8.0.1 packages from the GitHub release, as root, no prompt.
# FDB_BASE overrides the release URL (the planted lane points it at a release that does not exist).
set -euo pipefail
v=8.0.1
base=${FDB_BASE:-https://github.com/apple/foundationdb/releases/download/$v}
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq curl ca-certificates >/dev/null
d=$(mktemp -d)
curl -fsSL -o "$d/clients.deb" "$base/foundationdb-clients_${v}-1_amd64.deb"
curl -fsSL -o "$d/server.deb" "$base/foundationdb-server_${v}-1_amd64.deb"
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq "$d/clients.deb" "$d/server.deb" >/dev/null
# On the box systemd starts the service the package installs; a container has no systemd, so start fdbmonitor.
if ! pidof fdbmonitor >/dev/null; then
	/usr/lib/foundationdb/fdbmonitor --daemonize
fi
