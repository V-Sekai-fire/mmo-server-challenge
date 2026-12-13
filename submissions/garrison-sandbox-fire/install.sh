#!/usr/bin/env bash
# Submission contract: runs once as root on a clean Ubuntu 24.04 box.
#
# Installs Nix (no daemon: --init none works in CI's container and on the box),
# realises the flake's devshell (flake.nix, pinned by flake.lock: g++ and
# FoundationDB from the binary cache) and writes its environment to
# /opt/garrison/devshell.sh, which build.sh and run.sh source as a normal user.
# Everything slow happens here, outside build.sh's 10-minute limit.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq curl ca-certificates xz-utils git >/dev/null
NIX=/nix/var/nix/profiles/default/bin/nix
if [ ! -x "$NIX" ]; then
	curl --proto '=https' --tlsv1.2 -sSfL https://install.determinate.systems/nix |
		sh -s -- install linux --init none --no-confirm
fi
mkdir -p /opt/garrison
# --profile keeps the devshell's store paths alive (a GC root)
# The two paths cache.nixos.org lacks (FoundationDB 8.0.1 and the devshell)
# come from our Cachix cache instead of being built on the box.
"$NIX" --extra-experimental-features 'nix-command flakes' print-dev-env \
	--option extra-substituters https://v-sekai-fire.cachix.org \
	--option extra-trusted-public-keys v-sekai-fire.cachix.org-1:b2uWQYl8iPUltinfIEu3H699pMnr18QiTRQR8N+br0M= \
	--profile /opt/garrison/devshell-profile "path:$HERE" >/opt/garrison/devshell.sh
chmod -R a+rX /opt/garrison
