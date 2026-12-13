#!/usr/bin/env python3
"""Sparklines of utilization per CPU across the 50 ms tick, from the timeline bpftrace (@all/@srv/@oth[cpu, ms]).
Usage: spark.py <timeline.txt> [label]"""
import re, sys, collections
t = open(sys.argv[1], errors="replace").read(); label = sys.argv[2] if len(sys.argv) > 2 else ""
def grab(name):
    m = collections.defaultdict(int)
    for c, b, n in re.findall(r"@%s\[(\d+), (\d+)\]: (\d+)" % name, t): m[(int(c), int(b))] = int(n)
    return m
al, sv, ot = grab("all"), grab("srv"), grab("oth")
ticks = re.search(r"@ticks: (\d+)", t)
BARS = "·▁▂▃▄▅▆▇█"  # · idle (under 1/16), then 1/8 steps to full
def spark(vals): return "".join("·" if v < 1 / 16 else BARS[max(1, min(8, round(v * 8)))] for v in vals)
cpus = sorted({c for c, _ in al})
print(f"{label}  ({ticks.group(1) if ticks else '?'} ticks; one cell = 1 ms of the 50 ms tick, from tick start)")
print(f"{'cpu':>4} {'core':>4}  " + "".join(f"{b:<10}" for b in range(0, 50, 10)) + "  busy  idle  peak   (ms since tick start; · idle, ▁ to █ busy; each CPU 0 to 100%)")
srv_rows = []
for c in cpus:
    a = [al[(c, b)] or 1 for b in range(50)]
    s = [sv[(c, b)] / a[b] for b in range(50)]
    o = [ot[(c, b)] / a[b] for b in range(50)]
    server_cpu = sum(sv[(c, b)] for b in range(50)) > 0.02 * sum(a)
    vals = s if server_cpu else [x + y for x, y in zip(s, o)]
    if server_cpu: srv_rows.append(s)
    use = sum(vals) / 50
    role = "UNUSED" if use < 0.01 else ("server" if server_cpu else "bots/other")
    print(f"{c:>4} {c % 8:>4}  {spark(vals)}  {100 * use:3.0f}%  {100 - 100 * use:3.0f}%  {100 * max(vals):3.0f}%  {role}")
if srv_rows:
    agg = [sum(r[b] for r in srv_rows) / len(srv_rows) for b in range(50)]
