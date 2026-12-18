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

**Fights are playable natively** (direct host runs on Linux, driven live in
the EoP window): tournament matches with launches, collisions, Bit-Beast
attacks on both sides and Sleep Out results; the game's MusyX/AX audio
frames are mixed by the host; the memory card creates the game's save and
reads it back. Not yet verified: continuing a saved player after a
restart, the launcher/package path, Windows/Android, netplay, and listening
to the audio. `docs/STATUS.md` has the exact verified list and the open
faults — read it before claiming more.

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
`--card-a FILE`, `--eop-dir DIR`; see `--help`.

Diagnostic environment variables: `BEY_PAD_RECORD=FILE` records the pad by
field, `BEY_PAD_REPLAY=FILE` replays it (then hands control back to live
input; use a new empty `--save-dir` for each replay), `BEY_TRACE_PAD`,
`BEY_TRACE_MC` (memory-card commands), `BEY_DUMP_RAM=FILE` (guest RAM at a
loud stop).

## Playing

EoP's GameCube keys: A = `x`, B = `z`, X = `c`, Y = `s`, Z = `d`,
L/R = `q`/`w`, Start = `Return`, stick = arrow keys.

- Lobby: stick walks (B runs), A talks. Walk to *Tournament* or
  *Free Battle* to start a match.
- Launch: after the Gimmick screen ("Push A") and the 3-2-1 countdown, your
  INDICATOR bar fills gold during "Let it…" — press **A** while it fills,
  before "Rip!". Pressing during the countdown, or too late, is a missed
  launch (a point to the opponent). **B** instead of A is a Bit-Beast launch
  when Legend Power is full.
- Battle: stick steers, A on a hit builds Legend Power, B fires your
  Bit-Beast (or dodges the opponent's), Z switches the camera, Start pauses.

## Smoke test

```sh
scripts/build_all.sh /path/to/Beyblade.iso path/to/libsagas_live_graphics.so
tests/smoke.sh ../work/ppc/native/GBTE70.so /path/to/Beyblade.iso path/to/libsagas_live_graphics.so 120
ctest --test-dir build --output-on-failure   # Hashi gc-dev contract test
```

## Layout

| Path | What |
|---|---|
| `host/` | The host: DOL/disc loader, Flipper device model (CP/PE/VI/PI/MI/DSP+ARAM+AI/DI/SI/EXI/GP), timing + interrupts, EoP session glue (Direct GX records, audio), memory card (Hashi format), IPL RTC/SRAM/font over EXI, REL core switching |
| `host/gc_ax.cpp` | The AX DSP microcode's frame work done by the host: SDK and MusyX command lists, voice decode (ADPCM/PCM), resampling, mixing, AI-DMA output |
| `lift/` | Kit 07 patch, lift profiles for the DOL and the two REL modules, Direct GX profiles |
| `scripts/make_core.sh` | Pinned Kit 07 lift + compile of the user's disc |
| `scripts/build_all.sh` | Host build (+ core if a disc is given) |
| `scripts/gate.sh` | Source gate: EoP required, no FIFO/emulator paths |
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
