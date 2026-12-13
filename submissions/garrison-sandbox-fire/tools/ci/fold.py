#!/usr/bin/env python3
"""Fold the full stacks of tools/ci/profile.sh windows into the collapsed format
of FlameGraph's flamegraph.pl: one line a stack, root first, frames joined by
';', then the sample count. The root frame is the thread's name, so the tick
thread's serial work (Amdahl's limit) stands apart from the pool's parallel
work; kernel frames come after the user frames, marked _[k]. Usage: fold.py <profile dir> [min players online] > stacks.folded"""
import pathlib
import re
import sys

d = pathlib.Path(sys.argv[1])
floor = int(sys.argv[2]) if len(sys.argv) > 2 else 0


def frame(line):
    line = re.sub(r"^\s*(0x)?[0-9a-f]+\s+", "", line.strip())  # the address
    line = re.sub(r"\s*\([^()]*\)\s*$", "", line)  # the module
    line = re.sub(r"\+\d+$", "", line)  # the offset
    return (line or "[unknown]").replace(";", ":")


folded = {}
for f in sorted(d.glob("w*.txt")):
    m = re.search(r"online(\d+)", f.stem)
    if m and int(m.group(1)) < floor:
        continue
    for body, c in re.findall(r"@stack\[(.*?)\]: (\d+)", f.read_text(errors="replace"), flags=re.S):
        # the key is the user stack, a comma line, then the kernel stack; each leaf first
        # the key: the thread's name, then the user stack, a comma line, the kernel stack
        lines = [l for l in body.split("\n") if l.strip()]
        thread = lines.pop(0).strip().rstrip(",").strip() if lines and not re.match(r"^\s*(0x)?[0-9a-f]+\s", lines[0]) else "?"
        cut = next((i for i, l in enumerate(lines) if l.strip() == ","), len(lines))
        user = [frame(l) for l in lines[:cut]]
        kern = [frame(l) + "_[k]" for l in lines[cut + 1:] if l.strip() != ","]
        stack = ";".join([thread.replace(";", ":")] + list(reversed(user)) + list(reversed(kern)))
        folded[stack] = folded.get(stack, 0) + int(c)
for k, v in sorted(folded.items()):
    print(f"{k} {v}")
