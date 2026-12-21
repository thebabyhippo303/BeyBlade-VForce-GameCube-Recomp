#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Play from the command line on any system (scripts/run.sh does the same with bash on Linux).

  run.py [DISC.iso | DISC.nkit.iso | DISC.rvz | ARCHIVE.7z/.zip] [host options...]

The disc is checked (GBTE70, main.dol digest); an archive or RVZ/WIA is unpacked once into ../work/disc.
Without a disc argument the staged disc in ../work/disc is used. Each game keeps its own core and saves
under ../work/<game id>. Core resolution prefers BEY_CORE, then ../work/<id>/core, then ../work/<id>/ppc/native
(a local Nimbus Lifter lift), then a bundled prebuilt core in cores/<id>/ inside an all-in-one package.
The memory card goes to ../work/saves/<id>, the renderer's settings and caches to ../work/eop.

Environment: BEY_WORK, BEY_CORE (main core), EOP_LIB (renderer library), BEY_HOST (the host program),
BEY_IDLE, BEY_TEX_PACK (HD texture pack directory), BEY_SHADER_SEED (directory with initial_pipeline_cache.db).
"""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import beydisc  # noqa: E402

WINDOWS = os.name == "nt"
LIB = ".dll" if WINDOWS else ".so"
PLATFORM = "windows-x86_64" if WINDOWS else "linux-x86_64"
TARGET_FPS = {"GBTE70": 60}


def work_dir():
    return Path(os.environ.get("BEY_WORK") or ROOT.parent / "work")


def host_program():
    """The host: BEY_HOST, else this checkout's build, else bin/ beside it (an all-in-one package)."""
    name = "kami-gc.exe" if WINDOWS else "kami-gc"
    for c in (os.environ.get("BEY_HOST", ""), ROOT / "build" / name, ROOT / "bin" / name):
        if c and Path(c).is_file():
            return Path(c)
    return None


def renderer_library(work):
    """The newest downloaded or included Eye of Providence release for this system, else a local build."""
    if os.environ.get("EOP_LIB"):
        return Path(os.environ["EOP_LIB"])
    name = "libsagas_live_graphics" + LIB
    sub = "bin" if WINDOWS else "lib"
    found = [*work.glob(f"eye-of-providence-*-{PLATFORM}/{sub}/{name}"),
             *ROOT.glob(f"eye-of-providence-*-{PLATFORM}/{sub}/{name}")]
    releases = sorted(found, key=lambda p: [int(n) for n in re.findall(r"\d+", p.parents[1].name)], reverse=True)
    local = [work / "eye-of-providence/build/renderer/base/native/sagas" / name]
    if not WINDOWS:
        local.append(Path.home() / "eye-of-providence-public/build/renderer/base/native/sagas" / name)
    return next((p for p in [*releases, *local] if p.is_file()), None)


def _cpu_supports_v3():
    if WINDOWS:
        return True
    try:
        txt = Path("/proc/cpuinfo").read_text(errors="replace")
        for line in txt.splitlines():
            if line.startswith("flags"):
                flags = set(line.split(":", 1)[1].split())
                return {"avx2", "bmi2", "fma"}.issubset(flags)
    except OSError:
        pass
    return False


def bundled_core(gid):
    """A prebuilt native core shipped inside an all-in-one package (cores/<gid>/)."""
    d = ROOT / "cores" / gid
    if not d.is_dir():
        return None
    if not WINDOWS:
        v3 = d / f"{gid}.so"
        base = d / f"{gid}-base.so"
        if _cpu_supports_v3() and v3.is_file():
            return v3
        if base.is_file():
            return base
        if v3.is_file():
            return v3
    exact = d / f"{gid}{LIB}"
    if exact.is_file():
        return exact
    cores = sorted(d.glob("*" + LIB))
    return cores[0] if cores else None


def game_core(work, gid):
    if os.environ.get("BEY_CORE"):
        return Path(os.environ["BEY_CORE"])
    for d in (work / gid / "core", work / gid / "ppc" / "native", work / "ppc" / "native"):
        cores = sorted(d.glob("*" + LIB))
        if cores:
            return cores[0]
    return bundled_core(gid)


def _saved_texture_pack(work, gid):
    try:
        data = json.loads((work / "launcher-settings.json").read_text(encoding="utf-8", errors="replace"))
        p = str((data.get("texture_packs") or {}).get(gid) or "").strip()
        if p and Path(p).is_dir():
            return p
    except (OSError, ValueError, AttributeError):
        pass
    return ""


