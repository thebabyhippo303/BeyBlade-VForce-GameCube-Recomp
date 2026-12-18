#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Lift Beyblade VForce (GBTE70) with the Nimbus Lifter (Kit 07, pinned) into
# one native core. The disc image and everything generated from it stay
# OUTSIDE this repository (see .gitignore): this script writes only to $WORK
# (default ../work next to this checkout).
#
#   scripts/make_core.sh /path/to/game.iso
#
# One lift, one module: main.dol plus the two REL modules the game links at
# run time (menu.rel = module 5, battle.rel = module 4, both at 0x8040BC40),
# taken from the disc by the lifter's "images" option. Each REL is lifted for
# its run-time base and BSS (checked against a live OSLink of the same bytes)
# and linked into the same .so with its symbols prefixed (rel5_, rel4_); the
# host selects them with --rel-image ID:BASE:BSS:PREFIX.
#
# The core is compiled at -O2 (BEY_OPT=O0..O3 overrides; the lifter's own
# default is O0, a debugging build).
#
# Inputs decided by tools, not by eye: the lifter reads the disc, finds the
# functions and refuses (non-zero exit) if any reached instruction is
# unsupported. Two runs of the same inputs produce byte-identical source
# (result.json records the digests).
set -euo pipefail

KIT_COMMIT=709d190520b044e1b854244da6dfda9199e1de8b
REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${BEY_WORK:-$(dirname "$REPO_ROOT")/work}"
DISC="${1:?usage: make_core.sh /path/to/game.iso}"

LIFTER="${NIMBUS_LIFTER:-$WORK/Nimbus-Lifter-kit07}"
if [ ! -x "$LIFTER/nimbus-lift" ]; then
  mkdir -p "$WORK"
  git clone https://github.com/thebabyhippo303/Nimbus-Lifter.git "$LIFTER"
fi
if [ -z "${NIMBUS_LIFTER:-}" ] && [ "$(git -C "$LIFTER" rev-parse HEAD)" != "$KIT_COMMIT" ]; then
  git -C "$LIFTER" fetch -q origin
  git -C "$LIFTER" checkout -q "$KIT_COMMIT"
fi
"$LIFTER/nimbus-lift" --verify >/dev/null
cp "$REPO_ROOT"/lift/*.json "$WORK/"

OUT="$WORK/ppc"
if [ -e "$OUT" ]; then
  echo "make_core: $OUT already exists; remove it (or set BEY_WORK) to relift" >&2
  exit 1
fi
echo "make_core: lifting $DISC (Nimbus Lifter $(git -C "$LIFTER" rev-parse --short HEAD 2>/dev/null || echo local)) -> $OUT"
(cd "$WORK" && "$LIFTER/nimbus-lift" --profile "$WORK/lift-profile.json" --input "$DISC" --out "$OUT" --compile --opt "${BEY_OPT:-O2}" --jobs "${JOBS:-$(nproc)}")

python3 - "$OUT/result.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r["status"] == "compiled", r
print("make_core: lifted", r["metrics"]["functions"], "guest functions, module",
      r["module"], "sha256", r["module_sha256"][:16] + "...")
for i in r.get("images", []):
    print("make_core: image", i["prefix"], i["id"], i.get("member"), i["metrics"]["functions"], "guest functions")
print("make_core: one core .so at", r["module"], "inside the lift output (keep it outside the repo)")
PY
