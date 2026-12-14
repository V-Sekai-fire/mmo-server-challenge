#!/usr/bin/env bash
# Study where the server's CPU goes, splitting the time inside sendmmsg into the real send, the bots' receive (a
# loopback artifact: the box's bots are on a second machine) and the desk's firewall (the box loads no conntrack).
# A level reads the real buckets, not the raw total, so the desk's +36% does not flatter or hide a change.
#   sendmmsg_split.sh [seconds]   (needs sudo bpftrace; the server must be running as garrison-server)
set -uo pipefail
S=${1:-20} O=$(mktemp -d)
sudo bpftrace -q -e "
kprobe:__sys_sendmmsg { @insend[tid] = 1; }
kretprobe:__sys_sendmmsg { delete(@insend[tid]); }
profile:hz:299 /comm == \"garrison-server\" || strncmp(comm, \"tick-\", 5) == 0/ {
  @srv = count();
  if (@insend[tid]) { @ks[kstack(perf)] = count(); @insendn = count(); }
  else { @uf[ustack(perf, 1)] = count(); } }
interval:s:$S { clear(@insend); exit(); }" >"$O/raw.txt" 2>&1
python3 - "$O/raw.txt" <<'PY'
import re,sys
s=open(sys.argv[1]).read()
g=lambda k: int(re.search(rf'@{k}: (\d+)',s).group(1)) if re.search(rf'@{k}: (\d+)',s) else 0
srv,ins=g('srv'),g('insendn')
print(f"server samples {srv}; inside sendmmsg {ins} ({100*ins/srv:.0f}%); tick's own work {srv-ins} ({100*(srv-ins)/srv:.0f}%)")
fw=('nf_hook_slow','nft_do_chain','nf_conntrack','nf_ct_','__nf_conntrack','ipv4_conntrack','nf_nat')
rx=('net_rx_action','process_backlog','__netif_receive','ip_rcv','ip_local_deliver','__udp4_lib_rcv','udp_queue_rcv','__udp_enqueue','sock_def_readable','__wake_up')
b={'firewall (desk only)':0,'bots receive (loopback only)':0,'real send':0}
for st,n in re.findall(r'@ks\[\n(.*?)\]: (\d+)',s,re.S):
    fns=[l.split()[1].split('+')[0] for l in st.strip().splitlines() if len(l.split())>1]
    k='firewall (desk only)' if any(f.startswith(fw) for f in fns) else 'bots receive (loopback only)' if any(f.startswith(rx) for f in fns) else 'real send'
    b[k]+=int(n)
for k,v in b.items(): print(f"  sendmmsg: {k:30s} {100*v/srv:5.1f}%")
real=srv-b['firewall (desk only)']-b['bots receive (loopback only)']
print(f"server without the desk artifacts: {100*real/srv:.0f}% of measured")
uf={}
for st,n in re.findall(r'@uf\[\n(.*?)\]: (\d+)',s,re.S):
    leaf=re.sub(r'\+0x[0-9a-f]+.*','',st.strip().splitlines()[0].strip()); leaf=re.sub(r'^[0-9a-f]+ ','',leaf)
    uf[leaf]=uf.get(leaf,0)+int(n)
print("the tick's own work, hot leaves:")
for k,v in sorted(uf.items(),key=lambda x:-x[1])[:10]: print(f"  {100*v/srv:5.1f}%  {k[:80]}")
PY
rm -rf "$O"