def shader_seed_dir():
    env_seed = os.environ.get("BEY_SHADER_SEED", "").strip()
    if env_seed:
        p = Path(env_seed)
        if p.is_file():
            return p.parent
        if (p / "initial_pipeline_cache.db").is_file():
            return p
    for d in (ROOT / "shaders", ROOT / "bin"):
        if (d / "initial_pipeline_cache.db").is_file():
            return d
    return None


def command(disc_arg=None, extra=()):
    """(argv, None) for the host, or (None, the reason it cannot start)."""
    work = work_dir()
    disc = disc_arg or os.environ.get("BEY_DISC", "")
    if not disc:
        staged = sorted([*work.glob("disc/*.iso"), *work.glob("disc/*.gcm")])
        if not staged:
            return None, "give your disc (ISO, NKit ISO, RVZ/WIA, or the 7z/zip it came in)"
        disc = str(staged[0])
    try:
        disc = str(beydisc.import_disc(disc))
    except (ValueError, OSError, subprocess.CalledProcessError) as e:
        return None, f"the disc could not be used: {e}"
    gid = beydisc.game_id(disc)
    host = host_program()
    if not host:
        return None, "the host is not built (scripts/setup.sh, or bin/ of the package)"
    core = game_core(work, gid)
    if not core:
        how = "scripts\\make_core.ps1" if WINDOWS else "scripts/make_core.sh"
        return None, f"no core for {gid}: put the core you have in {work / gid / 'core'} or run {how}"
    eop = renderer_library(work)
    if not eop:
        return None, "Eye of Providence is required: run the setup, or set EOP_LIB"
    perf = work / "eop" / "user" / "performance.ini"
    if not perf.is_file():  # the overlay is on by default, as the launcher sets it
        perf.parent.mkdir(parents=True, exist_ok=True)
        perf.write_text("".join(f"{k}=1\n" for k in ("fps", "speed", "maximum", "load", "frametime", "vi", "resolution")))
    saves = work / "saves" / gid
    saves.mkdir(parents=True, exist_ok=True)
    argv = [str(host), "--core", str(core)]
    for rel in (work / gid / "rel-images.txt", ROOT / "lift" / gid / "rel-images.txt", ROOT / "lift" / "rel-images.txt"):
        if rel.is_file():
            for spec in rel.read_text().split():
                argv += ["--rel-image", spec]
            break
    idle_val = os.environ.get("BEY_IDLE", "").strip()
    if not idle_val:
        for ic in (work / gid / "idle.txt", ROOT / "lift" / gid / "idle.txt", ROOT / "lift" / "idle.txt"):
            if ic.is_file():
                idle_val = ic.read_text().strip()
                break
    if idle_val and idle_val != "0":
        argv += ["--idle", idle_val]
    extra_list = list(extra)
    if gid in TARGET_FPS and "--target-fps" not in extra_list:
        argv += ["--target-fps", str(TARGET_FPS[gid])]
    if "--texture-pack" not in extra_list:
        tex_pack = os.environ.get("BEY_TEX_PACK", "").strip() or _saved_texture_pack(work, gid)
        if tex_pack and Path(tex_pack).is_dir():
            argv += ["--texture-pack", tex_pack]
    if "--shader-seed" not in extra_list:
        seed = shader_seed_dir()
        if seed:
            argv += ["--shader-seed", str(seed)]
    argv += ["--disc", disc, "--eop", str(eop), "--eop-dir", str(work / "eop"), "--save-dir", str(saves), *extra_list]
    return argv, None


def main(args):
    disc = args[0] if args and not args[0].startswith("-") else None
    argv, why = command(disc, args[1:] if disc else args)
    if not argv:
        print(f"run: {why}", file=sys.stderr)
        return 2
    if WINDOWS:  # Windows has no exec: wait for the game and pass on how it ended (the host is a console program:
        # no console window of its own, its output goes where run.py's goes)
        out = {}
        if sys.stdout is not None:  # hand the host our output (the launcher's log) explicitly: Windows passes no handles otherwise
            sys.stdout.flush()
            out = {"stdout": sys.stdout, "stderr": sys.stderr or sys.stdout}
        return subprocess.call(argv, creationflags=subprocess.CREATE_NO_WINDOW, **out)
    os.execv(argv[0], argv)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
