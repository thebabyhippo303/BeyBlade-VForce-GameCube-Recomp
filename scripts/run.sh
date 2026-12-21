#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Play from the command line.
#
#   scripts/run.sh [DISC.iso | DISC.nkit.iso | DISC.rvz | ARCHIVE.7z/.zip] [host options...]
#
# The disc is checked (GBTE70, main.dol digest); an archive or RVZ/WIA is unpacked once
# into ../work/disc. Without a disc argument the staged disc in ../work/disc is used.
# Core resolution prefers BEY_CORE, then ../work/<id>/core/*.so, then ../work/<id>/ppc/native/*.so,
# then a bundled prebuilt core in cores/<id>/ (selecting x86-64-v3 vs -base.so by CPU flags).
# The host is built first when missing (scripts/build_host.sh). The memory card goes to
# ../work/saves/<id>, the renderer's settings and caches to ../work/eop.
#
# Environment: BEY_WORK, BEY_CORE (main core .so), EOP_LIB (renderer library), BEY_HOST,
# BEY_IDLE, BEY_TEX_PACK, BEY_SHADER_SEED.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${BEY_WORK:-$(dirname "$ROOT")/work}"
export BEY_WORK="$WORK"

DISC=""
if [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then DISC="$1"; shift; fi
DISC="${DISC:-${BEY_DISC:-}}"
if [ -z "$DISC" ]; then
  DISC="$(ls "$WORK"/disc/*.iso "$WORK"/disc/*.gcm 2>/dev/null | head -1 || true)"
  [ -n "$DISC" ] || { echo "run: give your disc (ISO, NKit ISO, RVZ/WIA, or the 7z/zip it came in)" >&2; exit 2; }
fi
DISC="$(python3 -I "$ROOT/scripts/beydisc.py" import "$DISC")"
GAME="$(python3 -I "$ROOT/scripts/beydisc.py" info "$DISC" | cut -d" " -f1)"
GW="$WORK/$GAME"

HOST="${BEY_HOST:-$ROOT/build/kami-gc}"
[ -x "$HOST" ] || [ ! -x "$ROOT/bin/kami-gc" ] || HOST="$ROOT/bin/kami-gc"
[ -x "$HOST" ] || "$ROOT/scripts/build_host.sh"

CORE="${BEY_CORE:-$(ls "$GW"/core/*.so "$GW"/ppc/native/*.so "$WORK"/ppc/native/*.so 2>/dev/null | head -1 || true)}"
if [ -z "$CORE" ] && [ -d "$ROOT/cores/$GAME" ]; then
  CPU_FLAGS="$(grep -m1 '^flags' /proc/cpuinfo 2>/dev/null || true)"
  if echo "$CPU_FLAGS" | grep -qw avx2 && echo "$CPU_FLAGS" | grep -qw bmi2 && echo "$CPU_FLAGS" | grep -qw fma && [ -f "$ROOT/cores/$GAME/$GAME.so" ]; then
    CORE="$ROOT/cores/$GAME/$GAME.so"
  elif [ -f "$ROOT/cores/$GAME/$GAME-base.so" ]; then
    CORE="$ROOT/cores/$GAME/$GAME-base.so"
  elif [ -f "$ROOT/cores/$GAME/$GAME.so" ]; then
    CORE="$ROOT/cores/$GAME/$GAME.so"
  fi
fi
if [ -z "$CORE" ]; then
  "$ROOT/scripts/make_core.sh" "$DISC"
  CORE="$(ls "$GW"/ppc/native/*.so | head -1)"
fi
# One core: main.dol + menu.rel + battle.rel. A core from an older lift is refused.
if command -v nm >/dev/null; then
  SYMS="$(nm -D --defined-only "$CORE")"
  for s in nimbus_gx_stream rel5_nimbus_get_module rel4_nimbus_get_module; do
    printf '%s\n' "$SYMS" | grep -w "$s" >/dev/null || { echo "run: $CORE is an older lift (no $s); remove $GW/ppc and run scripts/make_core.sh" >&2; exit 1; }
  done
fi

if [ -z "${EOP_LIB:-}" ]; then
  # the newest downloaded or bundled release first (version order: 0.1.10 after 0.1.9)
  for c in $(ls -d "$WORK"/eye-of-providence-*-linux-x86_64 "$ROOT"/eye-of-providence-*-linux-x86_64 2>/dev/null | sort -rV | sed 's|$|/lib/libsagas_live_graphics.so|') \
           "$WORK/eye-of-providence/build/renderer/base/native/sagas/libsagas_live_graphics.so" \
           "$HOME/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so"; do
    [ -f "$c" ] && { EOP_LIB="$c"; break; }
  done
fi
[ -n "${EOP_LIB:-}" ] && [ -f "$EOP_LIB" ] || { echo "run: Eye of Providence is required: run scripts/setup.sh or set EOP_LIB" >&2; exit 1; }

IDLE_VAL="${BEY_IDLE:-}"
if [ -z "$IDLE_VAL" ]; then
  for ic in "$GW/idle.txt" "$ROOT/lift/$GAME/idle.txt" "$ROOT/lift/idle.txt"; do
    [ -f "$ic" ] && { IDLE_VAL="$(tr -d ' \t\r\n' < "$ic")"; break; }
  done
fi
IDLE=()
[ -n "$IDLE_VAL" ] && [ "$IDLE_VAL" != "0" ] && IDLE=(--idle "$IDLE_VAL")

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

TARGET_FPS_ARGS=()
case "$GAME" in
  GBTE70) TARGET_FPS_ARGS=(--target-fps 60) ;;
esac

TEX_PACK="${BEY_TEX_PACK:-}"
if [ -z "$TEX_PACK" ] && [ -f "$WORK/launcher-settings.json" ]; then
  TEX_PACK="$(python3 -I -c 'import json,sys; d=json.load(open(sys.argv[1])); print((d.get("texture_packs") or {}).get(sys.argv[2], ""))' "$WORK/launcher-settings.json" "$GAME" 2>/dev/null || true)"
fi
TEX_ARGS=()
[ -n "$TEX_PACK" ] && [ -d "$TEX_PACK" ] && TEX_ARGS=(--texture-pack "$TEX_PACK")

SEED_DIR="${BEY_SHADER_SEED:-}"
if [ -z "$SEED_DIR" ]; then
  for d in "$ROOT/shaders" "$ROOT/bin"; do
    [ -f "$d/initial_pipeline_cache.db" ] && { SEED_DIR="$d"; break; }
  done
fi
SEED_ARGS=()
[ -n "$SEED_DIR" ] && [ -f "$SEED_DIR/initial_pipeline_cache.db" ] && SEED_ARGS=(--shader-seed "$SEED_DIR")

mkdir -p "$WORK/saves/$GAME"
exec "$HOST" --core "$CORE" "${REL_IMAGES[@]}" "${IDLE[@]}" "${TARGET_FPS_ARGS[@]}" "${TEX_ARGS[@]}" "${SEED_ARGS[@]}" \
  --disc "$DISC" --eop "$EOP_LIB" \
  --eop-dir "$WORK/eop" --save-dir "$WORK/saves/$GAME" "$@"
