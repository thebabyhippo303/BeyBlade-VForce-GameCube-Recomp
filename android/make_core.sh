#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Lift and cross-compile this port's GameCube disc (including any REL images in lift-profile.json)
# into a single Android arm64 native core (.so) with the pinned Nimbus Lifter (70c9e2c) and Android NDK r29.
#
#   ANDROID_NDK=/path/to/android-ndk-r29 android/make_core.sh /path/to/game.iso
#
# Supports both lift/<GAME>/lift-profile.json and lift/lift-profile.json, and links any REL images
# in ppc/result.json["images"] into the same arm64 .so with their symbols prefixed (llvm-objcopy --redefine-syms).
set -euo pipefail

KIT_COMMIT=70c9e2c9b58d974e8929e955878f051981de7795
REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${BEY_WORK:-$(dirname "$REPO_ROOT")/work}"
DISC="${1:?usage: ANDROID_NDK=... android/make_core.sh /path/to/game.iso}"
: "${ANDROID_NDK:?set ANDROID_NDK to Android NDK r29}"

TOOLCHAIN="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
CC="$TOOLCHAIN/aarch64-linux-android30-clang"
STRIP="$TOOLCHAIN/llvm-strip"
NM="$TOOLCHAIN/llvm-nm"
OBJCOPY="$TOOLCHAIN/llvm-objcopy"
[ -x "$CC" ] || { echo "android/make_core.sh: compiler not found: $CC" >&2; exit 1; }

DISC="$(BEY_WORK="$WORK" python3 -I "$REPO_ROOT/scripts/beydisc.py" import "$DISC")"
GAME="$(BEY_WORK="$WORK" python3 -I "$REPO_ROOT/scripts/beydisc.py" info "$DISC" | cut -d" " -f1)"
GW="$WORK/$GAME"
PROF_DIR=""
if [ -f "$REPO_ROOT/lift/$GAME/lift-profile.json" ]; then
  PROF_DIR="$REPO_ROOT/lift/$GAME"
elif [ -f "$REPO_ROOT/lift/lift-profile.json" ]; then
  PROF_DIR="$REPO_ROOT/lift"
else
  echo "android/make_core.sh: $GAME has no lift profile yet" >&2
  exit 1
fi

