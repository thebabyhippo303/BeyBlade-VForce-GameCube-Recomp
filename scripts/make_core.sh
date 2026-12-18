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

# This title needs kit changes (lift/kit07-beyblade.patch): GXBegin's vertex
# count is in r31 here (r30 in Sagas); vertex stores into an open draw stay
# in the draw; REL modules take an explicit BSS address (rel_bss) and may
# open draws through the main executable's GXBegin (GXBegin_external).
# Apply them to a COPY of the pinned kit and refresh its checksum manifest.
KIT="$WORK/kit07-beyblade"
if [ ! -x "$KIT/nimbus-lift" ]; then
  rm -rf "$KIT" && cp -a "$LIFTER" "$KIT"
  patch -d "$KIT" -p1 < "$REPO_ROOT/lift/kit07-beyblade.patch"
  python3 "$REPO_ROOT/scripts/refresh_kit_sums.py" "$KIT" "$REPO_ROOT/lift/kit07-beyblade.patch"
fi
"$KIT/nimbus-lift" --verify >/dev/null
cp "$REPO_ROOT"/lift/*.json "$WORK/"

OUT="$WORK/ppc"
if [ -e "$OUT" ]; then
  echo "make_core: $OUT already exists; remove it (or set BEY_WORK) to relift" >&2
  exit 1
fi
echo "make_core: lifting $DISC (kit $KIT_COMMIT) -> $OUT"
(cd "$WORK" && "$KIT/nimbus-lift" --profile "$WORK/lift-profile.json" --input "$DISC" --out "$OUT" --compile --jobs "${JOBS:-4}")

python3 - "$OUT/result.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r["status"] == "compiled", r
print("make_core: lifted", r["metrics"]["functions"], "guest functions, module",
      r["module"], "sha256", r["module_sha256"][:16] + "...")
print("make_core: core .so is at", r["module"], "inside the lift output (keep it outside the repo)")
PY

# REL modules: the game links them at run time (OSLink) at fixed heap
# addresses; each is lifted for exactly that base and BSS (checked against a
# live link of the same bytes) and loaded with --rel-core ID:BASE:BSS:PATH.
python3 "$REPO_ROOT/scripts/disc_file.py" "$DISC" menu.rel "$WORK/menu.rel"
REL_OUT="$WORK/ppc-menu"
if [ -e "$REL_OUT" ]; then
  echo "make_core: $REL_OUT already exists; remove it to relift" >&2
  exit 1
fi
(cd "$WORK" && "$KIT/nimbus-lift" --profile "$WORK/rel-menu-profile.json" --input "$WORK/menu.rel" \
   --out "$REL_OUT" --compile --jobs "${JOBS:-4}")
echo "make_core: menu.rel core at $REL_OUT/native/GBTR05.so (--rel-core 5:0x8040BC40:0x804740C0:<path>)"

# battle.rel (module 4): linked at the same base once menu.rel is unloaded.
python3 "$REPO_ROOT/scripts/disc_file.py" "$DISC" battle.rel "$WORK/battle.rel"
REL_OUT="$WORK/ppc-battle"
if [ -e "$REL_OUT" ]; then
  echo "make_core: $REL_OUT already exists; remove it to relift" >&2
  exit 1
fi
(cd "$WORK" && "$KIT/nimbus-lift" --profile "$WORK/rel-battle-profile.json" --input "$WORK/battle.rel" \
   --out "$REL_OUT" --compile --jobs "${JOBS:-4}")
echo "make_core: battle.rel core at $REL_OUT/native/GBTR04.so (--rel-core 4:0x8040BC40:0x804489A0:<path>)"
