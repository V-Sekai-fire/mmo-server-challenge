#!/usr/bin/env python3
"""Fail when a tree under third_party/ is not its upstream repository at the commit its squash names.

git subtree --squash writes the upstream commit into the squash commit (git-subtree-split). For each
third_party/<name>, this reads the newest squash reachable from HEAD, fetches that commit from
<upstream-base>/<name>, and compares the vendored tree with the commit's tree. --same-tree also requires
the listed prefixes to hold one tree: every copy of a repository nested in another vendored one.

Usage:
  check_vendored_trees.py --upstream-base https://github.com/V-Sekai-fire [--same-tree PREFIX ...]
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path


def git(*arguments, check=True):
    result = subprocess.run(["git", *arguments], text=True, capture_output=True)
    if check and result.returncode != 0:
        raise SystemExit(f"git {' '.join(arguments)} failed: {result.stderr.strip()}")
    return result.stdout.strip() if result.returncode == 0 else None


def upstream_tree(upstream, commit):
    # A server that serves any reachable commit gives just that one; otherwise read its main.
    if git("fetch", "--quiet", "--no-tags", "--depth=1", upstream, commit, check=False) is None:
        git("fetch", "--quiet", "--no-tags", upstream, "main")
    return git("rev-parse", f"{commit}^{{tree}}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--upstream-base", required=True, help="URL or directory that holds each vendored repository")
    parser.add_argument("--same-tree", nargs="*", default=[], help="prefixes that must hold one tree")
    arguments = parser.parse_args()
    failures = 0
    third_party = Path("third_party")
    names = sorted(entry.name for entry in third_party.iterdir() if entry.is_dir()) if third_party.is_dir() else []
    for name in names:
        prefix = f"third_party/{name}"
        message = git("log", "-1", "--format=%B", f"--grep=^git-subtree-dir: {prefix}$", "HEAD")
        split = re.search(r"^git-subtree-split: ([0-9a-f]{40})$", message or "", re.MULTILINE)
        if not split:
            print(f"FAIL {prefix}: no squash commit names its upstream commit")
            failures += 1
            continue
        expected = upstream_tree(f"{arguments.upstream_base.rstrip('/')}/{name}", split.group(1))
        actual = git("rev-parse", f"HEAD:{prefix}")
        same = expected == actual
        failures += 0 if same else 1
        print(f"{'ok  ' if same else 'FAIL'} {prefix}: {name}@{split.group(1)[:12]} tree {expected[:12]}, vendored tree {actual[:12]}")
    if arguments.same_tree:
        trees = {prefix: git("rev-parse", f"HEAD:{prefix}") for prefix in arguments.same_tree}
        same = len(set(trees.values())) == 1
        failures += 0 if same else 1
        for prefix, tree in trees.items():
            print(f"{'ok  ' if same else 'FAIL'} {prefix}: tree {tree[:12]}")
    if failures:
        print(f"vendored tree check FAILED: {failures} problem(s)")
        return 1
    print(f"vendored tree check passed: {len(names)} vendored tree(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
