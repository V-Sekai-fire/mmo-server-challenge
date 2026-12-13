#!/usr/bin/env bash
# Export client/ (Godot 4.8, from the devshell) into the given directory as a
# single-threaded web build. Everything pinned comes from the devshell: the web
# template (GODOT_WEB_TEMPLATE) and godot-vrm (GODOT_VRM, its addons and, for
# the spike, its CC BY sample "Low-Poly Godette" by SirRichard94). They are
# copied into a scratch copy of client/, so none is committed here.
# Usage: export.sh <out-dir> [main scene, default the project's]
set -euo pipefail
OUT=$(mkdir -p "$1" && cd "$1" && pwd)
HERE="$(cd "$(dirname "$0")" && pwd)"
: "${GODOT_WEB_TEMPLATE:?run inside the devshell}" "${GODOT_VRM:?run inside the devshell}" "${GODETTE_VRM:?run inside the devshell}"
W=$(mktemp -d)
trap 'chmod -R u+w "$W" 2>/dev/null; rm -rf "$W"' EXIT
mkdir -p "$W/data/godot/export_templates/4.8.stable" "$W/client/addons" "$W/client/assets"
cp --no-preserve=mode "$GODOT_WEB_TEMPLATE" "$W/data/godot/export_templates/4.8.stable/web_nothreads_release.zip"
cp -r "$HERE/../../client/." "$W/client/"
rm -rf "$W/client/.godot"
cp -r --no-preserve=mode "$GODOT_VRM/addons/vrm" "$GODOT_VRM/addons/Godot-MToon-Shader" "$W/client/addons/"
cp --no-preserve=mode "$GODETTE_VRM" "$W/client/assets/godette.vrm"
chmod -R u+w "$W/client"
cd "$W/client"
if [ -n "${2:-}" ]; then sed -i "s|^run/main_scene=.*|run/main_scene=\"$2\"|" project.godot; fi
XDG_DATA_HOME="$W/data" godot --headless --import >"$W/import.log" 2>&1 || true
grep -i -E "error" "$W/import.log" | head -5 || true
XDG_DATA_HOME="$W/data" godot --headless --export-release Web "$OUT/index.html"
