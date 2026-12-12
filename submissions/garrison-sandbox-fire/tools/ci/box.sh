#!/usr/bin/env bash
# A clean ubuntu:24.04 box with host networking, as upstream's CI builds it:
# stock Ubuntu Server packages only, install.sh as root, build.sh as a normal
# user under the 10-minute limit. Usage: box.sh <entry-dir>
set -euo pipefail
DOCKER=${DOCKER:-docker} # DOCKER=podman on a desk without docker
ENTRY=$1
USERNS=() LABEL=
# rootless podman (a Fedora desk): the entrant owns the mounted entry, and SELinux lets the box read it
[ "$DOCKER" = podman ] && USERNS=(--userns=keep-id) LABEL=:z
"$DOCKER" run -d --name box "${USERNS[@]}" --network host --ulimit nofile=1000000:1000000 \
	-v "$ENTRY:/entry$LABEL" ubuntu:24.04 sleep infinity
"$DOCKER" exec -u 0 box bash -c 'export DEBIAN_FRONTEND=noninteractive; apt-get update -qq && apt-get install -y -qq --no-install-recommends ca-certificates curl wget git gnupg xz-utils python3 iproute2 procps sudo lsb-release >/dev/null'
"$DOCKER" exec -u 0 box useradd -m -o -u "$(id -u)" -s /bin/bash entrant
t0=$(date +%s)
"$DOCKER" exec -u 0 -w /entry -e DEBIAN_FRONTEND=noninteractive box bash ./install.sh
echo "install.sh: $(( $(date +%s) - t0 )) s"
t0=$(date +%s)
"$DOCKER" exec -u entrant -e HOME=/home/entrant -w /entry box timeout 600 bash ./build.sh
echo "build.sh: $(( $(date +%s) - t0 )) s"
test -f "$ENTRY/web/index.html"
