#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Minimal launcher for the Beyblade GC template port.

Finds the lifted core, the user's disc image and the Eye of Providence
library (arguments, environment, then the conventional work-folder
layout), then execs the host. EoP is required: there is no other
renderer in this port.

Usage:
  launcher.py --disc GAME.iso [--core CORE.so] [--eop LIB.so] [--exe HOST] [host args...]
Environment: BEY_CORE, BEY_DISC, EOP_LIB, BEY_EXE, BEY_WORK (default: ../work
next to this repository checkout).
"""
import os
import subprocess
import sys


def find_first(candidates):
    for c in candidates:
        if c and os.path.exists(c):
            return c
    return None


def main():
    args = sys.argv[1:]
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    work = os.environ.get("BEY_WORK") or os.path.join(os.path.dirname(repo), "work")

    def take(flag, env, default=None):
        if flag in args:
            i = args.index(flag)
            val = args[i + 1]
            del args[i:i + 2]
            return val
        return os.environ.get(env) or default

    disc = take("--disc", "BEY_DISC")
    core = take("--core", "BEY_CORE", find_first(
        [os.path.join(work, "ppc", "native", "GBTE70.so")]))
    # REL modules lifted by scripts/make_core.sh, each for its run-time link
    # address (module id : base : BSS : core).
    rel_cores = []
    for rel_id, base, bss, folder, name in (("5", "0x8040BC40", "0x804740C0", "ppc-menu", "GBTR05.so"),
                                            ("4", "0x8040BC40", "0x804489A0", "ppc-battle", "GBTR04.so")):
        path = os.path.join(work, folder, "native", name)
        if os.path.exists(path):
            rel_cores += ["--rel-core", f"{rel_id}:{base}:{bss}:{path}"]
    eop = take("--eop", "EOP_LIB", find_first([
        os.path.expanduser("~/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so")]))
    exe = take("--exe", "BEY_EXE", os.path.join(repo, "build", "beyblade-gc"))

    missing = [n for n, v in (("--disc", disc), ("--core", core), ("--eop", eop)) if not v]
    if missing:
        print(f"launcher: missing required: {', '.join(missing)}", file=sys.stderr)
        print("build the core with scripts/make_core.sh and EoP from "
              "https://github.com/thebabyhippo303/eye-of-providence", file=sys.stderr)
        return 2
    if not os.path.exists(exe):
        print(f"launcher: host executable not found at {exe} (run scripts/build_all.sh)", file=sys.stderr)
        return 2
    cmd = [exe, "--core", core, *rel_cores, "--disc", disc, "--eop", eop, *args]
    print("launcher:", " ".join(cmd), file=sys.stderr)
    return subprocess.call(cmd)


if __name__ == "__main__":
    raise SystemExit(main())
