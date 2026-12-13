#!/usr/bin/env bash
for n in 200 1000 5000; do for s in 1 2 3 4 5 6 7 8; do "$(dirname "$0")"/l2_commit $n $s 400 0; done; done
for s in 1 2 3 4 5 6 7 8; do "$(dirname "$0")"/l2_commit 1000 $s 40 1; done
echo DONE
