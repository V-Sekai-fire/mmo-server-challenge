#!/usr/bin/env python3
"""Summarise tools/ci/profile.sh windows: per window, the server's busiest
user frames (kernel frames named for samples inside system calls) and its
threads. Usage: profile_summary.py <dir> [top]"""
import pathlib
import re
import sys

d = pathlib.Path(sys.argv[1])
top = int(sys.argv[2]) if len(sys.argv) > 2 else 12
for f in sorted(d.glob("w*.txt")):
    t = f.read_text(errors="replace")
    agg, tot = {}, 0
    for body, c in re.findall(r"@top\[(.*?)\]: (\d+)", t, flags=re.S):
        lines = [l.strip() for l in body.split("\n") if l.strip() and l.strip() != ","]
        if not lines:
            continue
        user = re.sub(r"^[0-9a-f]+ ", "", lines[0])
        user = re.sub(r"\+\d+", "", user)
        user = re.sub(r"\(.*?\)\s*$", "", user).strip()
        if "[unknown]" in lines[0] or re.match(r"^0x[0-9a-f]+", user):
            k = re.sub(r"\+\d+", "", lines[1]) if len(lines) > 1 else "?"
            user = f"[syscall] {k}"
        agg[user] = agg.get(user, 0) + int(c)
        tot += int(c)
    th = sorted(((n, int(c)) for n, c in re.findall(r"@thread\[(.*?)\]: (\d+)", t)), key=lambda x: -x[1])
    print(f"## {f.stem}: {tot} samples (~{tot / 15 / 199:.2f} CPUs busy)")
    for k, v in sorted(agg.items(), key=lambda x: -x[1])[:top]:
        print(f"  {100 * v / max(tot, 1):5.1f}%  {k[:100]}")
    print("  threads:", ", ".join(f"{n} {c}" for n, c in th[:10]))