PPC="$GW/ppc"
if [ ! -f "$PPC/source/build.json" ]; then
  LIFTER="${NIMBUS_LIFTER:-$WORK/Nimbus-Lifter}"
  if [ ! -x "$LIFTER/nimbus-lift" ]; then
    mkdir -p "$WORK"
    git clone https://github.com/thebabyhippo303/Nimbus-Lifter.git "$LIFTER"
  fi
  if [ -z "${NIMBUS_LIFTER:-}" ] && [ "$(git -C "$LIFTER" rev-parse HEAD)" != "$KIT_COMMIT" ]; then
    git -C "$LIFTER" fetch -q origin
    git -C "$LIFTER" checkout -q "$KIT_COMMIT"
  fi
  "$LIFTER/nimbus-lift" --verify >/dev/null
  mkdir -p "$GW"
  cp "$PROF_DIR"/*.json "$GW/"
  for tf in rel-images.txt idle.txt; do [ -f "$PROF_DIR/$tf" ] && cp "$PROF_DIR/$tf" "$GW/$tf"; done
  if [ -e "$PPC" ]; then
    echo "android/make_core.sh: $PPC exists without source/build.json; remove it to relift" >&2
    exit 1
  fi
  echo "android/make_core.sh: lifting $DISC (Nimbus Lifter $(git -C "$LIFTER" rev-parse --short HEAD 2>/dev/null || echo local)) -> $PPC"
  (cd "$GW" && "$LIFTER/nimbus-lift" --profile "$GW/lift-profile.json" --input "$DISC" --out "$PPC" --jobs "${JOBS:-$(nproc)}")
else
  echo "android/make_core.sh: reusing lifted portable source in $PPC/source"
fi

OUT_DIR="$GW/android-core"
mkdir -p "$OUT_DIR"
OPT="${BEY_OPT:-O2}"
JOBS="${JOBS:-$(nproc)}"
echo "android/make_core.sh: cross-compiling $GAME for arm64-v8a (-$OPT, $JOBS jobs) -> $OUT_DIR/$GAME.so"

python3 - "$PPC" "$OUT_DIR" "$GAME" "$CC" "$STRIP" "$NM" "$OBJCOPY" "$OPT" "$JOBS" <<'PY'
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

ppc_dir = Path(sys.argv[1])
out_dir = Path(sys.argv[2])
game = sys.argv[3]
cc, strip, nm, objcopy = sys.argv[4], sys.argv[5], sys.argv[6], sys.argv[7]
opt = sys.argv[8]
jobs = int(sys.argv[9])

res = json.loads((ppc_dir / "result.json").read_text())
src_dir = ppc_dir / "source"
plan = json.loads((src_dir / "build.json").read_text())


def stage_arm64_source(orig_src: Path, stage_root: Path) -> Path:
    dc_hdr = orig_src / "funcs" / "sagas_dc.h"
    if not dc_hdr.is_file():
        return orig_src
    hdr_txt = dc_hdr.read_text()
    if '__asm__("" : "+x"(z))' not in hdr_txt:
        return orig_src
    stage_root.mkdir(parents=True, exist_ok=True)
    for entry in orig_src.iterdir():
        if entry.name in ("funcs", "unity"):
            sub = stage_root / entry.name
            sub.mkdir()
            for child in entry.iterdir():
                if entry.name == "funcs" and child.name == "sagas_dc.h":
                    (sub / child.name).write_text(hdr_txt.replace('__asm__("" : "+x"(z))', '__asm__("" : "+w"(z))'))
                else:
                    (sub / child.name).symlink_to(child)
        else:
            (stage_root / entry.name).symlink_to(entry)
    return stage_root


def compile_tree(tree_src: Path, tree_plan: dict, stage_dir: Path, obj_sub: Path):
    croot = stage_arm64_source(tree_src, stage_dir)
    obj_sub.mkdir(parents=True, exist_ok=True)
    flags = [*tree_plan["flags"], "-" + opt, "-fno-semantic-interposition"]

    def compile_one(item):
        idx, rel = item
        obj = obj_sub / f"part{idx:05d}.o"
        subprocess.run([cc, *flags, "-c", rel, "-o", str(obj)], cwd=croot, check=True)
        return obj

    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        return list(pool.map(compile_one, enumerate(tree_plan["units"])))


t0 = time.monotonic()
total_units = len(plan["units"])
with tempfile.TemporaryDirectory(dir=out_dir, prefix=".obj-") as tmp:
    tmp_path = Path(tmp)
    objects = compile_tree(src_dir, plan, tmp_path / "src_main", tmp_path / "obj_main")
    exports = list(plan.get("exports", []))
    if (src_dir / "nimbus_hand_gx.h").is_file() and "nimbus_gx_stream" not in exports:
        exports.append("nimbus_gx_stream")

    for img in res.get("images", []):
        prefix = img["prefix"]
        img_src = ppc_dir / img["source"]
        img_plan = json.loads((img_src / "build.json").read_text())
        total_units += len(img_plan["units"])
        parts = compile_tree(img_src, img_plan, tmp_path / f"src_{prefix}", tmp_path / f"obj_{prefix}")
        joined = tmp_path / f"{prefix}image.o"
        subprocess.run([cc, "-r", "-nostdlib", "-o", str(joined), *map(str, parts)], check=True)
        listing = subprocess.check_output([nm, "--defined-only", "--extern-only", str(joined)], text=True)
        names = sorted({line.split()[-1] for line in listing.splitlines() if line.split()})
        renames = tmp_path / f"{prefix}renames.txt"
        renames.write_text("".join(f"{n} {prefix}{n}\n" for n in names))
        subprocess.run([objcopy, f"--redefine-syms={renames}", str(joined)], check=True)
        objects.append(joined)
        exports.extend(prefix + e for e in img_plan.get("exports", []))

    raw_so = tmp_path / f"{game}.so"
    subprocess.run([cc, "-shared", "-Wl,-z,defs", "-Wl,-Bsymbolic-functions", "-o", str(raw_so), *map(str, objects), "-lm"], check=True)
    subprocess.run([strip, "--strip-unneeded", str(raw_so)], check=True)

    sym_out = subprocess.check_output([nm, "-D", "--defined-only", str(raw_so)], text=True)
    public = {line.split()[-1] for line in sym_out.splitlines() if line.split()}
    missing = [e for e in exports if e not in public]
    if missing:
        raise SystemExit(f"android/make_core.sh: missing expected exports: {missing}")

    dst_so = out_dir / f"{game}.so"
    os.replace(raw_so, dst_so)

h = hashlib.sha256()
with dst_so.open("rb") as f:
    for chunk in iter(lambda: f.read(1 << 20), b""):
        h.update(chunk)
digest = h.hexdigest()
elapsed = round(time.monotonic() - t0, 2)
meta = {
    "id": game,
    "abi": "arm64-v8a",
    "optimization": opt,
    "compilation_units": total_units,
    "images": [i["prefix"] for i in res.get("images", [])],
    "module": f"{game}.so",
    "module_sha256": digest,
    "size_bytes": dst_so.stat().st_size,
    "compile_seconds": elapsed,
}
(out_dir / "result-android.json").write_text(json.dumps(meta, indent=2) + "\n")
print(f"android/make_core.sh: built {dst_so} ({total_units} units, {len(res.get('images', []))} REL image(s), "
      f"{dst_so.stat().st_size / (1024*1024):.1f} MiB, {elapsed}s, sha256 {digest[:16]}...)")
PY
