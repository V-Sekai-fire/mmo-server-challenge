#!/usr/bin/env python3
"""Cut a braid program into pieces: one a first event. pieces.py <prog.vsrel> <out-dir> prints the pieces' paths.

The vsrel runtime's heap is fixed (relations/runtime/vkr_runtime.cpp: a program that needs more is cut into
pieces by its driver, never given more). A braid program generates every order of its events with
perm(<events>, q) and then filters them, so its interleaved search grows with the number of orders. Piece k
binds the order's first event to the k-th event before perm runs, which prunes the generation; the pieces'
answers together are the program's answers, each once."""
import os
import sys

src = open(sys.argv[1]).read()
out = sys.argv[2]
head = "solve (q):\n  perm("
i = src.index(head) + len(head)
if src[i] != "[":
    sys.exit("pieces.py: the solve clause must start with perm([...], q)")
depth, j, start, events = 0, i, i + 1, []
while True:
    c = src[j]
    if c == "[":
        depth += 1
    elif c == "]":
        depth -= 1
        if depth == 0:
            events.append(src[start:j].strip())
            break
    elif c == "," and depth == 1:
        events.append(src[start:j].strip())
        start = j + 1
    j += 1
if len(set(events)) != len(events):
    sys.exit("pieces.py: the events must be distinct, or a piece would repeat answers")
name = os.path.basename(sys.argv[1])[: -len(".vsrel")]
for k, e in enumerate(events):
    p = os.path.join(out, f"{name}.{k}.vsrel")
    piece = src.replace("solve (q):\n", f"relation first(x, l):\n  given (r):\n    [x, & r] =~ l\n\nsolve (q):\n  first({e}, q)\n", 1)
    open(p, "w").write(piece)
    print(p)
