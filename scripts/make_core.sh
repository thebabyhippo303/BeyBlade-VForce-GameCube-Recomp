#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Lift Beyblade VForce (GBTE70) with Nimbus Lifter Kit 07 (pinned) and
# compile the native core. The disc image and everything generated from
# it stay OUTSIDE this repository (see .gitignore): this script writes
# only to $WORK (default ../work next to this checkout).
#
#   scripts/make_core.sh /path/to/game.iso
#
# Inputs decided by tools, not by eye: the lifter reads the disc, finds
# main.dol, discovers the functions and refuses (non-zero exit) if any
# reached instruction is unsupported. Two runs of the same inputs must
# produce byte-identical source (result.json records the digests).
set -euo pipefail

KIT_COMMIT=adb48c039193a2c6a28f7df4abcf53e9278c8f44
REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${BEY_WORK:-$(dirname "$REPO_ROOT")/work}"
DISC="${1:?usage: make_core.sh /path/to/game.iso}"

LIFTER="${NIMBUS_LIFTER:-$WORK/Nimbus-Lifter-kit07}"
if [ ! -x "$LIFTER/nimbus-lift" ]; then
  mkdir -p "$WORK"
  git clone https://github.com/thebabyhippo303/Nimbus-Lifter.git "$LIFTER"
  git -C "$LIFTER" checkout "$KIT_COMMIT"
fi
"$LIFTER/nimbus-lift" --verify >/dev/null

OUT="$WORK/ppc"
if [ -e "$OUT" ]; then
  echo "make_core: $OUT already exists; remove it (or set BEY_WORK) to relift" >&2
  exit 1
fi
echo "make_core: lifting $DISC (kit $KIT_COMMIT) -> $OUT"
"$LIFTER/nimbus-lift" --target gc --input "$DISC" --out "$OUT" --compile --jobs "${JOBS:-4}"

python3 - "$OUT/result.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r["status"] == "compiled", r
print("make_core: lifted", r["metrics"]["functions"], "guest functions, module",
      r["module"], "sha256", r["module_sha256"][:16] + "...")
print("make_core: core .so is at", r["module"], "inside the lift output (keep it outside the repo)")
PY
