# Beyblade VForce: Super Tournament Battle — GameCube native port (template)

A native static-recompilation port of **Beyblade VForce: Super Tournament
Battle** (GameCube, `GBTE70`) built with the TNRP method: the game's
PowerPC code is lifted ahead of time to C (**Nimbus Lifter Kit 07**) and
compiled to a native module, and a fresh host supplies guest RAM, the
Flipper device registers, timing/interrupts, pads, memory card, disc and
DSP services. Graphics go only through **Eye of Providence (EoP)**, the
shared TNRP Vulkan renderer, opened as a GX window session. There is no
emulator and no interpreter anywhere in this tree, and no fallback path:
an unlifted guest address, an unknown device register, or an unrecognised
vector stub is a loud stop that names itself.

Licence: **GPLv3** (`LICENSE`). Vendored Hashi components keep their MIT
notice (`third_party/hashi/LICENSE-MIT.txt`).

## Status

Boot and SDK initialisation run end to end (OS/EXI/SI/DSP banners, memory
card probe, pad probe, interrupts, PPCSync). The first known fault is in
early heap/table initialisation — see `docs/STATUS.md` for the exact stop
and what is not yet verified. Read that before claiming anything plays.

## Build

You need: Linux x86-64, Clang 20, CMake 3.25+, Ninja, Python 3.12+, git,
a Vulkan-capable GPU/driver (for EoP), and **your own dump of the game
disc** (the disc image and everything generated from it stay outside this
repository — see `.gitignore`).

```sh
# 1. Lift the game (pinned Nimbus Lifter Kit 07 + lift/kit07-beyblade.patch)
#    and compile the cores: the main executable and the two REL modules
#    (menu.rel, battle.rel). Output goes to ../work (outside the repo).
scripts/make_core.sh /path/to/Beyblade.iso

# 2. Build the host.
TMPDIR=$PWD/../work/tmp CC=clang-20 CXX=clang++-20 scripts/build_all.sh

# 3. Run it (EoP library path from your Eye of Providence build).
./build/beyblade-gc \
  --core ../work/ppc/native/GBTE70.so \
  --rel-core 5:0x8040BC40:0x804740C0:../work/ppc-menu/native/GBTR05.so \
  --rel-core 4:0x8040BC40:0x804489A0:../work/ppc-battle/native/GBTR04.so \
  --disc /path/to/Beyblade.iso \
  --eop ~/eye-of-providence-public/build/renderer/base/native/sagas/libsagas_live_graphics.so
```

Eye of Providence is **required** — `--eop` has no default renderer and no
fallback. Build it from https://github.com/thebabyhippo303/eye-of-providence
(see its `BUILD.md`) and pass the resulting `libsagas_live_graphics.so`.

Useful run options: `--frames N`, `--seconds N`, `--uncapped`,
`--status-every N`, `--trace-{mmio,spr,di,si,dsp,exi} N`, `--save-dir DIR`,
`--card-a FILE`. `temporal` — see `--help`.

## Smoke test

```sh
scripts/build_all.sh /path/to/Beyblade.iso path/to/libsagas_live_graphics.so
tests/smoke.sh ../work/ppc/native/GBTE70.so /path/to/Beyblade.iso path/to/libsagas_live_graphics.so 120
ctest --test-dir build --output-on-failure   # Hashi gc-dev contract test
```

## Layout

| Path | What |
|---|---|
| `host/` | The host: DOL/disc loader, Flipper device model (CP/PE/VI/PI/MI/DSP+ARAM+AI/DI/SI/EXI/GP), timing + interrupts, EoP session glue, memory card (Hashi), IPL RTC/SRAM over EXI |
| `scripts/make_core.sh` | Pinned Kit 07 lift + compile of the user's disc |
| `scripts/build_all.sh` | Host build (+ core if a disc is given) |
| `launcher/launcher.py` | Minimal launcher wrapper (finds core/disc/EoP, runs the host) |
| `third_party/hashi/` | Vendored Hashi components (MIT): `gc-dev` (DTK/memory-card/SRAM) and `gc-cheats` |
| `docs/PORTING.md` | Route, rules, and how each piece was implemented |
| `docs/STATUS.md` | What is verified, the current fault, what is not verified |
| `PROVENANCE.md` | Exact revisions and borrowed components |

## Rules this port follows

From *TNRP's Declassified Recomp Survival Guide* (see `docs/PORTING.md`):
native lift only, one shared renderer (EoP), no emulator/interpreter/
fallback in the product path, loud stops instead of invented answers,
game data and generated code outside the source tree.
