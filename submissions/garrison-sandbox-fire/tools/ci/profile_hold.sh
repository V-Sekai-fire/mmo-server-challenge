#!/usr/bin/env bash
# The BPF profile on a desk, as CI's ramp takes it (tools/ci/profile.sh), at a fixed hold:
#   profile_hold.sh <entry> <out dir> <players>
# Builds the clean box (tools/ci/box.sh), holds <players> (check.sh probe) and samples the server with bpftrace,
# then summarises (profile_summary.py). Like a c6in.2xlarge, run.sh gets 4 cores, 8 threads (BOX_CPUS, default
# 0-3,8-11: podman exec passes its affinity on, so run.sh pins its fdbservers and tick threads inside that set);
# the bots run on the rest (BOT_CPUS). Run it with a high open-file limit (each bot player is a socket), e.g.
#   systemd-run --property=LimitNOFILE=1000000 ... ; needs rootless podman and passwordless sudo for bpftrace.
set -u
E=$(cd "$1" && pwd) O=$2 N=$3
BOX_CPUS=${BOX_CPUS:-0-3,8-11} BOT_CPUS=${BOT_CPUS:-4-7,12-15}
mkdir -p "$O" && cd "$O" || exit 1
[ -x bot/tide-bot ] || { echo "put upstream's tide-bot in $O/bot/" >&2; exit 1; }
podman rm -f box >/dev/null 2>&1
DOCKER=podman bash "$E/tools/ci/box.sh" "$E" >box.log 2>&1 || { echo "box failed (box.log)" >&2; exit 1; }
W=$(mktemp -d)
trap 'rm -rf "$W"; podman rm -f box >/dev/null 2>&1' EXIT
printf '#!/usr/bin/env bash\nexec taskset -c %s podman "$@"\n' "$BOX_CPUS" >"$W/podman-box" && chmod +x "$W/podman-box"
DOCKER=$W/podman-box PROFILE=true PROBE_N=$N PROBE_STEP_SECS=20 taskset -c "$BOT_CPUS" \
	bash "$E/tools/ci/check.sh" "$E" 42 probe >probe.log 2>&1
python3 "$E/tools/ci/profile_summary.py" out/profile | tee summary.txt
