#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Play from the command line.
#
#   scripts/run.sh [DISC.iso | DISC.nkit.iso | ARCHIVE.7z/.zip] [host options...]
#
# The disc is checked (GBTE70, main.dol digest); an archive is unpacked once
# into ../work/disc. Without a disc argument the staged disc in ../work/disc
# is used. The game is the disc's: each game keeps its own core and saves under
# ../work/<game id>. The core is the first of ../work/<id>/core/*.so (a core you
# supply) and ../work/<id>/ppc/native/*.so (a Nimbus Lifter lift, made by
# scripts/make_core.sh when the game has a lift profile in lift/<id>/). The host is
# built first when missing (scripts/build_host.sh). The memory card goes to
# ../work/saves/<id>, the renderer's settings and caches to ../work/eop.
#
# Environment: BEY_WORK, BEY_CORE (main core .so), EOP_LIB (renderer library).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${BEY_WORK:-$(dirname "$ROOT")/work}"
export BEY_WORK="$WORK"

DISC=""
if [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then DISC="$1"; shift; fi
DISC="${DISC:-${BEY_DISC:-}}"
if [ -z "$DISC" ]; then
  DISC="$(ls "$WORK"/disc/*.iso "$WORK"/disc/*.gcm 2>/dev/null | head -1 || true)"
  [ -n "$DISC" ] || { echo "run: give your disc (ISO, NKit ISO, or the 7z/zip it came in)" >&2; exit 2; }
fi
DISC="$(python3 -I "$ROOT/scripts/beydisc.py" import "$DISC")"
GAME="$(python3 -I "$ROOT/scripts/beydisc.py" info "$DISC" | cut -d" " -f1)"
GW="$WORK/$GAME"

HOST="$ROOT/build/beyblade-gc"
[ -x "$HOST" ] || "$ROOT/scripts/build_host.sh"

CORE="${BEY_CORE:-$(ls "$GW"/core/*.so "$GW"/ppc/native/*.so "$WORK"/ppc/native/*.so 2>/dev/null | head -1 || true)}"
if [ -z "$CORE" ]; then
  "$ROOT/scripts/make_core.sh" "$DISC"
  CORE="$(ls "$GW"/ppc/native/*.so | head -1)"
fi
# One core: main.dol. A core from an older lift (no Direct GX hooks) is refused.
if command -v nm >/dev/null; then
  SYMS="$(nm -D --defined-only "$CORE")"
  for s in nimbus_gx_stream rel5_nimbus_get_module rel4_nimbus_get_module; do
    printf '%s\n' "$SYMS" | grep -w "$s" >/dev/null || { echo "run: $CORE is an older lift (no $s); remove $GW/ppc and run scripts/make_core.sh" >&2; exit 1; }
  done
fi

if [ -z "${EOP_LIB:-}" ]; then
  # the newest downloaded release first (version order: 0.1.10 after 0.1.9)
  for c in $(ls -d "$WORK"/eye-of-providence-*-linux-x86_64 2>/dev/null | sort -rV | sed 's|$|/lib/libsagas_live_graphics.so|') \
           "$WORK/eye-of-providence/build/renderer/base/native/sagas/libsagas_live_graphics.so" \
           "$HOME/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so"; do
    [ -f "$c" ] && { EOP_LIB="$c"; break; }
  done
fi
[ -n "${EOP_LIB:-}" ] && [ -f "$EOP_LIB" ] || { echo "run: Eye of Providence is required: run scripts/setup.sh or set EOP_LIB" >&2; exit 1; }

# --idle ADDR:SDA: the SDK idle loop in SelectThread (lwz rD,SDA(r13); cmplwi rD,0; beq itself). Not derived for this
# game yet (docs/STATUS.md); without it the host simply does not skip idle time. Set BEY_IDLE=ADDR:SDA to pass one.
IDLE_VAL="${BEY_IDLE:-}"
if [ -z "$IDLE_VAL" ]; then
  for ic in "$GW/idle.txt" "$ROOT/lift/$GAME/idle.txt" "$ROOT/lift/idle.txt"; do
    [ -f "$ic" ] && { IDLE_VAL="$(tr -d '\r\n ' < "$ic")"; break; }
  done
fi
IDLE=()
[ -n "$IDLE_VAL" ] && IDLE=(--idle "$IDLE_VAL")
# --rel-image: a REL module at the address the game links it, when make_core.sh lifted any (none on this disc)
# The performance overlay is on by default, as the launcher sets it (launcher.py: the rows of
# eop/user/performance.ini); a start from here writes the same rows when there are none yet.
if [ ! -f "$WORK/eop/user/performance.ini" ]; then
  mkdir -p "$WORK/eop/user"
  printf '%s=1\n' fps speed maximum load frametime vi resolution > "$WORK/eop/user/performance.ini"
fi
REL_IMAGES=()
for rc in "$GW/rel-images.txt" "$ROOT/lift/$GAME/rel-images.txt" "$ROOT/lift/rel-images.txt"; do
  if [ -f "$rc" ]; then
    while read -r spec; do [ -n "$spec" ] && REL_IMAGES+=(--rel-image "$spec"); done < "$rc"
    break
  fi
done
mkdir -p "$WORK/saves/$GAME"
exec "$HOST" --core "$CORE" "${REL_IMAGES[@]}" "${IDLE[@]}" \
  --disc "$DISC" --eop "$EOP_LIB" \
  --eop-dir "$WORK/eop" --save-dir "$WORK/saves/$GAME" "$@"
